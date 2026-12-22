// ZZF's own items (S3.1; first built as the bench spike, D59/D65). Built in only when items/items.toml lists an item
// for this build (tools/build_plugin.py): items_data.h.
// ZZF grows GU's item table (rItemData, IDs 0..2990) to the end of ZZF's block, ID 4095 (D76), and raises GU's 27
// item bounds to match. The new records are byte copies of record 0 ("none"; the Item Box shows no "none" item),
// except ZZF's items: each copies the record of its game item (`template`), with its own ID. Made at run time: no game
// data ships with ZZF. Part 2 (below) adds the item texts; items_save.c keeps the stacks in ZZF's own files
// (docs/ai/design-items.md). Stand-alone (D74): no Definitive Edition.
//
// How (docs/ai unknowns U35, research-standalone-core.md section 8):
//   - a Forge hook at the load function's entry 0x192340 calls the load, then appends as DE's gear.c tbl_append does:
//     the class's allocator, a header {element size, count}, the old records copied, the old array freed;
//   - the bounds are `movw rX, #imm` words in 15 functions. MHGU Recomp runs recompiled code that ignores words
//     written into main, so each of the 15 gets a pass-through hook inside it first (it then runs interpreted and a
//     direct write takes effect; an entry hook does not do that: hook_stub.h). An IPS would also apply beside DE,
//     with ZZF off, and overwrite DE's own bounds. The bounds are raised only once the table is grown, and put back if a later
//     load cannot be grown, so no code reads past the table.
#include "items.h"

#include <stdbool.h>

#include "forge_api.h"
#include "gear.h"
#include "hook_stub.h"
#include "items_data.h"
#include "notes.h"
#include "quest.h"

#define ITEM_LOAD 0x192340U
#define ITEM_LOAD_W0 0xe92d41f0U  // push {r4-r8, lr}
#define ITEM_LOAD_W1 0xe24dd018U  // sub sp, sp, #24
#define TBL_ALLOC 0x1848f8U       // rItemData's allocator (size, align)
#define TBL_FREE 0x184934U        // its free (the array's header)
#define TBL_COUNT 0x64U           // resource offsets (DE gear.c tbl_append)
#define TBL_ARRAY 0x6cU
#define RECORD 0x38U              // bytes per record in memory
#define HEADER 8U                 // {element size, count} before the array
#define GU_COUNT 2991U            // GU's item IDs 0..2990
#define ZZF_COUNT (ZZF_ITEM_LAST + 1U)
#define BOUNDS 27U
#define FUNCS 15U

typedef uint64_t (*LoadFn)(uint32_t a, uint32_t b, uint32_t c, uint32_t d);
typedef uint8_t *(*AllocFn)(uint32_t size, uint32_t align);
typedef void (*FreeFn)(uint8_t *base);

// DE's ITEM_BOUND_SITES (its module/build.py) with GU 1.4.0's words there (#2989..#2991: gumain disassembly):
// `id - 1 <= n` checks, one loop over every ID, and the per-item buffer (0x3839bc). That buffer's constructor reads
// its allocation size (0x383f38) before its clear length (0x383f9c): the size goes first when raising and last when
// putting back, so a constructor running meanwhile never clears more than it allocated.
typedef struct {
    uint32_t site;
    uint32_t gu_word;
} Bound;
static const Bound BOUND[BOUNDS] = {
    {0x383f38U, 0xe3001bafU}, {0x6f3df8U, 0xe3002badU}, {0x6f90f4U, 0xe3002badU}, {0x6fa504U, 0xe3002badU},
    {0x6fa7ecU, 0xe3002badU}, {0x6fba28U, 0xe3002badU}, {0x6fcebcU, 0xe3005badU}, {0x6fcf98U, 0xe3005badU},
    {0x6fcfb0U, 0xe3005badU}, {0x6fd020U, 0xe3002badU}, {0x6fd0e0U, 0xe3002baeU}, {0x6fd19cU, 0xe3002badU},
    {0x7054e8U, 0xe3002badU}, {0x709438U, 0xe3002badU}, {0x7094ecU, 0xe3002badU}, {0x7094f4U, 0xe3002badU},
    {0x72f2b0U, 0xe3002badU}, {0x72f890U, 0xe3001badU}, {0x72fa24U, 0xe3001badU}, {0x72fbf4U, 0xe3001badU},
    {0x744394U, 0xe300abafU}, {0x78d9e4U, 0xe3003badU}, {0x383f14U, 0xe3001baeU}, {0x383f78U, 0xe3000baeU},
    {0x383f88U, 0xe3001bafU}, {0x383f9cU, 0xe3002bafU}, {0x383fd8U, 0xe3000bafU},
};
// A pass-through hook inside each function that holds them (never at its entry: MHGU Recomp interprets only a
// function with a hook inside it, bench 2026-12-20), on two words that are not pc-relative, no bound, no branch
// target's second word (gumain), with GU's words there.
typedef struct {
    uint32_t site;
    uint32_t w0;
    uint32_t w1;
} Site;
static const Site FUNC[FUNCS] = {
    {0x3839c0U, 0xe24dd038U, 0xe3a01006U}, {0x6f31dcU, 0xe24dd010U, 0xe1a05000U},
    {0x6f8e4cU, 0xe24dd054U, 0xe1a04000U}, {0x6fa3dcU, 0xe24dd024U, 0xe1a05000U},
    {0x6fb8e8U, 0xe24dd034U, 0xe3022ad4U}, {0x6fceacU, 0xe24dd00cU, 0xe1a08000U},
    {0x6fcfe8U, 0xe1a04000U, 0xe3010f71U}, {0x7045e0U, 0xe24dd01cU, 0xe1a08000U},
    {0x709424U, 0xe24dd00cU, 0xe1a04000U}, {0x72f140U, 0xe24dd05cU, 0xe1a08000U},
    {0x72f894U, 0xe1d45ab6U, 0xe5d460acU}, {0x72fa1cU, 0xe1a06001U, 0xe1a07000U},
    {0x72fb10U, 0xe1a09002U, 0xe1a04001U}, {0x744374U, 0xe24dd004U, 0xe1a04000U},
    {0x78d8b4U, 0xe24dd07cU, 0xe1a0b000U},
};

static uint32_t s_text;
static LoadFn s_load;
static uint32_t s_raised;
// Forge's trampolines of the pass-through hooks; read by the stubs' asm
void *zzf_pass[FUNCS];  // NOLINT(misc-use-internal-linkage)

ZZF_PASS_STUB(pass0, "zzf_pass + 0")
ZZF_PASS_STUB(pass1, "zzf_pass + 4")
ZZF_PASS_STUB(pass2, "zzf_pass + 8")
ZZF_PASS_STUB(pass3, "zzf_pass + 12")
ZZF_PASS_STUB(pass4, "zzf_pass + 16")
ZZF_PASS_STUB(pass5, "zzf_pass + 20")
ZZF_PASS_STUB(pass6, "zzf_pass + 24")
ZZF_PASS_STUB(pass7, "zzf_pass + 28")
ZZF_PASS_STUB(pass8, "zzf_pass + 32")
ZZF_PASS_STUB(pass9, "zzf_pass + 36")
ZZF_PASS_STUB(pass10, "zzf_pass + 40")
ZZF_PASS_STUB(pass11, "zzf_pass + 44")
ZZF_PASS_STUB(pass12, "zzf_pass + 48")
ZZF_PASS_STUB(pass13, "zzf_pass + 52")
ZZF_PASS_STUB(pass14, "zzf_pass + 56")

static volatile uint32_t *at(uint32_t offset) {
    return (volatile uint32_t *)(uintptr_t)(s_text + offset);
}

static uint32_t imm16(uint32_t w) {
    return ((w >> 4U) & 0xf000U) | (w & 0xfffU);
}

static uint32_t with_imm16(uint32_t w, uint32_t v) {
    return (w & 0xfff0f000U) | ((v & 0xf000U) << 4U) | (v & 0xfffU);
}

// a bound's word for a table of `count` items
static uint32_t bound_for(const Bound *b, uint32_t count) {
    return with_imm16(b->gu_word, imm16(b->gu_word) - GU_COUNT + count);
}

static void set_bounds(uint32_t raise) {
    for (uint32_t k = 0U; k < BOUNDS; k++) {
        const Bound *b = &BOUND[raise != 0U ? k : BOUNDS - 1U - k];
        *at(b->site) = bound_for(b, raise != 0U ? ZZF_COUNT : GU_COUNT);
    }
    s_raised = raise;
}

// Each ZZF item gets its own ID in its copied record. The memory layout of a record is not mapped (the file's: u32
// ID at +0, u16 sort = ID + 1 at +7, DE tools/items4u.py), so the fields are found in GU's own records: a word equal
// to the item's ID in records 0..PROBE-1 is the ID, one equal to ID + 1 the sort value. Logged; none found, none set.
#define PROBE 8U
#define WORDS (RECORD / 4U)
static void retag(uint8_t *arr) {
    int id_at = -1;
    int sort_at = -1;
    for (uint32_t w = 0U; w < WORDS; w++) {
        uint32_t is_id = 1U;
        uint32_t is_sort = 1U;
        for (uint32_t k = 0U; k < PROBE; k++) {
            const uint32_t v = ((const uint32_t *)(arr + (k * RECORD)))[w];
            is_id &= v == k ? 1U : 0U;
            is_sort &= v == k + 1U ? 1U : 0U;
        }
        id_at = is_id != 0U && id_at < 0 ? (int)w : id_at;
        sort_at = is_sort != 0U && sort_at < 0 ? (int)w : sort_at;
    }
    for (uint32_t k = 0U; k < ZZF_ITEM_N; k++) {
        uint32_t *rec = (uint32_t *)(arr + (ITEM_ID[k] * RECORD));
        if (id_at >= 0) {
            rec[id_at] = ITEM_ID[k];
        }
        if (sort_at >= 0) {
            rec[sort_at] = ITEM_ID[k] + 1U;
        }
    }
    forge_log(FORGE_LOG_INFO, "zzf: items: item records: ID word at +%x, sort word at +%x (fffffffc: not found)",
              (unsigned)(id_at * 4), (unsigned)(sort_at * 4));
}

static uint32_t grow(uint8_t *res) {
    const uint32_t count = *(uint32_t *)(res + TBL_COUNT);
    uint8_t *old = *(uint8_t **)(res + TBL_ARRAY);
    if (count == ZZF_COUNT && old != 0 && ((const uint32_t *)(old - HEADER))[1] == ZZF_COUNT) {
        forge_log(FORGE_LOG_INFO, "zzf: items: the item table kept its %u records", (unsigned)ZZF_COUNT);
        return 1U;  // a load that kept the resource (GU's version-mismatch path)
    }
    if (count != GU_COUNT || old == 0 || ((const uint32_t *)(old - HEADER))[0] != RECORD ||
        ((const uint32_t *)(old - HEADER))[1] != GU_COUNT) {
        forge_log(FORGE_LOG_WARN, "zzf: items off: the item table has %u records, expected %u", (unsigned)count,
                  (unsigned)GU_COUNT);
        return 0U;
    }
    uint8_t *base = ((AllocFn)(uintptr_t)(s_text + TBL_ALLOC))((ZZF_COUNT * RECORD) + HEADER, 16U);
    if (base == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: items off: no memory for %u records", (unsigned)ZZF_COUNT);
        return 0U;
    }
    ((uint32_t *)base)[0] = RECORD;
    ((uint32_t *)base)[1] = ZZF_COUNT;
    uint8_t *arr = base + HEADER;
    for (uint32_t i = 0U; i < GU_COUNT * RECORD; i++) {
        arr[i] = old[i];
    }
    for (uint32_t i = GU_COUNT * RECORD; i < ZZF_COUNT * RECORD; i++) {
        arr[i] = old[i % RECORD];  // record 0, "none"
    }
    for (uint32_t k = 0U; k < ZZF_ITEM_N; k++) {
        for (uint32_t i = 0U; i < RECORD; i++) {
            arr[(ITEM_ID[k] * RECORD) + i] = old[(ITEM_TEMPLATE[k] * RECORD) + i];
        }
    }
    retag(arr);
    *(uint8_t **)(res + TBL_ARRAY) = arr;
    *(uint32_t *)(res + TBL_COUNT) = ZZF_COUNT;
    ((FreeFn)(uintptr_t)(s_text + TBL_FREE))(old - HEADER);
    const uint32_t *r0 = (const uint32_t *)arr;
    forge_log(FORGE_LOG_INFO, "zzf: items: table %u -> %u records (record 0 words +4 %08x +10 %08x +18 %08x +24 %08x)",
              (unsigned)GU_COUNT, (unsigned)ZZF_COUNT, (unsigned)r0[1], (unsigned)r0[4], (unsigned)r0[6],
              (unsigned)r0[9]);
    return 1U;
}

static uint64_t item_load(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    const uint64_t r = s_load(a, b, c, d);
    if (grow((uint8_t *)(uintptr_t)a) != 0U) {
        if (s_raised == 0U) {
            set_bounds(1U);
            forge_log(FORGE_LOG_INFO, "zzf: items: %u item bounds raised to ID %u", (unsigned)BOUNDS,
                      (ZZF_COUNT - 1U));
        }
    } else if (s_raised != 0U) {
        set_bounds(0U);
        forge_log(FORGE_LOG_WARN, "zzf: items off: bounds put back to the game's");
    }
    return r;
}

// ---- part 2: the items' text (itemData GMD: item k = name 2k, description 2k + 1) ----
// As DE does (its items.c), every new rGUIMessage gets a copy of GU's vtable whose load (slot 11) runs GU's load, then
// ZZF's text: a hook on the load itself would put every text load in MHGU Recomp's interpreter. The copy reaches new
// objects through a hook in the factory 0xb83750 at 0xb837a4, right after its vptr store at 0xb83798 (no pc-relative
// word, no branch target): the object's vptr, when GU's, becomes the copy's. GU's vtable is never written (main's
// read-only data), and the destructors store GU's vptr again before they run.
#define GUI_NEW_HOOK 0xb837a4U
#define GU_GUI_VT 0x1794df4U    // GU's rGUIMessage vtable (DE items.c GUI_VT)
#define GU_GUI_LOAD 0xb839a8U   // its load, slot 11 (DE items.c GUI_LOAD)
#define GUI_NEW_W0 0xe5840064U  // str r0, [r4, #0x64]
#define GUI_NEW_W1 0xe5841068U  // str r1, [r4, #0x68]
#define GUI_SLOTS 18U  // GU's rGUIMessage vtable (DE items.c GUI_VT_SLOTS)
#define GUI_LOAD_SLOT 11U
#define GUI_PATH 0x8U    // "spa\table\itemData_spa"
#define GUI_NAME 0x8cU   // "itemData"
#define GUI_COUNT 0x88U
#define GUI_STRINGS 0x98U
#define GUI_ALLOC_SLOT 16U  // vt+0x40: the resource's allocator (DE gear.c gmd_append)
#define PATH_MAX_SCAN 64U

typedef uint32_t (*GuiLoad)(void *self, uint32_t a1, uint32_t a2, uint32_t a3);

static uint32_t s_vt[2U + GUI_SLOTS];  // offset-to-top, RTTI, the slots
static uint32_t s_text_ok;
static uint32_t s_text_grown;  // the last itemData load got ZZF's strings
// Forge's trampoline (the two displaced words, then 0xb837ac); read by gui_new_stub's asm
void *zzf_gui_new_original;  // NOLINT(misc-use-internal-linkage)

static const char EMPTY[] = "";

static uint32_t same(const char *a, const char *b) {
    for (; *a != '\0' && *a == *b; a++, b++) {
    }
    return *a == *b ? 1U : 0U;
}

static uint32_t spanish(const char *path) {
    const char *suffix = 0;
    for (uint32_t i = 0U; i < PATH_MAX_SCAN && path[i] != '\0'; i++) {
        if (path[i] == '_') {
            suffix = path + i + 1U;
        }
    }
    return suffix != 0 && same(suffix, "spa") != 0U ? 1U : 0U;
}

uint32_t path_has(const uint8_t *res, const char *part) {
    const char *p = (const char *)(res + GUI_PATH);
    for (uint32_t i = 0U; i < PATH_MAX_SCAN && p[i] != '\0'; i++) {
        uint32_t k = 0U;
        while (part[k] != '\0' && p[i + k] == part[k]) {
            k++;
        }
        if (part[k] == '\0') {
            return 1U;
        }
    }
    return 0U;
}

void grow_text(uint8_t *msg, GuiAlloc alloc, const char *what, uint32_t gu, uint32_t n, uint32_t per,
               PutFn put, uint32_t es) {
    const uint32_t count = *(uint32_t *)(msg + GUI_COUNT);
    const char **old = *(const char ***)(msg + GUI_STRINGS);
    const uint32_t want = per * (gu + n);
    if (count != per * gu || old == 0) {
        forge_log(FORGE_LOG_INFO, "zzf: %s names: %u strings, not GU's %u: none added", what, (unsigned)count,
                  (unsigned)(per * gu));
        return;
    }
    const char **arr = alloc(msg, want * sizeof(char *));
    if (arr == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: %s names: no memory: none added", what);
        return;
    }
    for (uint32_t i = 0U; i < count; i++) {
        arr[i] = old[i];
    }
    for (uint32_t i = count; i < want; i++) {
        arr[i] = EMPTY;
    }
    for (uint32_t w = 0U; w < n; w++) {
        put(arr, w, es);
    }
    *(const char ***)(msg + GUI_STRINGS) = arr;  // the old array stays allocated, as DE does (resident tables)
    *(uint32_t *)(msg + GUI_COUNT) = want;
    forge_log(FORGE_LOG_INFO, "zzf: %s names %u -> %u strings (%s)", what, (unsigned)count, (unsigned)want,
              es != 0U ? "Spanish" : "English");
}

static void item_text(uint8_t *msg) {
    const char *name = *(const char **)(msg + GUI_NAME);
    const char **old = *(const char ***)(msg + GUI_STRINGS);
    const uint32_t count = *(uint32_t *)(msg + GUI_COUNT);
    if (name == 0 || old == 0 || same(name, "itemData") == 0U) {
        return;
    }
    __atomic_store_n(&s_text_grown, 0U, __ATOMIC_RELEASE);
    if (count != 2U * GU_COUNT) {
        forge_log(FORGE_LOG_WARN, "zzf: items: item text has %u strings, expected %u: none added", (unsigned)count,
                  (2U * GU_COUNT));
        return;
    }
    const GuiAlloc alloc = (GuiAlloc)(uintptr_t)s_vt[2U + GUI_ALLOC_SLOT];
    const char **arr = alloc(msg, 2U * ZZF_COUNT * (uint32_t)sizeof(char *));
    if (arr == 0) {
        return;
    }
    for (uint32_t i = 0U; i < count; i++) {
        arr[i] = old[i];
    }
    for (uint32_t i = count; i < 2U * ZZF_COUNT; i++) {
        arr[i] = EMPTY;  // IDs with no ZZF item: never obtainable
    }
    const uint32_t es = spanish((const char *)(msg + GUI_PATH)) != 0U ? 2U : 0U;
    for (uint32_t k = 0U; k < ZZF_ITEM_N; k++) {
        arr[2U * ITEM_ID[k]] = ITEM_TEXT + ITEM_TEXT_AT[k][es];
        arr[(2U * ITEM_ID[k]) + 1U] = ITEM_TEXT + ITEM_TEXT_AT[k][es + 1U];
    }
    *(const char ***)(msg + GUI_STRINGS) = arr;  // the old array stays allocated, as DE does (resident tables)
    *(uint32_t *)(msg + GUI_COUNT) = 2U * ZZF_COUNT;
    __atomic_store_n(&s_text_grown, 1U, __ATOMIC_RELEASE);
    forge_log(FORGE_LOG_INFO, "zzf: items: item text %u -> %u strings (%s), %u ZZF item(s); item %u copies item %u, "
              "\"%s\"", (unsigned)count, (2U * ZZF_COUNT), es != 0U ? "Spanish" : "English", (unsigned)ZZF_ITEM_N,
              (unsigned)ITEM_ID[0], (unsigned)ITEM_TEMPLATE[0], old[2U * ITEM_TEMPLATE[0]]);
}

static uint32_t gui_load(void *self, uint32_t a1, uint32_t a2, uint32_t a3) {
    const uint32_t r = ((GuiLoad)(uintptr_t)(s_text + GU_GUI_LOAD))(self, a1, a2, a3);
    item_text((uint8_t *)self);
    const GuiAlloc alloc = (GuiAlloc)(uintptr_t)s_vt[2U + GUI_ALLOC_SLOT];
    const uint32_t es = spanish((const char *)self + GUI_PATH);
    gear_text((uint8_t *)self, alloc, es);
    quest_text((uint8_t *)self, es);
    notes_text((uint8_t *)self, alloc, es);
    return r;
}

__attribute__((used)) static void zzf_gui_new(uint32_t *obj) {
    if (obj[0] == s_text + GU_GUI_VT) {
        obj[0] = (uint32_t)(uintptr_t)&s_vt[2];
    }
}

// After the vptr store: the object is in r4. Then the two displaced stores and 0xb837ac.
ZZF_MID_STUB(gui_new_stub, "mov r0, r4\n", "zzf_gui_new", "zzf_gui_new_original")

// before any rGUIMessage exists: no thread can see a half-built copy
static void text_init(void) {
    const uint32_t *gu = (const uint32_t *)(uintptr_t)(s_text + GU_GUI_VT - 8U);
    if (gu[2U + GUI_LOAD_SLOT] != s_text + GU_GUI_LOAD || *at(GUI_NEW_HOOK) != GUI_NEW_W0 ||
        *at(GUI_NEW_HOOK + 4U) != GUI_NEW_W1) {
        forge_log(FORGE_LOG_WARN, "zzf: items: no item text: the text factory is not GU 1.4.0's");
        return;
    }
    for (uint32_t k = 0U; k < 2U + GUI_SLOTS; k++) {
        s_vt[k] = gu[k];
    }
    s_vt[2U + GUI_LOAD_SLOT] = (uint32_t)(uintptr_t)gui_load;
    (void)forge_hook_create((void *)(uintptr_t)(s_text + GUI_NEW_HOOK), (void *)gui_new_stub, &zzf_gui_new_original);
    if (zzf_gui_new_original == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: items: no item text: Forge could not hook the text factory");
        return;
    }
    s_text_ok = 1U;
}

// ZZF's stacks go back only with the table grown and the last itemData load given ZZF's strings: else the game would
// read past the text array
uint32_t items_ready(void) {
    return s_raised != 0U && s_text_ok != 0U && __atomic_load_n(&s_text_grown, __ATOMIC_ACQUIRE) != 0U ? 1U : 0U;
}

// 1: GU's two words are still at the site (no other mod's hook there) and its pass-through hook is in
static uint32_t pass(uint32_t k, void (*stub)(void)) {
    if (*at(FUNC[k].site) != FUNC[k].w0 || *at(FUNC[k].site + 4U) != FUNC[k].w1) {
        return 0U;
    }
    (void)forge_hook_create((void *)(uintptr_t)(s_text + FUNC[k].site), (void *)stub, &zzf_pass[k]);
    return zzf_pass[k] != 0 ? 1U : 0U;
}

uint32_t items_init(uint32_t text) {
    s_text = text;
    for (uint32_t i = 0U; i < BOUNDS; i++) {
        const uint32_t w = *at(BOUND[i].site);
        if (w != BOUND[i].gu_word) {
            forge_log(FORGE_LOG_WARN, "zzf: items off: main+%x holds %08x, not GU's item bound %08x",
                      (unsigned)BOUND[i].site, (unsigned)w, (unsigned)BOUND[i].gu_word);
            return 0U;
        }
    }
    if (*at(ITEM_LOAD) != ITEM_LOAD_W0 || *at(ITEM_LOAD + 4U) != ITEM_LOAD_W1) {
        forge_log(FORGE_LOG_WARN, "zzf: items off: the item table load is not GU 1.4.0's (another mod hooked it?)");
        return 0U;
    }
    // one call per stub: a table of their addresses would need data relocations
    const uint32_t passed = pass(0U, pass0) + pass(1U, pass1) + pass(2U, pass2) + pass(3U, pass3) + pass(4U, pass4) +
                            pass(5U, pass5) + pass(6U, pass6) + pass(7U, pass7) + pass(8U, pass8) + pass(9U, pass9) +
                            pass(10U, pass10) + pass(11U, pass11) + pass(12U, pass12) + pass(13U, pass13) +
                            pass(14U, pass14);
    if (passed != FUNCS) {
        // a pass-through hook that is in only runs the function: harmless; no bound is ever raised
        forge_log(FORGE_LOG_WARN, "zzf: items off: %u of %u bound functions could be hooked", (unsigned)passed,
                  (unsigned)FUNCS);
        return 0U;
    }
    void *original = 0;
    (void)forge_hook_create((void *)(uintptr_t)(s_text + ITEM_LOAD), (void *)item_load, &original);
    if (original == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: items off: Forge could not hook the item table load");
        return 0U;
    }
    s_load = (LoadFn)original;
    text_init();
    forge_log(FORGE_LOG_INFO, "zzf: items ready: %u ZZF item(s), table to ID %u once loaded, %u functions "
              "interpreted for the bounds", (unsigned)ZZF_ITEM_N, (ZZF_COUNT - 1U), (unsigned)FUNCS);
    return s_text_ok;
}
