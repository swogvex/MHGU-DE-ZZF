// ZZF's own quests, first bench spike (S3.3a, D84): ZZF's test quest (quest.h, allocations.toml) on the boards as a
// copy of a GU quest. Bench build only (ZZF_ITEM_SPIKE). Eight hooks:
//   - quest_group's parser at its common exit 0x39bb6c (r4 = the list, every load of it passes there): ZZF's quest is
//     appended after GU's entries the parser's way, as Definitive Edition's quest_group_append (module/quest.c, GPL:
//     new[] 0x37a5ec with the cookie {12, n}, entry ctor 0x37a654, dtor 0x37a684, delete[] 0x37a628).
//   - GU's only nn::fs::OpenFile call (0x82b4d0), two words before it (the path at sp+12): the name of ZZF's
//     quest's files (its arc, questData_, questLink_, text) gets the template's digits written in place (same length),
//     so the game reads GU's own files under ZZF's quest name. Nothing of Capcom's is shipped.
//   - the script check 0x3d7e90 (r1 = &result byte, r2 = quest ID) at its entry: called from "quest unlocked?"
//     0x3b2174 (return address 0x3b219c), which the board filler asks before it shows a quest and whose script has no
//     rule for ZZF's ID, it answers 1 for ZZF's quest. Not in 0x3b2174 itself: its first 0x20 bytes are checked by
//     the Key Quest Markers plugin, and its word at 0x3b2198 is a bl (Forge copies displaced words as they are).
//   - the boards' builder 0x3bab28 (r4 = boards; loaded rQuestData at [+0x24], count [+0x28]; each one's records at
//     +0x6c, count +0x64, 272 B, quest ID at +8, star at +14): ZZF's resource (path ending questData_<ZZF ID>) holds
//     the template's records, so its ID becomes ZZF's before the builder puts quests on the boards by that ID.
//   - research only: the board put 0x3bb318(boards, ID, star, record) at its entry, logged for ZZF's quest with its
//     cleared state as GU reads it (0x523da4(cleared map, ID); the map at [[main+0x1838d88]]+0x42c, as 0x3bb33c).
//   - the quest-data lookup 0x3ba50c(boards, ID) at its entry: for an ID whose quest arc is loaded it returns the
//     arc's questData, which for ZZF's quest is the template's own (same internal path, ID inside = the template's),
//     so after ZZF's quest was played the boards got the template's ID back and dropped ZZF's. For ZZF's ID it
//     answers ZZF's loose resource (ID already ZZF's).
//   - the quest setup 0x3ade34 where it stores the running quest's ID (0x3adf1c, str r3, [r4, #0xe0], from the
//     questData record +8): the template's ID becomes ZZF's while ZZF's quest is the one accepted ([[main+0x188ae38]]
//     +0xd68, Definitive Edition's notes), so the results scene clears ZZF's quest, not the template.
// What the game then makes of it (the quest's ID inside, its text, its clear bit) is what this spike logs.
#include "quest.h"

#include <stdint.h>

#include "forge_api.h"
#include "hook_stub.h"

#define OPEN_HOOK 0x82b4c0U
#define OPEN_W0 0xe2846004U  // add r6, r4, #4
#define OPEN_W1 0xe28d100cU  // add r1, sp, #12: the path
#define GROUP_HOOK 0x39bb6cU
#define GROUP_W0 0xe1a00008U  // mov r0, r8
#define GROUP_W1 0xe28dd018U  // add sp, sp, #24
#define CHECK_HOOK 0x3d7e90U
#define CHECK_W0 0xe92d47f0U  // push {r4-r10, lr}
#define CHECK_W1 0xe24ddd06U  // sub sp, sp, #384
#define UNLOCKED_RET 0x3b219cU  // after quest_unlocked's call
#define BUILD_HOOK 0x3bab28U
#define BUILD_W0 0xe5940028U  // ldr r0, [r4, #0x28]
#define BUILD_W1 0xe3500001U  // cmp r0, #1
#define BOARD_QUESTS 0x24U
#define BOARD_COUNT 0x28U
#define RES_PATH 0x8U  // a resource's path (gear.c)
#define RES_FLAGS 0x50U  // bit 0: loaded (the game's own loop 0x3ba598 tests it)
#define QD_COUNT 0x64U
#define QD_RECORDS 0x6cU
#define QD_ID 8U
#define PUT_HOOK 0x3bb318U
#define PUT_W0 0xe92d4bf0U  // push {r4-r9, r11, lr}
#define PUT_W1 0xe24dd008U  // sub sp, sp, #8
#define CLEARED_FN 0x523da4U
#define SAVE_CELL 0x1838d88U
#define CLEARED_MAP 0x42cU
#define FIND_HOOK 0x3ba50cU
#define FIND_W0 0xe92d48f0U  // push {r4-r7, r11, lr}
#define FIND_W1 0xe1a04001U  // mov r4, r1
#define MARK_HOOK 0x523f30U  // cleared-bit setter, research only
#define MARK_W0 0xe92d4bf0U
#define MARK_W1 0xe24dd008U
#define RUN_HOOK 0x3adf1cU
#define RUN_W0 0xe58430e0U  // str r3, [r4, #0xe0]
#define RUN_W1 0xe5921004U  // ldr r1, [r2, #4]
#define ACCEPT_CELL 0x188ae38U
#define ACCEPT_ID 0xd68U
#define QG_NEW 0x37a5ecU
#define QG_CTOR 0x37a654U
#define QG_DTOR 0x37a684U
#define QG_DELETE 0x37a628U
#define QG_COUNT 0x64U
#define QG_ENTRIES 0x6cU
#define QG_ENTRY 12U
#define PATH_SCAN 0x300U  // the path buffer: sp+12 .. sp+0x310
#define ID_DIGITS 7U
#define LOG_PATHS 64U
#define LOG_LISTS 4U
#define LOG_DIAG 32U

typedef void *(*NewFn)(uint32_t size, uint32_t align);
typedef void (*EntryFn)(uint8_t *entry);
typedef uint32_t (*ClearedFn)(const uint8_t *map, uint32_t id);

uint32_t zzf_quest_open_original;   // NOLINT(misc-use-internal-linkage)
uint32_t zzf_quest_group_original;  // NOLINT(misc-use-internal-linkage)
uint32_t zzf_quest_check_original;  // NOLINT(misc-use-internal-linkage)
uint32_t zzf_quest_build_original;  // NOLINT(misc-use-internal-linkage)
uint32_t zzf_quest_put_original;    // NOLINT(misc-use-internal-linkage)
uint32_t zzf_quest_find_original;   // NOLINT(misc-use-internal-linkage)
uint32_t zzf_quest_run_original;    // NOLINT(misc-use-internal-linkage)
uint32_t zzf_quest_mark_original;   // NOLINT(misc-use-internal-linkage)

static uint32_t s_text;
static uint32_t s_logged;
static uint32_t s_hits;
static uint32_t s_lists;
static uint32_t s_checks;
static uint32_t s_builds;
static uint32_t s_puts;
static uint32_t s_finds;
static uint32_t s_runs;
static uint32_t s_marks;
static uint32_t s_ours;  // 1 while ZZF's quest is the one set up (its start and its results)

static uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8U) | ((uint32_t)p[2] << 16U) | ((uint32_t)p[3] << 24U);
}

static void wr32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8U);
    p[2] = (uint8_t)(v >> 16U);
    p[3] = (uint8_t)(v >> 24U);
}

static void *main_at(uint32_t offset) {
    return (void *)(uintptr_t)(s_text + offset);
}

// The 7 digits of a quest ID, as GU's "q%07d".
static void digits(char *to, uint32_t id) {
    for (uint32_t i = ID_DIGITS; i-- > 0U;) {
        to[i] = (char)('0' + (id % 10U));
        id /= 10U;
    }
}

// Called by open_stub with the path GU is about to open. In the file name, ZZF's quest ID after 'q' or '_'
// (q0000199.arc, questData_0000199.ext, questData_0000199_eng.gmd, questLink_0000199.qdl ...) becomes the template's.
__attribute__((used)) static void zzf_quest_open(char *path) {
    uint32_t n = 0U;
    uint32_t name = 0U;
    while (n < PATH_SCAN && path[n] != '\0') {
        if (path[n] == '/' || path[n] == '\\') {
            name = n + 1U;
        }
        n++;
    }
    if (n == PATH_SCAN || path[name] != 'q') {
        return;  // not a quest file (all of GU's start with "q": quest arcs, questData_, questLink_)
    }
    char want[ID_DIGITS];
    digits(want, ZZF_TEST_QUEST);
    uint32_t hits = 0U;
    for (uint32_t i = name + 1U; i + ID_DIGITS <= n; i++) {
        uint32_t same = (path[i - 1U] == 'q' || path[i - 1U] == '_') ? 1U : 0U;
        for (uint32_t k = 0U; k < ID_DIGITS; k++) {
            same &= path[i + k] == want[k] ? 1U : 0U;
        }
        if (same != 0U) {
            digits(path + i, ZZF_TEST_TEMPLATE);
            hits++;
        }
    }
    uint32_t *count = hits != 0U ? &s_hits : &s_logged;
    if (*count < LOG_PATHS) {
        (*count)++;  // research: which quest files the game opens, and when
        forge_log(FORGE_LOG_INFO, "zzf: quests: open %s%s", path, hits != 0U ? " (ZZF's quest, read as GU's)" : "");
    }
}

ZZF_MID_STUB(open_stub, "add r0, sp, #100\n", "zzf_quest_open", "zzf_quest_open_original")

// Called by group_stub with quest_group once its parser has loaded GU's entries.
__attribute__((used)) static void zzf_quest_group(uint8_t *grp) {
    const uint32_t n = rd32(grp + QG_COUNT);
    uint8_t *e = (uint8_t *)(uintptr_t)rd32(grp + QG_ENTRIES);
    if (n == 0U || e == 0 || rd32(e + (QG_ENTRY * (n - 1U)) + 4U) == ZZF_TEST_QUEST) {
        return;  // nothing loaded, or ZZF's quest already in (a list that was kept)
    }
    uint8_t *blk = ((NewFn)main_at(QG_NEW))((QG_ENTRY * (n + 1U)) + 8U, 16U);
    if (blk == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: quests: quest list: no memory, ZZF's quest not added");
        return;
    }
    wr32(blk, QG_ENTRY);
    wr32(blk + 4, n + 1U);
    uint8_t *ne = blk + 8;
    for (uint32_t i = 0U; i <= n; i++) {
        uint8_t *p = ne + (QG_ENTRY * i);
        ((EntryFn)main_at(QG_CTOR))(p);
        if (i < n) {
            const uint8_t *o = e + (QG_ENTRY * i);
            wr32(p + 4, rd32(o + 4));
            p[8] = o[8];
            p[9] = o[9];
            p[10] = o[10];
        } else {
            wr32(p + 4, ZZF_TEST_QUEST);
            p[8] = 0U;   // group: a regular quest
            p[9] = 0U;
            // the name colour row, as DE's qg_colour: 0 for village 1..6-star and hub low rank, 1 above
            p[10] = (ZZF_TEST_QUEST < 700U || (ZZF_TEST_QUEST >= 10000U && ZZF_TEST_QUEST < 11000U)) ? 0U : 1U;
        }
    }
    for (uint32_t i = n; i-- > 0U;) {
        ((EntryFn)main_at(QG_DTOR))(e + (QG_ENTRY * i));
    }
    ((EntryFn)main_at(QG_DELETE))(e - 8);
    wr32(grp + QG_ENTRIES, (uint32_t)(uintptr_t)ne);
    wr32(grp + QG_COUNT, n + 1U);
    if (s_lists >= LOG_LISTS) {
        return;
    }
    s_lists++;
    forge_log(FORGE_LOG_INFO, "zzf: quests: quest list %u entries + ZZF's quest %u (index %u)", (unsigned)n,
              (unsigned)ZZF_TEST_QUEST, (unsigned)n);
}

ZZF_MID_STUB(group_stub, "mov r0, r4\n", "zzf_quest_group", "zzf_quest_group_original")

// 1 if the resource's path ends with "questData_" and ZZF's quest ID
static uint32_t is_ours(const uint8_t *res) {
    const char *p = (const char *)(res + RES_PATH);
    char want[] = {'q', 'u', 'e', 's', 't', 'D', 'a', 't', 'a', '_', '0', '0', '0', '0', '0', '0', '0'};
    const uint32_t lw = (uint32_t)sizeof want;
    digits(want + lw - ID_DIGITS, ZZF_TEST_QUEST);
    uint32_t lp = 0U;
    while (lp < PATH_SCAN && p[lp] != '\0') {
        lp++;
    }
    if (lp < lw || lp == PATH_SCAN) {
        return 0U;
    }
    uint32_t same = 1U;
    for (uint32_t i = 0U; i < lw; i++) {
        same &= p[lp - lw + i] == want[i] ? 1U : 0U;
    }
    return same;
}

// ZZF's loose quest data among the boards' loaded ones (its index in *at), or 0
static const uint8_t *find_ours(const uint8_t *boards, uint32_t *at) {
    const uint32_t n = rd32(boards + BOARD_COUNT);
    const uint8_t *list = (const uint8_t *)(uintptr_t)rd32(boards + BOARD_QUESTS);
    for (uint32_t i = 0U; list != 0 && i < n; i++) {
        const uint8_t *res = (const uint8_t *)(uintptr_t)rd32(list + (4U * i));
        if (res != 0 && (rd32(res + RES_FLAGS) & 1U) != 0U && is_ours(res) != 0U && rd32(res + QD_COUNT) != 0U) {
            *at = i;
            return res;
        }
    }
    return 0;
}

// ZZF's ID into its quest data's first record (it holds the template's); the ID it had
static uint32_t own_id(const uint8_t *res) {
    uint8_t *rec = (uint8_t *)(uintptr_t)rd32(res + QD_RECORDS);
    const uint32_t was = rec != 0 ? rd32(rec + QD_ID) : 0U;
    if (rec != 0 && was != ZZF_TEST_QUEST) {
        wr32(rec + QD_ID, ZZF_TEST_QUEST);
    }
    return was;
}

// Called by build_stub with the boards before the builder puts the loaded quests on them.
__attribute__((used)) static void zzf_quest_build(const uint8_t *boards) {
    const uint32_t n = rd32(boards + BOARD_COUNT);
    uint32_t i = 0U;
    const uint8_t *res = find_ours(boards, &i);
    if (res != 0) {
        const uint32_t was = own_id(res);
        if (s_builds < LOG_DIAG) {
            s_builds++;
            forge_log(FORGE_LOG_INFO, "zzf: quests: boards: ZZF's quest data %u of %u, ID %u -> %u", (unsigned)i,
                      (unsigned)n, (unsigned)was, (unsigned)ZZF_TEST_QUEST);
        }
        return;
    }
    if (s_builds < LOG_DIAG) {
        s_builds++;
        forge_log(FORGE_LOG_INFO, "zzf: quests: boards: ZZF's quest data not among %u loaded", (unsigned)n);
    }
}

ZZF_MID_STUB(build_stub, "mov r0, r4\n", "zzf_quest_build", "zzf_quest_build_original")

// GU's cleared state of a quest (0x523da4 on the cleared map), 2 when there is no save loaded
static uint32_t cleared(uint32_t id) {
    const uint8_t *cell = (const uint8_t *)(uintptr_t)rd32((const uint8_t *)main_at(SAVE_CELL));
    const uint8_t *save = cell != 0 ? (const uint8_t *)(uintptr_t)rd32(cell) : 0;
    if (save == 0) {
        return 2U;
    }
    return ((ClearedFn)main_at(CLEARED_FN))(save + CLEARED_MAP, id) != 0U ? 1U : 0U;
}

// Called by put_stub with r0..r3, r12, lr of the board put; research log only.
__attribute__((used)) static void zzf_quest_put(const uint32_t *regs) {
    if (regs[1] != ZZF_TEST_QUEST || s_puts >= LOG_DIAG) {
        return;
    }
    s_puts++;
    forge_log(FORGE_LOG_INFO, "zzf: quests: board put %u star %u from main+%x, cleared %u (GU's %u: %u)",
              (unsigned)regs[1], (unsigned)regs[2], (unsigned)(regs[5] - s_text), (unsigned)cleared(regs[1]),
              (unsigned)ZZF_TEST_TEMPLATE, (unsigned)cleared(ZZF_TEST_TEMPLATE));
}

ZZF_REGS_STUB(put_stub, "zzf_quest_put", "zzf_quest_put_original")

// Called by find_stub with r0..r3, r12, lr of the quest-data lookup: ZZF's loose resource for ZZF's ID.
__attribute__((used)) static uint32_t zzf_quest_find(uint32_t *regs) {
    if (regs[1] != ZZF_TEST_QUEST || regs[0] == 0U) {
        return 0U;
    }
    uint32_t i = 0U;
    const uint8_t *res = find_ours((const uint8_t *)(uintptr_t)regs[0], &i);
    if (s_finds < LOG_DIAG) {
        s_finds++;
        forge_log(FORGE_LOG_INFO, "zzf: quests: lookup of quest %u from main+%x: %s", (unsigned)regs[1],
                  (unsigned)(regs[5] - s_text), res != 0 ? "ZZF's quest data" : "not loaded, the game's way");
    }
    if (res == 0) {
        return 0U;
    }
    (void)own_id(res);
    regs[0] = (uint32_t)(uintptr_t)res;
    return 1U;
}

ZZF_ANSWER_STUB(find_stub, "zzf_quest_find", "zzf_quest_find_original")

// Called by run_stub with r0..r3, r12, lr where the quest setup stores the running quest's ID (r3).
__attribute__((used)) static void zzf_quest_run(uint32_t *regs) {
    const uint8_t *accept = (const uint8_t *)(uintptr_t)rd32((const uint8_t *)main_at(ACCEPT_CELL));
    const uint32_t id = accept != 0 ? rd32(accept + ACCEPT_ID) : 0U;
    // The game sets the quest up again for the results, after it has emptied the accepted ID (0x7608): ZZF keeps
    // what the accepted ID said at the last real start.
    if (id != 0U) {
        s_ours = id == ZZF_TEST_QUEST ? 1U : 0U;
    }
    if (regs[3] != ZZF_TEST_TEMPLATE) {
        s_ours = 0U;
    }
    if (s_ours == 0U) {
        return;
    }
    regs[3] = ZZF_TEST_QUEST;
    if (s_runs < LOG_DIAG) {
        s_runs++;
        forge_log(FORGE_LOG_INFO, "zzf: quests: running quest %u -> %u (ZZF's quest accepted)",
                  (unsigned)ZZF_TEST_TEMPLATE, (unsigned)ZZF_TEST_QUEST);
    }
}

ZZF_REGS_STUB(run_stub, "zzf_quest_run", "zzf_quest_run_original")

// Research (S3.3b): the cleared-bit setter 0x523f30(map, ID, set) at its entry, logged for ZZF's quest and its
// template, to see whether and from where a clear of ZZF's quest reaches it.
__attribute__((used)) static void zzf_quest_mark(const uint32_t *regs) {
    if ((regs[1] != ZZF_TEST_QUEST && regs[1] != ZZF_TEST_TEMPLATE) || s_marks >= LOG_DIAG) {
        return;
    }
    s_marks++;
    forge_log(FORGE_LOG_INFO, "zzf: quests: cleared mark %u for quest %u from main+%x (map main-relative %x)",
              (unsigned)regs[2], (unsigned)regs[1], (unsigned)(regs[5] - s_text), (unsigned)(regs[0] - s_text));
}
ZZF_REGS_STUB(mark_stub, "zzf_quest_mark", "zzf_quest_mark_original")

// Called by check_stub with r0..r3, r12, lr of a script check.
__attribute__((used)) static uint32_t zzf_quest_check(uint32_t *regs) {
    if (regs[2] != ZZF_TEST_QUEST) {
        return 0U;
    }
    const uint32_t ours = regs[5] == s_text + UNLOCKED_RET ? 1U : 0U;
    if (s_checks < LOG_DIAG) {
        s_checks++;  // research: who asks about ZZF's quest
        forge_log(FORGE_LOG_INFO, "zzf: quests: check for quest %u from main+%x%s", (unsigned)regs[2],
                  (unsigned)(regs[5] - s_text), ours != 0U ? ": unlocked" : "");
    }
    if (ours == 0U) {
        return 0U;
    }
    *(volatile uint8_t *)(uintptr_t)regs[1] = 1U;
    return 1U;
}

ZZF_ANSWER_STUB(check_stub, "zzf_quest_check", "zzf_quest_check_original")

struct site {
    uint32_t at, w0, w1;
    void (*stub)(void);
    uint32_t *cell;
};

void quest_init(uint32_t text) {
    s_text = text;
    const struct site sites[] = {
        {OPEN_HOOK, OPEN_W0, OPEN_W1, open_stub, &zzf_quest_open_original},
        {GROUP_HOOK, GROUP_W0, GROUP_W1, group_stub, &zzf_quest_group_original},
        {CHECK_HOOK, CHECK_W0, CHECK_W1, check_stub, &zzf_quest_check_original},
        {BUILD_HOOK, BUILD_W0, BUILD_W1, build_stub, &zzf_quest_build_original},
        {PUT_HOOK, PUT_W0, PUT_W1, put_stub, &zzf_quest_put_original},
        {FIND_HOOK, FIND_W0, FIND_W1, find_stub, &zzf_quest_find_original},
        {RUN_HOOK, RUN_W0, RUN_W1, run_stub, &zzf_quest_run_original},
        {MARK_HOOK, MARK_W0, MARK_W1, mark_stub, &zzf_quest_mark_original},
    };
    const uint32_t n = sizeof sites / sizeof sites[0];
    uint32_t ok = 1U;
    // every site checked before any is hooked: a half-hooked spike would send ZZF's clear to GU's quest
    for (uint32_t i = 0U; i < n; i++) {
        const volatile uint32_t *w = (const volatile uint32_t *)main_at(sites[i].at);
        if (w[0] != sites[i].w0 || w[1] != sites[i].w1) {
            forge_log(FORGE_LOG_WARN, "zzf: quests: main+%x is not GU 1.4.0's (%08x %08x)", (unsigned)sites[i].at,
                      (unsigned)w[0], (unsigned)w[1]);
            ok = 0U;
        }
    }
    for (uint32_t i = 0U; ok != 0U && i < n; i++) {
        void *orig = 0;
        (void)forge_hook_create(main_at(sites[i].at), (void *)sites[i].stub, &orig);
        *sites[i].cell = (uint32_t)(uintptr_t)orig;
        ok = orig != 0 ? 1U : 0U;
    }
    forge_log(ok != 0U ? FORGE_LOG_INFO : FORGE_LOG_WARN, "zzf: quests: spike %s (quest %u as GU's %u)",
              ok != 0U ? "ready" : "off", (unsigned)ZZF_TEST_QUEST, (unsigned)ZZF_TEST_TEMPLATE);
}
