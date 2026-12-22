// ZZF's own quests (S3.3, D84; quests/quests.toml): each reads a GU quest's files (its template) under ZZF's own ID,
// with ZZF's title, client and description, and shows on the boards once its `after` quest is cleared. Six hooks:
//   - quest_group's parser at its common exit 0x39bb6c (r4 = the list, every load of it passes there): ZZF's quests are
//     appended after GU's entries the parser's way, as Definitive Edition's quest_group_append (module/quest.c, GPL:
//     new[] 0x37a5ec with the cookie {12, n}, entry ctor 0x37a654, dtor 0x37a684, delete[] 0x37a628).
//   - GU's only nn::fs::OpenFile call (0x82b4d0), two words before it (the path at sp+12): the name of ZZF's
//     quest's files (its arc, questData_, questLink_, text) gets the template's digits written in place (same length),
//     so the game reads GU's own files under ZZF's quest name. Nothing of Capcom's is shipped.
//   - the script check 0x3d7e90 (r1 = &result byte, r2 = quest ID) at its entry: called from "quest unlocked?"
//     0x3b2174 (return address 0x3b219c), which the board filler asks before it shows a quest and whose script has no
//     rule for ZZF's IDs, it answers for ZZF's quests: open when `after` is cleared (0x523da4 on the cleared map
//     [[main+0x1838d88]]+0x42c, as 0x3bb33c). Not in 0x3b2174 itself: its first 0x20 bytes are checked by the Key
//     Quest Markers plugin, and its word at 0x3b2198 is a bl (Forge copies displaced words as they are).
//   - the boards' builder 0x3bab28 (r4 = boards; loaded rQuestData at [+0x24], count [+0x28]; each one's records at
//     +0x6c, count +0x64, 272 B, quest ID at +8, star at +14): ZZF's resource (path ending questData_<ZZF ID>) holds
//     the template's records, so its ID becomes ZZF's before the builder puts quests on the boards by that ID.
//   - the quest-data lookup 0x3ba50c(boards, ID) at its entry: for an ID whose quest arc is loaded it returns the
//     arc's questData, which for ZZF's quest is the template's own (same internal path, ID inside = the template's),
//     so after ZZF's quest was played the boards got the template's ID back and dropped ZZF's. For ZZF's ID it
//     answers ZZF's loose resource (ID already ZZF's).
//   - the quest setup 0x3ade34 where it stores the running quest's ID (0x3adf1c, str r3, [r4, #0xe0], from the
//     questData record +8): the template's ID becomes ZZF's while ZZF's quest is the one accepted ([[main+0x188ae38]]
//     +0xd68, Definitive Edition's notes), so the results scene clears ZZF's quest, not the template.
// The texts: a quest's record holds its text table in 7 languages (rGUIMessage pointers at +0xec, loaded and released
// by the record: parser 0x37539c, destructor 0x37094c). Where ZZF puts its ID in, it also trades the 5 with a loose
// file (not the two Chinese ones) for the same files under ZZF's ID (the open hook reads the template's), and
// quest_text puts ZZF's strings into them as they load. GU's own quest keeps its texts: should the game share one
// record between the two, its texts go back when GU's quest is put on a board or set up.
#include "quest.h"

#include "gear_save.h"
#include "icons.h"

#include <stdint.h>

#include "forge_api.h"
#include "hook_stub.h"

#if ZZF_QUEST_N > 0U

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
#define QD_ICONS 0xe0U  // 5 bytes: the board's monster icons (0x6135fc)
#define CLEARED_FN 0x523da4U
#define SAVE_CELL 0x1838d88U
#define CLEARED_MAP 0x42cU
#define FIND_HOOK 0x3ba50cU
#define FIND_W0 0xe92d48f0U  // push {r4-r7, r11, lr}
#define FIND_W1 0xe1a04001U  // mov r4, r1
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
#define NONE 0xffffffffU
#define REC_TEXTS 0xecU  // a record's text tables: eng, fre, ger, ita, spa, chT, chS
#define LANGS 5U  // the ones with loose text files; a Chinese game keeps the template's texts
#define RES_MGR 0x1839450U  // [[cell]] = the resource manager; its load (type, path, 1): vtable +0x30 (0x23245c)
#define MGR_LOAD_SLOT 12U
#define TYPE_FN 0x7aef68U        // resource type by ID, as the record's parser asks it (0x232448)
#define TYPE_TEXT 0x242bb29aU    // rGUIMessage
#define RES_RELEASE 0x887660U    // as the record's destructor
#define MSG_COUNT 0x88U          // rGUIMessage: strings, their table (items.c)
#define MSG_STRINGS 0x98U
#define QUEST_STRINGS 7U         // title, client, description, other monsters, objective, failure, subquest
#define OWN_STRINGS 3U           // ZZF's: the first three
#define PATH_ROOM 80U
#define LOG_PATHS 64U
#define LOG_LISTS 4U
#define LOG_DIAG 32U

typedef void *(*NewFn)(uint32_t size, uint32_t align);
typedef void (*EntryFn)(uint8_t *entry);
typedef uint32_t (*ClearedFn)(const uint8_t *map, uint32_t id);
typedef void *(*TypeFn)(uint32_t id);
typedef uint8_t *(*LoadFn)(void *mgr, void *type, const char *path, uint32_t mode);
typedef void (*ReleaseFn)(uint8_t *res);

uint32_t zzf_quest_open_original;   // NOLINT(misc-use-internal-linkage)
uint32_t zzf_quest_group_original;  // NOLINT(misc-use-internal-linkage)
uint32_t zzf_quest_check_original;  // NOLINT(misc-use-internal-linkage)
uint32_t zzf_quest_build_original;  // NOLINT(misc-use-internal-linkage)
uint32_t zzf_quest_find_original;   // NOLINT(misc-use-internal-linkage)
uint32_t zzf_quest_run_original;    // NOLINT(misc-use-internal-linkage)

static uint32_t s_text;
static uint32_t s_opens;
static uint32_t s_lists;
static uint32_t s_checks;
static uint32_t s_builds;
static uint32_t s_texts;
static uint32_t s_named;
static uint32_t s_on;  // every hook is in
static uint32_t s_no_text;  // bit per language whose load failed: not tried again (it keeps the template's text)
static uint32_t s_runs;
static uint32_t s_run;  // 1 + the ZZF quest set up now (its start and its results), 0: none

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

// ZZF's quest (its place in the list) with this ID, else NONE
static uint32_t quest_of(uint32_t id) {
    for (uint32_t k = 0U; k < ZZF_QUEST_N; k++) {
        if (QUEST_ID[k] == id) {
            return k;
        }
    }
    return NONE;
}

static uint32_t is_template(uint32_t id) {
    for (uint32_t k = 0U; k < ZZF_QUEST_N; k++) {
        if (QUEST_TEMPLATE[k] == id) {
            return 1U;
        }
    }
    return 0U;
}

// The quest ID in a quest file's path (7 digits after the 'q' or '_' of its name, "questData_0000199_spa"): where
// its digits start, or 0. *id gets the ID.
static char *path_id(char *path, uint32_t *id) {
    char *name = path;
    uint32_t n = 0U;
    for (; n < PATH_SCAN && path[n] != '\0'; n++) {
        if (path[n] == '/' || path[n] == '\\') {
            name = path + n + 1U;
        }
    }
    if (n == PATH_SCAN || name[0] != 'q') {
        return 0;  // not a quest file (all of GU's start with "q": quest arcs, questData_, questLink_)
    }
    for (char *p = name + 1; p + ID_DIGITS <= path + n; p++) {
        uint32_t v = 0U;
        uint32_t k = p[-1] == 'q' || p[-1] == '_' ? 0U : ID_DIGITS + 1U;
        for (; k < ID_DIGITS && p[k] >= '0' && p[k] <= '9'; k++) {
            v = (v * 10U) + (uint32_t)(p[k] - '0');
        }
        if (k == ID_DIGITS) {
            *id = v;
            return p;
        }
    }
    return 0;
}

// Called by open_stub with the path GU is about to open: a file of ZZF's quest (q0000199.arc, questData_0000199.ext,
// questData_0000199_eng.gmd, questLink_0000199.qdl ...) becomes its template's.
__attribute__((used)) static void zzf_quest_open(char *path) {
    uint32_t id = 0U;
    char *at = path_id(path, &id);
    const uint32_t k = at != 0 ? quest_of(id) : NONE;
    if (k == NONE) {
        return;
    }
    digits(at, QUEST_TEMPLATE[k]);
    if (s_opens < LOG_PATHS) {
        s_opens++;
        forge_log(FORGE_LOG_INFO, "zzf: quests: open %s for quest %u", path, (unsigned)id);
    }
}

ZZF_MID_STUB(open_stub, "add r0, sp, #100\n", "zzf_quest_open", "zzf_quest_open_original")

// A warning for each `after` quest that the quest list (n entries) does not hold: a mistake in quests.toml.
static void check_after(const uint8_t *list, uint32_t n) {
    for (uint32_t k = 0U; k < ZZF_QUEST_N; k++) {
        uint32_t i = 0U;
        while (i < n && rd32(list + (QG_ENTRY * i) + 4U) != QUEST_AFTER[k]) {
            i++;
        }
        if (QUEST_AFTER[k] != 0U && i == n) {
            forge_log(FORGE_LOG_WARN, "zzf: quests: quest %u waits for %u, which is not in the quest list",
                      (unsigned)QUEST_ID[k], (unsigned)QUEST_AFTER[k]);
        }
    }
}

// Called by group_stub with quest_group (r4) once its parser has loaded GU's entries.
__attribute__((used)) static void zzf_quest_group(uint8_t *grp) {
    const uint32_t n = rd32(grp + QG_COUNT);
    uint8_t *e = (uint8_t *)(uintptr_t)rd32(grp + QG_ENTRIES);
    if (n == GU_QUESTS + ZZF_QUEST_N && e != 0 && rd32(e + (QG_ENTRY * GU_QUESTS) + 4U) == QUEST_ID[0]) {
        gear_quests_in(1U);
        return;  // ZZF's quests already in (a list that was kept)
    }
    if (n == 0U || e == 0) {
        return;
    }
    if (n != GU_QUESTS) {  // ZZF's quest bits are kept by this index (gear_save.c): never append elsewhere
        if (s_lists++ < LOG_LISTS) {
            forge_log(FORGE_LOG_WARN, "zzf: quests: quest list of %u entries, not GU's %u: ZZF's quests not added",
                      (unsigned)n, (unsigned)GU_QUESTS);
        }
        return;
    }
    const uint32_t total = n + ZZF_QUEST_N;
    uint8_t *blk = ((NewFn)main_at(QG_NEW))((QG_ENTRY * total) + 8U, 16U);
    if (blk == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: quests: quest list: no memory, ZZF's quests not added");
        return;
    }
    wr32(blk, QG_ENTRY);
    wr32(blk + 4, total);
    uint8_t *ne = blk + 8;
    for (uint32_t i = 0U; i < total; i++) {
        uint8_t *p = ne + (QG_ENTRY * i);
        ((EntryFn)main_at(QG_CTOR))(p);
        if (i < n) {
            const uint8_t *o = e + (QG_ENTRY * i);
            wr32(p + 4, rd32(o + 4));
            p[8] = o[8];
            p[9] = o[9];
            p[10] = o[10];
        } else {
            const uint32_t id = QUEST_ID[i - n];
            wr32(p + 4, id);
            p[8] = 0U;   // group: a regular quest
            p[9] = 0U;
            // the name colour row, as DE's qg_colour: 0 for village 1..6-star and hub low rank, 1 above
            p[10] = (id < 700U || (id >= 10000U && id < 11000U)) ? 0U : 1U;
        }
    }
    for (uint32_t i = n; i-- > 0U;) {
        ((EntryFn)main_at(QG_DTOR))(e + (QG_ENTRY * i));
    }
    ((EntryFn)main_at(QG_DELETE))(e - 8);
    wr32(grp + QG_ENTRIES, (uint32_t)(uintptr_t)ne);
    wr32(grp + QG_COUNT, total);
    gear_quests_in(1U);  // ZZF's quest bits are its from now on (gear_save.c)
    if (s_lists >= LOG_LISTS) {
        return;
    }
    s_lists++;
    check_after(ne, total);
    forge_log(FORGE_LOG_INFO, "zzf: quests: quest list %u entries + %u of ZZF's", (unsigned)n, ZZF_QUEST_N);
}

ZZF_MID_STUB(group_stub, "mov r0, r4\n", "zzf_quest_group", "zzf_quest_group_original")

// ---- the quests' texts ----

// The text tables of a quest's record become those of quest `want` (ZZF's quest, or its template).
// shortcut: loads all 5 languages, one is shown: with dozens of ZZF quests, trade only the game's language
static void own_text(uint8_t *rec, uint32_t want) {
    uint32_t traded = 0U;
    const uint32_t skip = quest_of(want) != NONE ? s_no_text : 0U;  // GU's own texts always go back
    for (uint32_t i = 0U; i < LANGS; i++) {
        uint8_t *slot = rec + REC_TEXTS + (4U * i);
        uint8_t *msg = (uint8_t *)(uintptr_t)rd32(slot);
        uint32_t id = 0U;
        if (((skip >> i) & 1U) != 0U || msg == 0 || path_id((char *)(msg + RES_PATH), &id) == 0 || id == want) {
            continue;  // failed before, none, or done
        }
        char path[PATH_ROOM];
        uint32_t n = 0U;
        for (; n < PATH_ROOM - 1U && msg[RES_PATH + n] != 0U; n++) {
            path[n] = (char)msg[RES_PATH + n];
        }
        path[n] = '\0';
        char *at = path_id(path, &id);
        if (at == 0) {
            continue;
        }
        digits(at, want);
        void *mgr = (void *)(uintptr_t)rd32((const uint8_t *)(uintptr_t)rd32((const uint8_t *)main_at(RES_MGR)));
        const LoadFn load = (LoadFn)(uintptr_t)rd32((const uint8_t *)(uintptr_t)rd32(mgr) + (4U * MGR_LOAD_SLOT));
        const uint8_t *own = load(mgr, ((TypeFn)main_at(TYPE_FN))(TYPE_TEXT), path, 1U);
        if (own == 0) {
            s_no_text |= 1U << i;
            forge_log(FORGE_LOG_WARN, "zzf: quests: %s did not load: the game's text stays", path);
            continue;
        }
        wr32(slot, (uint32_t)(uintptr_t)own);
        ((ReleaseFn)main_at(RES_RELEASE))(msg);
        traded++;
    }
    if (traded != 0U && s_texts < LOG_DIAG) {
        s_texts++;
        forge_log(FORGE_LOG_INFO, "zzf: quests: %u text table(s) of quest %u in", (unsigned)traded, (unsigned)want);
    }
}

void quest_text(uint8_t *msg, uint32_t es) {
    uint32_t id = 0U;
    const uint32_t k = s_on != 0U && path_id((char *)(msg + RES_PATH), &id) != 0 ? quest_of(id) : NONE;
    uint8_t *strings = (uint8_t *)(uintptr_t)rd32(msg + MSG_STRINGS);
    if (k == NONE || strings == 0 || rd32(msg + MSG_COUNT) != QUEST_STRINGS) {
        return;
    }
    for (uint32_t i = 0U; i < OWN_STRINGS; i++) {  // the game frees the table and its own text block, never a string
        wr32(strings + (4U * i), (uint32_t)(uintptr_t)(QUEST_TEXT + QUEST_TEXT_AT[k][(es * OWN_STRINGS) + i]));
    }
    if (s_named < LOG_DIAG) {
        s_named++;
        forge_log(FORGE_LOG_INFO, "zzf: quests: %s is now \"%s\"", (const char *)(msg + RES_PATH),
                  QUEST_TEXT + QUEST_TEXT_AT[k][es * OWN_STRINGS]);
    }
}

// ---- the boards ----

// The first record of a quest data resource once loaded, with the quest ID of its path; else 0
static uint8_t *record_of(uint8_t *res, uint32_t *id) {
    if (res == 0 || (rd32(res + RES_FLAGS) & 1U) == 0U || rd32(res + QD_COUNT) == 0U ||
        path_id((char *)(res + RES_PATH), id) == 0) {
        return 0;
    }
    return (uint8_t *)(uintptr_t)rd32(res + QD_RECORDS);
}

// ZZF's ID, icon and texts into its quest data's record (it holds the template's)
static void own_record(uint8_t *rec, uint32_t id) {
    const uint32_t icon = QUEST_ICON[quest_of(id)];
    if (icon != 0U && icons_ready() != 0U && rec[QD_ICONS] != icon) {
        forge_log(FORGE_LOG_INFO, "zzf: quests: quest %u's icon byte %u -> %u", (unsigned)id, (unsigned)rec[QD_ICONS],
                  (unsigned)icon);
        rec[QD_ICONS] = (uint8_t)icon;
    }
    wr32(rec + QD_ID, id);
    own_text(rec, id);
}

// Called by build_stub with the boards before the builder puts the loaded quests on them.
__attribute__((used)) static void zzf_quest_build(const uint8_t *boards) {
    const uint32_t n = rd32(boards + BOARD_COUNT);
    const uint8_t *list = (const uint8_t *)(uintptr_t)rd32(boards + BOARD_QUESTS);
    uint32_t in = 0U;
    for (uint32_t i = 0U; list != 0 && i < n; i++) {
        uint32_t id = 0U;
        uint8_t *rec = record_of((uint8_t *)(uintptr_t)rd32(list + (4U * i)), &id);
        if (rec == 0) {
            continue;
        }
        if (quest_of(id) != NONE) {
            own_record(rec, id);
            in++;
        } else if (is_template(id) != 0U) {
            own_text(rec, id);  // GU's own quest, should its record be the one a ZZF quest ran on
        }
    }
    if (s_builds < LOG_DIAG) {
        s_builds++;
        forge_log(FORGE_LOG_INFO, "zzf: quests: boards: %u of ZZF's %u among %u quests loaded", (unsigned)in,
                  ZZF_QUEST_N, (unsigned)n);
    }
}

ZZF_MID_STUB(build_stub, "mov r0, r4\n", "zzf_quest_build", "zzf_quest_build_original")

// the character being played (its save slot in memory), or 0
static const uint8_t *character(void) {
    const uint8_t *cell = (const uint8_t *)(uintptr_t)rd32((const uint8_t *)main_at(SAVE_CELL));
    return cell != 0 ? (const uint8_t *)(uintptr_t)rd32(cell) : 0;
}

// 1 when GU's (or ZZF's) quest is cleared in the character being played (0x523da4; an ID in no list reads the bit of
// entry 0, a dummy: zzf_quest_group warns about one)
static uint32_t cleared(uint32_t id) {
    const uint8_t *save = character();
    return save != 0 && ((ClearedFn)main_at(CLEARED_FN))(save + CLEARED_MAP, id) != 0U ? 1U : 0U;
}

uint32_t quest_done(uint32_t id) {
    const uint32_t k = quest_of(id);
    const uint8_t *save = character();
    const uint32_t bit = GU_QUESTS + k;  // its place in the quest list, as 0x523e24 reads it
    return s_on != 0U && k != NONE && save != 0 ? ((uint32_t)save[CLEARED_MAP + (bit / 8U)] >> (bit % 8U)) & 1U : 0U;
}

// Called by find_stub with r0..r3, r12, lr of the quest-data lookup: ZZF's loose resource for ZZF's ID.
// shortcut: walks the loaded list (491) at each lookup, about 30 per board screen; keep the last hit when ZZF has many
__attribute__((used)) static uint32_t zzf_quest_find(uint32_t *regs) {
    const uint8_t *boards = (const uint8_t *)(uintptr_t)regs[0];
    if (boards == 0 || quest_of(regs[1]) == NONE) {
        return 0U;
    }
    const uint32_t n = rd32(boards + BOARD_COUNT);
    const uint8_t *list = (const uint8_t *)(uintptr_t)rd32(boards + BOARD_QUESTS);
    for (uint32_t i = 0U; list != 0 && i < n; i++) {
        uint32_t id = 0U;
        const uint32_t res = rd32(list + (4U * i));
        uint8_t *rec = record_of((uint8_t *)(uintptr_t)res, &id);
        if (rec != 0 && id == regs[1]) {
            own_record(rec, id);
            regs[0] = res;
            return 1U;
        }
    }
    return 0U;  // not loaded: the game's way
}

ZZF_ANSWER_STUB(find_stub, "zzf_quest_find", "zzf_quest_find_original")

// Called by run_stub with r0..r3, r12, lr where the quest setup stores the running quest's ID (r3; r1 = its record).
__attribute__((used)) static void zzf_quest_run(uint32_t *regs) {
    const uint8_t *accept = (const uint8_t *)(uintptr_t)rd32((const uint8_t *)main_at(ACCEPT_CELL));
    const uint32_t id = accept != 0 ? rd32(accept + ACCEPT_ID) : 0U;
    // The game sets the quest up again for the results, after it has emptied the accepted ID (0x7608): ZZF keeps
    // what the accepted ID said at the last real start.
    if (id != 0U) {
        const uint32_t k = quest_of(id);
        s_run = k != NONE ? k + 1U : 0U;
    }
    if (s_run != 0U && regs[3] != QUEST_TEMPLATE[s_run - 1U]) {
        s_run = 0U;
    }
    const uint32_t was = regs[3];
    if (s_run != 0U) {
        regs[3] = QUEST_ID[s_run - 1U];
    } else if (is_template(was) == 0U) {
        return;
    }
    if (regs[1] != 0U) {
        own_text((uint8_t *)(uintptr_t)regs[1], regs[3]);
    }
    if (s_run != 0U && s_runs < LOG_DIAG) {
        s_runs++;
        forge_log(FORGE_LOG_INFO, "zzf: quests: running quest %u -> %u", (unsigned)was, (unsigned)regs[3]);
    }
}

ZZF_REGS_STUB(run_stub, "zzf_quest_run", "zzf_quest_run_original")

// Called by check_stub with r0..r3, r12, lr of a script check.
__attribute__((used)) static uint32_t zzf_quest_check(uint32_t *regs) {
    const uint32_t k = regs[5] == s_text + UNLOCKED_RET ? quest_of(regs[2]) : NONE;
    if (k == NONE) {
        return 0U;
    }
    const uint32_t open = QUEST_AFTER[k] == 0U || cleared(QUEST_AFTER[k]) != 0U ? 1U : 0U;
    *(uint8_t *)(uintptr_t)regs[1] = (uint8_t)open;
    if (s_checks < LOG_DIAG) {
        s_checks++;
        forge_log(FORGE_LOG_INFO, "zzf: quests: quest %u %s (after %u)", (unsigned)regs[2],
                  open != 0U ? "open" : "locked", (unsigned)QUEST_AFTER[k]);
    }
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
        {FIND_HOOK, FIND_W0, FIND_W1, find_stub, &zzf_quest_find_original},
        {RUN_HOOK, RUN_W0, RUN_W1, run_stub, &zzf_quest_run_original},
    };
    const uint32_t n = sizeof sites / sizeof sites[0];
    uint32_t ok = 1U;
    // every site checked before any is hooked: a half-hooked set would send ZZF's clear to GU's quest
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
    s_on = ok;
    forge_log(ok != 0U ? FORGE_LOG_INFO : FORGE_LOG_WARN, "zzf: quests: %u of ZZF's %s", ZZF_QUEST_N,
              ok != 0U ? "ready" : "off");
}

#else

void quest_init(uint32_t text) {
    (void)text;
}

void quest_text(uint8_t *msg, uint32_t es) {
    (void)msg;
    (void)es;
}

uint32_t quest_done(uint32_t id) {
    (void)id;
    return 0U;
}

#endif
