// Spanish names and descriptions for Magnet Spike + Tonfa's Tonfa families (that mod shows them in English in
// every language). Only beside Magnet Spike + Tonfa v0.5.2, recognised word by word; any other version is left
// alone. Nothing is saved: the text lives in memory while the game runs, and removing ZZF brings back English.
//
// How (docs: COMPATIBILITY.md; every number below was read from magnet_spike.nro v0.5.2 and checked on the bench):
//   - where it is: Magnet Spike hooks main+0x76154 with Forge's `ldr pc, [pc, #-4]` + address, and that address is
//     its own code at +0xcd0, so its load address is that address - 0xcd0. Recomp starts Magnet Spike's plugin
//     before ZZF's when the load order has it first.
//   - its text: two tables of 205 string pointers in its data, names at +0xb9398 and descriptions right after,
//     which the game reads every time it shows a Tonfa. ZZF writes its own strings' addresses there for Spanish and
//     puts the English ones back for any other language.
//   - the language: Magnet Spike's function at +0x3958 runs after every text table the game loads (regs[4] = the
//     table). ZZF hooks it and reads the table's path suffix ("..._spa"), as Definitive Edition does. A Forge hook
//     makes Recomp interpret the hooked function: this one is 10 instructions, never the game's text loader.
#include <stdint.h>

#include "forge_api.h"
#include "lang_es.h"
#include "tonfa.h"

#define ARM_LDR_PC_PC_MINUS_4 0xe51ff004U
#define MS_HOOK_SITE 0x76154U   // in main: Magnet Spike's hook
#define MS_HOOK_TARGET 0xcd0U   // in Magnet Spike: where that hook leads
#define MS_TEXT_HOOK 0x3958U    // in Magnet Spike: its "text table loaded" function
#define MS_NAMES 0xb9398U       // in Magnet Spike: const char *names[205], then descriptions[205]
#define MS_IMAGE 0x138000U      // Magnet Spike's size in memory (Recomp's log), its strings included
#define MS_STRINGS_FNV 0x86fc0d6eU  // FNV-1a of v0.5.2's 410 strings, each with its 0
#define MS_STRING_MAX 256U
#define GMD_PATH 0x8U           // a text table: its path, then its name at +0x8c (Definitive Edition items.c)
#define GMD_NAME 0x8cU
#define GMD_PATH_MAX 64U

static const uint32_t MS_TARGET_WORDS[] = {0xe92d503fU, 0xe10fc000U, 0xeef10a10U, 0xe92d1001U,
                                           0xed2d0b20U, 0xed6d0b20U, 0xe28d0f42U, 0xeb005e65U,};
static const uint32_t MS_TEXT_HOOK_WORDS[] = {0xe92d4010U, 0xe5904010U, 0xe3540000U, 0x0a000007U};

typedef int (*text_loaded_t)(uint32_t *regs);

static volatile uint32_t *s_tables;  // Magnet Spike's names, then descriptions
static uint32_t s_english[2U * LANG_ES_FAMILIES];
static text_loaded_t s_original;
static int s_spanish;

static uint32_t word_at(uint32_t addr) {
    return *(const volatile uint32_t *)(uintptr_t)addr;
}

static int words_match(uint32_t addr, const uint32_t *words, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) {
        if (word_at(addr + (4U * i)) != words[i]) {
            return 0;
        }
    }
    return 1;
}

// FNV-1a of every string the tables point at; 0 if one lies outside Magnet Spike or has no end.
static uint32_t strings_hash(uint32_t base) {
    uint32_t h = 0x811c9dc5U;
    for (uint32_t i = 0; i < 2U * LANG_ES_FAMILIES; i++) {
        const uint32_t p = s_tables[i];
        if (p < base || p - base >= MS_IMAGE - MS_STRING_MAX) {
            return 0;
        }
        const volatile uint8_t *s = (const volatile uint8_t *)(uintptr_t)p;
        uint32_t k = 0;
        while (k < MS_STRING_MAX && s[k] != 0U) {
            h = (h ^ s[k]) * 0x01000193U;
            k++;
        }
        if (k == MS_STRING_MAX) {
            return 0;
        }
        h *= 0x01000193U;  // the string's terminating 0
    }
    return h;
}

static void show(int spanish) {
    if (spanish == s_spanish) {
        return;
    }
    for (uint32_t f = 0; f < LANG_ES_FAMILIES; f++) {
        const uint16_t name = LANG_ES_TONFA_NAME[f];
        const uint16_t desc = LANG_ES_TONFA_DESCRIPTION[f];
        const uint32_t text = (uint32_t)(uintptr_t)LANG_ES_TEXT;
        s_tables[f] = spanish && name != LANG_ES_NONE ? text + name : s_english[f];
        s_tables[LANG_ES_FAMILIES + f] = spanish && desc != LANG_ES_NONE ? text + desc : s_english[LANG_ES_FAMILIES + f];
    }
    s_spanish = spanish;
    forge_log(FORGE_LOG_INFO, "zzf: Tonfa text in %s", spanish ? "Spanish" : "English");
}

static int starts_with(const volatile char *s, const char *prefix) {
    while (*prefix != '\0') {
        if (*s++ != *prefix++) {
            return 0;
        }
    }
    return 1;
}

// The language of the common text table, "CommonMsg" or "CommonMsg_<lang>", from its path's last "_<lang>".
static int text_loaded(uint32_t *regs) {
    const uint32_t msg = regs[4];
    if (s_original == 0) {  // the hook is in place a moment before Forge hands back the original
        return 0;
    }
    const int r = s_original(regs);
    if (msg == 0U) {
        return r;
    }
    const volatile char *name = (const volatile char *)(uintptr_t)word_at(msg + GMD_NAME);
    if (name == 0 || !starts_with(name, "CommonMsg") || (name[9] != '\0' && name[9] != '_')) {
        return r;
    }
    const volatile char *path = (const volatile char *)(uintptr_t)(msg + GMD_PATH);
    const volatile char *suffix = 0;
    for (uint32_t i = 0; i < GMD_PATH_MAX && path[i] != '\0'; i++) {
        if (path[i] == '_') {
            suffix = path + i + 1;
        }
    }
    show(suffix != 0 && starts_with(suffix, "spa") && suffix[3] == '\0');
    return r;
}

void tonfa_init(uint32_t text) {
    if (word_at(text + MS_HOOK_SITE) != ARM_LDR_PC_PC_MINUS_4) {
        forge_log(FORGE_LOG_INFO, "zzf: Tonfa text: Magnet Spike + Tonfa not found, nothing to do");
        return;
    }
    const uint32_t target = word_at(text + MS_HOOK_SITE + 4U);
    const uint32_t base = target - MS_HOOK_TARGET;
    if (target < MS_HOOK_TARGET || !words_match(target, MS_TARGET_WORDS, sizeof MS_TARGET_WORDS / 4U) ||
        !words_match(base + MS_TEXT_HOOK, MS_TEXT_HOOK_WORDS, sizeof MS_TEXT_HOOK_WORDS / 4U)) {
        forge_log(FORGE_LOG_WARN, "zzf: Tonfa text off: not Magnet Spike + Tonfa v0.5.2, its text is left as it is");
        return;
    }
    s_tables = (volatile uint32_t *)(uintptr_t)(base + MS_NAMES);
    const uint32_t hash = strings_hash(base);
    if (hash != MS_STRINGS_FNV) {
        forge_log(FORGE_LOG_WARN, "zzf: Tonfa text off: Magnet Spike's Tonfa strings are not v0.5.2's (%08x)",
                  (unsigned)hash);
        return;
    }
    for (uint32_t i = 0; i < 2U * LANG_ES_FAMILIES; i++) {
        s_english[i] = s_tables[i];
    }
    void *original = 0;
    (void)forge_hook_create((void *)(uintptr_t)(base + MS_TEXT_HOOK), (void *)text_loaded, &original);
    if (original == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: Tonfa text off: Forge could not hook Magnet Spike's text function");
        return;
    }
    s_original = (text_loaded_t)original;
    forge_log(FORGE_LOG_INFO, "zzf: Tonfa text ready beside Magnet Spike + Tonfa v0.5.2 at %08x", (unsigned)base);
}
