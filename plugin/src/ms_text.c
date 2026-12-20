// ZZF's text for Magnet Spike + Tonfa, which shows its own text in English in every language:
//   - Tonfa families: Spanish names and descriptions when the game runs in Spanish;
//   - Magnet Spike weapons: one description per weapon (that mod gives all of them the same one), in Spanish when the
//     game runs in Spanish and in English otherwise; a weapon with none keeps the generic one, translated.
// Only beside Magnet Spike + Tonfa v0.5.2, recognised word by word; any other version is left alone. Nothing is saved:
// the text lives in memory while the game runs, and removing ZZF brings back that mod's own text.
//
// How (docs: COMPATIBILITY.md; every number below was read from magnet_spike.nro v0.5.2 and checked on the bench):
//   - where it is: Magnet Spike hooks main+0x76154 with Forge's `ldr pc, [pc, #-4]` + address, and that address is
//     its own code at +0xcd0, so its load address is that address - 0xcd0. Recomp starts Magnet Spike's plugin
//     before ZZF's when the load order has it first.
//   - Tonfa text: two tables of 205 string pointers in its data, names at +0xb9398 and descriptions right after,
//     which the game reads every time it shows a Tonfa. ZZF writes its own strings' addresses there for Spanish and
//     puts the English ones back for any other language.
//   - weapon descriptions: its function at +0x6c1c (smithy.c w_desc) returns the one description for every weapon;
//     the game calls it with the weapon's row, whose +4 holds the Great Sword ID it is built on (smithy.c tree_name).
//     ZZF hooks it and returns its own text for that ID. The original is never called.
//   - the language: Magnet Spike's function at +0x3958 runs after every text table the game loads (regs[4] = the
//     table). ZZF hooks it and reads the table's path suffix ("..._spa"), as Definitive Edition does. Both hooks
//     sit on Magnet Spike's own functions (10 and 3 instructions), never on the game's code.
#include <stdint.h>

#include "forge_api.h"
#include "lang.h"
#include "ms_text.h"

#define ARM_LDR_PC_PC_MINUS_4 0xe51ff004U
#define MS_HOOK_SITE 0x76154U   // in main: Magnet Spike's hook
#define MS_HOOK_TARGET 0xcd0U   // in Magnet Spike: where that hook leads
#define MS_TEXT_HOOK 0x3958U    // in Magnet Spike: its "text table loaded" function
#define MS_DESC_HOOK 0x6c1cU    // in Magnet Spike: its weapon description function
#define MS_DESC_TEXT 0x49d44U   // in Magnet Spike: the description it returns
#define MS_NAMES 0xb9398U       // in Magnet Spike: const char *names[205], then descriptions[205]
#define MS_IMAGE 0x138000U      // Magnet Spike's size in memory (Recomp's log), its strings included
#define MS_STRINGS_FNV 0x86fc0d6eU  // FNV-1a of v0.5.2's 410 Tonfa strings, each with its 0
#define MS_STRING_MAX 256U
#define MS_ROW_ID 4U            // a weapon row: the Great Sword ID at +4
#define GMD_PATH 0x8U           // a text table: its path, then its name at +0x8c (Definitive Edition items.c)
#define GMD_NAME 0x8cU
#define GMD_PATH_MAX 64U

static const uint32_t MS_TARGET_WORDS[] = {0xe92d503fU, 0xe10fc000U, 0xeef10a10U, 0xe92d1001U,
                                           0xed2d0b20U, 0xed6d0b20U, 0xe28d0f42U, 0xeb005e65U,};
static const uint32_t MS_TEXT_HOOK_WORDS[] = {0xe92d4010U, 0xe5904010U, 0xe3540000U, 0x0a000007U};
// ldr r0, [pc, #4]; add r0, pc, r0; bx lr; .word MS_DESC_TEXT - (MS_DESC_HOOK + 12)
static const uint32_t MS_DESC_HOOK_WORDS[] = {0xe59f0004U, 0xe08f0000U, 0xe12fff1eU, 0x0004311cU};
static const char MS_DESC_START[] = "A Frontier Magnet Spike.";

typedef int (*text_loaded_t)(uint32_t *regs);

static uint32_t s_base;
static volatile uint32_t *s_tables;  // Magnet Spike's Tonfa names, then descriptions
static uint32_t s_english[2U * LANG_TONFA_FAMILIES];
static const char *s_ms_description;  // Magnet Spike's own weapon description
static text_loaded_t s_original;
static volatile int s_spanish;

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

static int starts_with(const volatile char *s, const char *prefix) {
    while (*prefix != '\0') {
        if (*s++ != *prefix++) {
            return 0;
        }
    }
    return 1;
}

// FNV-1a of every string the Tonfa tables point at; 0 if one lies outside Magnet Spike or has no end.
static uint32_t strings_hash(uint32_t base) {
    uint32_t h = 0x811c9dc5U;
    for (uint32_t i = 0; i < 2U * LANG_TONFA_FAMILIES; i++) {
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
    const uint32_t text = (uint32_t)(uintptr_t)LANG_TEXT;
    for (uint32_t f = 0; f < LANG_TONFA_FAMILIES; f++) {
        const uint16_t name = LANG_ES_TONFA_NAME[f];
        const uint16_t desc = LANG_ES_TONFA_DESCRIPTION[f];
        s_tables[f] = spanish && name != LANG_NONE ? text + name : s_english[f];
        s_tables[LANG_TONFA_FAMILIES + f] =
            spanish && desc != LANG_NONE ? text + desc : s_english[LANG_TONFA_FAMILIES + f];
    }
    s_spanish = spanish;
    forge_log(FORGE_LOG_INFO, "zzf: Magnet Spike text in %s", spanish ? "Spanish" : "English");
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

// Magnet Spike's weapon description, by the Great Sword ID in the row the game asks about.
static const char *weapon_description(const uint8_t *row) {
    const uint32_t at = (uint32_t)(uintptr_t)row;
    const uint32_t id = at >= s_base && at - s_base < MS_IMAGE - 8U ? word_at(at + MS_ROW_ID) : 0U;
    const uint16_t *own = s_spanish ? LANG_ES_MS_DESCRIPTION : LANG_EN_MS_DESCRIPTION;
    uint16_t off = id < LANG_MS_WEAPONS ? own[id] : LANG_NONE;
    if (off == LANG_NONE) {
        off = own[0];  // the generic description in this language
    }
    return off == LANG_NONE ? s_ms_description : LANG_TEXT + off;
}

static void hook_descriptions(uint32_t base) {
    const char *text = (const char *)(uintptr_t)(base + MS_DESC_TEXT);
    if (!words_match(base + MS_DESC_HOOK, MS_DESC_HOOK_WORDS, sizeof MS_DESC_HOOK_WORDS / 4U) ||
        !starts_with(text, MS_DESC_START)) {
        forge_log(FORGE_LOG_WARN, "zzf: Magnet Spike weapon descriptions off: not v0.5.2's description function");
        return;
    }
    s_ms_description = text;
    void *original = 0;
    (void)forge_hook_create((void *)(uintptr_t)(base + MS_DESC_HOOK), (void *)weapon_description, &original);
    if (original == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: Magnet Spike weapon descriptions off: Forge could not hook it");
        return;
    }
    forge_log(FORGE_LOG_INFO, "zzf: Magnet Spike weapon descriptions ready");
}

void ms_text_init(uint32_t text) {
    if (word_at(text + MS_HOOK_SITE) != ARM_LDR_PC_PC_MINUS_4) {
        forge_log(FORGE_LOG_INFO, "zzf: Magnet Spike text: Magnet Spike + Tonfa not found, nothing to do (if it is installed, "
                  "list Magnet-Spike before MHGU-ZZF in mods\\load_order.txt)");
        return;
    }
    const uint32_t target = word_at(text + MS_HOOK_SITE + 4U);
    const uint32_t base = target - MS_HOOK_TARGET;
    if (target < MS_HOOK_TARGET || !words_match(target, MS_TARGET_WORDS, sizeof MS_TARGET_WORDS / 4U) ||
        !words_match(base + MS_TEXT_HOOK, MS_TEXT_HOOK_WORDS, sizeof MS_TEXT_HOOK_WORDS / 4U)) {
        forge_log(FORGE_LOG_WARN, "zzf: Magnet Spike text off: not Magnet Spike + Tonfa v0.5.2, left as it is");
        return;
    }
    s_base = base;
    s_tables = (volatile uint32_t *)(uintptr_t)(base + MS_NAMES);
    const uint32_t hash = strings_hash(base);
    if (hash != MS_STRINGS_FNV) {
        forge_log(FORGE_LOG_WARN, "zzf: Magnet Spike text off: its Tonfa strings are not v0.5.2's (%08x)",
                  (unsigned)hash);
        return;
    }
    for (uint32_t i = 0; i < 2U * LANG_TONFA_FAMILIES; i++) {
        s_english[i] = s_tables[i];
    }
    void *original = 0;
    (void)forge_hook_create((void *)(uintptr_t)(base + MS_TEXT_HOOK), (void *)text_loaded, &original);
    if (original == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: Magnet Spike text off: Forge could not hook its text function");
        return;
    }
    s_original = (text_loaded_t)original;
    forge_log(FORGE_LOG_INFO, "zzf: Magnet Spike text ready beside Magnet Spike + Tonfa v0.5.2 at %08x",
              (unsigned)base);
    hook_descriptions(base);
}
