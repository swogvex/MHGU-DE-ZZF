// ZZF's title picture: the Press A screen shows romfs `nativeNX/zzf/title.tex` (tools/make_title.py) in place of the
// game's HD_title01, in every language.
//
// Ported from Definitive Edition 6.0.1 (GPL-3.0-or-later, github.com/Scrimas/MHGU-Definitive-Edition): module/title.c
// (title_gui) and module/wystone_ui.c (the rGUI vtable copy and its factory hook). How it works:
//   - Each new rGUI gets a copy of GU's rGUI vtable (0x1794c9c, 22 slots after the offset-to-top and RTTI words) in
//     which slot 16 runs title_gui, then GU's fixup 0xb7f988. GU's vtable is not written (main's read-only data), and
//     no hook sits in 0xb7f988: MHGU Recomp would interpret all of that 4.7 KB function on every .gui load.
//   - title_gui runs before the fixup reads the raw .gui (res +0x64): a texture entry whose path ends in GU's
//     HD_title01 gets ZZF's path written over its own in the file's string pool, so the fixup requests (and later
//     releases) ZZF's texture as it would GU's; GU's own is never requested.
//   - The copy reaches new objects through a hook in the rGUI factory 0xb7f1d4 right after its only vptr store
//     (0xb7f218 `str r1, [r0]`): the hook sits on the next two words, which hold no pc-relative word and are no branch
//     target, and swaps the object's vptr when it is GU's. The destructors store GU's vptr again before they run.
#include "title.h"

#include "forge_api.h"

#define RGUI_VT 0x1794c9cU   // GU's rGUI vtable (its slots; DE wystone_ui.c RGUI_VT)
#define RGUI_SLOTS 22U
#define RGUI_FIXUP 0xb7f988U  // slot 16
#define FIXUP_SLOT 16U
#define NEW_HOOK 0xb7f21cU    // in the factory 0xb7f1d4, after the vptr store
#define NEW_W0 0xe3a01000U    // mov r1, #0
#define NEW_W1 0xe5801064U    // str r1, [r0, #0x64]
#define RAW 0x64U             // the raw .gui file, while it loads
#define GUI_MAGIC 0x495547U   // "GUI"
#define GUI_N_TEX 0x70U       // texture entries: 64 bytes each, the path's string offset at +0x2c
#define GUI_TEXES 0xe8U
#define GUI_STRINGS 0x104U
#define TEX_SIZE 64U
#define TEX_PATH 0x2cU
#define NONE 0xffffffffU

typedef uint32_t (*GuiFixup)(void *self, uint32_t a1, uint32_t a2, uint32_t a3);

static const char ZZF_PATH[] = "zzf\\title";                            // romfs nativeNX/zzf/title.tex
static const char GU_TAIL[] = "\\GUI\\99_texture\\HD_title01_BM_NOMIP";  // after the language folder
_Static_assert(sizeof ZZF_PATH < sizeof GU_TAIL, "ZZF's path must fit in GU's");

static uint32_t s_text;
static uint32_t s_vt[2U + RGUI_SLOTS];  // offset-to-top, RTTI, the slots
// Forge's trampoline (the two displaced words, then 0xb7f224); read by new_stub's asm
void *zzf_title_new_original;  // NOLINT(misc-use-internal-linkage)

static uint32_t word(const uint8_t *p, uint32_t offset) { return *(const uint32_t *)(p + offset); }

static void title_gui(const uint8_t *res) {
    uint8_t *f = *(uint8_t *const *)(res + RAW);
    if (f == 0 || word(f, 0U) != GUI_MAGIC) {
        return;
    }
    const uint32_t tail = (uint32_t)sizeof GU_TAIL - 1U;
    for (uint32_t i = 0U; i < word(f, GUI_N_TEX); i++) {
        const uint32_t off = word(f + word(f, GUI_TEXES) + (TEX_SIZE * i), TEX_PATH);
        if (off == NONE) {
            continue;
        }
        char *p = (char *)f + word(f, GUI_STRINGS) + off;
        uint32_t n = 0U;
        while (p[n] != '\0') {
            n++;
        }
        uint32_t k = 0U;
        while (n >= tail && k < tail && p[n - tail + k] == GU_TAIL[k]) {
            k++;
        }
        if (n < tail || k < tail) {
            continue;
        }
        forge_log(FORGE_LOG_INFO, "zzf: title: %s -> %s", p, ZZF_PATH);
        for (k = 0U; k < (uint32_t)sizeof ZZF_PATH; k++) {
            p[k] = ZZF_PATH[k];
        }
    }
}

static uint32_t gui_fixup(void *self, uint32_t a1, uint32_t a2, uint32_t a3) {
    title_gui((const uint8_t *)self);
    return ((GuiFixup)(uintptr_t)(s_text + RGUI_FIXUP))(self, a1, a2, a3);
}

__attribute__((used)) static void zzf_title_new(uint32_t *obj) {
    if (obj[0] == s_text + RGUI_VT) {
        obj[0] = (uint32_t)(uintptr_t)&s_vt[2];
    }
}

// Mid-function hook body: save what the factory still uses, call zzf_title_new(r0), restore, then Forge's trampoline
// (the two displaced words, then 0xb7f224). As items.c's gui_new_stub: the jump reads the trampoline pc-relatively
// and keeps every register.
// shortcut: a copy of items.c's stub (bench-only, paused), share one stub when items come back (S1.3).
__attribute__((naked)) static void new_stub(void) {
    __asm__ volatile(
        "push {r0-r3, r12, lr}\n"
        "vpush {d0-d7}\n"
        "bl zzf_title_new\n"
        "vpop {d0-d7}\n"
        "pop {r0-r3, r12, lr}\n"
        "sub sp, sp, #4\n"
        "push {r0}\n"
        "ldr r0, 2f\n"
        "1: add r0, pc, r0\n"
        "ldr r0, [r0]\n"
        "str r0, [sp, #4]\n"
        "pop {r0, pc}\n"
        "2: .word zzf_title_new_original - (1b + 8)\n");
}

void title_init(uint32_t text) {
    const uint32_t *gu = (const uint32_t *)(uintptr_t)(text + RGUI_VT - 8U);
    const uint32_t *hook = (const uint32_t *)(uintptr_t)(text + NEW_HOOK);
    if (gu[2U + FIXUP_SLOT] != text + RGUI_FIXUP || hook[0] != NEW_W0 || hook[1] != NEW_W1) {
        forge_log(FORGE_LOG_WARN, "zzf: title: the game's title code is not GU 1.4.0's: the game's own title shows");
        return;
    }
    s_text = text;
    // before any rGUI exists: no thread can see a half-built copy
    for (uint32_t k = 0U; k < 2U + RGUI_SLOTS; k++) {
        s_vt[k] = gu[k];
    }
    s_vt[2U + FIXUP_SLOT] = (uint32_t)(uintptr_t)gui_fixup;
    // forge_onInit runs before the game builds any rGUI, so no stub runs before Forge fills the trampoline
    (void)forge_hook_create((void *)(uintptr_t)(text + NEW_HOOK), (void *)new_stub, &zzf_title_new_original);
    if (zzf_title_new_original == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: title: Forge could not hook the GUI factory: the game's own title shows");
        return;
    }
    forge_log(FORGE_LOG_INFO, "zzf: title: ZZF's picture ready");
}
