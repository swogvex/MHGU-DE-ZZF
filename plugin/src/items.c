// ZZF's own items, part 1 (bench spike, D59/D65; built only with build_plugin.py --item-spike, never released).
// After Definitive Edition has appended its items to GU's item table (rItemData), ZZF grows the table to ID 4000 and
// raises DE's 27 item bounds to match. The new records 3112..4000 are byte copies of record 0 ("none"), made at run
// time: no game data ships with ZZF. Nothing is saved; no item can be obtained yet (docs/ai/design-items.md).
//
// How (verified on the bench, docs/ai unknowns U35): a Forge hook at the load function's entry 0x192340 (DE patches
// only its exit 0x19237c, never hook a DE site) calls the load, DE's append included, then appends as DE's gear.c
// tbl_append does: the class's allocator, a header {element size, count}, the old records copied, the old array freed.
// The bounds are `movw rX, #imm` words DE's IPS already raised, so their functions run interpreted and a direct
// write takes effect (forge_patch_* would log a WARN). They are raised only once the table is grown, and put back
// if a later load cannot be grown, so no code reads past the table.
#include "items.h"

#include "forge_api.h"

#define ITEM_LOAD 0x192340U
#define ITEM_LOAD_W0 0xe92d41f0U  // push {r4-r8, lr}
#define ITEM_LOAD_W1 0xe24dd018U  // sub sp, sp, #24
#define TBL_ALLOC 0x1848f8U       // rItemData's allocator (size, align)
#define TBL_FREE 0x184934U        // its free (the array's header)
#define TBL_COUNT 0x64U           // resource offsets (DE gear.c tbl_append)
#define TBL_ARRAY 0x6cU
#define RECORD 0x38U              // bytes per record in memory
#define HEADER 8U                 // {element size, count} before the array
#define DE_COUNT 3112U            // DE 5.0.0: GU's 2991 + 121
#define ZZF_COUNT 4001U           // IDs 0..4000
#define BOUNDS 27U
#define BOUND_LOW (DE_COUNT - 2U)  // DE's bounds are count - 2, - 1 or the count
#define MOVW_MASK 0x0ff00000U
#define MOVW 0x03000000U

typedef uint64_t (*LoadFn)(uint32_t a, uint32_t b, uint32_t c, uint32_t d);
typedef uint8_t *(*AllocFn)(uint32_t size, uint32_t align);
typedef void (*FreeFn)(uint8_t *base);

// DE's ITEM_BOUND_SITES (its module/build.py): `id - 1 <= n` checks, one loop over every ID, a per-item buffer.
static const uint32_t BOUND_SITE[BOUNDS] = {
    0x6f3df8U, 0x6f90f4U, 0x6fa504U, 0x6fa7ecU, 0x6fba28U, 0x6fcebcU, 0x6fcf98U, 0x6fcfb0U, 0x6fd020U,
    0x6fd0e0U, 0x6fd19cU, 0x7054e8U, 0x709438U, 0x7094ecU, 0x7094f4U, 0x72f2b0U, 0x72f890U, 0x72fa24U,
    0x72fbf4U, 0x744394U, 0x78d9e4U, 0x383f14U, 0x383f38U, 0x383f78U, 0x383f88U, 0x383f9cU, 0x383fd8U,
};

static uint32_t s_text;
static LoadFn s_load;
static uint32_t s_de_word[BOUNDS];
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
    for (uint32_t i = 0U; i < BOUNDS; i++) {
        *at(BOUND_SITE[i]) = raise != 0U ? with_imm16(s_de_word[i], imm16(s_de_word[i]) + (ZZF_COUNT - DE_COUNT))
                                         : s_de_word[i];
    }
    s_raised = raise;
}

static uint32_t grow(uint8_t *res) {
    const uint32_t count = *(uint32_t *)(res + TBL_COUNT);
    uint8_t *old = *(uint8_t **)(res + TBL_ARRAY);
    if (count == ZZF_COUNT && old != 0 && ((const uint32_t *)(old - HEADER))[1] == ZZF_COUNT) {
        return 1U;  // this table was already grown (a load that kept the resource)
    }
    if (count != DE_COUNT || old == 0) {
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
    *(uint8_t **)(res + TBL_ARRAY) = arr;
    *(uint32_t *)(res + TBL_COUNT) = ZZF_COUNT;
    ((FreeFn)(uintptr_t)(s_text + TBL_FREE))(old - HEADER);
    return 1U;
}

static uint64_t item_load(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    const uint64_t r = s_load(a, b, c, d);
    if (grow((uint8_t *)(uintptr_t)a) != 0U) {
        if (s_raised == 0U) {
            set_bounds(1U);
        }
        forge_log(FORGE_LOG_INFO, "zzf: items: table %u -> %u records, %u bounds raised", (unsigned)DE_COUNT,
                  (unsigned)ZZF_COUNT, (unsigned)BOUNDS);
    } else if (s_raised != 0U) {
        set_bounds(0U);
        forge_log(FORGE_LOG_WARN, "zzf: items off: bounds put back to Definitive Edition's");
    }
    return r;
}

void items_init(uint32_t text) {
    s_text = text;
    for (uint32_t i = 0U; i < BOUNDS; i++) {
        const uint32_t w = *at(BOUND_SITE[i]);
        if ((w & MOVW_MASK) != MOVW || imm16(w) < BOUND_LOW || imm16(w) > DE_COUNT) {
            forge_log(FORGE_LOG_WARN, "zzf: items off: main+%x holds %08x, not DE 5.0.0's item bound",
                      (unsigned)BOUND_SITE[i], (unsigned)w);
            return;
        }
        s_de_word[i] = w;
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
    forge_log(FORGE_LOG_INFO, "zzf: items spike ready (bench only): table to ID %u once loaded",
              (ZZF_COUNT - 1U));
}
