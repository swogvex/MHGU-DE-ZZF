// ZZF's own pages in the Hunter's Notes' large-monster list (S3.4, notes/notes.toml). Ported from Definitive Edition
// 6.0.1's module/notes.c (GPL-3.0-or-later), for the list screen only:
//   - GU's list (123 records of 16 B, reached through the data word 0x183ec4c) and display order (0x1631ef4) are
//     copied at start with ZZF's entries: each copies its template's record, with ZZF's name and description, no tips
//     page, and is listed right after it.
//   - the list screen's builder 0x5b0b48 takes the order from a pc-relative literal and stops at entry 123: both
//     words are rewritten. The hook at 0x5b0bd4 answers for ZZF's entries (r0 = the unlock map's word, r11 = the
//     entry) and puts the function in the interpreter, which reads the new words (hook_stub.h).
//   - the page 0x5b20b0 reads the name's number as a byte, and ZZF's names come after GU's 268: its three `ldrb`
//     become `ldr` (GU's records hold a u32 there, upper bytes zero). A pass-through hook inside it, as above.
// Nothing is written to the save: a ZZF page is open while its quest is cleared.
// GU's other loops over the list keep its 123: the talks that open a page (0x245868, 0x247ae4), the types' counts
// (0x55fef8, 0x55ff50) and "is this monster's page open?" (0x524728, for S4: a monster of ZZF's needs an answer there).
// shortcut: entries 123..127 only: their NEW bits in GU's save map are free and stay 0, so the NEW mark needs no hook;
// from 128 the bits are another list's (Definitive Edition's notes_list_new and notes_new_clear hooks).
#include "notes.h"

#include <stdint.h>

#include "forge_api.h"
#include "hook_stub.h"
#include "notes_data.h"
#include "quest.h"

#if ZZF_NOTES_N > 0U

#define GU_LIST 0x162d9f0U
#define GU_ORDER 0x1631ef4U
#define GU_NOTES 123U
#define NOTES_MAX 128U
#define LIST_WORD 0x183ec4cU  // data word -> the list (every reader goes through it)
#define REC_WORDS 4U          // a record: u32 name, u16 monster ID, u8 type, u8 threat, u16 description, u16 tips, u8 tabs, 3 x u8
#define REC_TEXT 2U           // its word of description and tips
#define NO_TIPS 0xffff0000U
#define REC_TABS 3U  // its word of the page's tabs (low byte): 3 in GU with tips, 2 without
#define TABS_NO_TIPS 2U
#define GU_NAMES 268U  // monsterName's strings
#define GU_PAGES 220U  // HN_MonsterListMsg's strings

#define SHOW_HOOK 0x5b0bd4U
#define SHOW_W0 0xe20b101fU  // and r1, r11, #31
#define SHOW_W1 0xe110011aU  // tst r0, r10, lsl r1
#define ORDER_LIT 0x5b0ce4U
#define ORDER_GU 0x01081354U
#define ORDER_USE 0x5b0b98U  // add r8, pc, r0
#define BOUND 0x5b0cb8U
#define BOUND_GU 0xe355007bU  // cmp r5, #123
#define PAGE_HOOK 0x5b20b4U
#define PAGE_W0 0xe24dd01cU  // sub sp, sp, #28
#define PAGE_W1 0xe1a04000U  // mov r4, r0
#define NAME_A 0x5b21ccU
#define NAME_A_GU 0xe5d06000U  // ldrb r6, [r0]
#define NAME_B 0x5b2298U
#define NAME_C 0x5b230cU
#define NAME_BC_GU 0xe5d02000U  // ldrb r2, [r0]
#define LDRB_BIT (1U << 22U)

_Static_assert(GU_NOTES + ZZF_NOTES_N <= NOTES_MAX, "entries from 128 need the NEW mark's hooks");

uint32_t zzf_notes_show_original;  // NOLINT(misc-use-internal-linkage)
uint32_t zzf_notes_page_original;  // NOLINT(misc-use-internal-linkage)

static uint32_t s_text;
static uint32_t s_list[(GU_NOTES + ZZF_NOTES_N) * REC_WORDS];
static uint32_t s_order[GU_NOTES + ZZF_NOTES_N];
static uint32_t s_shown;  // log once

static volatile uint32_t *at(uint32_t offset) {
    return (volatile uint32_t *)(uintptr_t)(s_text + offset);
}

// Called by show_stub in the list builder: regs[0] = the unlock map's word of `entry`.
__attribute__((used)) static void zzf_notes_show(uint32_t *regs, uint32_t entry) {
    if (entry < GU_NOTES || entry >= GU_NOTES + ZZF_NOTES_N) {
        return;
    }
    const uint32_t quest = NOTES_QUEST[entry - GU_NOTES];
    const uint32_t open = quest_done(quest);
    regs[0] = open != 0U ? 0xffffffffU : 0U;
    if (s_shown == 0U) {
        s_shown = 1U;
        forge_log(FORGE_LOG_INFO, "zzf: notes: entry %u %s (quest %u)", (unsigned)entry,
                  open != 0U ? "open" : "closed", (unsigned)quest);
    }
}

ZZF_MID_STUB(show_stub, "add r0, sp, #64\nmov r1, r11\n", "zzf_notes_show", "zzf_notes_show_original")
ZZF_PASS_STUB(page_stub, "zzf_notes_page_original")

static void put_name(const char **arr, uint32_t w, uint32_t es) {
    arr[GU_NAMES + w] = NOTES_TEXT + NOTES_TEXT_AT[w][es != 0U ? 2U : 0U];
}

static void put_page(const char **arr, uint32_t w, uint32_t es) {
    arr[GU_PAGES + w] = NOTES_TEXT + NOTES_TEXT_AT[w][es != 0U ? 3U : 1U];
}

void notes_text(uint8_t *msg, GuiAlloc alloc, uint32_t es) {
    if (path_has(msg, "monsterName_") != 0U) {
        grow_text(msg, alloc, "notes: monster", GU_NAMES, ZZF_NOTES_N, 1U, put_name, es);
    } else if (path_has(msg, "HN_MonsterListMsg_") != 0U) {
        grow_text(msg, alloc, "notes: page", GU_PAGES, ZZF_NOTES_N, 1U, put_page, es);
    }
}

static void build(void) {
    for (uint32_t i = 0U; i < GU_NOTES * REC_WORDS; i++) {
        s_list[i] = at(GU_LIST)[i];
    }
    for (uint32_t i = 0U; i < GU_NOTES; i++) {
        s_order[i] = at(GU_ORDER)[i];
    }
    for (uint32_t w = 0U; w < ZZF_NOTES_N; w++) {
        uint32_t *rec = s_list + ((GU_NOTES + w) * REC_WORDS);
        for (uint32_t i = 0U; i < REC_WORDS; i++) {
            rec[i] = s_list[(NOTES_TEMPLATE[w] * REC_WORDS) + i];
        }
        rec[0] = GU_NAMES + w;
        rec[REC_TEXT] = NO_TIPS | (GU_PAGES + w);
        rec[REC_TABS] = (rec[REC_TABS] & ~0xffU) | TABS_NO_TIPS;
        uint32_t k = GU_NOTES + w;  // its place: the entries after its template move down one
        for (; k > 0U && s_order[k - 1U] != NOTES_TEMPLATE[w]; k--) {
            s_order[k] = s_order[k - 1U];
        }
        s_order[k] = GU_NOTES + w;
    }
}

static uint32_t hook(uint32_t site, void (*stub)(void), uint32_t *cell) {
    void *orig = 0;
    (void)forge_hook_create((void *)(uintptr_t)(s_text + site), (void *)stub, &orig);
    *cell = (uint32_t)(uintptr_t)orig;
    return orig != 0 ? 1U : 0U;
}

void notes_init(uint32_t text) {
    s_text = text;
    if (*at(LIST_WORD) != s_text + GU_LIST || *at(SHOW_HOOK) != SHOW_W0 || *at(SHOW_HOOK + 4U) != SHOW_W1 ||
        *at(ORDER_LIT) != ORDER_GU || *at(BOUND) != BOUND_GU || *at(PAGE_HOOK) != PAGE_W0 ||
        *at(PAGE_HOOK + 4U) != PAGE_W1 || *at(NAME_A) != NAME_A_GU || *at(NAME_B) != NAME_BC_GU ||
        *at(NAME_C) != NAME_BC_GU) {
        forge_log(FORGE_LOG_WARN, "zzf: notes off: the Hunter's Notes are not GU 1.4.0's (another mod changed them?)");
        return;
    }
    build();
    if (hook(SHOW_HOOK, show_stub, &zzf_notes_show_original) == 0U ||
        hook(PAGE_HOOK, page_stub, &zzf_notes_page_original) == 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: notes off: Forge could not hook the Hunter's Notes");
        return;
    }
    *at(LIST_WORD) = (uint32_t)(uintptr_t)s_list;
    *at(NAME_A) = NAME_A_GU & ~LDRB_BIT;
    *at(NAME_B) = NAME_BC_GU & ~LDRB_BIT;
    *at(NAME_C) = NAME_BC_GU & ~LDRB_BIT;
    *at(ORDER_LIT) = (uint32_t)(uintptr_t)s_order - (s_text + ORDER_USE + 8U);
    *at(BOUND) = BOUND_GU + ZZF_NOTES_N;
    forge_log(FORGE_LOG_INFO, "zzf: notes: %u entries of the game, %u of ZZF's", GU_NOTES, ZZF_NOTES_N);
}

#else

void notes_init(uint32_t text) {
    (void)text;
}

void notes_text(uint8_t *msg, GuiAlloc alloc, uint32_t es) {
    (void)msg;
    (void)alloc;
    (void)es;
}

#endif
