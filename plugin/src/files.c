// ZZF's file IDs: the game finds a resource by file ID through 0x152960(_, id), which bounds the ID (1..0x106d0),
// reads the (path hash, type) pair at 0x15a0ce0 + 8 id and tail-calls the resource manager's find, vt slot 0x38:
// find(mgr, find, hash, type). ZZF answers for its own IDs (from `base`) with its own pairs, the same way.
//
// Ported from Definitive Edition 6.0.1 (GPL-3.0-or-later, github.com/Scrimas/MHGU-Definitive-Edition): module/port.c
// file_id_c. Magnet Spike + Tonfa (GPL-3.0) already hooks 0x152960's entry for its 0x1f000 block, so ZZF's hook sits
// inside the function, at 0x152968 (before its compare; r1 = the ID; still a leaf, lr = the return address): the
// other mod answers first, the rest reaches ZZF. Being inside, the function then runs in MHGU Recomp's interpreter.
#include "files.h"

#include "forge_api.h"
#include "hook_stub.h"

#define LOOKUP 0x152960U
#define HOOK 0x152968U      // movt r2, #1 ; cmp r0, r2
#define HOOK_W0 0xe3402001U
#define HOOK_W1 0xe1500002U
#define GU_PAIRS 0x15a0ce0U  // {path hash, type} per file ID
#define GOT_MGR 0x1839450U   // data word -> the resource manager's pointer
#define FIND_SLOT (0x38U / 4U)
#define FILES_MAX 2048U

typedef uint32_t (*FindFn)(void *mgr, void *find, uint32_t hash, uint32_t type);

static uint32_t s_text;
static uint32_t s_base;
static uint32_t s_n;
static uint32_t s_pair[FILES_MAX][2];
// Forge's trampoline; read by the stub's asm
void *zzf_files_cell;  // NOLINT(misc-use-internal-linkage)

static uint32_t word(uint32_t offset) {
    return *(const volatile uint32_t *)(uintptr_t)(s_text + offset);
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): an address and an ID
void files_init(uint32_t text, uint32_t base) {
    s_text = text;
    s_base = base;
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): two outputs
uint32_t files_gu(uint32_t id, uint32_t *hash, uint32_t *type) {
    if (id - 1U >= FILE_GU_LAST) {
        return 0U;
    }
    *hash = word(GU_PAIRS + (8U * id));
    *type = word(GU_PAIRS + (8U * id) + 4U);
    return 1U;
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): a hash and a type
uint32_t files_add(uint32_t hash, uint32_t type) {
    if (s_n >= FILES_MAX) {
        return 0U;
    }
    s_pair[s_n][0] = hash;
    s_pair[s_n][1] = type;
    return s_base + s_n++;
}

// regs[1] = the file ID; 1 = answered (regs[0] = the resource or 0)
__attribute__((used)) static uint32_t zzf_files_lookup(uint32_t *regs) {
    const uint32_t k = regs[1] - s_base;
    if (k >= s_n) {
        return 0U;
    }
    void *mgr = *(void *const *)(uintptr_t)word(GOT_MGR);
    const FindFn find = (*(FindFn *const *)mgr)[FIND_SLOT];
    regs[0] = find(mgr, (void *)find, s_pair[k][0], s_pair[k][1]);
    static uint32_t s_logged;  // the first few answers: the bench's proof that the hook is reached
    if (s_logged < 8U) {
        s_logged++;
        forge_log(FORGE_LOG_INFO, "zzf: files: %x -> hash %08x type %08x -> %x", (unsigned)regs[1],
                  (unsigned)s_pair[k][0], (unsigned)s_pair[k][1], (unsigned)regs[0]);
    }
    return 1U;
}

ZZF_ANSWER_STUB(lookup_stub, "zzf_files_lookup", "zzf_files_cell")

uint32_t files_hook(void) {
    if (s_n == 0U) {
        return 0U;
    }
    if (word(HOOK) != HOOK_W0 || word(HOOK + 4U) != HOOK_W1 || s_base <= FILE_GU_LAST) {
        forge_log(FORGE_LOG_WARN, "zzf: files: the game's file lookup (main+%x) is not GU 1.4.0's: no ZZF files",
                  (unsigned)LOOKUP);
        return 0U;
    }
    (void)forge_hook_create((void *)(uintptr_t)(s_text + HOOK), (void *)lookup_stub, &zzf_files_cell);
    forge_log(zzf_files_cell != 0 ? FORGE_LOG_INFO : FORGE_LOG_WARN, "zzf: files: %u file IDs from %x %s",
              (unsigned)s_n, (unsigned)s_base, zzf_files_cell != 0 ? "ready" : "NOT hooked");
    return zzf_files_cell != 0 ? 1U : 0U;
}
