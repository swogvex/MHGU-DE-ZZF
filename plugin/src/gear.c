// ZZF's own weapons (S3.2a, D79): built in with items.c (tools/build_plugin.py), the weapons of gear/weapons.toml
// (gear_data.h). Today only the Great Sword (class 00).
//
// GU's weapon tables share the generic table loader items.c grows the item table through (the same code, checked
// in gumain: push {r4-r8, lr}; sub sp, sp, #24; 9 calls, the 7th the element allocator, the 5th its free; count at
// res+0x64, array at res+0x6c, {u32 element size, u32 count} before it). As Definitive Edition 6.0.1's gear.c
// tbl_append (GPL-3.0-or-later), a hook at each loader appends ZZF's records once GU's load returns: a larger array
// from the class's own allocator, the old records copied, the old array freed. Unlike DE, ZZF's records are made at
// run time from a game weapon's (the template) records, so no game data ships with ZZF:
//   weapon00BaseData   one record per weapon ID (mIndex = ID = record index): the template's, its ID set and its
//                      upgrade tree cleared (the weapon is forged, never upgraded into);
//   weapon00LevelData  one row per level: the template's rows, row number and weapon ID set;
//   weapon00MsgData    the name index, one record per ID (mIndex);
//   weaponCreateW00    the forge recipe: the template's (its first material kept as the recipe's key), ZZF's
//                      materials in slots 1..3;
//   weaponProcessW00   one record per level: the template's, level 1 without materials (no parent).
// Record layouts in memory: DE notes/gear-weapons.md sections 1, 2, 4 and 5 (from GU's parse functions). The names
// (weapon00MsgData_<lang> GMD, 6 strings per ID) come through items.c's text hook (gear_text).
#include "gear.h"

#include <stdint.h>

#include "forge_api.h"
#include "gear_data.h"

#if ZZF_WEAPON_N == 0
// a build with ZZF items but no weapon of its own
void gear_init(uint32_t text) {
    (void)text;
}
void gear_text(uint8_t *msg, GearAlloc alloc, uint32_t es) {
    (void)msg;
    (void)alloc;
    (void)es;
}
uint32_t gear_ready(void) {
    return 0U;
}
#else

#define TBL_COUNT 0x64U
#define TBL_ARRAY 0x6cU
#define TBL_PATH 0x8U
#define HEADER 8U
#define LOAD_W0 0xe92d41f0U  // push {r4-r8, lr}
#define LOAD_W1 0xe24dd018U  // sub sp, sp, #24
#define MSG_STRINGS 6U       // per weapon: name and description at three levels (DE notes/gear-weapons.md 5)
#define PATH_SCAN 64U

typedef struct {
    uint32_t load;   // the class's table load (entry hooked)
    uint32_t alloc;  // its element allocator (size, align) and free (the array's header)
    uint32_t free;
    uint32_t size;  // bytes per record in memory
    const char *path;
} Table;
typedef uint64_t (*LoadFn)(uint32_t a, uint32_t b, uint32_t c, uint32_t d);
typedef uint8_t *(*AllocFn)(uint32_t size, uint32_t align);
typedef void (*FreeFn)(uint8_t *base);

enum { T_BASE, T_LEVEL, T_MSG, T_CREATE, T_PROCESS, TABLES };

static uint32_t s_text;
static LoadFn s_load[TABLES];
static uint32_t s_base_in;  // 1 once the base table holds ZZF's weapons

uint32_t gear_ready(void) {
    return s_base_in;
}

static uint32_t rd16(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8U);
}

static uint32_t rd32(const uint8_t *p) {
    return rd16(p) | (rd16(p + 2) << 16U);
}

static void wr16(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8U);
}

static void wr32(uint8_t *p, uint32_t v) {
    wr16(p, v);
    wr16(p + 2, v >> 16U);
}

static void copy(uint8_t *to, const uint8_t *from, uint32_t n) {  // no memcpy in a freestanding plugin
    for (uint32_t i = 0U; i < n; i++) {
        to[i] = from[i];
    }
}

// The tables (gumain; DE gear_hooks.txt names their load exits at load + 0x3c). Path suffixes as DE matches them.
static Table table(uint32_t k) {
    switch (k) {
        case T_BASE:
            return (Table){0x12f5bcU, 0xf55c8U, 0xf5604U, 40U, "table\\weapon00BaseData"};
        case T_LEVEL:
            return (Table){0x12fa94U, 0xf6f18U, 0xf6f54U, 20U, "table\\weapon00LevelData"};
        case T_MSG:
            return (Table){0x12ff5cU, 0xf7aecU, 0xf7b28U, 8U, "table\\weapon00MsgData"};
        case T_CREATE:
            return (Table){0x4ca0c4U, 0x4bd8a4U, 0x4bd8e0U, 44U, "table\\weaponCreateW00"};
        default:
            return (Table){0x4ca540U, 0x4bed0cU, 0x4bed48U, 36U, "table\\weaponProcessW00"};
    }
}

// 1 if the resource's path (res+0x8) ends with `suffix`
static uint32_t path_ends(const uint8_t *res, const char *suffix) {
    const char *p = (const char *)(res + TBL_PATH);
    uint32_t lp = 0U;
    uint32_t ls = 0U;
    while (lp < PATH_SCAN && p[lp] != '\0') {
        lp++;
    }
    while (suffix[ls] != '\0') {
        ls++;
    }
    if (ls > lp) {
        return 0U;
    }
    for (uint32_t i = 0U; i < ls; i++) {
        if (p[lp - ls + i] != suffix[i]) {
            return 0U;
        }
    }
    return 1U;
}

// A loaded table as GU left it: which table, its records, how many, bytes each.
typedef struct {
    uint32_t k;
    const uint8_t *arr;
    uint32_t n;
    uint32_t size;
} View;

// The weapon field of record r (create: +6 u16 mNo; process: +4 u16 mNo; level: +8 u8 mNo).
static uint32_t weapon_of(uint32_t k, const uint8_t *r) {
    if (k == T_CREATE) {
        return rd16(r + 6);
    }
    return k == T_PROCESS ? rd16(r + 4) : r[8];
}

static const uint8_t *rec(const View *v, uint32_t i) {
    return v->arr + (i * v->size);
}

static uint32_t count_of(const View *v, uint32_t id) {
    uint32_t c = 0U;
    for (uint32_t i = 0U; i < v->n; i++) {
        c += weapon_of(v->k, rec(v, i)) == id ? 1U : 0U;
    }
    return c;
}

// The first record of weapon `id`, or 0.
static const uint8_t *first_of(const View *v, uint32_t id) {
    for (uint32_t i = 0U; i < v->n; i++) {
        if (weapon_of(v->k, rec(v, i)) == id) {
            return rec(v, i);
        }
    }
    return 0;
}

// How many records ZZF adds (its own weapons' and the templates' records), 0 when the table holds ours already.
static uint32_t added(const View *v) {
    if (v->k == T_BASE || v->k == T_MSG) {
        return v->n == GU_W00 ? ZZF_WEAPON_N : 0U;  // a record per ID: only onto GU's exact table
    }
    if (v->n == 0U || s_base_in == 0U) {
        return 0U;  // the other tables only once the base holds ZZF's weapons: no recipe without stats
    }
    if (v->k == T_CREATE && v->n != GU_CREATE[0]) {
        return 0U;  // a recipe's number is its smithy bit: only onto GU's exact table, so ZZF's stay below 160
    }
    uint32_t add = 0U;
    for (uint32_t w = 0U; w < ZZF_WEAPON_N; w++) {
        if (count_of(v, WEAPON_ID[w]) != 0U) {
            return 0U;  // a reload that kept the resource
        }
        add += v->k == T_CREATE ? 1U : count_of(v, WEAPON_TEMPLATE[w]);
    }
    return add;
}

// Base and name index: the template's record with weapon w's ID.
static void fill_one(const View *v, uint32_t w, uint8_t *to) {
    copy(to, rec(v, WEAPON_TEMPLATE[w]), v->size);
    wr32(to + 4, WEAPON_ID[w]);  // mIndex
    if (v->k == T_BASE) {
        for (uint32_t i = 28U; i < 38U; i++) {
            to[i] = 0U;  // mDeriveLv[5], mDeriveID[5]: no upgrade from this weapon
        }
    }
}

// The forge recipe: the template's (or, for a weapon only upgraded into, record 0 without materials), weapon w's
// materials in slots 1..3.
static void fill_create(const View *v, uint32_t w, uint8_t *to) {
    const uint8_t *src = first_of(v, WEAPON_TEMPLATE[w]);
    copy(to, src != 0 ? src : v->arr, v->size);
    wr16(to + 4, 1U);            // mLv
    wr16(to + 6, WEAPON_ID[w]);  // mNo
    wr16(to + 8, 0U);            // mDispFlag
    if (src == 0) {
        for (uint32_t i = 10U; i < 26U; i++) {
            to[i] = 0U;
        }
    }
    for (uint32_t m = 0U; m < WEAPON_MATERIALS; m++) {
        wr16(to + 12U + (2U * m), WEAPON_MATERIAL[w][m][0]);  // mItem[1..3]
        to[19U + m] = (uint8_t)WEAPON_MATERIAL[w][m][1];       // mNum[1..3]
        to[23U + m] = 0U;                                       // mKey[1..3]
    }
}

// Levels and upgrades: the template's rows with weapon w's ID (levels: row numbers from `row`; upgrades: level 1
// without materials, as the weapon has no parent). Returns how many.
static uint32_t fill_rows(const View *v, uint32_t w, uint8_t *to, uint32_t row) {
    uint32_t c = 0U;
    for (uint32_t i = 0U; i < v->n; i++) {
        if (weapon_of(v->k, rec(v, i)) != WEAPON_TEMPLATE[w]) {
            continue;
        }
        uint8_t *e = to + (c * v->size);
        copy(e, rec(v, i), v->size);
        c++;
        if (v->k == T_LEVEL) {
            wr32(e + 4, row + c - 1U);  // mIndex = row number
            e[8] = WEAPON_ID[w];
            continue;
        }
        wr16(e + 4, WEAPON_ID[w]);
        for (uint32_t b = 8U; rd16(e + 6) == 1U && b < 20U; b++) {
            e[b] = 0U;  // level 1: mItem[4], mNum[4]
        }
    }
    return c;
}

// Weapon w's records, written from `to` on (row: the first one's record number); returns how many.
static uint32_t fill(const View *v, uint32_t w, uint8_t *to, uint32_t row) {
    if (v->k == T_BASE || v->k == T_MSG) {
        fill_one(v, w, to);
        return 1U;
    }
    if (v->k == T_CREATE) {
        fill_create(v, w, to);
        return 1U;
    }
    return fill_rows(v, w, to, row);
}

static void append(uint32_t k, uint8_t *res) {
    const Table t = table(k);
    if (path_ends(res, t.path) == 0U) {
        return;  // another file of the class (another weapon class's create or process table)
    }
    const uint32_t n = *(uint32_t *)(res + TBL_COUNT);
    uint8_t *old = *(uint8_t **)(res + TBL_ARRAY);
    if (old == 0 || rd32(old - HEADER) != t.size || rd32(old - HEADER + 4U) != n) {
        forge_log(FORGE_LOG_WARN, "zzf: gear: %s: not the table ZZF expects: nothing added", t.path);
        return;
    }
    const View v = {k, old, n, t.size};
    if (k == T_BASE && n == GU_W00 + ZZF_WEAPON_N) {
        s_base_in = 1U;  // a reload that kept the resource
    }
    const uint32_t add = added(&v);
    if (add == 0U) {
        forge_log(FORGE_LOG_INFO, "zzf: gear: %s: %u records, nothing added (ZZF's already in, or not GU's count)",
                  t.path, (unsigned)n);
        return;
    }
    uint8_t *base = ((AllocFn)(uintptr_t)(s_text + t.alloc))(((n + add) * t.size) + HEADER, 16U);
    if (base == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: gear: %s: no memory: nothing added", t.path);
        return;
    }
    wr32(base, t.size);
    wr32(base + 4, n + add);
    uint8_t *arr = base + HEADER;
    copy(arr, old, n * t.size);
    uint32_t at = n;
    for (uint32_t w = 0U; w < ZZF_WEAPON_N; w++) {
        at += fill(&v, w, arr + (at * t.size), at);
    }
    *(uint8_t **)(res + TBL_ARRAY) = arr;
    *(uint32_t *)(res + TBL_COUNT) = at;
    if (k == T_BASE) {
        s_base_in = 1U;
    }
    ((FreeFn)(uintptr_t)(s_text + t.free))(old - HEADER);
    forge_log(FORGE_LOG_INFO, "zzf: gear: %s: %u -> %u records (weapon %u copies weapon %u)", t.path, (unsigned)n,
              (unsigned)at, (unsigned)WEAPON_ID[0], (unsigned)WEAPON_TEMPLATE[0]);
}

#define LOADER(name, k)                                                    \
    static uint64_t name(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { \
        const uint64_t r = s_load[k](a, b, c, d);                          \
        append(k, (uint8_t *)(uintptr_t)a);                                \
        return r;                                                          \
    }
LOADER(load_base, T_BASE)
LOADER(load_level, T_LEVEL)
LOADER(load_msg, T_MSG)
LOADER(load_create, T_CREATE)
LOADER(load_process, T_PROCESS)

// ---- names: weapon00MsgData_<lang> GMD, 6 strings per weapon ID (an rGUIMessage: items.c's text hook) ----
#define GUI_COUNT 0x88U
#define GUI_STRINGS 0x98U
static const char EMPTY[] = "";

// 1 if the resource's path holds `part`
static uint32_t path_has(const uint8_t *res, const char *part) {
    const char *p = (const char *)(res + TBL_PATH);
    for (uint32_t i = 0U; i < PATH_SCAN && p[i] != '\0'; i++) {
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

void gear_text(uint8_t *msg, GearAlloc alloc, uint32_t es) {
    if (path_has(msg, "weapon00MsgData_") == 0U) {
        return;
    }
    const uint32_t count = *(uint32_t *)(msg + GUI_COUNT);
    const char **old = *(const char ***)(msg + GUI_STRINGS);
    const uint32_t want = MSG_STRINGS * (GU_W00 + ZZF_WEAPON_N);
    if (count != MSG_STRINGS * GU_W00 || old == 0) {
        forge_log(FORGE_LOG_INFO, "zzf: gear: weapon00 names: %u strings, not GU's %u: none added", (unsigned)count,
                  MSG_STRINGS * GU_W00);
        return;
    }
    const char **arr = alloc(msg, want * sizeof(char *));
    if (arr == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: gear: weapon00 names: no memory: none added");
        return;
    }
    for (uint32_t i = 0U; i < count; i++) {
        arr[i] = old[i];
    }
    for (uint32_t i = count; i < want; i++) {
        arr[i] = EMPTY;
    }
    for (uint32_t w = 0U; w < ZZF_WEAPON_N; w++) {
        const uint32_t at = MSG_STRINGS * WEAPON_ID[w];
        const char *name = WEAPON_TEXT + WEAPON_TEXT_AT[w][es != 0U ? 2U : 0U];
        const char *desc = WEAPON_TEXT + WEAPON_TEXT_AT[w][es != 0U ? 3U : 1U];
        for (uint32_t s = 0U; at + s < want && s < MSG_STRINGS; s++) {
            arr[at + s] = (s & 1U) == 0U ? name : desc;  // the same name at every level (A, B, C)
        }
    }
    *(const char ***)(msg + GUI_STRINGS) = arr;  // the old array stays allocated, as items.c and DE do
    *(uint32_t *)(msg + GUI_COUNT) = want;
    forge_log(FORGE_LOG_INFO, "zzf: gear: weapon00 names %u -> %u strings (%s)", (unsigned)count, (unsigned)want,
              es != 0U ? "Spanish" : "English");
}

void gear_init(uint32_t text) {
    s_text = text;
    for (uint32_t k = 0U; k < TABLES; k++) {
        const Table t = table(k);
        const volatile uint32_t *p = (const volatile uint32_t *)(uintptr_t)(s_text + t.load);
        if (p[0] != LOAD_W0 || p[1] != LOAD_W1) {
            forge_log(FORGE_LOG_WARN, "zzf: gear off: the %s load is not GU 1.4.0's", t.path);
            return;
        }
    }
    // one call per loader: a table of their addresses would need data relocations. The base last, and only with
    // the others in: without its records no other table gets ZZF's weapons (no recipe for a weapon with no stats)
    void *orig[TABLES] = {0, 0, 0, 0, 0};
    (void)forge_hook_create((void *)(uintptr_t)(s_text + table(T_LEVEL).load), (void *)load_level, &orig[T_LEVEL]);
    (void)forge_hook_create((void *)(uintptr_t)(s_text + table(T_MSG).load), (void *)load_msg, &orig[T_MSG]);
    (void)forge_hook_create((void *)(uintptr_t)(s_text + table(T_CREATE).load), (void *)load_create,
                            &orig[T_CREATE]);
    (void)forge_hook_create((void *)(uintptr_t)(s_text + table(T_PROCESS).load), (void *)load_process,
                            &orig[T_PROCESS]);
    uint32_t ok = 0U;
    for (uint32_t k = 0U; k < TABLES; k++) {
        s_load[k] = (LoadFn)orig[k];
        ok += orig[k] != 0 ? 1U : 0U;
    }
    if (ok == TABLES - 1U) {
        (void)forge_hook_create((void *)(uintptr_t)(s_text + table(T_BASE).load), (void *)load_base,
                                &orig[T_BASE]);
        s_load[T_BASE] = (LoadFn)orig[T_BASE];
        ok += orig[T_BASE] != 0 ? 1U : 0U;
    }
    // a hooked table without the base only runs the game's load: nothing is added
    forge_log(ok == TABLES ? FORGE_LOG_INFO : FORGE_LOG_WARN, "zzf: gear%s: %u weapon(s), %u of %u table loads hooked",
              ok == TABLES ? "" : " off", (unsigned)ZZF_WEAPON_N, (unsigned)ok, (unsigned)TABLES);
}
#endif
