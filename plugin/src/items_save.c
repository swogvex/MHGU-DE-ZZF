// ZZF's own items, save v3 (S3.1; first built as the bench spike, D59/D66-D69, D77; built in with items.c):
// ZZF's item stacks never reach GU's save. They live in ZZF's own pair of files per character slot,
// savedata:\zzf_<slot>a.bin / zzf_<slot>b.bin, and are taken out of the live Item Box, the pouch and the item
// loadouts around every pack of the live character, put back after it and after a load (docs/ai/design-items.md
// section 8).
//
// Hooks (GU 1.4.0; all callers pass 1-3 register arguments):
//   0x3e0980(scene, slot), 0x3e11a8(scene, slot)  the live character's packers (GU's pack 0x3e0ea4 runs inside
//                                                 them)
//   0x3e0d58(scene, slot), 0x3e21b8(scene)        the live character's loads (the second, the load scene's step,
//                                                 parses slot [scene+0x40] inline): after one that loaded a
//                                                 character, ZZF's stacks of that slot go back in
//   0x51dbb4                                      every character load (also the title's): the box changes owner
//   0x3e798c                                      new save data: every file kept untouched for the session
//   0x8778cc, mount 0x878da0                      save read: ZZF's files read while mounted; at the next live load
//                                                 of a slot, it picks from them the file written for it
//   0x199ae4                                      the Item Box sort, replaced (box_sort: every 12-bit ID)
//   0x877e90 (mid-function, in the save write)    GU's files written, not committed: ZZF's file written
//                                                 there, so GU's commit 0x877ea4 covers all three
// Identity (D69, D77; read only): a file holds DE's link of the slot (always 0 since ZZF stands alone, D74), the hunter
// name, the FNV-1a of the slot's bytes as written and the slot's weapon-use total. At load the file whose hash matches
// the slot read is the one for that save; else the newest file of the same link and name whose weapon-use total is not
// above the slot's (played without ZZF: WARN). A GU save restored without ZZF's files can fit only the older ZZF file:
// it is taken and the next save writes over the newer one; fitting neither, the slot keeps its files untouched. The
// game keeps no value fixed at a character's creation (unknowns U47): a new character of the same name starts at total
// 0 and takes no file with a total above 0 (a file of total 0, or a version 2 file, still fits it). Another
// character's files are never applied and never written over.
// File v7 (27384 B): 64-byte header {"ZFF1", u16 version 7, u8 slot, u8 0, u32 sequence, u32 count, u32 DE link,
// u32 slot hash, 32-byte hunter name, u32 weapon-use total, u32 gear bytes}, 1024 records {u16 where, u16 index, u16 ID,
// u16 count}, GEAR_CAP bytes of gear records (gear_save.c), STORE_BYTES of smithy marks past GU's arrays (gear_save.h
// store_at), CRC-32 of all before it. Version 6: the same, with no quests records (S3.3b); a version 6 ZZF sees a
// version 7 file as newer and leaves it as it is. Version 5 (24644 B): no store; version 4: also no smithy bits
// records (S3.2c); version 3 (8260 B: no gear),
// version 2 (no total either: taken as 0) and version 1 files (the first spike's, box only) are read and replaced.
// ZZF's gear (S3.2b): at GU's write of the image (0x877c58, before GU writes its file) every slot packed since, or
// holding a ZZF piece, gets its ZZF gear split out (gear_save.c): GU's file holds vanilla gear only, the image stays
// so (the live game keeps everything). At a slot's parse (0x3e0db8) the slot picks its ZZF file, then that file's gear
// goes back into the image before GU reads it.
// Known limits: ZZF's state counts its file as written before GU's commit; a slot with another character's
// files holds no ZZF items while those files exist.
#include <stdbool.h>

#include "forge_api.h"
#include "gear.h"
#include "gear_save.h"
#include "hook_stub.h"
#include "items.h"
#include "items_data.h"

#define SLOTS 3U
#define MAX_STACKS 1024U  // shortcut: one character's ZZF stacks in all containers; size from the real items later
#define FILE_HEADER 64U
#define FILE_RECORD 8U
#define FILE_ITEMS_END (FILE_HEADER + (MAX_STACKS * FILE_RECORD))
#define FILE_STORE (FILE_ITEMS_END + GEAR_CAP)
#define FILE_BODY (FILE_STORE + STORE_BYTES)
#define FILE_SIZE (FILE_BODY + 4U)
#define V5_SIZE (FILE_STORE + 4U)      // versions 4 and 5: no store
#define V3_SIZE (FILE_ITEMS_END + 4U)  // versions 2 and 3: no gear
#define FILE_GEAR_N 60U                // the gear bytes in the header (version 4 on)
#define FILE_MAGIC 0x3146465aU  // "ZFF1" (its bytes in the file; the name says ZZF, the magic stays as written)
#define FILE_VERSION 7U
#define FILE_TOTAL 56U  // the weapon-use total in the header (version 3)
#define V1_SIZE 532U  // version 1 (the first spike): 16-byte header, 64 x {box slot, id, count, 0}, CRC
#define V1_STACKS 64U
#define NAME_LEN 32U

#define BOX_GLOBAL 0x1858438U  // [main+0x1858438] = sItemBox (DE notes/item-box.md)
#define BOX_ENTRIES 0x1aU      // {u16 id, s16 count} per slot
#define BOX_SLOTS 0x198f04U    // the character's slot count (1000..2300)
#define BOX_ADD 0x1990dcU      // (box, id, n, &slot): 0 new slot, 1 stacked
#define LOADOUTS 0x62f4U       // sItemBox +0x62f4: 24 loadouts of 170 B, items at +0x2a: 32 x {u16 id, u16 count}
#define LOADOUT_N 24U
#define LOADOUT_SIZE 170U
#define LOADOUT_ITEMS 0x2aU
#define LOADOUT_ITEM_N 32U
#define POUCH_GLOBAL 0x18584b8U  // [main+0x18584b8] = the pouch manager: DE's "[0x183a828]" is its GOT entry
                                 // (as 0x183a81c holds sItemBox's 0x1858438; bench 2026-12-18: 0x183a828 found none)
#define POUCH_ENTRIES 0x1aU      // 50 x {u16 item, s16 count}: 0..23 the pouch, 24..49 by mode
#define POUCH_N 50U
#define POUCH_FREE_N 24U  // a stack with no room at its index goes to the first free one of these
#define STACK_MAX 999U    // read limit: the per-ID total (DE notes/item-box.md); a stack is 99

enum { IN_BOX, IN_POUCH, IN_LOADOUT };

#define IMAGE_SIZE 5159064U  // the save scene's image (DE savefile.c: manager +0x44 base, +0x48 size, +0x4c 0xc)
#define IMAGE_KIND 0xcU
#define SLOT_SIZE 0x11F8C4U  // one character's bytes (DE modsave.h)
#define SLOT_LINK 0x50BEU    // DE's link record "MHDL", u32 link, u32 generation, u8 state (DE modsave.h)
// The Guild Card's weapon-use counts: 3 rows (village, hub, arena) of 15 u16, unaligned, 0x1E apart (bench
// 2026-12-21, unknowns U47). The village row's entries 0..6 are skipped: 3..6 hold other data (non-zero on a new
// character), 0..2 never moved in any bench save and sit just before it.
#define SLOT_USE 0xC7A67U
#define USE_ROW 0x1EU
#define USE_ROWS 3U
#define USE_N 15U
#define USE_VILLAGE_SKIP 7U

#define FS_OPEN 0x13f04b4U  // nn::fs entries in GU's import table (DE savefile.c)
#define FS_CREATE 0x13f04a8U
#define FS_SIZE 0x13f043cU
#define FS_READ 0x13f0448U
#define FS_WRITE 0x13f0454U
#define FS_FLUSH 0x13f0460U
#define FS_CLOSE 0x13f046cU
#define FS_DELETE 0x13f0424U
#define FS_READ_MODE 1
#define FS_WRITE_MODE 2
#define FS_NOT_FOUND 0x202U  // nn::fs ResultPathNotFound (bench: no-file reads, 2026-12-18)

#define WRITE_HOOK 0x877e90U  // `ldr r0, [r4, #0xf1c]; cmp r0, #1` before GU's commit; r4 = the save manager
#define WRITE_W0 0xe5940f1cU
#define WRITE_W1 0xe3500001U
#define SPLIT_HOOK 0x877c58U  // `mov r3, r4; ldrb r0, [r3, #0xe98]!`: GU about to write its file, mounted; r4 = the manager
#define SPLIT_W0 0xe1a03004U
#define SPLIT_W1 0xe5f30e98U
#define STREAM_AT 8U      // GU's parse 0x3e0db8(scene, stream): stream +8 the slot's bytes, +12 the image
#define STREAM_IMAGE 12U

#define KEY_TEST 55  // Forge input.h ForgeKey_Period: the '.' key (same place on US and Spanish keyboards)
#define BUTTON_STICK_L 4  // ForgeButton_StickL / StickR: both sticks pressed in (L3 + R3) on a controller
#define BUTTON_STICK_R 5
#define SCENE_SLOT 0x40U  // the load scene's slot index (read there before its parse)

typedef struct {
    // cppcheck-suppress unusedStructMember ; nn::fs's file handle, passed by value to the fs calls
    void *h;
} FsFile;
typedef uint32_t (*FsOpen)(FsFile *out, const char *path, int mode);
typedef uint32_t (*FsCreate)(const char *path, int64_t size);
typedef uint32_t (*FsSize)(int64_t *out, FsFile f);
typedef uint32_t (*FsRead)(uint32_t *out, FsFile f, int64_t offset, void *buf, uint32_t size);
typedef uint32_t (*FsWrite)(FsFile f, int64_t offset, const void *buf, uint32_t size, const int *option);
typedef uint32_t (*FsFlush)(FsFile f);
typedef void (*FsClose)(FsFile f);
typedef uint32_t (*FsDelete)(const char *path);
typedef uint64_t (*Fn)(uint32_t a, uint32_t b, uint32_t c, uint32_t d);
typedef uint32_t (*SlotsFn)(void);
typedef uint32_t (*AddFn)(void *box, uint32_t id, uint32_t n, uint32_t *slot);

typedef struct {
    uint16_t where;  // IN_BOX, IN_POUCH, IN_LOADOUT
    uint16_t index;  // box slot, pouch slot, or loadout * 32 + item
    uint16_t id;
    uint16_t count;
} Stack;

typedef struct {  // one file as read
    Stack stacks[MAX_STACKS];
    uint32_t n;
    uint32_t seq;
    uint32_t link;
    uint32_t hash;
    uint8_t name[NAME_LEN];
    uint32_t total;  // the slot's weapon-use total when written (0 before version 3)
    uint32_t version;
    uint8_t gear[GEAR_CAP];  // gear records (version 4 on)
    uint32_t gear_n;
    uint8_t store[STORE_BYTES];  // smithy marks past GU's arrays (version 6 on)
} FileData;

typedef struct {
    Stack stacks[MAX_STACKS];  // every ZZF stack the slot's character owns
    uint32_t n;
    Stack over[MAX_STACKS];  // the part of stacks[] with no room now (still owned, still saved, as box stacks)
    uint32_t over_n;
    uint32_t seq;
    uint32_t next_file;  // 0 = a, 1 = b: the file the next write takes
    uint32_t has_file;   // a valid file exists for this character
    uint32_t last_hash;  // the slot hash of the last file written or picked: the same again is not rewritten
    uint32_t gen;        // odd while a pack changes stacks[] (the save thread then waits)
    uint32_t dirty;      // changed since the last file
    uint8_t keep;        // files that are not this character's or cannot be read: never written this session
    uint8_t fresh;       // the files were read since the last pick or write: the next load may pick from them
    uint8_t gear_packed;  // GEAR_PACKED | GEAR_MINE since the last split (set by a pack, taken by the save thread)
    uint8_t gear[GEAR_CAP];   // the character's ZZF gear (gear_save.c records), as its file holds it
    uint32_t gear_n;
    uint8_t aside[GEAR_CAP];  // records the last merge found no place for: written again by the next split
    uint32_t aside_n;
    uint8_t store[STORE_BYTES];  // the character's smithy marks past GU's arrays (the live ones while it is s_owner)
} SlotItems;

static uint32_t s_text;
static uint32_t s_ready;  // every hook in place
static SlotItems s_slot[SLOTS];
static FileData s_file[SLOTS][2];  // the read's files, a and b
static uint32_t s_file_state[SLOTS][2];
static int s_owner = -1;  // the slot whose character the live box is (with its ZZF stacks back), -1 none
static uint32_t s_live_load;
static uint32_t s_char_loaded;  // a character load ran inside the live load
static volatile uint32_t s_reading;
static volatile uint32_t s_mgr;  // the save manager of the last read of the character image (its files picked at load)
static uint8_t s_buf[FILE_SIZE];
static Stack s_aside[MAX_STACKS];  // a pack's stacks (packs never nest: verified in the disassembly)
static Stack s_left[MAX_STACKS];

// Forge's trampoline for WRITE_HOOK (the two displaced words, then 0x877e98); read by write_stub's asm
uint32_t zzf_save_write_original;  // NOLINT(misc-use-internal-linkage)
// The same for SPLIT_HOOK (then 0x877c60); read by split_stub's asm
uint32_t zzf_gear_split_original;  // NOLINT(misc-use-internal-linkage)
static uint8_t s_gear_out[GEAR_CAP];
static uint8_t s_journal[GEAR_JOURNAL];  // a parse's merge, put back right after it (game thread)
static uint8_t s_preview[SLOTS][GEAR_PREVIEW_JOURNAL];  // the slot select's look per slot (U51), undone before
static uint8_t *s_preview_slot[SLOTS];                  // GU writes or parses the image
static uint8_t *s_preview_image;                        // the image they are in
static uint32_t s_preview_n[SLOTS];
static uint8_t s_gear_in[SLOTS];     // the slot's last parse had its character's ZZF gear in (or none to put in)
#define GEAR_PACKED 1U
#define GEAR_MINE 2U  // the pack was of the character ZZF follows, with its gear in

static Fn s_pack_live;
static Fn s_pack_flag;
static Fn s_load_live;
static Fn s_load_step;
static Fn s_char_load;
static Fn s_new_data;
static Fn s_read;
static Fn s_mount;
static Fn s_box_sort;  // GU's sort: never called (box_sort replaces it)
static Fn s_parse;

static void *main_at(uint32_t offset) {
    return (void *)(uintptr_t)(s_text + offset);
}

static uint8_t *box(void) {
    return *(uint8_t **)main_at(BOX_GLOBAL);
}

static uint8_t *pouch(void) {
    return *(uint8_t **)main_at(POUCH_GLOBAL);
}

static uint16_t *box_entry(uint8_t *b, uint32_t slot) {
    return (uint16_t *)(b + BOX_ENTRIES + (4U * slot));
}

static uint16_t *pouch_entry(uint8_t *p, uint32_t slot) {
    return (uint16_t *)(p + POUCH_ENTRIES + (4U * slot));
}

static uint16_t *loadout_entry(uint8_t *b, uint32_t index) {
    return (uint16_t *)(b + LOADOUTS + (LOADOUT_SIZE * (index / LOADOUT_ITEM_N)) + LOADOUT_ITEMS +
                        (4U * (index % LOADOUT_ITEM_N)));
}

static uint32_t is_zzf(uint32_t id) {
    return id >= ZZF_ITEM_FIRST && id <= ZZF_ITEM_LAST ? 1U : 0U;
}

static uint32_t crc32(const uint8_t *p, uint32_t n) {
    uint32_t c = 0xffffffffU;
    for (uint32_t i = 0U; i < n; i++) {
        c ^= p[i];
        for (uint32_t k = 0U; k < 8U; k++) {
            c = (c >> 1U) ^ (0xedb88320U & (0U - (c & 1U)));
        }
    }
    return ~c;
}

static uint32_t fnv(const uint8_t *p, uint32_t n) {
    uint32_t h = 0x811c9dc5U;
    for (uint32_t i = 0U; i < n; i++) {
        h = (h ^ p[i]) * 0x01000193U;
    }
    return h;
}

static void put16(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8U);
}

static void put32(uint8_t *p, uint32_t v) {
    put16(p, v);
    put16(p + 2, v >> 16U);
}

static uint32_t get16(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8U);
}

static uint32_t get32(const uint8_t *p) {
    return get16(p) | (get16(p + 2) << 16U);
}

static void copy_stacks(Stack *to, const Stack *from, uint32_t n) {  // no memcpy in a freestanding plugin
    for (uint32_t i = 0U; i < n; i++) {
        to[i] = from[i];
    }
}

static uint32_t same_bytes(const uint8_t *a, const uint8_t *b, uint32_t n) {
    for (uint32_t i = 0U; i < n; i++) {
        if (a[i] != b[i]) {
            return 0U;
        }
    }
    return 1U;
}

// "savedata:\zzf_1a.bin": slot 0..2, file 0 (a) or 1 (b)
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static void path_of(char *out, uint32_t slot, uint32_t file) {
    static const char head[] = "savedata:\\zzf_";
    uint32_t i = 0U;
    for (; head[i] != '\0'; i++) {
        out[i] = head[i];
    }
    out[i++] = (char)('1' + slot);
    out[i++] = (char)('a' + file);
    out[i++] = '.';
    out[i++] = 'b';
    out[i++] = 'i';
    out[i++] = 'n';
    out[i] = '\0';
}

// ---- the save image (the save scene's buffer) ----

// The image the save manager reads or writes, or 0 when it is not the 3-slot character image.
static uint8_t *image_of(uint32_t mgr) {
    if (mgr == 0U || *(const int32_t *)(uintptr_t)(mgr + 0xcc4U) < 1 ||
        *(const uint32_t *)(uintptr_t)(mgr + 0x48U) != IMAGE_SIZE ||
        *(const uint32_t *)(uintptr_t)(mgr + 0x4cU) != IMAGE_KIND) {
        return 0;
    }
    return *(uint8_t **)(uintptr_t)(mgr + 0x44U);
}

// Slot k's bytes in the image, or 0 for an unused slot.
static uint8_t *image_slot(uint8_t *image, uint32_t k) {
    const uint32_t off = get32(image + 0x10U + (4U * k));
    if (image[4U + k] == 0U || off > IMAGE_SIZE - SLOT_SIZE) {
        return 0;
    }
    return image + off;
}

static uint32_t slot_link(const uint8_t *slot) {
    const uint8_t *p = slot + SLOT_LINK;
    return p[0] == 'M' && p[1] == 'H' && p[2] == 'D' && p[3] == 'L' ? get32(p + 4) : 0U;
}

// How many quests the character has played, by the Guild Card's weapon-use counts: never falls, 0 when created.
static uint32_t weapon_total(const uint8_t *slot) {
    uint32_t t = 0U;
    for (uint32_t r = 0U; r < USE_ROWS; r++) {
        for (uint32_t i = r == 0U ? USE_VILLAGE_SKIP : 0U; i < USE_N; i++) {
            t += get16(slot + SLOT_USE + (r * USE_ROW) + (2U * i));
        }
    }
    return t;
}

// ---- the live containers ----

// Takes up to `limit` ZZF stacks out of the live box, pouch and loadouts. More can only come through a way the test
// key does not check: they stay where they are, with a WARN.
static uint32_t take_out(Stack *out, uint32_t limit) {
    uint8_t *b = box();
    uint8_t *p = pouch();
    uint32_t n = 0U;
    uint32_t left = 0U;
    const uint32_t slots = b != 0 ? ((SlotsFn)main_at(BOX_SLOTS))() : 0U;
    for (uint32_t i = 0U; i < slots + POUCH_N + (LOADOUT_N * LOADOUT_ITEM_N); i++) {
        uint16_t *e = 0;
        Stack st = {IN_BOX, (uint16_t)i, 0U, 0U};
        if (i < slots) {
            e = box_entry(b, i);
        } else if (i < slots + POUCH_N) {
            st = (Stack){IN_POUCH, (uint16_t)(i - slots), 0U, 0U};
            e = p != 0 ? pouch_entry(p, i - slots) : 0;
        } else {
            st = (Stack){IN_LOADOUT, (uint16_t)(i - slots - POUCH_N), 0U, 0U};
            e = b != 0 ? loadout_entry(b, i - slots - POUCH_N) : 0;
        }
        if (e == 0 || is_zzf(e[0]) == 0U || e[1] == 0U) {
            continue;
        }
        if (n == limit) {
            left++;
            continue;
        }
        st.id = e[0];
        st.count = e[1];
        out[n++] = st;
        e[0] = 0U;
        e[1] = 0U;
    }
    if (left != 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: items: %u ZZF stack(s) over the limit stay where they are (not in ZZF's file)",
                  (unsigned)left);
    }
    return n;
}

// A loadout stack's place: its own line when empty, else none (a loadout line is a list entry, not an item).
static uint16_t *loadout_place(uint8_t *b, const Stack *st) {
    if (b != 0 && st->index < LOADOUT_N * LOADOUT_ITEM_N && loadout_entry(b, st->index)[0] == 0U) {
        return loadout_entry(b, st->index);
    }
    forge_log(FORGE_LOG_WARN, "zzf: items: loadout line %u taken: ID %u x%u dropped from the loadout",
              (unsigned)st->index, (unsigned)st->id, (unsigned)st->count);
    return 0;
}

// A pouch stack's place: its own slot when empty, else the first free pouch slot, else none.
static uint16_t *pouch_place(uint8_t *p, const Stack *st) {
    if (p == 0) {
        return 0;
    }
    if (st->index < POUCH_N && pouch_entry(p, st->index)[0] == 0U) {
        return pouch_entry(p, st->index);
    }
    for (uint32_t s = 0U; s < POUCH_FREE_N; s++) {
        if (pouch_entry(p, s)[0] == 0U) {
            return pouch_entry(p, s);
        }
    }
    return 0;
}

#ifdef ZZF_ITEM_SPIKE
// How many ZZF stacks the live box, pouch and loadouts hold (the test key's limit).
static uint32_t zzf_count(void) {
    uint8_t *b = box();
    uint8_t *p = pouch();
    uint32_t n = 0U;
    const uint32_t slots = b != 0 ? ((SlotsFn)main_at(BOX_SLOTS))() : 0U;
    for (uint32_t s = 0U; s < slots; s++) {
        n += is_zzf(box_entry(b, s)[0]);
    }
    for (uint32_t s = 0U; p != 0 && s < POUCH_N; s++) {
        n += is_zzf(pouch_entry(p, s)[0]);
    }
    for (uint32_t s = 0U; b != 0 && s < LOADOUT_N * LOADOUT_ITEM_N; s++) {
        n += is_zzf(loadout_entry(b, s)[0]);
    }
    return n;
}
#endif

// A box place: the stack's own box slot when empty, else the first free one, else none.
static uint16_t *box_place(uint8_t *b, uint32_t slots, const Stack *st) {
    if (b == 0) {
        return 0;
    }
    if (st->where == IN_BOX && st->index < slots && box_entry(b, st->index)[0] == 0U) {
        return box_entry(b, st->index);
    }
    for (uint32_t s = 0U; s < slots; s++) {
        if (box_entry(b, s)[0] == 0U) {
            return box_entry(b, s);
        }
    }
    return 0;
}

// Puts stacks back in their place; a pouch stack with no pouch room goes to the box. A dropped loadout line drops
// nothing owned. The stacks with no room go to left[] as box stacks (never dropped); returns how many.
static uint32_t put_in(const Stack *st, uint32_t n, Stack *left) {
    uint8_t *b = box();
    uint8_t *p = pouch();
    uint32_t n_left = 0U;
    const uint32_t slots = b != 0 ? ((SlotsFn)main_at(BOX_SLOTS))() : 0U;
    for (uint32_t i = 0U; i < n; i++) {
        uint16_t *e = 0;
        if (st[i].where == IN_LOADOUT) {
            e = loadout_place(b, &st[i]);
            if (e == 0) {
                continue;
            }
        } else {
            e = st[i].where == IN_POUCH ? pouch_place(p, &st[i]) : 0;
            e = e != 0 ? e : box_place(b, slots, &st[i]);
        }
        if (e == 0) {
            left[n_left++] = (Stack){IN_BOX, 0xffffU, st[i].id, st[i].count};
            continue;
        }
        e[0] = st[i].id;
        e[1] = st[i].count;
    }
    return n_left;
}

// ---- the files ----

enum { FILE_NONE, FILE_OK, FILE_BAD, FILE_NEWER };

static uint32_t parse_v1(uint32_t slot, FileData *out) {
    const uint32_t n = s_buf[7];
    if (s_buf[6] != slot || n > V1_STACKS || get32(s_buf + V1_SIZE - 4U) != crc32(s_buf, V1_SIZE - 4U)) {
        return FILE_BAD;
    }
    for (uint32_t i = 0U; i < n; i++) {
        const uint8_t *p = s_buf + 16U + (i * 8U);
        const Stack st = {IN_BOX, (uint16_t)get16(p), (uint16_t)get16(p + 2), (uint16_t)get16(p + 4)};
        if (is_zzf(st.id) == 0U || st.count == 0U || st.count > STACK_MAX) {
            return FILE_BAD;  // the same record checks as version 2
        }
        out->stacks[i] = st;
    }
    out->n = n;
    out->gear_n = 0U;
    for (uint32_t i = 0U; i < STORE_BYTES; i++) {
        out->store[i] = 0U;
    }
    out->seq = get32(s_buf + 8);
    out->link = 0U;
    out->hash = 0U;
    out->total = 0U;
    for (uint32_t i = 0U; i < NAME_LEN; i++) {
        out->name[i] = 0U;
    }
    return FILE_OK;
}

// A file's size by its version (2 on).
static uint32_t file_size(uint32_t version) {
    if (version >= 6U) {
        return FILE_SIZE;
    }
    return version >= 4U ? V5_SIZE : V3_SIZE;
}

// The gear records and the store of a checked file in s_buf.
static void read_body(FileData *out, uint32_t version) {
    for (uint32_t i = 0U; i < out->gear_n; i++) {
        out->gear[i] = s_buf[FILE_ITEMS_END + i];
    }
    for (uint32_t i = 0U; i < STORE_BYTES; i++) {
        out->store[i] = version >= 6U ? s_buf[FILE_STORE + i] : 0U;
    }
}

static uint32_t read_file(uint32_t slot, uint32_t file, FileData *out) {
    char path[32];
    path_of(path, slot, file);
    FsFile f;
    uint32_t r = ((FsOpen)main_at(FS_OPEN))(&f, path, FS_READ_MODE);
    if (r == FS_NOT_FOUND) {
        return FILE_NONE;
    }
    if (r != 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: items: %s: open failed (%08x)", path, (unsigned)r);
        return FILE_BAD;
    }
    int64_t size = 0;
    uint32_t got = 0U;
    r = ((FsSize)main_at(FS_SIZE))(&size, f);
    if (r == 0U && size >= 16) {  // the header first: a newer or older version has another size
        r = ((FsRead)main_at(FS_READ))(&got, f, 0, s_buf, size < (int64_t)FILE_SIZE ? (uint32_t)size : FILE_SIZE);
    }
    ((FsClose)main_at(FS_CLOSE))(f);
    if (r != 0U || size < 16 || got < 16U || get32(s_buf) != FILE_MAGIC) {
        return FILE_BAD;
    }
    const uint32_t version = get16(s_buf + 4);
    out->version = version;
    if (version > FILE_VERSION) {
        return FILE_NEWER;
    }
    if (version == 1U) {
        return size == (int64_t)V1_SIZE && got == V1_SIZE ? parse_v1(slot, out) : FILE_BAD;
    }
    const uint32_t n = get32(s_buf + 12);
    const uint32_t want = file_size(version);
    out->gear_n = version >= 4U ? get32(s_buf + FILE_GEAR_N) : 0U;
    if (version < 2U || size != (int64_t)want || got != want || s_buf[6] != slot || n > MAX_STACKS ||
        get32(s_buf + want - 4U) != crc32(s_buf, want - 4U) || out->gear_n > GEAR_CAP ||
        gear_valid(s_buf + FILE_ITEMS_END, out->gear_n) == 0U) {
        return FILE_BAD;
    }
    read_body(out, version);
    for (uint32_t i = 0U; i < n; i++) {
        const uint8_t *p = s_buf + FILE_HEADER + (i * FILE_RECORD);
        const Stack st = {(uint16_t)get16(p), (uint16_t)get16(p + 2), (uint16_t)get16(p + 4), (uint16_t)get16(p + 6)};
        if (st.where > IN_LOADOUT || is_zzf(st.id) == 0U || st.count == 0U || st.count > STACK_MAX) {
            return FILE_BAD;
        }
        out->stacks[i] = st;
    }
    out->n = n;
    out->seq = get32(s_buf + 8);
    out->link = get32(s_buf + 16);
    out->hash = get32(s_buf + 20);
    out->total = version >= 3U ? get32(s_buf + FILE_TOTAL) : 0U;
    for (uint32_t i = 0U; i < NAME_LEN; i++) {
        out->name[i] = s_buf[24U + i];
    }
    return FILE_OK;
}

// At the save read's mount: both files of every slot, kept for the next live load's pick.
static void read_files(void) {
    for (uint32_t k = 0U; k < SLOTS; k++) {
        if (s_slot[k].dirty != 0U || s_slot[k].keep != 0U) {
            s_file_state[k][0] = FILE_NONE;  // newer in memory, or blocked
            s_file_state[k][1] = FILE_NONE;
            continue;
        }
        s_file_state[k][0] = read_file(k, 0U, &s_file[k][0]);
        s_file_state[k][1] = read_file(k, 1U, &s_file[k][1]);
        s_slot[k].fresh = 1U;
    }
}

static uint32_t same_char(const FileData *f, uint32_t link, const uint8_t *name) {
    if (f->version == 1U) {
        return 1U;  // the first spike's files: no identity, taken as the slot's character (migration)
    }
    // DE writes a link only once the character holds something of DE's: a file from before that (link 0) goes by
    // the name alone, and its next write takes the link.
    return (f->link == link || f->link == 0U) && same_bytes(f->name, name, NAME_LEN) != 0U ? 1U : 0U;
}

// The file for this slot's bytes: the newest whose hash matches (*exact = 1), else the newest of the same
// character with a weapon-use total not above the slot's (D77), else -1. (A pack that changed only ZZF's stacks writes
// the same hash again: the newer one wins.)
static int pick_one(uint32_t k, const uint8_t *slot, uint32_t hash, uint32_t *exact) {
    const uint32_t link = slot_link(slot);
    const uint32_t total = weapon_total(slot);
    int pick = -1;
    *exact = 0U;
    for (uint32_t f = 0U; f < 2U; f++) {
        const FileData *fd = &s_file[k][f];
        if (s_file_state[k][f] != FILE_OK || same_char(fd, link, slot) == 0U) {
            continue;
        }
        const uint32_t hit = fd->version >= 2U && fd->hash == hash ? 1U : 0U;
        if (hit == 0U && fd->total > total) {
            continue;  // a character that has played less than the file's: a new one of the same name
        }
        if (pick < 0 || hit > *exact || (hit == *exact && fd->seq > s_file[k][pick].seq)) {
            pick = (int)f;
            *exact = hit;
        }
    }
    return pick;
}

// Slot k's list becomes file f's. hash: the slot's when the file is this save's, else 0 (the next write binds the
// list to the slot as saved).
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static void take_file(uint32_t k, uint32_t f, uint32_t hash) {
    SlotItems *si = &s_slot[k];
    const FileData *fd = &s_file[k][f];
    copy_stacks(si->stacks, fd->stacks, fd->n);
    si->n = fd->n;
    for (uint32_t i = 0U; i < fd->gear_n; i++) {
        si->gear[i] = fd->gear[i];
    }
    si->gear_n = fd->gear_n;
    si->aside_n = 0U;
    for (uint32_t i = 0U; i < STORE_BYTES; i++) {
        si->store[i] = fd->store[i];
    }
    si->seq = fd->seq;
    si->next_file = f ^ 1U;
    si->has_file = 1U;
    si->last_hash = hash;
    forge_log(hash != 0U ? FORGE_LOG_INFO : FORGE_LOG_WARN,
              "zzf: items: slot %u: %u ZZF stack(s) read (%s, sequence %u%s)", k + 1U, (unsigned)fd->n,
              hash != 0U ? "this save's" : "newest of this character, not this save's",
              (unsigned)fd->seq, fd->version == 1U ? ", first spike's file" : "");
}

// At a live load of slot k (the image as parsed): the slot picks its file from the last read's. Not at the read
// itself: right after GU's boot reads the image could show the slot empty or as another character (bench, 60 FPS).
static void pick_slot(uint8_t *image, uint32_t k) {
    SlotItems *si = &s_slot[k];
    const uint32_t ra = s_file_state[k][0];
    const uint32_t rb = s_file_state[k][1];
    const uint8_t *slot = image_slot(image, k);
    if (si->dirty != 0U || si->keep != 0U || si->fresh == 0U || (ra == FILE_NONE && rb == FILE_NONE) ||
        slot == 0) {
        return;  // newer in memory, blocked, no read since the last pick or write, no file, or no character
    }
    si->fresh = 0U;
    if (ra == FILE_NEWER || rb == FILE_NEWER) {
        si->keep = 1U;
        forge_log(FORGE_LOG_WARN, "zzf: items: slot %u: ZZF files from a newer ZZF: kept as they are, never "
                  "written over", k + 1U);
        return;
    }
    const uint32_t hash = fnv(slot, SLOT_SIZE);
    uint32_t exact = 0U;
    const int pick = pick_one(k, slot, hash, &exact);
    if (pick < 0) {
        si->keep = 1U;  // another character's files, or none valid: never applied, never written over
        forge_log(FORGE_LOG_WARN,
                  "zzf: items: slot %u: ZZF files %s: kept as they are, never written over (slot link %08x name %.8s "
                  "weapon use %u, files' links %08x %08x, weapon use %u %u)", k + 1U,
                  ra == FILE_OK || rb == FILE_OK ? "of another character" : "damaged", (unsigned)slot_link(slot),
                  (const char *)slot, (unsigned)weapon_total(slot), (unsigned)s_file[k][0].link,
                  (unsigned)s_file[k][1].link, (unsigned)s_file[k][0].total, (unsigned)s_file[k][1].total);
        return;
    }
    take_file(k, (uint32_t)pick, exact != 0U ? hash : 0U);
}

// Builds slot k's file image. 0 if a pack changed the list meanwhile (the caller tries again), else its gen + 2.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static uint32_t snapshot(SlotItems *si, uint32_t slot, uint32_t hash, const uint8_t *image_slot_bytes) {
    const uint32_t gen = __atomic_load_n(&si->gen, __ATOMIC_ACQUIRE);
    if ((gen & 1U) != 0U) {
        return 0U;
    }
    for (uint32_t i = 0U; i < FILE_SIZE; i++) {
        s_buf[i] = 0U;
    }
    const uint32_t n = si->n <= MAX_STACKS ? si->n : MAX_STACKS;
    put32(s_buf, FILE_MAGIC);
    put16(s_buf + 4, FILE_VERSION);
    s_buf[6] = (uint8_t)slot;
    put32(s_buf + 8, si->seq + 1U);
    put32(s_buf + 12, n);
    put32(s_buf + 16, slot_link(image_slot_bytes));
    put32(s_buf + 20, hash);
    for (uint32_t i = 0U; i < NAME_LEN; i++) {
        s_buf[24U + i] = image_slot_bytes[i];
    }
    put32(s_buf + FILE_TOTAL, weapon_total(image_slot_bytes));
    put32(s_buf + FILE_GEAR_N, si->gear_n);
    for (uint32_t i = 0U; i < si->gear_n; i++) {
        s_buf[FILE_ITEMS_END + i] = si->gear[i];
    }
    for (uint32_t i = 0U; i < STORE_BYTES; i++) {
        s_buf[FILE_STORE + i] = si->store[i];
    }
    for (uint32_t i = 0U; i < n; i++) {
        uint8_t *p = s_buf + FILE_HEADER + (i * FILE_RECORD);
        put16(p, si->stacks[i].where);
        put16(p + 2, si->stacks[i].index);
        put16(p + 4, si->stacks[i].id);
        put16(p + 6, si->stacks[i].count);
    }
    put32(s_buf + FILE_BODY, crc32(s_buf, FILE_BODY));
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    return __atomic_load_n(&si->gen, __ATOMIC_RELAXED) == gen ? gen + 2U : 0U;
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static uint32_t write_slot(uint32_t slot, uint32_t hash, const uint8_t *image_slot_bytes) {
    SlotItems *si = &s_slot[slot];
    uint32_t gen = 0U;
    for (uint32_t tries = 0U; gen == 0U && tries < 1000U; tries++) {
        gen = snapshot(si, slot, hash, image_slot_bytes);
    }
    if (gen == 0U) {
        return 1U;  // a pack kept the list busy: the next save writes it
    }
    gen -= 2U;
    char path[32];
    path_of(path, slot, si->next_file);
    FsFile f;
    const int opt = 0;
    uint32_t r = ((FsOpen)main_at(FS_OPEN))(&f, path, FS_WRITE_MODE);
    if (r == 0U) {
        int64_t size = 0;
        if (((FsSize)main_at(FS_SIZE))(&size, f) != 0U || size != (int64_t)FILE_SIZE) {
            ((FsClose)main_at(FS_CLOSE))(f);  // a file of another size (the first spike's): made again
            r = ((FsDelete)main_at(FS_DELETE))(path);
            if (r != 0U) {
                return r;
            }
            r = 1U;
        }
    }
    if (r != 0U) {
        r = ((FsCreate)main_at(FS_CREATE))(path, FILE_SIZE);
        if (r == 0U) {
            r = ((FsOpen)main_at(FS_OPEN))(&f, path, FS_WRITE_MODE);
        }
        if (r != 0U) {
            return r;
        }
    }
    r = ((FsWrite)main_at(FS_WRITE))(f, 0, s_buf, FILE_SIZE, &opt);
    if (r == 0U) {
        r = ((FsFlush)main_at(FS_FLUSH))(f);
    }
    ((FsClose)main_at(FS_CLOSE))(f);
    if (r == 0U) {
        si->seq++;
        si->next_file ^= 1U;
        si->has_file = 1U;
        si->last_hash = hash;
        si->fresh = 0U;  // the files read before this write are older than memory
        if (__atomic_load_n(&si->gen, __ATOMIC_ACQUIRE) == gen) {
            si->dirty = 0U;  // no pack since the image: nothing newer to write
        }
    }
    return r;
}

static uint32_t store_any(const SlotItems *si) {
    for (uint32_t i = 0U; i < STORE_BYTES; i++) {
        if (si->store[i] != 0U) {
            return 1U;
        }
    }
    return 0U;
}

// Called by write_stub at 0x877e90 (GU's and DE's files written, GU's commit next) with the save manager.
__attribute__((used)) static void zzf_save_write(uint32_t mgr) {
    uint8_t *image = image_of(mgr);
    if (image == 0 || s_ready == 0U) {
        return;
    }
    for (uint32_t k = 0U; k < SLOTS; k++) {
        SlotItems *si = &s_slot[k];
        const uint8_t *slot = image_slot(image, k);
        if (si->keep != 0U || slot == 0 ||
            (si->n == 0U && si->gear_n == 0U && si->has_file == 0U && store_any(si) == 0U)) {
            continue;  // blocked, no character, or nothing ever to keep
        }
        const uint32_t hash = fnv(slot, SLOT_SIZE);
        if (hash == si->last_hash && si->dirty == 0U) {
            continue;  // this image's file is on disk already (system_backup is the same image)
        }
        if (si->dirty == 0U && s_owner != (int)k) {
            continue;  // not packed since a load ZZF did not follow: never stamp this save's hash on an old list
        }
        const uint32_t packed = si->dirty;
        const uint32_t e = write_slot(k, hash, slot);
        if (e != 0U) {
            forge_log(FORGE_LOG_WARN, "zzf: items: slot %u: ZZF file not written (%08x): next save tries again", k + 1U,
                      (unsigned)e);
            continue;
        }
        forge_log(FORGE_LOG_INFO, "zzf: items: slot %u: %u ZZF stack(s) written (sequence %u, slot hash %08x, %s)",
                  k + 1U, (unsigned)si->n, (unsigned)si->seq, (unsigned)hash,
                  packed != 0U ? "packed this session" : "no pack since the last read or write");
    }
}

// Mid-function hook body at 0x877e90: zzf_save_write(r4), then the two displaced words and 0x877e98.
ZZF_MID_STUB(write_stub, "mov r0, r4\n", "zzf_save_write", "zzf_save_write_original")

// ---- ZZF's gear out of GU's file (gear_save.c) ----

// Slot k's ZZF gear out of the image, kept as the character's. Only for a pack of the character ZZF followed with its
// gear back in (else a split could replace its file's gear with none): another pack leaves the image as it is (a ZZF
// piece then stays in GU's file, WARN), so no piece is ever thrown away.
static void split_slot(SlotItems *si, uint32_t k, uint8_t *slot) {
    uint32_t left = 0U;
    const uint32_t n = gear_split(slot, si->aside, si->aside_n, s_gear_out, &left);
    if (left != 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: gear: slot %u: %u ZZF piece(s) stay in the game's save (no room in ZZF's file, "
                  "or no other weapon to hold)", k + 1U, (unsigned)left);
    }
    // the asides stay for the next save too: only a load (gear_merge) can place them
    if (n != si->gear_n || same_bytes(s_gear_out, si->gear, n) == 0U) {
        for (uint32_t i = 0U; i < n; i++) {
            si->gear[i] = s_gear_out[i];
        }
        si->gear_n = n;
        si->dirty = 1U;
    }
    forge_log(FORGE_LOG_INFO, "zzf: gear: slot %u: ZZF gear out of the game's save (%u bytes of records)", k + 1U,
              (unsigned)n);
}

// ---- the slot select's look (U51) ----

// Every slot's look undone (the image back as GU read it), only on the image it was made in: another buffer's read or
// write leaves it as it is. A slot GU packed since (the live character written over its header) is GU's: only its
// journal goes (bench 2026-12-21: undoing it put the read's stand-ins over the pack's copies, and the split then kept
// no copy records).
static void preview_undo(const uint8_t *image) {
    for (uint32_t k = 0U; image != 0 && image == s_preview_image && k < SLOTS; k++) {
        const uint32_t n = __atomic_exchange_n(&s_preview_n[k], 0U, __ATOMIC_ACQ_REL);
        const uint32_t packed = __atomic_load_n(&s_slot[k].gear_packed, __ATOMIC_ACQUIRE) & GEAR_PACKED;
        if (n != 0U && s_preview_slot[k] != 0 && packed == 0U) {
            (void)gear_unpreview(s_preview_slot[k], s_preview[k], n);
        }
    }
}

// Right after GU's read: a slot whose bytes are exactly its ZZF file's slot as last written (not an empty or
// half-read image: the boot's first read shows every slot empty, bench 2026-12-21) shows its ZZF pieces.
static void preview_read(uint8_t *image) {
    const uint32_t kinds = gear_ready();
    for (uint32_t k = 0U; image != 0 && s_ready != 0U && kinds != 0U && k < SLOTS; k++) {
        uint8_t *slot = image_slot(image, k);
        uint32_t exact = 0U;
        const int pick = slot != 0 && s_slot[k].keep == 0U ? pick_one(k, slot, fnv(slot, SLOT_SIZE), &exact) : -1;
        if (pick < 0 || exact == 0U || s_file[k][pick].gear_n == 0U) {
            __atomic_store_n(&s_preview_n[k], 0U, __ATOMIC_RELEASE);  // no stale look survives a read
            continue;
        }
        gear_kinds(kinds);
        const FileData *fd = &s_file[k][pick];
        s_preview_slot[k] = slot;
        s_preview_image = image;
        __atomic_store_n(&s_preview_n[k], gear_preview(slot, fd->gear, fd->gear_n, s_preview[k]), __ATOMIC_RELEASE);
        forge_log(FORGE_LOG_INFO, "zzf: gear: slot %u: ZZF gear shown on the slot select (%u bytes changed in memory)",
                  k + 1U, (unsigned)s_preview_n[k]);
    }
}

// Called by split_stub at 0x877c58 (GU about to write its file from the image) with the save manager.
__attribute__((used)) static void zzf_gear_split(uint32_t mgr) {
    uint8_t *image = image_of(mgr);
    for (uint32_t k = 0U; image != 0 && image == s_preview_image && k < SLOTS; k++) {
        uint8_t *slot = image_slot(image, k);
        const uint32_t packed_k = __atomic_load_n(&s_slot[k].gear_packed, __ATOMIC_ACQUIRE) & GEAR_PACKED;
        for (uint32_t j = 0U; slot != 0 && packed_k == 0U && j < SLOTS; j++) {  // a copy of a previewed slot, in memory
            // a packed slot (k: its own live pieces; j: no longer the look) is GU's, never compared
            const uint32_t packed_j = __atomic_load_n(&s_slot[j].gear_packed, __ATOMIC_ACQUIRE) & GEAR_PACKED;
            const uint32_t c = j != k && packed_j == 0U && s_preview_n[j] != 0U && s_preview_slot[j] != slot
                                   ? gear_scrub(slot, s_preview_slot[j])
                                   : 0U;
            if (c != 0U) {
                forge_log(FORGE_LOG_WARN, "zzf: gear: slot %u: %u ZZF piece(s) of slot %u's slot select look made the "
                          "game's own before writing", k + 1U, (unsigned)c, j + 1U);
            }
        }
    }
    preview_undo(image);  // then the look itself: it never reaches GU's file
    if (image == 0 || s_ready == 0U || gear_ready() == 0U) {
        return;  // gear off: ZZF's files keep their gear, the image holds none of it
    }
    for (uint32_t k = 0U; k < SLOTS; k++) {
        uint8_t *slot = image_slot(image, k);
        SlotItems *si = &s_slot[k];
        const uint32_t packed = __atomic_exchange_n(&si->gear_packed, 0U, __ATOMIC_ACQ_REL);
        if (slot == 0 || (packed & GEAR_PACKED) == 0U) {
            continue;  // the image is as read (a parse puts it back): nothing of ZZF's in it
        }
        if ((packed & GEAR_MINE) != 0U) {
            split_slot(si, k, slot);
        } else if (gear_held(slot) != 0U) {
            forge_log(FORGE_LOG_WARN, "zzf: gear: slot %u packed while ZZF does not follow its character: its ZZF gear "
                      "stays in the game's save (needs ZZF to load)", k + 1U);
        }
    }
}

ZZF_MID_STUB(split_stub, "mov r0, r4\n", "zzf_gear_split", "zzf_gear_split_original")

// GU's parse of one slot of the save image into the live character: the slot picks its ZZF file first (by the bytes as
// read), its ZZF gear goes into the image for GU to read, and the image is put back as read right after.
static uint64_t parse(uint32_t scene, uint32_t stream, uint32_t c, uint32_t d) {
    uint8_t *image = stream != 0U ? *(uint8_t **)(uintptr_t)(stream + STREAM_IMAGE) : 0;
    preview_undo(image);  // the slot as read: its file pick (hash) and merge see GU's bytes
    const uint32_t at = stream != 0U ? *(const uint32_t *)(uintptr_t)(stream + STREAM_AT) : 0U;
    uint8_t *slot = 0;
    uint32_t k = 0U;
    // only the save image's slots: 0x3e0db8 has other callers over other buffers (0x3e7d10, 0x3e7f90, 0x3e8254)
    for (; image != 0 && image == image_of(s_mgr) && s_ready != 0U && k < SLOTS && slot == 0; k++) {
        slot = (uint32_t)(uintptr_t)image_slot(image, k) == at ? image_slot(image, k) : 0;
    }
    if (slot == 0) {
        return s_parse(scene, stream, c, d);
    }
    k--;
    pick_slot(image, k);
    SlotItems *si = &s_slot[k];
    const uint32_t ok = si->keep == 0U && gear_ready() != 0U && items_ready() != 0U ? 1U : 0U;
    s_gear_in[k] = ok;  // the character's gear is in (or it has none): its packs may split
    uint32_t journal = 0U;
    if (ok != 0U && si->gear_n != 0U) {
        GearStats st;
        gear_kinds(gear_ready());
        journal = gear_merge(slot, si->gear, si->gear_n, si->aside, &si->aside_n, s_journal, &st);
        forge_log(st.aside != 0U ? FORGE_LOG_WARN : FORGE_LOG_INFO,
                  "zzf: gear: slot %u: ZZF gear back in (%u placed, %u moved, %u left as the game has them, %u kept "
                  "aside for later)", k + 1U, (unsigned)st.placed, (unsigned)st.moved, (unsigned)st.kept,
                  (unsigned)st.aside);
    }
    const uint64_t r = s_parse(scene, stream, c, d);
    gear_restore(slot, s_journal, journal);  // the image as read: a later write of it holds no ZZF piece
    return r;
}

// ---- the Item Box sort ----
// GU 0x199ae4(box) (Y in the box; 6 other callers): box +0x1a {u16 id, s16 count} x slots, its sorted copy +0x240a (same
// layout, 2300 entries), which 0x199d6c copies back to the box when the player confirms; +0x47fa u16 x slots set to
// 0xffff. It sums every stack's count into a u32[2991] on its stack, indexed by the ID with no bound, writes stacks
// of 99 then the rest per ID in ID order, then bubble-sorts them by the item record's u16 +0x10 (ascending) and count
// (descending), a stable order. ZZF's IDs past 2990 would write past that array. Replaced (an entry hook that never
// calls GU's) by Definitive Edition 6.0.1's item_box_sort_c (GPL-3.0-or-later, module/items.c), for GU's box: the
// same merge and order on static buffers for every 12-bit ID; items past the table follow the known ones in ID order.
#define BOX_DST 0x240aU
#define BOX_FLAGS 0x47faU
#define BOX_CAP 2300U    // the sorted copy's entries
#define BOX_IDS 4096U    // the save's 12-bit item IDs
#define ITEM_MGR 0x18583a8U    // [main+0x18583a8] = rItemData's manager (DE items.c)
#define ITEM_RECORD 0x194228U  // (mgr, id): the record, 0 past the table
#define SORT_KEY 0x10U
#define STACK_FULL 99U

typedef const uint8_t *(*RecordFn)(void *mgr, uint32_t id);
static uint32_t s_box_sum[BOX_IDS];
static uint32_t s_box_ent[BOX_CAP];  // id | count << 16
static uint32_t s_box_key[BOX_CAP];  // record +0x10, or 0x10000 + id past the table

static uint32_t box_before(uint32_t key, uint32_t ent, uint32_t key2, uint32_t ent2) {  // GU's swap test
    return key < key2 || (key == key2 && (int16_t)(ent >> 16U) > (int16_t)(ent2 >> 16U)) ? 1U : 0U;
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static uint64_t box_sort(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    (void)b;
    (void)c;
    (void)d;
    uint8_t *bx = (uint8_t *)(uintptr_t)a;
    void *mgr = *(void **)main_at(ITEM_MGR);
    uint32_t slots = ((SlotsFn)main_at(BOX_SLOTS))();
    slots = slots > BOX_CAP ? BOX_CAP : slots;
    uint32_t n = 0U;
    for (uint32_t k = 0U; k < slots; k++) {
        put32(bx + BOX_DST + (4U * k), 0U);
        put16(bx + BOX_FLAGS + (2U * k), 0xffffU);
    }
    for (uint32_t i = 0U; i < BOX_IDS; i++) {
        s_box_sum[i] = 0U;
    }
    for (uint32_t k = 0U; k < slots; k++) {
        const uint32_t id = get16(bx + BOX_ENTRIES + (4U * k));
        if (id < BOX_IDS) {
            s_box_sum[id] += (uint32_t)(int32_t)(int16_t)get16(bx + BOX_ENTRIES + (4U * k) + 2U);
        }
    }
    for (uint32_t id = 0U; id < BOX_IDS; id++) {
        const uint8_t *rec = s_box_sum[id] != 0U ? ((RecordFn)main_at(ITEM_RECORD))(mgr, id) : 0;
        const uint32_t key = rec != 0 ? get16(rec + SORT_KEY) : 0x10000U + id;
        for (uint32_t left = s_box_sum[id]; left != 0U && n < slots; n++) {
            const uint32_t q = left >= STACK_FULL ? STACK_FULL : left;
            s_box_ent[n] = id | (q << 16U);
            s_box_key[n] = key;
            left -= q;
        }
    }
    for (uint32_t i = 1U; i < n; i++) {  // insertion sort: stable, GU's bubble sort's order
        const uint32_t e = s_box_ent[i];
        const uint32_t key = s_box_key[i];
        uint32_t j = i;
        for (; j != 0U && box_before(key, e, s_box_key[j - 1U], s_box_ent[j - 1U]) != 0U; j--) {
            s_box_ent[j] = s_box_ent[j - 1U];
            s_box_key[j] = s_box_key[j - 1U];
        }
        s_box_ent[j] = e;
        s_box_key[j] = key;
    }
    for (uint32_t k = 0U; k < n; k++) {
        put16(bx + BOX_DST + (4U * k), s_box_ent[k]);
        put16(bx + BOX_DST + (4U * k) + 2U, s_box_ent[k] >> 16U);
    }
    return 0U;
}

// ---- hooks ----

static void count_in(const Stack *s, uint32_t n, uint32_t in[3]) {
    for (uint32_t i = 0U; i < n; i++) {
        in[s[i].where < 3U ? s[i].where : 0U]++;
    }
}

static uint64_t pack(Fn original, uint32_t scene, uint32_t slot, uint32_t c, uint32_t d) {
    const uint32_t mine = slot < SLOTS && s_owner == (int)slot ? 1U : 0U;
    if (slot < SLOTS) {
        const uint8_t mark = mine != 0U && s_slot[slot].keep == 0U && s_gear_in[slot] != 0U ? GEAR_PACKED | GEAR_MINE
                                                                                         : GEAR_PACKED;
        __atomic_store_n(&s_slot[slot].gear_packed, mark, __ATOMIC_RELEASE);
    }
    const uint32_t n = take_out(s_aside, mine != 0U ? MAX_STACKS - s_slot[slot].over_n : MAX_STACKS);
    if (mine != 0U) {
        SlotItems *si = &s_slot[slot];
        __atomic_fetch_add(&si->gen, 1U, __ATOMIC_ACQ_REL);  // odd: the save thread waits
        copy_stacks(si->stacks, s_aside, n);
        copy_stacks(si->stacks + n, si->over, si->over_n);  // take_out kept n + over_n <= MAX_STACKS
        si->n = n + si->over_n;
        si->dirty = 1U;
        __atomic_fetch_add(&si->gen, 1U, __ATOMIC_RELEASE);
        uint32_t in[3] = {0U, 0U, 0U};
        count_in(s_aside, n, in);
        forge_log(FORGE_LOG_INFO,
                  "zzf: items: slot %u packed: %u ZZF stack(s) taken out (box %u, pouch %u, loadouts %u)", slot + 1U,
                  (unsigned)n, (unsigned)in[IN_BOX], (unsigned)in[IN_POUCH], (unsigned)in[IN_LOADOUT]);
    } else if (n != 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: items: slot %u packed while the box is slot %d's: its ZZF stacks not saved",
                  slot + 1U, s_owner + 1);
    }
    const uint64_t r = original(scene, slot, c, d);
    const uint32_t n_left = put_in(s_aside, n, s_left);
    if (n_left != 0U && mine != 0U) {
        SlotItems *si = &s_slot[slot];
        copy_stacks(si->over + si->over_n, s_left, n_left);  // already in stacks[]: saved, back in at the next load
        si->over_n += n_left;
        forge_log(FORGE_LOG_WARN, "zzf: items: %u ZZF stack(s) found no room back (still saved)", (unsigned)n_left);
    } else if (n_left != 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: items: %u ZZF stack(s) found no room back: lost", (unsigned)n_left);
    }
    return r;
}

static uint64_t pack_live(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return pack(s_pack_live, a, b, c, d);
}

static uint64_t pack_flag(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return pack(s_pack_flag, a, b, c, d);
}

static uint64_t char_load(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    const uint64_t r = s_char_load(a, b, c, d);
    if (s_live_load != 0U) {
        s_char_loaded = 1U;
    } else if (s_owner >= 0) {
        // A load ZZF does not follow (the title's): the box is nobody's ZZF knows.
        forge_log(FORGE_LOG_WARN, "zzf: items: a character loaded outside a followed load: slot %d's ZZF stacks are "
                  "not saved until its next load", s_owner + 1);
        s_owner = -1;
    }
    return r;
}

// After a live load that loaded a character: that slot's stacks go back in.
static void loaded(uint32_t slot) {
    uint8_t *image = image_of(s_mgr);
    if (slot < SLOTS && image != 0) {
        pick_slot(image, slot);
    }
    // The list is the truth: ZZF stacks already live (the last character's, an old DE file's) never stay twice.
    const uint32_t stale = take_out(s_aside, MAX_STACKS);
    for (uint32_t i = 0U; i < stale; i++) {
        forge_log(FORGE_LOG_WARN, "zzf: items: slot %u: ID %u x%u already in place %u/%u: the file's list wins",
                  slot + 1U, (unsigned)s_aside[i].id, (unsigned)s_aside[i].count, (unsigned)s_aside[i].where,
                  (unsigned)s_aside[i].index);
    }
    // Only a character with its ZZF stacks back may be saved as the slot's list: never without every hook or table.
    if (slot >= SLOTS || s_ready == 0U || items_ready() == 0U || s_slot[slot].keep != 0U || box() == 0) {
        s_owner = -1;
        if (slot < SLOTS) {
            forge_log(FORGE_LOG_WARN, "zzf: items: slot %u loaded without ZZF items (their files stay untouched)",
                      slot + 1U);
        }
        return;
    }
    SlotItems *si = &s_slot[slot];
    si->over_n = put_in(si->stacks, si->n, si->over);
    s_owner = (int)slot;
    uint32_t in[3] = {0U, 0U, 0U};
    count_in(si->stacks, si->n, in);
    forge_log(FORGE_LOG_INFO, "zzf: items: slot %u loaded: %u ZZF stack(s) back (box %u, pouch %u, loadouts %u)%s",
              slot + 1U, (unsigned)(si->n - si->over_n), (unsigned)in[IN_BOX], (unsigned)in[IN_POUCH],
              (unsigned)in[IN_LOADOUT], si->over_n != 0U ? ", some with no room: still saved" : "");
}

static uint64_t live(Fn original, uint32_t scene, uint32_t slot, uint32_t c, uint32_t d) {
    s_char_loaded = 0U;
    s_live_load = 1U;
    const uint64_t r = original(scene, slot, c, d);
    s_live_load = 0U;
    return r;
}

static uint64_t load_live(uint32_t scene, uint32_t slot, uint32_t c, uint32_t d) {
    const uint64_t r = live(s_load_live, scene, slot, c, d);
    if (s_char_loaded != 0U) {
        loaded(slot);
    }
    return r;
}

static uint64_t load_step(uint32_t scene, uint32_t b, uint32_t c, uint32_t d) {
    const uint64_t r = live(s_load_step, scene, b, c, d);
    if (s_char_loaded != 0U) {
        loaded(*(const uint32_t *)(uintptr_t)(scene + SCENE_SLOT));
    }
    return r;
}

static uint64_t new_data(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    // shortcut: new save data replaces every character; ZZF keeps every file as it is for the session (never written
    // over). A later boot gives a file only to a slot of the same link and name (identity above).
    for (uint32_t k = 0U; k < SLOTS; k++) {
        s_slot[k].keep = 1U;
        s_slot[k].n = 0U;
        s_slot[k].over_n = 0U;
        s_slot[k].gear_n = 0U;
        s_slot[k].aside_n = 0U;
        for (uint32_t i = 0U; i < STORE_BYTES; i++) {
            s_slot[k].store[i] = 0U;
        }
    }
    s_owner = -1;
    forge_log(FORGE_LOG_WARN, "zzf: items: new save data: ZZF files kept untouched, no ZZF items this session");
    return s_new_data(a, b, c, d);
}

static uint64_t save_read(uint32_t mgr, uint32_t b, uint32_t c, uint32_t d) {
    for (uint32_t k = 0U; k < SLOTS; k++) {  // a read whose mount fails picks nothing (no earlier read's files)
        s_file_state[k][0] = FILE_NONE;
        s_file_state[k][1] = FILE_NONE;
    }
    preview_undo(image_of(mgr));  // before the read: always the right bytes, whatever the read then does
    s_reading = 1U;
    const uint64_t r = s_read(mgr, b, c, d);
    s_reading = 0U;
    if (image_of(mgr) != 0) {
        s_mgr = mgr;
        preview_read(image_of(mgr));
    }
    return r;
}

static uint64_t save_mount(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    const uint64_t r = s_mount(a, b, c, d);
    if ((uint32_t)r == 0U && s_reading != 0U) {
        read_files();
    }
    return r;
}

#ifdef ZZF_ITEM_SPIKE
// Bench only: the '.' key, or L3 + R3 on a controller, adds one of each ZZF item in turn to the live box.
static uint32_t s_key_item;
static uint32_t s_update_seen;
static uint32_t s_key_was_down;  // the test key's state at the last update: one add per press
void items_save_update(void) {
    if (s_update_seen == 0U) {
        s_update_seen = 1U;
        forge_log(FORGE_LOG_INFO, "zzf: items: test key '.' and L3 + R3 watched");
    }
    // The press edge from the plugin's own state: Forge's "pressed" lasts until its next present, so several game
    // updates (load screens, 30 vs 60 FPS) could each see it.
    const uint32_t down =
        forge_input_isKeyDown(KEY_TEST) || (forge_input_isDown(BUTTON_STICK_L) && forge_input_isDown(BUTTON_STICK_R))
            ? 1U
            : 0U;
    const uint32_t was = s_key_was_down;
    s_key_was_down = down;
    if (down == 0U || was != 0U) {
        return;
    }
    uint8_t *b = box();
    const int owner = s_owner;
    if (b == 0 || owner < 0) {
        forge_log(FORGE_LOG_WARN, "zzf: items: test key: no character with ZZF items loaded");
        return;
    }
    const uint32_t held = s_slot[owner].over_n + zzf_count();
    uint32_t slot = 0U;
    const uint32_t id = ITEM_ID[s_key_item];
    s_key_item = (s_key_item + 1U) % ZZF_ITEM_N;
    const uint32_t r = held >= MAX_STACKS ? 5U : ((AddFn)main_at(BOX_ADD))(b, id, 1U, &slot);
    forge_log(FORGE_LOG_INFO, "zzf: items: test key: item %u %s (box slot %u)", (unsigned)id,
              r <= 1U ? "added" : "NOT added (box full)", (unsigned)slot);
}
#endif

// ---- the smithy store (S3.2d) ----
// GU's smithy bits: weapons set 0x52484c(sUserInfo, category 7..21, bit), read 0x5248c0, NEW clear 0x524904 and read
// 0x52493c; armour 0x524980, 0x5249f4, 0x524a38, 0x524a70 (categories 1..5). None bounds the bit: past its array GU
// would write the next arrays (another class's or part's marks). Such a bit never reaches GU's code: a listed mark lives
// in the character's store (its file), a NEW mark past the arrays is none (as DE's store: NEW is GU's for its own gear).

static Fn s_set_w;
static Fn s_get_w;
static Fn s_new_clear_w;
static Fn s_new_get_w;
static Fn s_set_a;
static Fn s_get_a;
static Fn s_new_clear_a;
static Fn s_new_get_a;
static uint32_t s_store_logs;

// The live character's store, or 0 (no character ZZF follows: its marks are not kept).
static SlotItems *store_of(void) {
    return s_owner >= 0 && s_slot[s_owner].keep == 0U ? &s_slot[s_owner] : 0;
}

static uint64_t store_set(Fn original, uint32_t info, uint32_t cat, uint32_t bit, uint32_t d) {
    uint8_t mask = 0U;
    const uint32_t at = store_at(cat, bit, &mask);
    if (at == STORE_GU) {
        return original(info, cat, bit, d);
    }
    SlotItems *si = store_of();
    const uint32_t kept = at != STORE_PAST && si != 0 ? 1U : 0U;
    if (kept != 0U && (si->store[at] & mask) == 0U) {
        __atomic_fetch_add(&si->gen, 1U, __ATOMIC_ACQ_REL);  // odd, as a pack: a write being built tries again
        si->store[at] |= mask;
        si->dirty = 1U;
        __atomic_fetch_add(&si->gen, 1U, __ATOMIC_RELEASE);
    }
    if (s_store_logs < 24U && (kept == 0U || (si->store[at] & mask) != 0U)) {
        s_store_logs++;
        forge_log(kept != 0U ? FORGE_LOG_INFO : FORGE_LOG_WARN, "zzf: smithy: category %u mark %u %s", (unsigned)cat,
                  (unsigned)bit, kept != 0U ? "kept in ZZF's file (past the game's)" : "dropped (no ZZF character, or "
                  "past ZZF's store)");
    }
    return 0U;
}

static uint64_t store_get(Fn original, uint32_t info, uint32_t cat, uint32_t bit, uint32_t d) {
    uint8_t mask = 0U;
    const uint32_t at = store_at(cat, bit, &mask);
    if (at == STORE_GU) {
        return original(info, cat, bit, d);
    }
    const SlotItems *si = store_of();
    return at != STORE_PAST && si != 0 && (si->store[at] & mask) != 0U ? 1U : 0U;
}

static uint64_t store_new(Fn original, uint32_t info, uint32_t cat, uint32_t bit, uint32_t d) {
    uint8_t mask = 0U;
    return store_at(cat, bit, &mask) == STORE_GU ? original(info, cat, bit, d) : 0U;  // read: not NEW; clear: nothing
}

static uint64_t set_w(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return store_set(s_set_w, a, b, c, d);
}
static uint64_t get_w(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return store_get(s_get_w, a, b, c, d);
}
static uint64_t new_clear_w(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return store_new(s_new_clear_w, a, b, c, d);
}
static uint64_t new_get_w(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return store_new(s_new_get_w, a, b, c, d);
}
static uint64_t set_a(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return store_set(s_set_a, a, b, c, d);
}
static uint64_t get_a(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return store_get(s_get_a, a, b, c, d);
}
static uint64_t new_clear_a(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return store_new(s_new_clear_a, a, b, c, d);
}
static uint64_t new_get_a(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return store_new(s_new_get_a, a, b, c, d);
}

typedef struct {
    uint32_t offset;
    uint32_t w0;
    uint32_t w1;
} Site;

static uint32_t words_ok(Site s) {
    const volatile uint32_t *p = (const volatile uint32_t *)main_at(s.offset);
    if (p[0] == s.w0 && p[1] == s.w1) {
        return 1U;
    }
    forge_log(FORGE_LOG_WARN, "zzf: items: main+%x is not GU 1.4.0's (%08x %08x)", (unsigned)s.offset,
              (unsigned)p[0], (unsigned)p[1]);
    return 0U;
}

static uint32_t hook(Site s, void *detour, Fn *original) {
    void *orig = 0;
    (void)forge_hook_create(main_at(s.offset), detour, &orig);
    *original = (Fn)orig;
    return orig != 0 ? 1U : 0U;
}

static uint32_t hook_mid(Site s, void (*stub)(void), uint32_t *cell) {
    void *orig = 0;
    (void)forge_hook_create(main_at(s.offset), (void *)stub, &orig);
    *cell = (uint32_t)(uintptr_t)orig;
    return orig != 0 ? 1U : 0U;
}

uint32_t items_save_init(uint32_t text) {
    s_text = text;
    const Site mount = {0x878da0U, 0xe92d41f0U, 0xe24dd008U};
    const Site read = {0x8778ccU, 0xe92d4ff0U, 0xe24ddfe1U};
    const Site write = {WRITE_HOOK, WRITE_W0, WRITE_W1};
    const Site packer = {0x3e0980U, 0xe92d41f0U, 0xe24dd018U};
    const Site flag = {0x3e11a8U, 0xe92d4800U, 0xe24dd018U};
    const Site chr = {0x51dbb4U, 0xe92d4070U, 0xe1a04001U};
    const Site fresh = {0x3e798cU, 0xe92d48f0U, 0xe24dd038U};
    const Site load = {0x3e0d58U, 0xe92d4800U, 0xe24dd018U};
    const Site step = {0x3e21b8U, 0xe92d41f0U, 0xe24dd020U};
    const Site sort = {0x199ae4U, 0xe92d4ff0U, 0xe24ddfb1U};
    const Site split = {SPLIT_HOOK, SPLIT_W0, SPLIT_W1};
    const Site parsed = {0x3e0db8U, 0xe92d4ff0U, 0xe24ddfa1U};
    const Site set_wsite = {0x52484cU, 0xe2413007U, 0xe353000eU};
    const Site get_wsite = {0x5248c0U, 0xe2411007U, 0xe1a03000U};
    const Site clr_wsite = {0x524904U, 0xe2411007U, 0xe351000eU};
    const Site new_wsite = {0x52493cU, 0xe2411007U, 0xe1a03000U};
    const Site set_asite = {0x524980U, 0xe2411001U, 0xe3510004U};
    const Site get_asite = {0x5249f4U, 0xe2411001U, 0xe1a03000U};
    const Site clr_asite = {0x524a38U, 0xe2411001U, 0xe3510004U};
    const Site new_asite = {0x524a70U, 0xe2411001U, 0xe1a03000U};
    // every word first, nothing hooked on a mismatch; the live loads last, and they put no stack in unless s_ready
    const uint32_t words = words_ok(mount) & words_ok(read) & words_ok(write) & words_ok(packer) & words_ok(flag) &
                           words_ok(chr) & words_ok(fresh) & words_ok(load) & words_ok(step) & words_ok(sort) &
                           words_ok(split) & words_ok(parsed) & words_ok(set_wsite) & words_ok(get_wsite) &
                           words_ok(clr_wsite) & words_ok(new_wsite) & words_ok(set_asite) & words_ok(get_asite) &
                           words_ok(clr_asite) & words_ok(new_asite);
    // the smithy store first: ZZF's gear (gear_init) comes only with it in
    const uint32_t ok = words != 0U && hook(set_wsite, (void *)set_w, &s_set_w) != 0U &&
                        hook(get_wsite, (void *)get_w, &s_get_w) != 0U &&
                        hook(clr_wsite, (void *)new_clear_w, &s_new_clear_w) != 0U &&
                        hook(new_wsite, (void *)new_get_w, &s_new_get_w) != 0U &&
                        hook(set_asite, (void *)set_a, &s_set_a) != 0U &&
                        hook(get_asite, (void *)get_a, &s_get_a) != 0U &&
                        hook(clr_asite, (void *)new_clear_a, &s_new_clear_a) != 0U &&
                        hook(new_asite, (void *)new_get_a, &s_new_get_a) != 0U &&
                        hook(mount, (void *)save_mount, &s_mount) != 0U &&
                        hook(read, (void *)save_read, &s_read) != 0U &&
                        hook_mid(write, write_stub, &zzf_save_write_original) != 0U &&
                        hook_mid(split, split_stub, &zzf_gear_split_original) != 0U &&
                        hook(parsed, (void *)parse, &s_parse) != 0U &&
                        hook(packer, (void *)pack_live, &s_pack_live) != 0U &&
                        hook(flag, (void *)pack_flag, &s_pack_flag) != 0U &&
                        hook(chr, (void *)char_load, &s_char_load) != 0U &&
                        hook(fresh, (void *)new_data, &s_new_data) != 0U &&
                        hook(sort, (void *)box_sort, &s_box_sort) != 0U &&
                        hook(load, (void *)load_live, &s_load_live) != 0U &&
                        hook(step, (void *)load_step, &s_load_step) != 0U;
    s_ready = ok;
    forge_log(ok != 0U ? FORGE_LOG_INFO : FORGE_LOG_WARN, "zzf: items: own save files %s",
              ok != 0U ? "ready (v7: box, pouch, loadouts, gear, smithy marks, store and quests)"
                       : "NOT ready (ZZF items stay out of the box, no ZZF gear)");
    return ok;
}
