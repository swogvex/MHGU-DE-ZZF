// ZZF's own monster icons (S3.4): a third atlas after GU's HD_cmn_micon00 / 01, romfs nativeNX/zzf/micon_sd.tex or
// micon_hd.tex (tools/make_icons.py). Based on Definitive Edition 6.0.1's module/icons.c (GPL-3.0-or-later).
// GU's setter 0x56ef50(ui, obj, kind, index, ids) binds texture ids[index / 98] for index < 196 only, then sets the
// cell rect index % 98 for any index. Three hooks:
//   - in the setter (0x56ef58, after its push): for ZZF's index the sprite is bound to GU's second atlas (ids[1]),
//     then its entry (sprite +0x104) is swapped for a copy whose texture is ZZF's: same size, same cells. The sprite
//     keeps GU's texture ID (+0x100), so the quest board's rebind of that ID after the setter changes nothing. For
//     GU's index on a sprite that shows ZZF's atlas the ID is cleared first, so GU's bind does its work.
//     No atlas: cell 146, empty in GU's.
//   - the board's icon mapper 0x3a3178(_, byte) at its entry: bytes from 200 on are ZZF's cells.
//   - the board's loop at 0x6132e0: it adds the hyper badge to bytes from 142 on, so it goes on with byte 0 and the
//     mapper, called next, gets ZZF's byte from s_board.
#include "icons.h"

#include "forge_api.h"
#include "hook_stub.h"
#include "registry.h"

#define SET_HOOK 0x56ef58U
#define SET_W0 0xe1a07003U  // mov r7, r3
#define SET_W1 0xe1a08002U  // mov r8, r2
#define MAP_HOOK 0x3a3178U
#define MAP_W0 0xe351008eU  // cmp r1, #142
#define MAP_W1 0x22811072U  // addhs r1, r1, #114
#define LOOP_HOOK 0x6132e0U
#define LOOP_W0 0xe6ef7071U  // uxtb r7, r1
#define LOOP_W1 0xe1a01007U  // mov r1, r7
#define BIND 0xa4faf0U       // (sprite, texture ID)
#define RES_MGR 0x1839450U   // [[cell]] = the resource manager; its load (type, path, 1): vtable +0x30
#define MGR_LOAD_SLOT 12U
#define TYPE_TEXTURE 0x183f6e0U  // [cell] = rTexture's type
#define FALLBACK 146U
#define UI_GUI 0x24U  // the setter's ui -> its .gui; the sprite lookup is 0x546f48's
#define GUI_OBJ_N 0x298U
#define GUI_OBJS 0xf8U
#define GUI_OBJS_2 0x294U
#define OBJ_KINDS 0xd8U
#define SPR_GUI 0x78U
#define SPR_ID 0x100U
#define SPR_ENTRY 0x104U
#define NO_ID 0xffffffffU
#define ENTRY_WORDS 16U  // a .gui texture entry: 64 B
#define ENTRY_TEX 10U    // its word of the texture; words 1..3 are its flags and rect
#define TEX_GPU 0xd0U
#define TEX_W 0xdcU
#define TEX_H 0xe0U
#define SD 512U
#define HD 1024U  // GU's atlas as the "HD UI" mods replace it
#define POOL 8U
#define LOG_MAX 8U
#define BENCH_MONSTER 0x55U  // the Great Maccao

typedef void (*BindFn)(uint32_t sprite, uint32_t id);
typedef uint32_t (*LoadFn)(uint32_t mgr, uint32_t type, const char *path, uint32_t mode);

uint32_t zzf_icon_set_original;   // NOLINT(misc-use-internal-linkage)
uint32_t zzf_icon_map_original;   // NOLINT(misc-use-internal-linkage)
uint32_t zzf_icon_loop_original;  // NOLINT(misc-use-internal-linkage)

static uint32_t s_text;
static uint32_t s_on;
static uint32_t s_board;  // ZZF's icon byte between the board's loop and the mapper
static uint32_t s_tex[2];  // ZZF's atlas, SD and HD
static uint32_t s_tried[2];
static uint32_t s_pool[POOL][ENTRY_WORDS];  // entry copies: never freed, sprites point at them
static uint32_t s_pool_n;
static uint32_t s_logged;

static uint32_t rd(uint32_t address) {
    return *(const volatile uint32_t *)(uintptr_t)address;
}

static void wr(uint32_t address, uint32_t v) {
    *(volatile uint32_t *)(uintptr_t)address = v;
}

// ZZF's atlas of the size of GU's texture `gu`, loaded on first use; 0: none of that size, or not ready
static uint32_t atlas(uint32_t gu) {
    const uint32_t size = rd(gu + TEX_W);
    if (size != rd(gu + TEX_H) || (size != SD && size != HD)) {
        return 0U;
    }
    const uint32_t k = size == HD ? 1U : 0U;
    if (s_tried[k] == 0U) {
        s_tried[k] = 1U;
        const char *path = k != 0U ? "zzf\\micon_hd" : "zzf\\micon_sd";
        const uint32_t mgr = rd(rd(s_text + RES_MGR));
        const LoadFn load = (LoadFn)(uintptr_t)rd(rd(mgr) + (4U * MGR_LOAD_SLOT));
        s_tex[k] = load(mgr, rd(s_text + TYPE_TEXTURE), path, 1U);
        forge_log(s_tex[k] != 0U ? FORGE_LOG_INFO : FORGE_LOG_WARN, "zzf: icons: %s %s", path,
                  s_tex[k] != 0U ? "loaded" : "did not load");
    }
    const uint32_t t = s_tex[k];
    return t != 0U && rd(t + TEX_W) == size && rd(t + TEX_H) == size && rd(t + TEX_GPU) != 0U ? t : 0U;
}

static uint32_t is_copy(uint32_t entry) {
    const uint32_t first = (uint32_t)(uintptr_t)s_pool;
    return entry >= first && entry < first + (uint32_t)sizeof s_pool ? 1U : 0U;
}

// A copy of GU's texture entry that draws texture `tex`, one per flags and rect; 0: no room
static uint32_t copy_of(uint32_t entry, uint32_t tex) {
    for (uint32_t k = 0U; k < POOL; k++) {
        uint32_t *c = s_pool[k];
        if (k == s_pool_n) {
            for (uint32_t i = 0U; i < ENTRY_WORDS; i++) {
                c[i] = rd(entry + (4U * i));
            }
            c[ENTRY_TEX] = tex;
            s_pool_n++;
        }
        if (c[1] == rd(entry + 4U) && c[2] == rd(entry + 8U) && c[3] == rd(entry + 12U) && c[ENTRY_TEX] == tex) {
            return (uint32_t)(uintptr_t)c;
        }
    }
    return 0U;
}

// The setter's sprite, looked up as 0x546f48 does
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): GU's order
static uint32_t sprite_of(uint32_t ui, uint32_t obj, uint32_t kind) {
    const uint32_t gui = rd(ui + UI_GUI);
    const uint32_t n = rd(gui + GUI_OBJ_N);
    const uint32_t o = obj < n ? rd(rd(gui + GUI_OBJS) + (4U * obj)) : rd(rd(gui + GUI_OBJS_2) + (4U * (obj - n)));
    const uint32_t kinds = rd(o + OBJ_KINDS);
    return kinds != 0U ? rd(kinds + (4U * kind)) : 0U;
}

// The sprite shows ZZF's atlas (its cell is the setter's to set); 0 if it cannot
static uint32_t show(uint32_t sprite, uint32_t gu_id) {
    if (sprite == 0U || rd(sprite + SPR_GUI) == 0U) {
        return 0U;
    }
    ((BindFn)(uintptr_t)(s_text + BIND))(sprite, gu_id);  // nothing to do when it has that ID already
    const uint32_t entry = rd(sprite + SPR_ENTRY);
    if (is_copy(entry) != 0U) {
        return 1U;
    }
    const uint32_t gu = entry != 0U ? rd(entry + (4U * ENTRY_TEX)) : 0U;
    const uint32_t tex = gu != 0U ? atlas(gu) : 0U;
    const uint32_t copy = tex != 0U ? copy_of(entry, tex) : 0U;
    if (copy == 0U) {
        return 0U;
    }
    wr(sprite + SPR_ENTRY, copy);
    return 1U;
}

// Called by set_stub with the setter's r0..r3 (ui, obj, kind, index) and its fifth argument, GU's two texture IDs.
__attribute__((used)) static void zzf_icon_set(uint32_t *regs, const uint32_t *ids) {
    const uint32_t index = regs[3];
    if (index >= ICON_FIRST + ICON_CELLS) {
        return;
    }
    const uint32_t sprite = sprite_of(regs[0], regs[1], regs[2]);
    if (index < ICON_FIRST) {
        if (sprite != 0U && is_copy(rd(sprite + SPR_ENTRY)) != 0U) {
            wr(sprite + SPR_ID, NO_ID);
        }
        return;
    }
    const uint32_t ok = show(sprite, ids[1]);
    if (ok == 0U) {
        regs[3] = FALLBACK;
    }
    if (s_logged < LOG_MAX) {
        s_logged++;
        forge_log(FORGE_LOG_INFO, "zzf: icons: icon %u %s", (unsigned)index, ok != 0U ? "shown" : "left empty");
    }
}

// sp: 88 bytes saved by the stub, 40 by the setter, then its fifth argument
ZZF_MID_STUB(set_stub, "add r0, sp, #64\nldr r1, [sp, #128]\n", "zzf_icon_set", "zzf_icon_set_original")

// Called by map_stub with the mapper's r0..r3: r1 = a quest record's icon byte; its answer is the index + 1.
__attribute__((used)) static uint32_t zzf_icon_map(uint32_t *regs) {
    const uint32_t byte = regs[1] == 0U ? s_board : regs[1];
    s_board = 0U;
    if (byte < BOARD_FIRST || byte >= BOARD_FIRST + ICON_CELLS) {
        return 0U;
    }
    regs[0] = byte - BOARD_FIRST + ICON_FIRST + 1U;
    return 1U;
}

ZZF_ANSWER_STUB(map_stub, "zzf_icon_map", "zzf_icon_map_original")

// Called by loop_stub with r1 = the icon byte the board's loop is on.
__attribute__((used)) static void zzf_icon_loop(uint32_t *regs) {
    s_board = 0U;
    if ((regs[1] & 0xffU) >= BOARD_FIRST) {
        s_board = regs[1] & 0xffU;
        regs[1] = 0U;
    }
}

ZZF_MID_STUB(loop_stub, "add r0, sp, #64\n", "zzf_icon_loop", "zzf_icon_loop_original")

static uint32_t site_ok(uint32_t site, uint32_t w0, uint32_t w1) {
    return rd(s_text + site) == w0 && rd(s_text + site + 4U) == w1 ? 1U : 0U;
}

static uint32_t hook(uint32_t site, void (*stub)(void), uint32_t *cell) {
    void *orig = 0;
    (void)forge_hook_create((void *)(uintptr_t)(s_text + site), (void *)stub, &orig);
    *cell = (uint32_t)(uintptr_t)orig;
    return orig != 0 ? 1U : 0U;
}

uint32_t icons_ready(void) {
    return s_on;
}

void icons_init(uint32_t text) {
    s_text = text;
    if ((site_ok(SET_HOOK, SET_W0, SET_W1) & site_ok(MAP_HOOK, MAP_W0, MAP_W1) &
         site_ok(LOOP_HOOK, LOOP_W0, LOOP_W1)) == 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: icons off: the icon code is not GU 1.4.0's (another mod changed it?)");
        return;
    }
    s_on = hook(SET_HOOK, set_stub, &zzf_icon_set_original) & hook(MAP_HOOK, map_stub, &zzf_icon_map_original) &
           hook(LOOP_HOOK, loop_stub, &zzf_icon_loop_original);
    if (s_on == 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: icons off: Forge could not hook the icon code");
        return;
    }
#ifdef ZZF_ITEM_SPIKE
    registry_set_icon(BENCH_MONSTER, ICON_BENCH);  // bench: shows ZZF's icon wherever a monster's icon is drawn
#endif
    forge_log(FORGE_LOG_INFO, "zzf: icons ready: ZZF's from %u on", ICON_FIRST);
}
