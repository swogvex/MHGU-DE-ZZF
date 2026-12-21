// ZZF's own weapons (S3.2a, D79) and armour (S3.2e, D83): built in with items.c (tools/build_plugin.py), the pieces of
// gear/weapons.toml and gear/armor.toml (gear_data.h). Weapons: today only the Great Sword (class 00).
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
//   armorSeriesData    one record per series ID: the template's, its ID and sort set;
//   armorCreateA00..04 per part, the forge recipe: the template's (key material kept), ZZF's materials in slots
//                      1..3 (a part the template has no recipe for gets none);
//   armorProcessA00    the template's level rows with ZZF's ID.
// Record layouts in memory: DE notes/gear-weapons.md sections 1, 2, 4 and 5, and for armour GU's parse functions
// 0xd75fc, 0x4a8c68, 0x4aa02c (research-s3.2.md, S3.2e). The names (weapon00MsgData_<lang> GMD, 6 strings per ID;
// armorSeriesData_<lang>, 10 per series) come through items.c's text hook (gear_text).
#include "gear.h"

#include <stdint.h>

#include "forge_api.h"
#include "gear_data.h"
#include "gear_save.h"

#if ZZF_WEAPON_N == 0 && ZZF_ARMOR_N == 0
// a build with ZZF items but no gear of its own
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
#define SERIES_STRINGS 10U   // per armour series: 5 part names, then 5 descriptions ([V] armorSeriesData_spa)
#define PARTS 5U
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

enum { T_BASE, T_LEVEL, T_MSG, T_CREATE, T_PROCESS, T_SERIES, T_ACREATE, T_APROCESS, TABLES };

static uint32_t s_text;
static LoadFn s_load[TABLES];
static uint32_t s_base_in;    // 1 once the base table holds ZZF's weapons
static uint32_t s_series_in;  // 1 once the armour series table holds ZZF's armour

uint32_t gear_ready(void) {
    return (s_base_in != 0U ? GEAR_WEAPONS : 0U) | (s_series_in != 0U ? GEAR_ARMOUR : 0U);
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
        case T_PROCESS:
            return (Table){0x4ca540U, 0x4bed0cU, 0x4bed48U, 36U, "table\\weaponProcessW00"};
        case T_SERIES:
            return (Table){0x129958U, 0xd4768U, 0xd47a4U, 140U, "table\\armorSeriesData"};
        case T_ACREATE:  // one loader for the five parts' files (part_of)
            return (Table){0x4bfea4U, 0x4a7f4cU, 0x4a7f88U, 48U, "table\\armorCreateA0"};
        default:
            return (Table){0x4c0324U, 0x4a94f8U, 0x4a9534U, 44U, "table\\armorProcessA00"};
    }
}

// The part (0 head .. 4 legs) of an armorCreateA0N resource, PARTS when another file.
static const char *create_path(uint32_t part) {
    switch (part) {
        case 0U:
            return "table\\armorCreateA00";
        case 1U:
            return "table\\armorCreateA01";
        case 2U:
            return "table\\armorCreateA02";
        case 3U:
            return "table\\armorCreateA03";
        default:
            return "table\\armorCreateA04";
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

// A loaded table as GU left it: which table, its records, how many, bytes each (and an armour recipe file's part).
typedef struct {
    uint32_t k;
    const uint8_t *arr;
    uint32_t n;
    uint32_t size;
    uint32_t part;
} View;

static uint32_t is_armor(uint32_t k) {
    return k >= T_SERIES ? 1U : 0U;
}

// ZZF's pieces of a table's kind: how many, piece w's ID, its template.
static uint32_t pieces(uint32_t k) {
    return is_armor(k) != 0U ? ZZF_ARMOR_N : ZZF_WEAPON_N;  // NOLINT(bugprone-branch-clone): equal in some builds
}

static uint32_t id_at(uint32_t k, uint32_t w) {
#if ZZF_ARMOR_N > 0
    if (is_armor(k) != 0U) {
        return ARMOR_ID[w];
    }
#endif
#if ZZF_WEAPON_N > 0
    return is_armor(k) == 0U ? WEAPON_ID[w] : 0U;
#else
    (void)k;
    (void)w;
    return 0U;
#endif
}

static uint32_t template_at(uint32_t k, uint32_t w) {
#if ZZF_ARMOR_N > 0
    if (is_armor(k) != 0U) {
        return ARMOR_TEMPLATE[w];
    }
#endif
#if ZZF_WEAPON_N > 0
    return is_armor(k) == 0U ? WEAPON_TEMPLATE[w] : 0U;
#else
    (void)k;
    (void)w;
    return 0U;
#endif
}

// Forge material m of piece w: j 0 the item, 1 the count.
static uint32_t material(uint32_t k, uint32_t w, uint32_t m, uint32_t j) {
#if ZZF_ARMOR_N > 0
    if (is_armor(k) != 0U) {
        return ARMOR_MATERIAL[w][m][j];
    }
#endif
#if ZZF_WEAPON_N > 0
    return is_armor(k) == 0U ? WEAPON_MATERIAL[w][m][j] : 0U;
#else
    (void)k;
    (void)w;
    (void)m;
    (void)j;
    return 0U;
#endif
}

// shortcut: an armour recipe or level row is the template's only when the template is its first series ID (true of
// Leather, [V] dump); a template named in slots 2..4 gets no copy, add a match on all four before such a template.
// The piece a record is of (weapon create: +6 u16 mNo; weapon process, armour recipe and level rows: +4 u16, the first
// of the record's four armour IDs; series: +4 u32; weapon level: +8 u8 mNo).
static uint32_t weapon_of(uint32_t k, const uint8_t *r) {
    if (k == T_CREATE) {
        return rd16(r + 6);
    }
    if (k == T_SERIES) {
        return rd32(r + 4);
    }
    return k == T_PROCESS || k == T_ACREATE || k == T_APROCESS ? rd16(r + 4) : r[8];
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

// GU's exact record count for a table whose record number means something (an ID, a smithy mark), else 0.
static uint32_t exact_count(const View *v) {
    switch (v->k) {
        case T_BASE:
        case T_MSG:
            return GU_W00;
        case T_CREATE:
            return GU_CREATE[0];
        case T_SERIES:
            return GU_ARMOR;
        case T_ACREATE:
            return GU_ACREATE[v->part];
        default:
            return 0U;
    }
}

// How many records ZZF adds (its own pieces' and the templates' records), 0 when the table holds ours already.
static uint32_t added(const View *v) {
    const uint32_t exact = exact_count(v);
    if (exact != 0U && v->n != exact) {
        return 0U;  // a record number is an ID or a smithy mark: only onto GU's exact table
    }
    if (v->k == T_BASE || v->k == T_MSG || v->k == T_SERIES) {
        return pieces(v->k);  // a record per ID
    }
    if (v->n == 0U || (is_armor(v->k) != 0U ? s_series_in : s_base_in) == 0U) {
        return 0U;  // the other tables only once the base holds ZZF's pieces: no recipe without stats
    }
    uint32_t add = 0U;
    for (uint32_t w = 0U; w < pieces(v->k); w++) {
        if (count_of(v, id_at(v->k, w)) != 0U) {
            return 0U;  // a reload that kept the resource
        }
        const uint32_t from = count_of(v, template_at(v->k, w));
        if (v->k == T_CREATE) {
            add += 1U;  // a recipe for every weapon
        } else if (v->k == T_ACREATE) {
            add += from != 0U ? 1U : 0U;  // a part's recipe only when the template has one
        } else {
            add += from;
        }
    }
    return add;
}

// Base and name index: the template's record with weapon w's ID.
static void fill_one(const View *v, uint32_t w, uint8_t *to) {
    copy(to, rec(v, template_at(v->k, w)), v->size);
    wr32(to + 4, id_at(v->k, w));  // mIndex
    if (v->k == T_BASE) {
        for (uint32_t i = 28U; i < 38U; i++) {
            to[i] = 0U;  // mDeriveLv[5], mDeriveID[5]: no upgrade from this weapon
        }
    }
}

// The forge recipe: the template's (or, for a weapon only upgraded into, record 0 without materials), weapon w's
// materials in slots 1..3.
static void fill_create(const View *v, uint32_t w, uint8_t *to) {
    const uint8_t *src = first_of(v, template_at(v->k, w));
    copy(to, src != 0 ? src : v->arr, v->size);
    wr16(to + 4, 1U);                 // mLv
    wr16(to + 6, id_at(v->k, w));  // mNo
    wr16(to + 8, 0U);            // mDispFlag
    if (src == 0) {
        for (uint32_t i = 10U; i < 26U; i++) {
            to[i] = 0U;
        }
    }
    for (uint32_t m = 0U; m < WEAPON_MATERIALS; m++) {
        wr16(to + 12U + (2U * m), material(T_CREATE, w, m, 0U));  // mItem[1..3]
        to[19U + m] = (uint8_t)material(T_CREATE, w, m, 1U);       // mNum[1..3]
        to[23U + m] = 0U;                                           // mKey[1..3]
    }
}

// An armour recipe or level row names up to four series at +4..+10: ZZF's alone, so no game series gets a second row.
static void set_ids(uint8_t *r, uint32_t id) {
    for (uint32_t s = 0U; s < 4U; s++) {
        wr16(r + 4U + (2U * s), s == 0U ? id : 0U);
    }
}

// Armour: the series record (ID and sort set), a part's recipe (IDs {ID, 0, 0, 0}, ZZF's materials in slots 1..3 at
// +16.. / counts +0x17.. / keys +0x1b..) or the level rows (IDs {ID, 0, 0, 0}). Returns how many records.
static uint32_t fill_armor(const View *v, uint32_t w, uint8_t *to) {
    const uint32_t id = id_at(v->k, w);
    const uint8_t *src = first_of(v, template_at(v->k, w));
    if (v->k == T_SERIES) {
        copy(to, src != 0 ? src : v->arr, v->size);  // never short: a series record per ID
        wr32(to + 4, id);
        wr16(to + 8, id);  // sort = ID, as DE's
        return 1U;
    }
    if (v->k == T_ACREATE) {
        if (src == 0) {
            return 0U;
        }
        copy(to, src, v->size);
        set_ids(to, id);
        for (uint32_t m = 0U; m < WEAPON_MATERIALS; m++) {
            wr16(to + 16U + (2U * m), material(T_ACREATE, w, m, 0U));
            to[0x17U + m] = (uint8_t)material(T_ACREATE, w, m, 1U);
            to[0x1bU + m] = 0U;
        }
        return 1U;
    }
    uint32_t c = 0U;
    for (uint32_t i = 0U; i < v->n; i++) {
        if (weapon_of(v->k, rec(v, i)) == template_at(v->k, w)) {
            uint8_t *e = to + (c * v->size);
            copy(e, rec(v, i), v->size);
            set_ids(e, id);
            c++;
        }
    }
    return c;
}

// Levels and upgrades: the template's rows with weapon w's ID (levels: row numbers from `row`; upgrades: level 1
// without materials, as the weapon has no parent). Returns how many.
static uint32_t fill_rows(const View *v, uint32_t w, uint8_t *to, uint32_t row) {
    uint32_t c = 0U;
    for (uint32_t i = 0U; i < v->n; i++) {
        if (weapon_of(v->k, rec(v, i)) != template_at(v->k, w)) {
            continue;
        }
        uint8_t *e = to + (c * v->size);
        copy(e, rec(v, i), v->size);
        c++;
        if (v->k == T_LEVEL) {
            wr32(e + 4, row + c - 1U);  // mIndex = row number
            e[8] = (uint8_t)id_at(v->k, w);
            continue;
        }
        wr16(e + 4, id_at(v->k, w));
        for (uint32_t b = 8U; rd16(e + 6) == 1U && b < 20U; b++) {
            e[b] = 0U;  // level 1: mItem[4], mNum[4]
        }
    }
    return c;
}

// Piece w's records, written from `to` on (row: the first one's record number); returns how many.
static uint32_t fill(const View *v, uint32_t w, uint8_t *to, uint32_t row) {
    if (is_armor(v->k) != 0U) {
        return fill_armor(v, w, to);
    }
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
    uint32_t part = 0U;
    while (k == T_ACREATE && part < PARTS && path_ends(res, create_path(part)) == 0U) {
        part++;
    }
    if (part == PARTS || (k != T_ACREATE && path_ends(res, t.path) == 0U)) {
        return;  // another file of the class (another weapon class's create or process table)
    }
    const char *name = k == T_ACREATE ? create_path(part) : t.path;
    const uint32_t n = *(uint32_t *)(res + TBL_COUNT);
    uint8_t *old = *(uint8_t **)(res + TBL_ARRAY);
    if (old == 0 || rd32(old - HEADER) != t.size || rd32(old - HEADER + 4U) != n) {
        forge_log(FORGE_LOG_WARN, "zzf: gear: %s: not the table ZZF expects: nothing added", name);
        return;
    }
    const View v = {k, old, n, t.size, part};
    if (k == T_BASE && n == GU_W00 + ZZF_WEAPON_N) {
        s_base_in = 1U;  // a reload that kept the resource
    }
    if (k == T_SERIES && n == GU_ARMOR + ZZF_ARMOR_N) {
        s_series_in = 1U;
    }
    const uint32_t add = added(&v);
    if (add == 0U) {
        forge_log(FORGE_LOG_INFO, "zzf: gear: %s: %u records, nothing added (ZZF's already in, or not GU's count)",
                  name, (unsigned)n);
        return;
    }
    uint8_t *base = ((AllocFn)(uintptr_t)(s_text + t.alloc))(((n + add) * t.size) + HEADER, 16U);
    if (base == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: gear: %s: no memory: nothing added", name);
        return;
    }
    wr32(base, t.size);
    wr32(base + 4, n + add);
    uint8_t *arr = base + HEADER;
    copy(arr, old, n * t.size);
    uint32_t at = n;
    for (uint32_t w = 0U; w < pieces(k); w++) {
        at += fill(&v, w, arr + (at * t.size), at);
    }
    *(uint8_t **)(res + TBL_ARRAY) = arr;
    *(uint32_t *)(res + TBL_COUNT) = at;
    s_base_in = k == T_BASE ? 1U : s_base_in;
    s_series_in = k == T_SERIES ? 1U : s_series_in;
    ((FreeFn)(uintptr_t)(s_text + t.free))(old - HEADER);
    forge_log(FORGE_LOG_INFO, "zzf: gear: %s: %u -> %u records (%s %u copies %u)",
              name, (unsigned)n, (unsigned)at,
              is_armor(k) != 0U ? "armour" : "weapon", (unsigned)id_at(k, 0U), (unsigned)template_at(k, 0U));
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
LOADER(load_series, T_SERIES)
LOADER(load_acreate, T_ACREATE)
LOADER(load_aprocess, T_APROCESS)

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

// GU's name list of a kind grown by ZZF's IDs (per ID `per` strings, each set by put), or left alone.
typedef void (*PutFn)(const char **arr, uint32_t w, uint32_t es);

static void grow_text(uint8_t *msg, GearAlloc alloc, const char *what, uint32_t gu, uint32_t n, uint32_t per,
                      PutFn put, uint32_t es) {
    const uint32_t count = *(uint32_t *)(msg + GUI_COUNT);
    const char **old = *(const char ***)(msg + GUI_STRINGS);
    const uint32_t want = per * (gu + n);
    if (count != per * gu || old == 0) {
        forge_log(FORGE_LOG_INFO, "zzf: gear: %s names: %u strings, not GU's %u: none added", what, (unsigned)count,
                  (unsigned)(per * gu));
        return;
    }
    const char **arr = alloc(msg, want * sizeof(char *));
    if (arr == 0) {
        forge_log(FORGE_LOG_WARN, "zzf: gear: %s names: no memory: none added", what);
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
    *(const char ***)(msg + GUI_STRINGS) = arr;  // the old array stays allocated, as items.c and DE do
    *(uint32_t *)(msg + GUI_COUNT) = want;
    forge_log(FORGE_LOG_INFO, "zzf: gear: %s names %u -> %u strings (%s)", what, (unsigned)count, (unsigned)want,
              es != 0U ? "Spanish" : "English");
}

#if ZZF_WEAPON_N > 0
// IDs run from GU's count with no gap (make_gear.py): weapon w's strings are inside the grown list.
static void put_weapon(const char **arr, uint32_t w, uint32_t es) {
    const uint32_t at = MSG_STRINGS * WEAPON_ID[w];
    const char *name = WEAPON_TEXT + WEAPON_TEXT_AT[w][es != 0U ? 2U : 0U];
    const char *desc = WEAPON_TEXT + WEAPON_TEXT_AT[w][es != 0U ? 3U : 1U];
    for (uint32_t s = 0U; s < MSG_STRINGS; s++) {
        arr[at + s] = (s & 1U) == 0U ? name : desc;  // the same name at every level (A, B, C)
    }
}
#endif

#if ZZF_ARMOR_N > 0
static void put_armor(const char **arr, uint32_t w, uint32_t es) {
    const uint32_t at = SERIES_STRINGS * ARMOR_ID[w];
    for (uint32_t p = 0U; p < PARTS; p++) {
        arr[at + p] = ARMOR_TEXT + ARMOR_TEXT_AT[w][es != 0U ? 2U : 0U][p];
        arr[at + PARTS + p] = ARMOR_TEXT + ARMOR_TEXT_AT[w][es != 0U ? 3U : 1U][p];
    }
}
#endif

void gear_text(uint8_t *msg, GearAlloc alloc, uint32_t es) {
#if ZZF_WEAPON_N > 0
    if (path_has(msg, "weapon00MsgData_") != 0U) {
        grow_text(msg, alloc, "weapon00", GU_W00, ZZF_WEAPON_N, MSG_STRINGS, put_weapon, es);
    }
#endif
#if ZZF_ARMOR_N > 0
    if (path_has(msg, "armorSeriesData_") != 0U) {
        grow_text(msg, alloc, "armour", GU_ARMOR, ZZF_ARMOR_N, SERIES_STRINGS, put_armor, es);
    }
#endif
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
    // one call per loader: a table of their addresses would need data relocations. The two ID tables (weapon base,
    // armour series) last, and only with every other in: without their records no other table gets ZZF's pieces (no
    // recipe for a piece with no stats)
    void *orig[TABLES] = {0, 0, 0, 0, 0, 0, 0, 0};
    (void)forge_hook_create((void *)(uintptr_t)(s_text + table(T_LEVEL).load), (void *)load_level, &orig[T_LEVEL]);
    (void)forge_hook_create((void *)(uintptr_t)(s_text + table(T_MSG).load), (void *)load_msg, &orig[T_MSG]);
    (void)forge_hook_create((void *)(uintptr_t)(s_text + table(T_CREATE).load), (void *)load_create,
                            &orig[T_CREATE]);
    (void)forge_hook_create((void *)(uintptr_t)(s_text + table(T_PROCESS).load), (void *)load_process,
                            &orig[T_PROCESS]);
    (void)forge_hook_create((void *)(uintptr_t)(s_text + table(T_ACREATE).load), (void *)load_acreate,
                            &orig[T_ACREATE]);
    (void)forge_hook_create((void *)(uintptr_t)(s_text + table(T_APROCESS).load), (void *)load_aprocess,
                            &orig[T_APROCESS]);
    uint32_t ok = 0U;
    for (uint32_t k = 0U; k < TABLES; k++) {
        s_load[k] = (LoadFn)orig[k];
        ok += orig[k] != 0 ? 1U : 0U;
    }
    if (ok == TABLES - 2U) {
        (void)forge_hook_create((void *)(uintptr_t)(s_text + table(T_BASE).load), (void *)load_base,
                                &orig[T_BASE]);
        (void)forge_hook_create((void *)(uintptr_t)(s_text + table(T_SERIES).load), (void *)load_series,
                                &orig[T_SERIES]);
        s_load[T_BASE] = (LoadFn)orig[T_BASE];
        s_load[T_SERIES] = (LoadFn)orig[T_SERIES];
        ok += (orig[T_BASE] != 0 ? 1U : 0U) + (orig[T_SERIES] != 0 ? 1U : 0U);
    }
    // a hooked table without its kind's ID table in adds nothing; the save split works per kind (gear_kinds)
    forge_log(ok == TABLES ? FORGE_LOG_INFO : FORGE_LOG_WARN,
              "zzf: gear%s: %u weapon(s), %u armour series, %u of %u table loads hooked", ok == TABLES ? "" : " off",
              (unsigned)ZZF_WEAPON_N, (unsigned)ZZF_ARMOR_N, (unsigned)ok, (unsigned)TABLES);
}
#endif
