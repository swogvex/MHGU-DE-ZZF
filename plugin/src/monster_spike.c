// Bench only (D59-style spike, never in a release; ID 0x59 is a bench-only test ID, as item 4000): S1.4 step B's test monster. Registry index 137, ID 0x59 (em089),
// is a copy of the Bulldrome (registry.c clones its table entries) and takes the Bulldrome's place in every quest:
// the spawn prep (0x68a70), the arc request (0x15334c, which then loads romfs arc/enemy/em089_00.arc: a copy of
// em030_00.arc the bench makes from the owner's own game files, never in a repo) and the factory (0x4ebcc,
// registry.c) swap its ID. Code that would index past GU's 137 entries sees the Bulldrome instead, so the hunt counts
// as a Bulldrome's (in the bench character's save) and nothing is written past an array:
//   - 0x3a75c8 (quest-end tally into a 137-entry array, no bound) and 0x3a3930 (reads it): ID r1 -> the Bulldrome's;
//   - 0x526f48 (the save's size record by ID, no bound): ID r1 -> the Bulldrome's;
//   - 0x69c258 (per-index record of a 137-entry resource; null past it crashes at 0x69c1cc): index r1 -> 26.
// All after DE 6.0.1's module/main.c and notes/registry.md (GPL-3.0-or-later). Em number 89 is past GU's sound table
// (bound 88), so the test monster makes no sound of its own.
// The bench's melee damage x10 (owner's request, to finish the test hunt with starting gear): at 0x1774f8, where the
// melee hit handler adds raw (s16) and element (s20) (DE wystone.c), both are multiplied first.
#include "monster_spike.h"

#include "forge_api.h"
#include "hook_stub.h"
#include "files.h"
#include "registry.h"

#define DAMAGE_X "#10.0"

typedef struct {
    uint32_t fn;
    uint32_t w0;
    uint32_t w1;
} Site;

#define SITES 7U
static const Site SITE[SITES] = {
    {0x68a70U, 0xe92d48f0U, 0xe24dd008U},   // spawn prep (quest, id)
    {0x15334cU, 0xe92d4800U, 0xe24dd008U},  // arc request (mgr, id)
    {0x3a75c8U, 0xe92d4ff0U, 0xe24dd064U},  // quest-end tally (obj, id, ..)
    {0x3a3930U, 0xe92d4010U, 0xe1a04000U},  // hunted? (obj, id)
    {0x526f48U, 0xe92d4830U, 0xe1a05000U},  // size record (save, id, k)
    {0x69c258U, 0xe92d4010U, 0xe1a02000U},  // per-index record (res, index)
    {0x1774f8U, 0xee3a0a08U, 0xeeb72a00U},  // melee: vadd s0, s20, s16
};

static uint32_t s_text;
static uint32_t s_manifest[REG_MANIFEST_IDS];  // the donor's, each game file ID behind a new ZZF one (files.c)
static uint32_t s_live;  // every hook in: only then does the test monster take the Bulldrome's place
// Forge's trampolines; read by the stubs' asm
void *zzf_spike_cell[SITES];  // NOLINT(misc-use-internal-linkage)

#define LOG_MAX 40U  // log lines per run: the bench's proof of where the test monster went
static uint32_t s_logged;

static void note(const char *what, uint32_t from, uint32_t to, uint32_t lr) {
    if (s_logged < LOG_MAX) {
        s_logged++;
        forge_log(FORGE_LOG_INFO, "zzf: monster spike: %s %x -> %x (lr main+%x)", what, (unsigned)from, (unsigned)to,
                  (unsigned)(lr - s_text));
    }
}

uint32_t monster_spike_swap(uint32_t id) {
    return s_live != 0U && (id & 0xffffU) == SPIKE_DONOR_ID ? (id & 0xffff0000U) | SPIKE_ID : id;
}

void monster_spike_note(const char *what, uint32_t from, uint32_t to, uint32_t lr) {
    if (from != to) {
        note(what, from, to, lr);
    }
}

static uint32_t to_donor(uint32_t id) {
    return (id & 0xffffU) == SPIKE_ID ? (id & 0xffff0000U) | SPIKE_DONOR_ID : id;
}

// regs[5] = lr (ZZF_REGS_STUB)
__attribute__((used)) static void zzf_spike_prep(uint32_t *regs) {
    const uint32_t id = regs[1];
    regs[1] = monster_spike_swap(id);
    monster_spike_note("spawn prep", id, regs[1], regs[5]);
}

__attribute__((used)) static void zzf_spike_arc(uint32_t *regs) {
    const uint32_t id = regs[1];
    regs[1] = monster_spike_swap(id);
    monster_spike_note("arc request", id, regs[1], regs[5]);
}

__attribute__((used)) static void zzf_spike_tally(uint32_t *regs) {
    const uint32_t id = regs[1];
    regs[1] = to_donor(id);
    monster_spike_note("quest-end tally", id, regs[1], regs[5]);
}

__attribute__((used)) static void zzf_spike_donor_r1(uint32_t *regs) {
    const uint32_t id = regs[1];
    regs[1] = to_donor(id);
    monster_spike_note("hunted / size read", id, regs[1], regs[5]);
}

__attribute__((used)) static void zzf_spike_record(uint32_t *regs) {
    if (regs[1] >= REG_GU_N) {
        note("record index", regs[1], SPIKE_DONOR_INDEX, regs[5]);
        regs[1] = SPIKE_DONOR_INDEX;
    }
}

ZZF_REGS_STUB(prep_stub, "zzf_spike_prep", "zzf_spike_cell + 0")
ZZF_REGS_STUB(arc_stub, "zzf_spike_arc", "zzf_spike_cell + 4")
ZZF_REGS_STUB(tally_stub, "zzf_spike_tally", "zzf_spike_cell + 8")
ZZF_REGS_STUB(hunted_stub, "zzf_spike_donor_r1", "zzf_spike_cell + 12")
ZZF_REGS_STUB(size_stub, "zzf_spike_donor_r1", "zzf_spike_cell + 16")
ZZF_REGS_STUB(record_stub, "zzf_spike_record", "zzf_spike_cell + 20")

// mid-function: s0 is written by the displaced vadd, so it holds the factor; r0 carries the trampoline
__attribute__((naked)) static void damage_stub(void) {
    __asm__ volatile("vmov.f32 s0, " DAMAGE_X "\n"
                     "vmul.f32 s16, s16, s0\n"
                     "vmul.f32 s20, s20, s0\n"
                     "sub sp, sp, #4\n"
                     "push {r0}\n"
                     "ldr r0, 2f\n"
                     "1: add r0, pc, r0\n"
                     "ldr r0, [r0]\n"
                     "str r0, [sp, #4]\n"
                     "pop {r0, pc}\n"
                     "2: .word zzf_spike_cell + 24 - (1b + 8)\n");
}

static uint32_t hook(uint32_t k, void *stub) {
    zzf_spike_cell[k] = 0;
    (void)forge_hook_create((void *)(uintptr_t)(s_text + SITE[k].fn), stub, &zzf_spike_cell[k]);
    return zzf_spike_cell[k] != 0 ? 1U : 0U;
}

void monster_spike_init(uint32_t text) {
    s_text = text;
    for (uint32_t k = 0U; k < SITES; k++) {
        const volatile uint32_t *p = (const volatile uint32_t *)(uintptr_t)(text + SITE[k].fn);
        if (p[0] != SITE[k].w0 || p[1] != SITE[k].w1) {
            forge_log(FORGE_LOG_WARN, "zzf: monster spike: main+%x is not GU 1.4.0's: no test monster",
                      (unsigned)SITE[k].fn);
            return;
        }
    }
    // one call per hook (a table of function pointers would need data relocations); the guards first: without all
    // of them the test monster never takes the Bulldrome's place
    const uint32_t guards = hook(2U, (void *)tally_stub) + hook(3U, (void *)hunted_stub) +
                            hook(4U, (void *)size_stub) + hook(5U, (void *)record_stub);
    if (guards != 4U) {
        forge_log(FORGE_LOG_WARN, "zzf: monster spike: %u of 4 guards hooked: no test monster", (unsigned)guards);
        return;
    }
    const uint32_t hooked = guards + hook(6U, (void *)damage_stub) + hook(0U, (void *)prep_stub) +
                            hook(1U, (void *)arc_stub);
    s_live = hooked == SITES ? 1U : 0U;
    if (s_live != 0U) {
        registry_enable_spike();  // index 137 is looked up only once its unbounded users are guarded
    }
    // S1.4 step C: the test monster's files by new IDs (bench-only test block), each the donor's same file
    if (s_live != 0U) {
        const uint32_t *donor = registry_manifest(SPIKE_DONOR_INDEX);
        uint32_t moved = 0U;
        files_init(text, SPIKE_FILE_BASE);
        for (uint32_t k = 0U; k < REG_MANIFEST_IDS; k++) {
            uint32_t hash = 0U;
            uint32_t type = 0U;
            const uint32_t id = files_gu(donor[k], &hash, &type) != 0U ? files_add(hash, type) : 0U;
            s_manifest[k] = id != 0U ? id : donor[k];
            moved += id != 0U ? 1U : 0U;
        }
        if (files_hook() != 0U) {
            registry_set_manifest(REG_GU_N, s_manifest);
        } else {
            moved = 0U;
        }
        forge_log(FORGE_LOG_INFO, "zzf: monster spike: %u of %u files of the test monster by ZZF file IDs",
                  (unsigned)moved, REG_MANIFEST_IDS);
    }
    forge_log(s_live != 0U ? FORGE_LOG_INFO : FORGE_LOG_WARN,
              "zzf: monster spike (bench only): test monster %x (em%03u) for the Bulldrome %s, melee damage x10, "
              "%u of %u hooks",
              SPIKE_ID, SPIKE_EM, s_live != 0U ? "on" : "off", (unsigned)hooked, SITES);
}
