// MHGU DE ZZF's Forge plugin. It checks that it runs beside a Definitive Edition version ZZF was tested with; on any
// other it stays off (COMPATIBILITY.md). Content is added only when that check passes: today, ZZF's text for
// Magnet Spike + Tonfa (ms_text.c).
//
// How the DE version is told (docs/ai U31): DE logs no version, but its IPS patch for main differs per release and the
// port applies it before plugins start. de_versions.h holds the words each tested release writes; the plugin reads
// them back from the game's code. A word may differ for two known reasons only:
//   - another mod hooked it with Forge's hook form, `ldr pc, [pc, #-4]` + address (Magnet Spike hooks six entries DE
//     also patches), so the word is that instruction, or the address after it;
//   - the port placed DE's module elsewhere: the table marks the words that are distances from main's code to DE's
//     module (`movable`), and they may all differ by one page-aligned amount (0x440000 in Recomp 0.22.4: 16 of
//     DE 5.0.0's words).
// Any other different word means another DE release: ZZF stays off. DE 4.1.1, for example, differs from 5.0.0 in
// 70 or more words that neither reason explains.
// Known limit: a DE release that changes only its other files (romfs, its module) and none of these words looks the
// same (COMPATIBILITY.md says so).
#include <stdint.h>

#include "de_versions.h"
#include "forge_api.h"
#include "ms_text.h"
#ifdef ZZF_ITEM_SPIKE
#include "items.h"
#endif

#ifndef ZZF_VERSION
#error "ZZF_VERSION must be set by the build (tools/build_plugin.py)"
#endif

#define ZZF_NAME "MHGU DE ZZF"
#define FORGE_NEEDED_MAJOR 2U
#define FORGE_NEEDED_MINOR 0U
#define ARM_LDR_PC_PC_MINUS_4 0xe51ff004U  // Forge's hook: ldr pc, [pc, #-4], then the address
#define PAGE_MASK 0xfffU

_Static_assert(sizeof ZZF_NAME <= sizeof ((ForgePluginInitParam *)0)->name, "ZZF_NAME must fit Forge's name");

typedef struct {
    uint32_t same;
    uint32_t hooked;       // changed by another mod's hook
    uint32_t moved;        // a distance into DE's module, shifted by the port
    uint32_t unexplained;  // any other difference: not this DE release
} DeCheck;

static uint32_t read_word(uint32_t text, uint32_t offset) {
    return *(const volatile uint32_t *)(uintptr_t)(text + offset);
}

static int is_hooked(uint32_t text, uint32_t offset, uint32_t got) {
    return got == ARM_LDR_PC_PC_MINUS_4 || (offset >= 4U && read_word(text, offset - 4U) == ARM_LDR_PC_PC_MINUS_4);
}

static DeCheck check_version(uint32_t text, const ZzfDeVersion *de) {
    DeCheck r = {0, 0, 0, 0};
    uint32_t shift = 0;  // the port's distance, taken from the first moved word
    for (uint32_t i = 0; i < de->count; i++) {
        const ZzfDeWord *w = &de->words[i];
        const uint32_t got = read_word(text, w->offset);
        const uint32_t delta = got - w->word;
        if (got == w->word) {
            r.same++;
        } else if (is_hooked(text, w->offset, got)) {
            r.hooked++;
        } else if (w->movable && (delta & PAGE_MASK) == 0U && (shift == 0U || delta == shift)) {
            shift = delta;
            r.moved++;
        } else {
            r.unexplained++;
        }
    }
    return r;
}

// Fewer unexplained words first; on a tie (a release that keeps every word of another), more words that matched.
static int better(DeCheck a, DeCheck b) {
    if (a.unexplained != b.unexplained) {
        return a.unexplained < b.unexplained;
    }
    return a.same + a.hooked + a.moved > b.same + b.hooked + b.moved;
}

void forge_onLoad(ForgePluginInitParam *param) {
    param->major = FORGE_NEEDED_MAJOR;
    param->minor = FORGE_NEEDED_MINOR;
    param->patch = 0;
    static const char name[] = ZZF_NAME;
    for (uint32_t i = 0; i < sizeof name; i++) {
        param->name[i] = name[i];
    }
}

void forge_onInit(void) {
    const uint32_t text = forge_mem_getMainTextAddr();
    if (text == 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: %s off: Forge gave no address for the game's code", ZZF_VERSION);
        return;
    }
    const uint32_t n = sizeof ZZF_DE_VERSIONS / sizeof ZZF_DE_VERSIONS[0];
    const ZzfDeVersion *best = &ZZF_DE_VERSIONS[0];
    DeCheck best_check = check_version(text, best);
    // (one tested DE version today: the loop matters once the table holds more)
    // cppcheck-suppress knownConditionTrueFalse
    for (uint32_t i = 1; i < n; i++) {
        const DeCheck c = check_version(text, &ZZF_DE_VERSIONS[i]);
        if (better(c, best_check)) {
            best = &ZZF_DE_VERSIONS[i];
            best_check = c;
        }
    }
    if (best_check.unexplained == 0U && best_check.same > 0U) {
        forge_log(FORGE_LOG_INFO,
                  "zzf: %s on, beside Definitive Edition %s (%u words: %u same, %u hooked by other mods, "
                  "%u moved by the port)",
                  ZZF_VERSION, best->version, (unsigned)best->count, (unsigned)best_check.same,
                  (unsigned)best_check.hooked, (unsigned)best_check.moved);
        ms_text_init(text);
#ifdef ZZF_ITEM_SPIKE
        items_init(text);
        items_save_init(text);
#endif
    } else {
        forge_log(FORGE_LOG_WARN,
                  "zzf: %s off: no tested Definitive Edition found (closest %s: %u of %u words differ). "
                  "ZZF needs a DE version it was tested with: see COMPATIBILITY.md",
                  ZZF_VERSION, best->version, (unsigned)best_check.unexplained, (unsigned)best->count);
    }
}

#ifdef ZZF_ITEM_SPIKE
// Forge calls it after every game update (its plugin.cpp): the bench's Ctrl+F9 test key.
ZZF_EXPORT void forge_onUpdate(float delta) {
    (void)delta;
    items_save_update();
}
#endif
