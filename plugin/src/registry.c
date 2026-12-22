// ZZF's monster registry: the game's per-monster tables, indexed by registry index (0..136 in GU), are read from
// ZZF's copies, which have room for indexes up to 255 (D74: 137..255 are ZZF's). Step A of S1.4: the copies hold
// GU's 137 entries only, so the game must play exactly as before.
//
// Ported from Definitive Edition 6.0.1 (GPL-3.0-or-later, github.com/Scrimas/MHGU-Definitive-Edition): the tables and
// their users are module/build.py's REG_TABLES, LIT_PATCHES and WORD_PATCHES and module/main.c's redirects (DE
// notes/registry.md). DE patches main with IPS; ZZF does it at start instead:
//   - id -> index (0x50b64, 53 callers) and index -> id (0x50bdc, 14) are replaced whole by C searches over ZZF's
//     pair table, so no hot path runs in MHGU Recomp's interpreter. Three small readers are replaced whole too: the
//     CRO name (0x4ed10, its table read at 0x4ed28), the attribute bits (0x6b3fc, read at 0x6b410) and the UI icon
//     (0x560ca4). Each hook sits on a real entry (a function with `bl` callers), never on a branch target.
//   - The other users of a table take it from a pc-relative literal: each such function gets a pass-through hook
//     inside it (it then runs in the interpreter, which reads the literal ZZF writes; hook_stub.h) and its literal is
//     pointed at ZZF's copy: the factory's DTI (0x4ebcc), three CRO users (0x4ed48, 0x4ed9c, 0x4edec) and the u16
//     table's user (0xaca40). All are called when a monster loads, not every frame.
//   - The file manifests and the map icon classes are reached through data words (0x1839618, 0x183fff0), which are
//     written to point at ZZF's copies.
// Each copy keeps GU's word before its table, so a read at index -1 (an unknown ID, no bound in GU) gets what GU's did.
// All words are checked first; on any mismatch nothing is changed and the game's own tables stay in use.
#include "registry.h"

#include "forge_api.h"
#include "hook_stub.h"
#ifdef ZZF_MONSTER_SPIKE
#include "monster_spike.h"
#endif

#define GU_N REG_GU_N
#define REG_MAX 256U  // indexes 0..255: the index is a byte in the game's data (DE notes/registry.md)
#define EM_MAX 256U   // em numbers 0..255
#define NOT_FOUND 0xffffffffU
#define NO_ID 0xffffU
#define SPECIAL_ID 0x1063U  // the ID 0x4ed10 and 0x6b3fc answer without the registry
#define SPECIAL_FLAGS 0x400c2080U

// GU's tables (DE build.py REG_TABLES)
#define GU_PAIRS 0x1597ea4U    // {id, index} x 137
#define GU_DTI 0x1731e2cU      // class DTI per index
#define GU_CRO 0x1732050U      // "roEmNNN.cro" name per index
#define GU_FILES 0x1732a68U    // file manifest per index (0xCC bytes: 51 file IDs)
#define GU_FLAGS 0x159f4dcU    // attribute bits per index
#define GU_ICON 0x162e7f8U     // UI icon / name index per index
#define GU_U16 0x159fb3aU      // u16 per index, read at [index + 1]: 138 entries
#define GU_MAPICON 0x1635354U  // map icon size class per em number: 89 entries
#define GU_EMS 89U
#define GOT_FILES 0x1839618U     // data word -> GU_FILES (about 40 readers)
#define WORD_MAPICON 0x183fff0U  // data word -> GU_MAPICON (cUIOQuestMapIcon 0x61a994)
#define CRO_SPECIAL_LIT 0x4ed40U  // 0x4ed10's name for SPECIAL_ID: pc-relative from 0x4ed20
#define CRO_SPECIAL_GU 0x0150204eU
#define CRO_SPECIAL_PC 0x4ed28U

typedef struct {
    uint32_t fn;  // function start
    uint32_t w0;  // its first two words in GU 1.4.0
    uint32_t w1;
} Fn;

// whole replacements
#define REPLACED 5U
static const Fn REPLACE[REPLACED] = {
    {0x50b64U, 0xe92d4800U, 0xe59f2060U},   // id_to_index
    {0x50bdcU, 0xe92d4800U, 0xe59f1068U},   // index_to_id
    {0x4ed10U, 0xe3011063U, 0xe1500001U},   // cro_of
    {0x6b3fcU, 0xe3010063U, 0xe1510000U},   // flags_of
    {0x560ca4U, 0xe92d4800U, 0xe1a00001U},  // icon_of
};

// pass-through functions and the literal each takes a table from
typedef struct {
    Fn fn;            // the pass-through's site: inside the function (see hook_stub.h), with GU's two words there
    uint32_t lit;     // literal word
    uint32_t gu_lit;  // its GU value
    uint32_t use;     // the `add rN, pc, rM` that uses it (pc = use + 8)
} Lit;
#define LITS 5U
static const Lit LIT[LITS] = {
    {{0x4ebd0U, 0xe24dd010U, 0xe1a09003U}, 0x4ece8U, 0x016e3228U, 0x4ebfcU},  // DTI (factory 0x4ebcc)
    {{0x4ed4cU, 0xe3011063U, 0xe1500001U}, 0x4ed94U, 0x016e32dcU, 0x4ed6cU},  // CRO (0x4ed48)
    {{0x4eda0U, 0xe3011063U, 0xe1500001U}, 0x4ede4U, 0x016e3288U, 0x4edc0U},  // CRO (0x4ed9c)
    {{0x4edf0U, 0xe3011063U, 0xe1500001U}, 0x4ee38U, 0x016e3238U, 0x4ee10U},  // CRO (0x4edec)
    {{0xaca44U, 0xe24dd010U, 0xe1a04000U}, 0xacba8U, 0x014f2ffaU, 0xacb38U},  // u16 (0xaca40)
};

static uint32_t s_text;
static uint32_t s_count;  // registry entries: GU's, then ZZF's
static uint32_t s_pairs[REG_MAX * 2U];
// [0] = GU's word before the table, then the entries
static uint32_t s_dti[1U + REG_MAX];
static uint32_t s_cro[1U + REG_MAX];
static uint32_t s_files[1U + REG_MAX];
static uint32_t s_flags[REG_MAX];
static uint32_t s_icon[1U + REG_MAX];
static uint16_t s_u16[REG_MAX + 1U];
static uint32_t s_mapicon[EM_MAX];
// Forge's trampolines of the pass-through hooks; read by the stubs' asm
void *zzf_reg_pass[LITS];  // NOLINT(misc-use-internal-linkage)

#ifdef ZZF_MONSTER_SPIKE
// bench: the factory (id r0) makes the test monster in the Bulldrome's place (monster_spike.c)
__attribute__((used)) static void zzf_reg_factory(uint32_t *regs) {
    const uint32_t id = regs[0];
    regs[0] = monster_spike_swap(id);
    monster_spike_note("factory", id, regs[0], regs[5]);
}
ZZF_REGS_STUB(pass0, "zzf_reg_factory", "zzf_reg_pass + 0")
#else
ZZF_PASS_STUB(pass0, "zzf_reg_pass + 0")
#endif
ZZF_PASS_STUB(pass1, "zzf_reg_pass + 4")
ZZF_PASS_STUB(pass2, "zzf_reg_pass + 8")
ZZF_PASS_STUB(pass3, "zzf_reg_pass + 12")
ZZF_PASS_STUB(pass4, "zzf_reg_pass + 16")

static uint32_t s_seen;  // bit k: REPLACE[k] has answered once (logged: step A's proof that each hook fires)

static void seen(uint32_t k) {
    if ((s_seen & (1U << k)) == 0U) {
        s_seen |= 1U << k;
        forge_log(FORGE_LOG_INFO, "zzf: registry: main+%x answered by ZZF", (unsigned)REPLACE[k].fn);
    }
}

static volatile uint32_t *at(uint32_t offset) {
    return (volatile uint32_t *)(uintptr_t)(s_text + offset);
}

// 0x50b64(id): the index of `id`, or -1 (GU compares the whole word)
static uint32_t id_to_index(uint32_t id) {
    seen(0U);
    for (uint32_t k = 0U; k < s_count; k++) {
        if (s_pairs[2U * k] == id) {
            return s_pairs[(2U * k) + 1U];
        }
    }
    return NOT_FOUND;
}

// 0x50bdc(index): the ID at `index` (16 bits), or 0xffff
static uint32_t index_to_id(uint32_t index) {
    seen(1U);
    for (uint32_t k = 0U; k < s_count; k++) {
        if (s_pairs[(2U * k) + 1U] == index) {
            return s_pairs[2U * k] & NO_ID;
        }
    }
    return NO_ID;
}

// 0x4ed10(id): GU reads its table unbounded, so index -1 reads the word before it ([0] here)
static uint32_t cro_of(uint32_t id) {
    seen(2U);
    if (id == SPECIAL_ID) {
        return s_text + CRO_SPECIAL_PC + *at(CRO_SPECIAL_LIT);
    }
    return s_cro[id_to_index(id) + 1U];
}

// 0x6b3fc(_, id): index -1 -> 0
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): GU's signature
static uint32_t flags_of(uint32_t self, uint32_t id) {
    (void)self;
    seen(3U);
    if (id == SPECIAL_ID) {
        return SPECIAL_FLAGS;
    }
    const uint32_t i = id_to_index(id);
    return i < s_count ? s_flags[i] : 0U;
}

// 0x560ca4(_, id): unbounded as cro_of
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): GU's signature
static uint32_t icon_of(uint32_t self, uint32_t id) {
    (void)self;
    seen(4U);
    return s_icon[id_to_index(id) + 1U];
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): an address and a count
static void copy_words(uint32_t *to, uint32_t from, uint32_t words) {
    for (uint32_t k = 0U; k < words; k++) {
        to[k] = *at(from + (4U * k));
    }
}

static uint32_t fn_ok(const Fn *f) {
    return *at(f->fn) == f->w0 && *at(f->fn + 4U) == f->w1 ? 1U : 0U;
}

static uint32_t all_ok(void) {
    uint32_t ok = *at(GOT_FILES) == s_text + GU_FILES && *at(WORD_MAPICON) == s_text + GU_MAPICON &&
                          *at(CRO_SPECIAL_LIT) == CRO_SPECIAL_GU
                      ? 1U
                      : 0U;
    for (uint32_t k = 0U; k < REPLACED; k++) {
        ok &= fn_ok(&REPLACE[k]);
    }
    for (uint32_t k = 0U; k < LITS; k++) {
        ok &= fn_ok(&LIT[k].fn) & (*at(LIT[k].lit) == LIT[k].gu_lit ? 1U : 0U);
    }
    return ok;
}

static void build(void) {
    copy_words(s_pairs, GU_PAIRS, 2U * GU_N);
    copy_words(s_dti, GU_DTI - 4U, 1U + GU_N);
    copy_words(s_cro, GU_CRO - 4U, 1U + GU_N);
    copy_words(s_files, GU_FILES - 4U, 1U + GU_N);
    copy_words(s_flags, GU_FLAGS, GU_N);
    copy_words(s_icon, GU_ICON - 4U, 1U + GU_N);
    copy_words(s_mapicon, GU_MAPICON, GU_EMS);
    const volatile uint16_t *u16 = (const volatile uint16_t *)(uintptr_t)(s_text + GU_U16);
    for (uint32_t k = 0U; k <= GU_N; k++) {
        s_u16[k] = u16[k];
    }
    s_count = GU_N;
#ifdef ZZF_MONSTER_SPIKE
    // bench: index 137 = a copy of the donor's entries (DE's CLONE_RATHIAN test); looked up only once the spike's guards are in too
    const uint32_t d = SPIKE_DONOR_INDEX;
    s_pairs[2U * GU_N] = SPIKE_ID;
    s_pairs[(2U * GU_N) + 1U] = GU_N;
    s_dti[1U + GU_N] = s_dti[1U + d];
    s_cro[1U + GU_N] = s_cro[1U + d];
    s_files[1U + GU_N] = s_files[1U + d];
    s_flags[GU_N] = s_flags[d];
    s_icon[1U + GU_N] = s_icon[1U + d];
    s_u16[1U + GU_N] = s_u16[1U + d];
    s_mapicon[SPIKE_EM] = s_mapicon[SPIKE_DONOR_EM];
#endif
}

static uint32_t hook(uint32_t fn, void *detour, void **original) {
    *original = 0;
    (void)forge_hook_create((void *)(uintptr_t)(s_text + fn), detour, original);
    return *original != 0 ? 1U : 0U;
}

// a pass-through, then its literal pointed at `table` (only once the function runs in the interpreter)
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): a stub and its table
static uint32_t pass(uint32_t k, void *stub, const void *table) {
    if (hook(LIT[k].fn.fn, stub, &zzf_reg_pass[k]) == 0U) {
        return 0U;
    }
    *at(LIT[k].lit) = (uint32_t)(uintptr_t)table - (s_text + LIT[k].use + 8U);
    return 1U;
}

static uint32_t replace(uint32_t k, void *detour) {
    void *unused = 0;
    return hook(REPLACE[k].fn, detour, &unused);
}

#ifdef ZZF_ITEMS
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): an ID and its icon
void registry_set_icon(uint32_t id, uint32_t icon) {
    for (uint32_t k = 0U; k < s_count; k++) {
        if (s_pairs[2U * k] == id) {
            s_icon[1U + s_pairs[(2U * k) + 1U]] = icon;
        }
    }
}
#endif

#ifdef ZZF_MONSTER_SPIKE
const uint32_t *registry_manifest(uint32_t index) {
    return (const uint32_t *)(uintptr_t)s_files[1U + index];
}

void registry_set_manifest(uint32_t index, const uint32_t *manifest) {
    s_files[1U + index] = (uint32_t)(uintptr_t)manifest;
}
#endif

uint32_t registry_init(uint32_t text) {
    s_text = text;
    if (all_ok() == 0U) {
        forge_log(FORGE_LOG_WARN, "zzf: registry: the game's monster tables are not GU 1.4.0's: left as they are");
        return 0U;
    }
    build();  // before any hook: no caller sees a half-built table
    // one call per hook: a table of function pointers would need data relocations (items.c does the same)
    uint32_t hooked = pass(0U, (void *)pass0, &s_dti[1]) + pass(1U, (void *)pass1, &s_cro[1]) +
                      pass(2U, (void *)pass2, &s_cro[1]) + pass(3U, (void *)pass3, &s_cro[1]) +
                      pass(4U, (void *)pass4, s_u16);
    hooked += replace(0U, (void *)id_to_index) + replace(1U, (void *)index_to_id) + replace(2U, (void *)cro_of) +
              replace(3U, (void *)flags_of) + replace(4U, (void *)icon_of);
    *at(GOT_FILES) = (uint32_t)(uintptr_t)&s_files[1];
    *at(WORD_MAPICON) = (uint32_t)(uintptr_t)s_mapicon;
    // ZZF's own entries turn on only when every hook is in; else the game's 137 stay, read from the copies
    const uint32_t all = hooked == LITS + REPLACED ? 1U : 0U;
    forge_log(all != 0U ? FORGE_LOG_INFO : FORGE_LOG_WARN,
              "zzf: registry: %u monsters of the game, %u of %u functions hooked", GU_N, (unsigned)hooked,
              LITS + REPLACED);
    return all;
}

#ifdef ZZF_MONSTER_SPIKE
void registry_enable_spike(void) {
    s_count = GU_N + 1U;
    forge_log(FORGE_LOG_INFO, "zzf: registry: %u monsters (%u of the game, 1 of ZZF)", (unsigned)s_count, GU_N);
}
#endif
