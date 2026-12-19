// ZZF's own items, parts 1 and 2 (bench spike, D59/D65; built only with build_plugin.py --item-spike, never released).
// After Definitive Edition has appended its items to GU's item table (rItemData), ZZF grows the table to ID 4000 and
// raises DE's 27 item bounds to match. The new records 3112..3999 are byte copies of record 0 ("none"); the test
// item 4000 copies DE's 3070 (a real material, allocations.toml: Pure Frenzy Crystal), since the Item Box shows
// no "none" item (bench: added, not shown). Made at run time: no game data ships with ZZF. Part 2 (below) adds
// the item texts after DE's; items_save.c keeps the stacks in ZZF's own files (docs/ai/design-items.md).
//
// How (verified on the bench, docs/ai unknowns U35): a Forge hook at the load function's entry 0x192340 (DE patches
// only its exit 0x19237c, never hook a DE site) calls the load, DE's append included, then appends as DE's gear.c
// tbl_append does: the class's allocator, a header {element size, count}, the old records copied, the old array freed.
// The bounds are `movw rX, #imm` words DE's IPS already raised, so their functions run interpreted and a direct
// write takes effect (forge_patch_* would log a WARN). They are raised only once the table is grown, and put back
// if a later load cannot be grown, so no code reads past the table.
#include "items.h"

#include <stdbool.h>

#include "forge_api.h"

#define ITEM_LOAD 0x192340U
#define ITEM_LOAD_W0 0xe92d41f0U  // push {r4-r8, lr}
#define ITEM_LOAD_W1 0xe24dd018U  // sub sp, sp, #24
#define TBL_ALLOC 0x1848f8U       // rItemData's allocator (size, align)
#define TBL_FREE 0x184934U        // its free (the array's header)
#define TBL_COUNT 0x64U           // resource offsets (DE gear.c tbl_append)
#define TBL_ARRAY 0x6cU
#define TEMPLATE 3070U            // DE 5.0.0's appended material copied by the test item
#define RECORD 0x38U              // bytes per record in memory
#define HEADER 8U                 // {element size, count} before the array
#define DE_COUNT 3112U            // DE 5.0.0: GU's 2991 + 121
#define ZZF_COUNT 4001U           // IDs 0..4000
#define BOUNDS 27U

typedef uint64_t (*LoadFn)(uint32_t a, uint32_t b, uint32_t c, uint32_t d);
typedef uint8_t *(*AllocFn)(uint32_t size, uint32_t align);
typedef void (*FreeFn)(uint8_t *base);

// DE's ITEM_BOUND_SITES (its module/build.py) with the words DE 5.0.0's IPS writes there (GU's #2989..#2991 + 121):
// `id - 1 <= n` checks, one loop over every ID, and the per-item buffer (0x3839bc). That buffer's constructor reads
// its allocation size (0x383f38) before its clear length (0x383f9c): the size goes first when raising and last when
// putting back, so a constructor running meanwhile never clears more than it allocated.
typedef struct {
    uint32_t site;
    uint32_t de_word;
} Bound;
static const Bound BOUND[BOUNDS] = {
    {0x383f38U, 0xe3001c28U}, {0x6f3df8U, 0xe3002c26U}, {0x6f90f4U, 0xe3002c26U}, {0x6fa504U, 0xe3002c26U},
    {0x6fa7ecU, 0xe3002c26U}, {0x6fba28U, 0xe3002c26U}, {0x6fcebcU, 0xe3005c26U}, {0x6fcf98U, 0xe3005c26U},
    {0x6fcfb0U, 0xe3005c26U}, {0x6fd020U, 0xe3002c26U}, {0x6fd0e0U, 0xe3002c27U}, {0x6fd19cU, 0xe3002c26U},
    {0x7054e8U, 0xe3002c26U}, {0x709438U, 0xe3002c26U}, {0x7094ecU, 0xe3002c26U}, {0x7094f4U, 0xe3002c26U},
    {0x72f2b0U, 0xe3002c26U}, {0x72f890U, 0xe3001c26U}, {0x72fa24U, 0xe3001c26U}, {0x72fbf4U, 0xe3001c26U},
    {0x744394U, 0xe300ac28U}, {0x78d9e4U, 0xe3003c26U}, {0x383f14U, 0xe3001c27U}, {0x383f78U, 0xe3000c27U},
    {0x383f88U, 0xe3001c28U}, {0x383f9cU, 0xe3002c28U}, {0x383fd8U, 0xe3000c28U},
};

static uint32_t s_text;
static LoadFn s_load;
static uint32_t s_raised;

static volatile uint32_t *at(uint32_t offset) {
    return (volatile uint32_t *)(uintptr_t)(s_text + offset);
}

static uint32_t imm16(uint32_t w) {
    return ((w >> 4U) & 0xf000U) | (w & 0xfffU);
}

static uint32_t with_imm16(uint32_t w, uint32_t v) {
    return (w & 0xfff0f000U) | ((v & 0xf000U) << 4U) | (v & 0xfffU);
}

static void set_bounds(uint32_t raise) {
    for (uint32_t k = 0U; k < BOUNDS; k++) {
        const Bound *b = &BOUND[raise != 0U ? k : BOUNDS - 1U - k];
        *at(b->site) = raise != 0U ? with_imm16(b->de_word, imm16(b->de_word) + (ZZF_COUNT - DE_COUNT)) : b->de_word;
    }
    s_raised = raise;
}

static uint32_t grow(uint8_t *res) {
    const uint32_t count = *(uint32_t *)(res + TBL_COUNT);
    uint8_t *old = *(uint8_t **)(res + TBL_ARRAY);
    if (count == ZZF_COUNT && old != 0 && ((const uint32_t *)(old - HEADER))[1] == ZZF_COUNT) {
        forge_log(FORGE_LOG_INFO, "zzf: items: the item table kept its %u records", (unsigned)ZZF_COUNT);
        return 1U;  // a load that kept the resource (GU's version-mismatch path)
    }
    if (count != DE_COUNT || old == 0 || ((const uint32_t *)(old - HEADER))[0] != RECORD ||
        ((const uint32_t *)(old - HEADER))[1] != DE_COUNT) {
        forge_log(FORGE_LOG_WARN, "zzf: items off: the item table has %u records, expected %u", (unsigned)count,
                  (unsigned)DE_COUNT);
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
    for (uint32_t i = 0U; i < DE_COUNT * RECORD; i++) {
        arr[i] = old[i];
    }
    for (uint32_t i = DE_COUNT * RECORD; i < ZZF_COUNT * RECORD; i++) {
        arr[i] = old[i % RECORD];  // record 0, "none"
    }
    for (uint32_t i = 0U; i < RECORD; i++) {
        arr[(ZZF_ITEM_FIRST * RECORD) + i] = old[(TEMPLATE * RECORD) + i];
    }
    *(uint8_t **)(res + TBL_ARRAY) = arr;
    *(uint32_t *)(res + TBL_COUNT) = ZZF_COUNT;
    ((FreeFn)(uintptr_t)(s_text + TBL_FREE))(old - HEADER);
    const uint32_t *r0 = (const uint32_t *)arr;
    forge_log(FORGE_LOG_INFO, "zzf: items: table %u -> %u records (record 0 words +4 %08x +10 %08x +18 %08x +24 %08x)",
              (unsigned)DE_COUNT, (unsigned)ZZF_COUNT, (unsigned)r0[1], (unsigned)r0[4], (unsigned)r0[6],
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
        forge_log(FORGE_LOG_WARN, "zzf: items off: bounds put back to Definitive Edition's");
    }
    return r;
}

// ---- part 2: the items' text (itemData GMD: item k = name 2k, description 2k + 1) ----
// DE gives every new rGUIMessage a copy of GU's vtable whose load (slot 11) runs GU's load, then DE's texts (DE
// items.c): a hook on the load itself would put every text load in Recomp's interpreter. ZZF does the same one step
// later: a hook in the factory 0xb83750 at 0xb837a4, after DE's vptr store at 0xb83798 (DE's trampoline replays
// 0xb83798 and 0xb8379c and returns to 0xb837a0, so 0xb837a4 is the first word main runs again; it is not a DE site and
// holds no pc-relative word). There the object's vptr is DE's copy: ZZF copies that vtable once and wraps slot 11.
#define GUI_NEW_HOOK 0xb837a4U
#define GUI_NEW_W0 0xe5840064U  // str r0, [r4, #0x64]
#define GUI_NEW_W1 0xe5841068U  // str r1, [r4, #0x68]
#define GUI_SLOTS 18U
#define GUI_LOAD_SLOT 11U
#define GUI_PATH 0x8U    // "spa\table\itemData_spa"
#define GUI_NAME 0x8cU   // "itemData"
#define GUI_COUNT 0x88U
#define GUI_STRINGS 0x98U
#define GUI_ALLOC_SLOT 16U  // vt+0x40: the resource's allocator (DE gear.c gmd_append)
#define PATH_MAX_SCAN 64U

typedef uint32_t (*GuiLoad)(void *self, uint32_t a1, uint32_t a2, uint32_t a3);
typedef const char **(*GuiAlloc)(void *self, uint32_t size);

static uint32_t s_vt[2U + GUI_SLOTS];  // offset-to-top, RTTI, the slots
static uint32_t s_vt_from;             // the vtable it copies (DE's copy)
static GuiLoad s_inner_load;
// Forge's trampoline (the two displaced words, then 0xb837ac); read by gui_new_stub's asm
uint32_t zzf_gui_new_original;  // NOLINT(misc-use-internal-linkage)

static const char EMPTY[] = "";
// plain arrays, no table of pointers: the plugin carries no data relocations
static const char NAME_EN[] = "ZZF test item";
static const char DESC_EN[] = "A bench test item of MHGU DE ZZF.\r\nNever in a release.";
static const char NAME_ES[] = "Objeto de prueba ZZF";
static const char DESC_ES[] = "Objeto de prueba del banco de ZZF.\r\nNunca se publica.";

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

static void item_text(uint8_t *msg) {
    const char *name = *(const char **)(msg + GUI_NAME);
    const char **old = *(const char ***)(msg + GUI_STRINGS);
    const uint32_t count = *(uint32_t *)(msg + GUI_COUNT);
    if (name == 0 || old == 0 || same(name, "itemData") == 0U) {
        return;
    }
    if (count != 2U * DE_COUNT) {
        forge_log(FORGE_LOG_WARN, "zzf: items: item text has %u strings, expected %u: none added", (unsigned)count,
                  (2U * DE_COUNT));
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
    for (uint32_t i = count; i < 2U * (ZZF_COUNT - 1U); i++) {
        arr[i] = EMPTY;  // IDs 3112..3999: never obtainable
    }
    const uint32_t es = spanish((const char *)(msg + GUI_PATH));
    arr[2U * (ZZF_COUNT - 1U)] = es != 0U ? NAME_ES : NAME_EN;
    arr[(2U * (ZZF_COUNT - 1U)) + 1U] = es != 0U ? DESC_ES : DESC_EN;
    *(const char ***)(msg + GUI_STRINGS) = arr;  // the old array stays allocated, as DE's (resident tables)
    *(uint32_t *)(msg + GUI_COUNT) = 2U * ZZF_COUNT;
    forge_log(FORGE_LOG_INFO, "zzf: items: item text %u -> %u strings (%s)", (unsigned)count,
              (2U * ZZF_COUNT), es != 0U ? "Spanish" : "English");
}

static uint32_t gui_load(void *self, uint32_t a1, uint32_t a2, uint32_t a3) {
    const uint32_t r = s_inner_load(self, a1, a2, a3);
    item_text((uint8_t *)self);
    return r;
}

// Called by the stub with the new rGUIMessage (r4). The first thread to get here builds ZZF's copy of that object's
// vtable and publishes it (release); until then, and for an object with another vtable, the object is left alone
// (it only misses ZZF's text).
enum { VT_NONE, VT_BUILDING, VT_READY };
static uint32_t s_vt_state;

__attribute__((used)) static void zzf_gui_new(uint32_t *obj) {
    const uint32_t vt = obj[0];
    uint32_t expected = VT_NONE;
    if (__atomic_load_n(&s_vt_state, __ATOMIC_ACQUIRE) == VT_NONE &&
        __atomic_compare_exchange_n(&s_vt_state, &expected, VT_BUILDING, false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) {
        const uint32_t *src = (const uint32_t *)(uintptr_t)(vt - 8U);
        for (uint32_t k = 0U; k < 2U + GUI_SLOTS; k++) {
            s_vt[k] = src[k];
        }
        s_inner_load = (GuiLoad)(uintptr_t)s_vt[2U + GUI_LOAD_SLOT];
        s_vt[2U + GUI_LOAD_SLOT] = (uint32_t)(uintptr_t)gui_load;
        s_vt_from = vt;
        __atomic_store_n(&s_vt_state, VT_READY, __ATOMIC_RELEASE);
        forge_log(FORGE_LOG_INFO, "zzf: items: text loads wrapped (vtable %08x, load %08x)", (unsigned)vt,
                  (unsigned)(uintptr_t)s_inner_load);
    }
    if (__atomic_load_n(&s_vt_state, __ATOMIC_ACQUIRE) == VT_READY && vt == s_vt_from) {
        obj[0] = (uint32_t)(uintptr_t)&s_vt[2];
    }
}

// Mid-function hook body: save what the factory may still use, call zzf_gui_new(r4), restore, then Forge's trampoline
// (the two displaced stores, then 0xb837ac). The jump reads the trampoline pc-relatively (no absolute address to
// relocate) and keeps every register.
__attribute__((naked)) static void gui_new_stub(void) {
    __asm__ volatile(
        "push {r0-r3, r12, lr}\n"
        "vpush {d0-d7}\n"
        "mov r0, r4\n"
        "bl zzf_gui_new\n"
        "vpop {d0-d7}\n"
        "pop {r0-r3, r12, lr}\n"
        "sub sp, sp, #4\n"
        "push {r0}\n"
        "ldr r0, 2f\n"
        "1: add r0, pc, r0\n"
        "ldr r0, [r0]\n"
        "str r0, [sp, #4]\n"
        "pop {r0, pc}\n"
        "2: .word zzf_gui_new_original - (1b + 8)\n");
}

static void text_init(void) {
    if (*at(GUI_NEW_HOOK) != GUI_NEW_W0 || *at(GUI_NEW_HOOK + 4U) != GUI_NEW_W1) {
        forge_log(FORGE_LOG_WARN, "zzf: items: no item text: the text factory is not GU 1.4.0's");
        return;
    }
    void *original = 0;
    (void)forge_hook_create((void *)(uintptr_t)(s_text + GUI_NEW_HOOK), (void *)gui_new_stub, &original);
    if (original == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: items: no item text: Forge could not hook the text factory");
        return;
    }
    zzf_gui_new_original = (uint32_t)(uintptr_t)original;
}

uint32_t items_ready(void) {
    return s_raised;
}

void items_init(uint32_t text) {
    s_text = text;
    for (uint32_t i = 0U; i < BOUNDS; i++) {
        const uint32_t w = *at(BOUND[i].site);
        if (w != BOUND[i].de_word) {
            forge_log(FORGE_LOG_WARN, "zzf: items off: main+%x holds %08x, not DE 5.0.0's item bound %08x",
                      (unsigned)BOUND[i].site, (unsigned)w, (unsigned)BOUND[i].de_word);
            return;
        }
    }
    if (*at(ITEM_LOAD) != ITEM_LOAD_W0 || *at(ITEM_LOAD + 4U) != ITEM_LOAD_W1) {
        forge_log(FORGE_LOG_WARN, "zzf: items off: the item table load is not GU 1.4.0's (another mod hooked it?)");
        return;
    }
    void *original = 0;
    (void)forge_hook_create((void *)(uintptr_t)(s_text + ITEM_LOAD), (void *)item_load, &original);
    if (original == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: items off: Forge could not hook the item table load");
        return;
    }
    s_load = (LoadFn)original;
    text_init();
    forge_log(FORGE_LOG_INFO, "zzf: items spike ready (bench only): table to ID %u once loaded",
              (ZZF_COUNT - 1U));
}
