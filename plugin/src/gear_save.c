// ZZF's gear out of GU's save and back (S3.2b). A fork, cut to what ZZF adds today, of Definitive Edition 6.0.1's
// module/modsave.c ms_split / ms_merge (GPL-3.0-or-later; its notes/mod-save-format.md "Where the split looks" and
// "The merge"). Offsets are relative to a character's slot in GU's save image.
//
// The split, in this order (the worn gear first, so a piece the budget leaves in the box is just not worn):
//   worn gear (7 x u16 box index): a worn ZZF weapon becomes a vanilla weapon of the box (its class first), else a
//     starter weapon (class 1, ID 1) in the first empty entry; any other worn ZZF piece becomes none; the two weapon
//     class bytes follow the replacement. A hunter with nothing to hold keeps everything in GU's slot (no record).
//   the slot header's copies of the worn pieces (the slot select's hunter): the replacement, or GU's empty piece of
//     the part (type k, the rest zero: a zero copy left that hunter unfinished, DE bench).
//   the own Guild Card's equipment (shown to other players): a ZZF piece zeroed.
//   My Sets: a ZZF piece's index none, its jewel copies zero.
//   the equipment box: each ZZF piece as a gear record, its entry zeroed.
//   the smithy marks (S3.2c, DE's bit_range): per weapon class and armour part (S3.2f), the listed and NEW bits of
//     ZZF's forge records, each run of set bits a bits record, the bits cleared. Not the by-ID maps (0x45DF, 0x4D5F): a
//     save that never ran a mod holds bits there past GU's counts (unknowns U49), so its bits are not known to be ZZF's.
//   the quests (S3.3b, DE's "quest bits by quest ID" and "the card's quest history"): ZZF's quests' bits in the
//     cleared, seen and failed maps (bit = quest list index, ZZF's from GU_QUESTS) as one quests record per map, the
//     bits cleared; a record of the Guild Card's quest history of one of ZZF's quests as a bytes record, zeroed.
// Records: {u8 kind, u8 0, u16 length, payload}. Gear (2): u16 box index, the 36-byte entry. Bytes (3): u32 offset,
// u16 n, the n original bytes, the n bytes GU's slot got. Bits (4): u32 offset, u16 first bit, u16 bits. The merge puts
// gear back first (its own entry when empty, else the first empty one; the worn gear and My Sets follow it), then each
// byte record whose bytes GU's slot still holds as the split left them, then sets the bits again. Quests (5): u8 map,
// u8 0, u16 n, n x u32 quest ID; a quest this build does not have goes aside.
#include "gear_save.h"

#include "gear_data.h"

#define SLOT_BYTES 0x11F8C4U
#define EQBOX 0x62EEU  // the equipment box: 2000 x 36 B (u16 +0: type in bits 0..4; u16 +2: ID)
#define EQBOX_N 2000U
#define ENTRY 36U
#define WORN 0x23B39U  // worn gear: weapon, then the armour parts and the talisman, box indexes
#define WORN_N 7U
#define WORN_BYTES 14U
#define CLASS_AT0 0x240U  // the current weapon class: the slot header's and the player record's
#define CLASS_AT1 0x23B47U
#define COPIES 0x110U  // the slot header's copies of the worn pieces: 7 x 36 B, 44 apart
#define COPY_STEP 44U
#define CARD 0xC7211U  // the own Guild Card's equipment: 7 x 44 B, the entry's first 4 bytes first
#define CARD_ENTRY 44U
#define MYSETS 0x208C8U  // My Sets: 40 x 0x88 B
#define MYSET_N 40U
#define MYSET 0x88U
#define MYSET_REFS 0x30U  // 7 x u16 box index, then 7 x 6-byte jewel copies
#define MYSET_JEWELS 0xEU  // from MYSET_REFS
#define MYSET_SPAN 56U
#define JEWEL_COPY 6U
#define TYPE_MASK 0x1FU
#define WEAPON_ID_LAST 255U  // upgrade-tree IDs are u8 (allocations.toml)
#define ARMOUR_TYPE_FIRST 1U  // box types 1..5: head, body, arms, waist, legs
#define ARMOUR_TYPE_LAST 5U
#define WEAPON_FIRST 7U
#define WEAPON_LAST 21U
#define STARTER_CLASS 1U
#define STARTER_ID 1U
#define NONE 0xFFFFU
#define UNPLACED 0xFFFEU
#define REC 4U
#define GEAR_REC (2U + ENTRY)
#define BITS_REC 8U
#define SMITHY 0x36AFU  // per class 40 B: listed bits (by forge record), then NEW bits (DE: by weapon ID)
#define SMITHY_STEP 40U
#define SMITHY_NEW 20U
#define SMITHY_BITS 160U  // GU's setter 0x52484c has no bound: a class's records stop at 159 (allocations.toml)
#define SMITHY_SPAN (SMITHY_BITS / 8U)
#define CLASSES 15U
#define PARTS 5U
#define MAPS 2U
#define ARMOUR_SMITHY 0x3907U  // per part 576 B: listed bits (4 x forge record + sub), then NEW bits (by armour ID)
#define ARMOUR_STEP 576U
#define ARMOUR_NEW 288U
#define ARMOUR_MARK_LAST 2303U  // GU's 288-byte maps
#define ARMOUR_LISTED_SPAN 36U  // ZZF's listed bytes of a part: 30 at most today (count 517), 6 spare
#define MAP_SPAN 128U           // the widest map's ZZF bytes: armour NEW, bits 1287..2303
#define ALL_MAPS ((CLASSES + PARTS) * MAPS)
// quests cleared, seen, failed: 3 x 0x100 B, bit = quest list index (DE; [V] a bench save's seen bit 1509)
#define QUEST_MAPS 0x2C77U
#define QUEST_MAP 0x100U
#define QUEST_MAP_N 3U
#define HISTORY 0xC7AD5U  // the own Guild Card's quest history: 10 x 160 B, u16 quest ID at +6 (DE)
#define HISTORY_N 10U
#define HISTORY_REC 160U
#define HISTORY_ID 6U
_Static_assert(GU_QUESTS + ZZF_QUEST_N <= QUEST_MAP * 8U, "ZZF's quests fit GU's quest maps");
_Static_assert((CLASSES * MAPS * (6U + SMITHY_SPAN)) + (PARTS * ((6U + ARMOUR_LISTED_SPAN) + (6U + MAP_SPAN))) <=
                   GEAR_JOURNAL - GEAR_CAP,
               "journal room for the smithy maps");

enum { K_GEAR = 2, K_BYTES = 3, K_BITS = 4, K_QUESTS = 5 };

static uint8_t s_added[EQBOX_N];      // split: entry i holds a ZZF piece
static uint16_t s_moved[EQBOX_N];     // merge: where record i's piece went (NONE: no record, UNPLACED: aside)
static uint8_t s_unplaced[WORN_N];    // merge: the piece worn at x is aside, so its copies stay as GU has them
static uint32_t s_worn_back;          // merge: the worn gear is the split's again (its copies may follow it)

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

static void cpy(uint8_t *to, const uint8_t *from, uint32_t n) {  // no memcpy in a freestanding plugin
    for (uint32_t i = 0U; i < n; i++) {
        to[i] = from[i];
    }
}

static void zero(uint8_t *p, uint32_t n) {
    for (uint32_t i = 0U; i < n; i++) {
        p[i] = 0U;
    }
}

static uint32_t same(const uint8_t *a, const uint8_t *b, uint32_t n) {
    for (uint32_t i = 0U; i < n; i++) {
        if (a[i] != b[i]) {
            return 0U;
        }
    }
    return 1U;
}

static uint32_t any(const uint8_t *p, uint32_t n) {
    for (uint32_t i = 0U; i < n; i++) {
        if (p[i] != 0U) {
            return 1U;
        }
    }
    return 0U;
}

static uint8_t *entry(uint8_t *slot, uint32_t i) {
    return slot + EQBOX + (ENTRY * i);
}

// A piece of ZZF's ID blocks (allocations.toml): a weapon from GU's count of its class to 255, never Magnet Spike's
// class; an armour part (box types 1..5) of a series from GU's count to ZZF_ARMOR_LAST.
static uint32_t is_added(const uint8_t *e) {
    const uint32_t t = rd16(e) & TYPE_MASK;
    const uint32_t id = rd16(e + 2);
    if (t >= WEAPON_FIRST && t <= WEAPON_LAST) {
        return GU_WEAPONS[t - WEAPON_FIRST] != NONE && id >= GU_WEAPONS[t - WEAPON_FIRST] && id <= WEAPON_ID_LAST ? 1U
                                                                                                                  : 0U;
    }
    return t >= ARMOUR_TYPE_FIRST && t <= ARMOUR_TYPE_LAST && id >= GU_ARMOR && id <= ZZF_ARMOR_LAST ? 1U : 0U;
}

static uint32_t s_kinds = GEAR_WEAPONS | GEAR_ARMOUR;  // set before every merge (gear_kinds)

void gear_kinds(uint32_t kinds) {
    s_kinds = kinds;
}

// A ZZF piece this build's tables hold this session (only those may go back into the game).
static uint32_t is_defined(const uint8_t *e) {
    const uint32_t t = rd16(e) & TYPE_MASK;
    const uint32_t id = rd16(e + 2);
#if ZZF_WEAPON_N > 0
    for (uint32_t w = 0U; (s_kinds & GEAR_WEAPONS) != 0U && w < ZZF_WEAPON_N; w++) {
        if (t == WEAPON_FIRST + WEAPON_CLASS[w] && id == WEAPON_ID[w]) {
            return 1U;
        }
    }
#endif
#if ZZF_ARMOR_N > 0
    for (uint32_t w = 0U; (s_kinds & GEAR_ARMOUR) != 0U && w < ZZF_ARMOR_N; w++) {
        if (t >= ARMOUR_TYPE_FIRST && t <= ARMOUR_TYPE_LAST && id == ARMOR_ID[w]) {
            return 1U;  // a part the template lacks has no recipe: such a piece cannot be held
        }
    }
#endif
    (void)t;
    (void)id;
    return 0U;
}

static uint32_t first_empty(uint8_t *slot) {
    for (uint32_t j = 0U; j < EQBOX_N; j++) {
        if (any(entry(slot, j), ENTRY) == 0U) {
            return j;
        }
    }
    return NONE;
}

uint32_t gear_held(const uint8_t *slot) {
    for (uint32_t i = 0U; i < EQBOX_N; i++) {
        if (is_added(slot + EQBOX + (ENTRY * i)) != 0U) {
            return 1U;
        }
    }
    return 0U;
}

// Smithy bit map k (weapon class k / 2, then armour part k / 2 - 15; listed, NEW): its offset and ZZF's bits
// first..last (DE's bit_range: never a vanilla bit). 0 for Magnet Spike's class.
static uint32_t bit_map(uint32_t k, uint32_t *first, uint32_t *last) {
    const uint32_t t = k / MAPS;
    if (t >= CLASSES && t < CLASSES + PARTS) {
        const uint32_t p = t - CLASSES;
        *last = ARMOUR_MARK_LAST;
        // NEW: by armour ID, ZZF's from GU's count ([V] a played GU save: none past 1057)
        *first = k % MAPS == 0U ? 4U * GU_ACREATE[p] : GU_ARMOR;
        return ARMOUR_SMITHY + (ARMOUR_STEP * p) + (k % MAPS == 0U ? 0U : ARMOUR_NEW);
    }
    if (t >= CLASSES || GU_WEAPONS[t] == NONE) {
        return 0U;
    }
    *last = SMITHY_BITS - 1U;
    if (k % MAPS == 0U) {
        *first = GU_CREATE[t];
        return SMITHY + (SMITHY_STEP * t);
    }
    *first = GU_WEAPONS[t] > GU_CREATE[t] ? GU_WEAPONS[t] : GU_CREATE[t];
    return SMITHY + (SMITHY_STEP * t) + SMITHY_NEW;
}

static uint32_t bit(const uint8_t *slot, uint32_t o, uint32_t b) {
    return ((uint32_t)slot[o + (b >> 3U)] >> (b & 7U)) & 1U;
}

// ZZF's quest i (list index GU_QUESTS + i), i < ZZF_QUEST_N.
static uint32_t zzf_quest(uint32_t i) {
#if ZZF_QUEST_N > 0U
    static const uint32_t ids[ZZF_QUEST_N] = ZZF_QUEST_IDS;
    return ids[i];
#else
    (void)i;
    return NONE;
#endif
}

static uint32_t s_quests_in;  // gear_quests_in

void gear_quests_in(uint32_t in) {
    s_quests_in = in;
}

// A quest's list index when it is one of ZZF's and in the quest list, else NONE.
static uint32_t quest_index(uint32_t id) {
    for (uint32_t i = 0U; s_quests_in != 0U && i < ZZF_QUEST_N; i++) {
        if (zzf_quest(i) == id) {
            return GU_QUESTS + i;
        }
    }
    return NONE;
}

// A Guild Card quest history record (the split's only bytes record outside the gear).
static uint32_t is_history(uint32_t at, uint32_t m) {
    return m == HISTORY_REC && at >= HISTORY && (at - HISTORY) % HISTORY_REC == 0U &&
                   (at - HISTORY) / HISTORY_REC < HISTORY_N
               ? 1U
               : 0U;
}

// ---- split ----

typedef struct {
    uint8_t *out;
    uint32_t n;
    uint32_t left;
    uint8_t *slot;
} Out;

// A record's payload in out, or 0 past the budget (counted in left).
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static uint8_t *put(Out *w, uint32_t kind, uint32_t len) {
    if (w->n + REC + len > GEAR_CAP) {
        w->left++;
        return 0;
    }
    uint8_t *p = w->out + w->n;
    p[0] = (uint8_t)kind;
    p[1] = 0U;
    wr16(p + 2, len);
    w->n += REC + len;
    return p + REC;
}

// A bytes record; GU's slot gets van.
static void put_bytes(Out *w, uint32_t at, uint32_t m, const uint8_t *van) {
    uint8_t *p = put(w, K_BYTES, 6U + (2U * m));
    if (p == 0) {
        return;
    }
    wr32(p, at);
    wr16(p + 4, m);
    cpy(p + 6, w->slot + at, m);
    cpy(p + 6 + m, van, m);
    cpy(w->slot + at, van, m);
}

// A vanilla weapon of the box, class cls first, else any; NONE when the box has none.
static uint32_t replacement(uint8_t *slot, uint32_t cls) {
    for (uint32_t pass = 0U; pass < 2U; pass++) {
        for (uint32_t j = 0U; j < EQBOX_N; j++) {
            const uint32_t t = rd16(entry(slot, j)) & TYPE_MASK;
            // a game weapon: never Magnet Spike's class (GU's save would then need that mod)
            if (t >= WEAPON_FIRST && t <= WEAPON_LAST && GU_WEAPONS[t - WEAPON_FIRST] != NONE && s_added[j] == 0U &&
                (pass != 0U || t - WEAPON_FIRST == cls)) {
                return j;
            }
        }
    }
    return NONE;
}

// The worn gear. Returns the replacement weapon's box index, NONE when no ZZF weapon is worn, UNPLACED when the
// hunter would have nothing to hold (then nothing is split).
static uint32_t split_worn(Out *w) {
    uint8_t *slot = w->slot;
    uint8_t v[WORN_BYTES];
    uint32_t hit = 0U;
    cpy(v, slot + WORN, WORN_BYTES);
    for (uint32_t x = 0U; x < WORN_N; x++) {
        const uint32_t b = rd16(v + (2U * x));
        if (b < EQBOX_N && s_added[b] != 0U) {
            wr16(v + (2U * x), NONE);
            hit = 1U;
        }
    }
    const uint32_t b0 = rd16(slot + WORN);
    if (hit == 0U || b0 >= EQBOX_N || s_added[b0] == 0U) {
        if (hit != 0U) {
            put_bytes(w, WORN, WORN_BYTES, v);
        }
        return NONE;
    }
    uint32_t got = replacement(slot, (rd16(entry(slot, b0)) & TYPE_MASK) - WEAPON_FIRST);
    const uint32_t starter = got == NONE ? first_empty(slot) : NONE;
    if (got == NONE && starter == NONE) {
        return UNPLACED;
    }
    got = got != NONE ? got : starter;
    wr16(v, got);
    put_bytes(w, WORN, WORN_BYTES, v);
    if (starter != NONE) {
        uint8_t e[ENTRY];
        zero(e, ENTRY);
        wr16(e, WEAPON_FIRST + STARTER_CLASS);
        wr16(e + 2, STARTER_ID);
        put_bytes(w, EQBOX + (ENTRY * starter), ENTRY, e);
    }
    const uint8_t cls = (uint8_t)((rd16(entry(slot, got)) & TYPE_MASK) - WEAPON_FIRST);
    if (slot[CLASS_AT0] != cls) {
        put_bytes(w, CLASS_AT0, 1U, &cls);
    }
    if (slot[CLASS_AT1] != cls) {
        put_bytes(w, CLASS_AT1, 1U, &cls);
    }
    return got;
}

// The slot header's copies and the Guild Card's equipment.
static void split_copies(Out *w, uint32_t got) {
    uint8_t e[CARD_ENTRY];
    for (uint32_t k = 0U; k < WORN_N; k++) {
        const uint32_t o = COPIES + (COPY_STEP * k);
        if (any(w->slot + o, ENTRY) == 0U || is_added(w->slot + o) == 0U) {
            continue;
        }
        zero(e, ENTRY);
        if (k == 0U && got != NONE) {
            cpy(e, entry(w->slot, got), ENTRY);
        } else if (k != 0U) {
            wr16(e, k);  // GU's empty piece of part k (GU's loader 0x2756cc)
        }
        put_bytes(w, o, ENTRY, e);
    }
    zero(e, CARD_ENTRY);
    for (uint32_t k = 0U; k < WORN_N; k++) {
        const uint32_t o = CARD + (CARD_ENTRY * k);
        if (is_added(w->slot + o) != 0U) {
            put_bytes(w, o, CARD_ENTRY, e);
        }
    }
}

static void split_sets(Out *w) {
    uint8_t v[MYSET_SPAN];
    for (uint32_t s = 0U; s < MYSET_N; s++) {
        const uint32_t o = MYSETS + (MYSET * s) + MYSET_REFS;
        uint32_t hit = 0U;
        cpy(v, w->slot + o, MYSET_SPAN);
        for (uint32_t j = 0U; j < WORN_N; j++) {
            const uint32_t b = rd16(v + (2U * j));
            if (b < EQBOX_N && s_added[b] != 0U) {
                wr16(v + (2U * j), NONE);
                zero(v + MYSET_JEWELS + (JEWEL_COPY * j), JEWEL_COPY);
                hit = 1U;
            }
        }
        if (hit != 0U) {
            put_bytes(w, o, MYSET_SPAN, v);
        }
    }
}

static void split_box(Out *w) {
    for (uint32_t i = 0U; i < EQBOX_N; i++) {
        uint8_t *p = s_added[i] != 0U ? put(w, K_GEAR, GEAR_REC) : 0;
        if (p != 0) {
            wr16(p, i);
            cpy(p + 2, entry(w->slot, i), ENTRY);
            zero(entry(w->slot, i), ENTRY);
        }
    }
}

// Each run of ZZF's set smithy bits as a bits record, the bits cleared.
static void split_bits(Out *w) {
    for (uint32_t k = 0U; k < ALL_MAPS; k++) {
        uint32_t b = 0U;
        uint32_t last = 0U;
        const uint32_t o = bit_map(k, &b, &last);
        while (o != 0U && b <= last) {
            uint32_t x = b;
            while (x <= last && bit(w->slot, o, x) != 0U) {
                x++;
            }
            uint8_t *p = x != b ? put(w, K_BITS, BITS_REC) : 0;
            if (p != 0) {
                wr32(p, o);
                wr16(p + 4, b);
                wr16(p + 6, x - b);
                for (uint32_t y = b; y < x; y++) {
                    w->slot[o + (y >> 3U)] &= (uint8_t)~(1U << (y & 7U));
                }
            }
            b = x + 1U;
        }
    }
}

static void split_quests(Out *w) {
    for (uint32_t k = 0U; k < HISTORY_N; k++) {
        const uint32_t at = HISTORY + (HISTORY_REC * k);
        uint8_t z[HISTORY_REC];
        zero(z, HISTORY_REC);
        if (quest_index(rd16(w->slot + at + HISTORY_ID)) != NONE) {
            put_bytes(w, at, HISTORY_REC, z);
        }
    }
    for (uint32_t m = 0U; m < QUEST_MAP_N; m++) {
        const uint32_t o = QUEST_MAPS + (QUEST_MAP * m);
        uint32_t c = 0U;
        for (uint32_t i = 0U; s_quests_in != 0U && i < ZZF_QUEST_N; i++) {
            c += bit(w->slot, o, GU_QUESTS + i);
        }
        uint8_t *p = c != 0U ? put(w, K_QUESTS, 4U + (4U * c)) : 0;
        if (p == 0) {
            continue;  // none set, or past the budget: they stay in GU's slot
        }
        p[0] = (uint8_t)m;
        p[1] = 0U;
        wr16(p + 2, c);
        c = 0U;
        for (uint32_t i = 0U; i < ZZF_QUEST_N; i++) {
            const uint32_t b = GU_QUESTS + i;
            if (bit(w->slot, o, b) != 0U) {
                wr32(p + 4 + (4U * c++), zzf_quest(i));
                w->slot[o + (b >> 3U)] &= (uint8_t)~(1U << (b & 7U));
            }
        }
    }
}

uint32_t gear_split(uint8_t *slot, const uint8_t *aside, uint32_t aside_n, uint8_t *out, uint32_t *left) {
    Out w = {out, 0U, 0U, slot};
    uint32_t held = 0U;
    for (uint32_t i = 0U; i < EQBOX_N; i++) {
        s_added[i] = (uint8_t)is_added(entry(slot, i));
        held += s_added[i];
    }
    // asides first, as they were: they live nowhere else
    for (uint32_t o = 0U; o + REC <= aside_n && o + REC + rd16(aside + o + 2) <= aside_n;) {
        const uint32_t len = rd16(aside + o + 2);
        uint8_t *p = put(&w, aside[o], len);
        if (p != 0) {
            cpy(p, aside + o + REC, len);
        }
        o += REC + len;
    }
    uint32_t stuck = 0U;
    if (held != 0U) {
        const uint32_t got = split_worn(&w);
        if (got == UNPLACED) {
            stuck = held;  // nothing for the hunter to hold: GU's slot keeps every ZZF piece
        } else {
            split_copies(&w, got);
            split_sets(&w);
            split_box(&w);
        }
    }
    const uint32_t pieces_left = w.left;
    split_bits(&w);  // marks, not pieces (not counted in left): a run past the budget stays in GU's slot, unused by it
    split_quests(&w);  // marks too: GU reads a quest's bits only while its quest list holds ZZF's quests
    *left = stuck + pieces_left;
    return w.n;
}

// ---- merge ----

typedef struct {
    uint8_t *slot;
    uint8_t *j;  // {u32 offset, u16 n, the n bytes before} per change: gear_restore puts them back
    uint32_t n;
} Merge;

// The slot's bytes at..at+m become `to`, the old ones into the journal (it never overflows: gear and bytes changes are
// each no larger than their record, plus one change per smithy map and one per quest map: GEAR_JOURNAL).
static void change(Merge *mg, uint32_t at, const uint8_t *to, uint32_t m) {
    if (mg->n + 6U + m > GEAR_JOURNAL) {
        return;  // not reached (above); a change the journal could not undo is never made
    }
    wr32(mg->j + mg->n, at);
    wr16(mg->j + mg->n + 4, m);
    cpy(mg->j + mg->n + 6, mg->slot + at, m);
    mg->n += 6U + m;
    cpy(mg->slot + at, to, m);
}

void gear_restore(uint8_t *slot, const uint8_t *journal, uint32_t n) {
    for (uint32_t o = 0U; o + 6U <= n && o + 6U + rd16(journal + o + 4) <= n; o += 6U + rd16(journal + o + 4)) {
        cpy(slot + rd32(journal + o), journal + o + 6, rd16(journal + o + 4));  // changes never overlap: any order
    }
}

static void put_aside(uint8_t *aside, uint32_t *aside_n, const uint8_t *rec, GearStats *st) {
    const uint32_t len = REC + rd16(rec + 2);
    if (*aside_n + len <= GEAR_CAP) {
        cpy(aside + *aside_n, rec, len);
        *aside_n += len;
    }
    st->aside++;
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static void merge_gear(Merge *mg, const uint8_t *rec, uint8_t *aside, uint32_t *aside_n, GearStats *st) {
    uint8_t *slot = mg->slot;
    const uint32_t i = rd16(rec + REC);
    const uint8_t *e = rec + REC + 2;
    if (i >= EQBOX_N) {
        put_aside(aside, aside_n, rec, st);  // never from gear_valid's records
        return;
    }
    if (same(entry(slot, i), e, ENTRY) != 0U) {
        s_moved[i] = (uint16_t)i;
        return;
    }
    const uint32_t j = any(entry(slot, i), ENTRY) == 0U ? i : first_empty(slot);
    if (j == NONE || is_defined(e) == 0U) {
        s_moved[i] = UNPLACED;
        put_aside(aside, aside_n, rec, st);
        return;
    }
    change(mg, EQBOX + (ENTRY * j), e, ENTRY);
    s_moved[i] = (uint16_t)j;
    st->placed++;
    st->moved += j != i ? 1U : 0U;
}

// The worn place a copy follows (a header copy, a card entry, a weapon class byte, the starter weapon), or NONE.
static uint32_t follows(uint32_t at, uint32_t m) {
    if (m == 1U && (at == CLASS_AT0 || at == CLASS_AT1)) {
        return 0U;
    }
    if (m == ENTRY && at >= EQBOX && at < EQBOX + (ENTRY * EQBOX_N)) {
        return 0U;  // the starter weapon
    }
    if (m == ENTRY && at >= COPIES && (at - COPIES) % COPY_STEP == 0U && (at - COPIES) / COPY_STEP < WORN_N) {
        return (at - COPIES) / COPY_STEP;
    }
    if (m == CARD_ENTRY && at >= CARD && (at - CARD) % CARD_ENTRY == 0U && (at - CARD) / CARD_ENTRY < WORN_N) {
        return (at - CARD) / CARD_ENTRY;
    }
    return NONE;
}

// Box indexes back where their pieces went; a piece aside leaves GU's value (and its jewel copies) as they were.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static void merge_refs(uint8_t *to, const uint8_t *van, uint32_t jewels, uint32_t worn) {
    for (uint32_t x = 0U; x < WORN_N; x++) {
        const uint32_t b = rd16(to + (2U * x));
        const uint32_t m = b < EQBOX_N ? s_moved[b] : NONE;
        if (m == UNPLACED) {
            wr16(to + (2U * x), rd16(van + (2U * x)));
            if (jewels != 0U) {
                cpy(to + jewels + (JEWEL_COPY * x), van + jewels + (JEWEL_COPY * x), JEWEL_COPY);
            }
            s_unplaced[x] = worn != 0U ? 1U : s_unplaced[x];
        } else if (m != NONE) {
            wr16(to + (2U * x), m);
        }
    }
}

static uint32_t is_set(uint32_t at, uint32_t m) {
    return m == MYSET_SPAN && at >= MYSETS && at < MYSETS + (MYSET * MYSET_N) && (at - MYSETS) % MYSET == MYSET_REFS
               ? 1U
               : 0U;
}

static void merge_bytes(Merge *mg, const uint8_t *p, GearStats *st) {
    const uint32_t at = rd32(p);
    const uint32_t m = rd16(p + 4);
    const uint8_t *orig = p + 6;
    const uint8_t *van = p + 6 + m;
    const uint32_t worn = at == WORN && m == WORN_BYTES ? 1U : 0U;
    const uint32_t x = follows(at, m);
    if (same(mg->slot + at, orig, m) != 0U) {
        s_worn_back = worn != 0U ? 1U : s_worn_back;
        return;
    }
    if (same(mg->slot + at, van, m) == 0U) {
        st->kept++;  // changed without ZZF: GU's slot is the truth
        return;
    }
    if (x != NONE && (s_worn_back == 0U || s_unplaced[x] != 0U)) {
        st->kept++;  // the worn gear is not the split's (changed without ZZF, or its piece aside): its copies stay
        return;
    }
    if (worn != 0U || is_set(at, m) != 0U) {
        uint8_t to[MYSET_SPAN];  // the largest record a merge changes refs in; others are copied whole
        cpy(to, orig, m);
        merge_refs(to, van, worn != 0U ? 0U : MYSET_JEWELS, worn);
        change(mg, at, to, m);
        s_worn_back = worn != 0U ? 1U : s_worn_back;
    } else {
        change(mg, at, orig, m);
    }
    st->placed++;
}

// Every bits record of the file set again, one change per map (records of one map may share a byte: one journal entry
// keeps gear_restore exact). Only gear_valid's records reach here; a record outside the map's ZZF bits is skipped.
static void merge_bits(Merge *mg, const uint8_t *in, uint32_t n) {
    for (uint32_t k = 0U; k < ALL_MAPS; k++) {
        uint32_t first = 0U;
        uint32_t last = 0U;
        const uint32_t o = bit_map(k, &first, &last);
        const uint32_t lo = first >> 3U;
        const uint32_t span = (last >> 3U) + 1U - lo;
        uint8_t to[MAP_SPAN];
        if (o == 0U || span > MAP_SPAN) {  // never with GU's counts (test_armour_journal_room): no overflow of to
            continue;
        }
        zero(to, sizeof to);
        cpy(to, mg->slot + o + lo, span);
        for (uint32_t r = 0U; r + REC <= n && r + REC + rd16(in + r + 2) <= n; r += REC + rd16(in + r + 2)) {
            const uint8_t *p = in + r + REC;
            const uint32_t b = rd16(p + 4);
            const uint32_t m = rd16(p + 6);
            if (in[r] != K_BITS || rd16(in + r + 2) != BITS_REC || rd32(p) != o || b < first || b + m > last + 1U) {
                continue;
            }
            for (uint32_t x = b; x < b + m; x++) {
                to[(x >> 3U) - lo] |= (uint8_t)(1U << (x & 7U));
            }
        }
        if (same(mg->slot + o + lo, to, span) == 0U) {
            change(mg, o + lo, to, span);
        }
    }
}

// Every quests record's bits set again; the quests this build does not have (or not in the list) go aside as one
// record. One change per map, made first: quests share bytes, and one journal entry keeps gear_restore exact.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static void merge_quests(Merge *mg, const uint8_t *in, uint32_t n, uint8_t *aside, uint32_t *aside_n, GearStats *st) {
    for (uint32_t m = 0U; m < QUEST_MAP_N; m++) {
        const uint32_t at = QUEST_MAPS + (QUEST_MAP * m) + (GU_QUESTS >> 3U);
        change(mg, at, mg->slot + at, QUEST_SPAN);
    }
    for (uint32_t r = 0U; r + REC <= n && r + REC + rd16(in + r + 2) <= n; r += REC + rd16(in + r + 2)) {
        const uint8_t *p = in + r + REC;
        if (in[r] != K_QUESTS) {
            continue;
        }
        const uint32_t o = QUEST_MAPS + (QUEST_MAP * p[0]);
        const uint32_t c = rd16(p + 2);
        uint8_t *a = aside + *aside_n;  // the unknown IDs, written in place: kept only when they fit
        const uint32_t room = *aside_n + REC + 4U + (4U * c) <= GEAR_CAP ? 1U : 0U;
        uint32_t u = 0U;
        for (uint32_t x = 0U; x < c; x++) {
            const uint32_t id = rd32(p + 4 + (4U * x));
            const uint32_t b = quest_index(id);
            if (b == NONE) {
                if (room != 0U) {
                    wr32(a + REC + 4 + (4U * u), id);
                }
                u++;
            } else {
                mg->slot[o + (b >> 3U)] |= (uint8_t)(1U << (b & 7U));
            }
        }
        if (u != 0U) {
            if (room != 0U) {
                a[0] = K_QUESTS;
                a[1] = 0U;
                wr16(a + 2, 4U + (4U * u));
                a[REC] = p[0];
                a[REC + 1] = 0U;
                wr16(a + REC + 2, u);
                *aside_n += REC + 4U + (4U * u);
            }
            st->aside++;
        }
    }
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
uint32_t gear_merge(uint8_t *slot, const uint8_t *in, uint32_t n, uint8_t *aside, uint32_t *aside_n, uint8_t *journal,
                    GearStats *st) {
    Merge mg = {slot, journal, 0U};
    for (uint32_t i = 0U; i < EQBOX_N; i++) {
        s_moved[i] = NONE;
    }
    for (uint32_t x = 0U; x < WORN_N; x++) {
        s_unplaced[x] = 0U;
    }
    s_worn_back = 0U;
    *aside_n = 0U;
    *st = (GearStats){0U, 0U, 0U, 0U};
    for (uint32_t o = 0U; o + REC <= n && o + REC + rd16(in + o + 2) <= n; o += REC + rd16(in + o + 2)) {
        if (in[o] == K_GEAR) {
            merge_gear(&mg, in + o, aside, aside_n, st);  // gear first: the references follow a piece that moved
        }
    }
    for (uint32_t o = 0U; o + REC <= n && o + REC + rd16(in + o + 2) <= n; o += REC + rd16(in + o + 2)) {
        if (in[o] != K_BYTES) {
            continue;
        }
        const uint8_t *p = in + o + REC;
        if (is_history(rd32(p), rd16(p + 4)) != 0U && quest_index(rd16(p + 6 + HISTORY_ID)) == NONE) {
            put_aside(aside, aside_n, in + o, st);  // in the slot, the next split would leave it in GU's save
        } else {
            merge_bytes(&mg, p, st);
        }
    }
    merge_bits(&mg, in, n);  // last: marks, not pieces (not counted in st)
    merge_quests(&mg, in, n, aside, aside_n, st);
    return mg.n;
}

// A bytes record only where the split writes one, its box indexes inside the box.
static uint32_t bytes_ok(const uint8_t *p) {
    const uint32_t at = rd32(p);
    const uint32_t m = rd16(p + 4);
    const uint32_t refs = (at == WORN && m == WORN_BYTES) || is_set(at, m) != 0U ? 1U : 0U;
    if (refs == 0U && follows(at, m) == NONE && is_history(at, m) == 0U) {
        return 0U;
    }
    for (uint32_t x = 0U; refs != 0U && x < WORN_N; x++) {
        const uint32_t b = rd16(p + 6 + (2U * x));
        if (b != NONE && b >= EQBOX_N) {
            return 0U;
        }
    }
    return 1U;
}

// ---- the smithy store ----

#define ARMOUR_FIRST 1U
#define ARMOUR_LAST 5U
#define ARMOUR_BITS 2304U  // GU's 288-byte arrays per part (0x524980: 4 x record + sub, no bound)
#define WEAPON_STORE_END 256U
#define ARMOUR_STORE_END 6400U
#define WEAPON_STORE_STEP ((WEAPON_STORE_END - SMITHY_BITS) / 8U)
#define ARMOUR_STORE_STEP ((ARMOUR_STORE_END - ARMOUR_BITS) / 8U)
_Static_assert((CLASSES * WEAPON_STORE_STEP) + ((ARMOUR_LAST - ARMOUR_FIRST + 1U) * ARMOUR_STORE_STEP) == STORE_BYTES,
               "store layout");

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
uint32_t store_at(uint32_t cat, uint32_t mark, uint8_t *mask) {
    uint32_t base = 0U;
    uint32_t off = 0U;
    if (cat >= WEAPON_FIRST && cat <= WEAPON_LAST) {
        if (mark < SMITHY_BITS) {
            return STORE_GU;
        }
        base = (cat - WEAPON_FIRST) * WEAPON_STORE_STEP;
        off = mark < WEAPON_STORE_END ? mark - SMITHY_BITS : STORE_PAST;
    } else if (cat >= ARMOUR_FIRST && cat <= ARMOUR_LAST) {
        if (mark < ARMOUR_BITS) {
            return STORE_GU;
        }
        base = (CLASSES * WEAPON_STORE_STEP) + ((cat - ARMOUR_FIRST) * ARMOUR_STORE_STEP);
        off = mark < ARMOUR_STORE_END ? mark - ARMOUR_BITS : STORE_PAST;
    } else {
        return STORE_GU;  // GU's setters return at once for these (their own bound on the category)
    }
    if (off == STORE_PAST) {
        return STORE_PAST;
    }
    *mask = (uint8_t)(1U << (off & 7U));
    return base + (off >> 3U);
}

// A bits record inside one map's ZZF bits.
static uint32_t bits_ok(const uint8_t *p) {
    const uint32_t o = rd32(p);
    const uint32_t b = rd16(p + 4);
    const uint32_t m = rd16(p + 6);
    for (uint32_t k = 0U; k < ALL_MAPS; k++) {
        uint32_t first = 0U;
        uint32_t last = 0U;
        if (bit_map(k, &first, &last) == o && o != 0U) {
            return m != 0U && b >= first && b + m - 1U <= last ? 1U : 0U;
        }
    }
    return 0U;
}

uint32_t gear_valid(const uint8_t *in, uint32_t n) {
    for (uint32_t o = 0U; o < n;) {
        if (n - o < REC || rd16(in + o + 2) > n - o - REC || in[o + 1] != 0U) {
            return 0U;
        }
        const uint32_t len = rd16(in + o + 2);
        const uint8_t *p = in + o + REC;
        if (in[o] == K_GEAR) {
            if (len != GEAR_REC || rd16(p) >= EQBOX_N) {
                return 0U;
            }
        } else if (in[o] == K_BITS) {
            if (len != BITS_REC || bits_ok(p) == 0U) {
                return 0U;
            }
        } else if (in[o] == K_QUESTS) {
            if (len < 4U || p[0] >= QUEST_MAP_N || p[1] != 0U || len != 4U + (4U * rd16(p + 2))) {
                return 0U;
            }
        } else if (in[o] != K_BYTES || len < 6U || len != 6U + (2U * rd16(p + 4)) || bytes_ok(p) == 0U) {
            return 0U;
        }
        o += REC + len;
    }
    return 1U;
}

// ---- the slot select's look ----

// A header bytes record of this pass (0: a copy, 1: the class byte) put back as the split found it; 1 when it was.
// Journal entry (not gear_restore's: the bytes after too, for gear_unpreview): u32 offset, u16 m, the m bytes before,
// the m bytes after.
_Static_assert(GEAR_PREVIEW_JOURNAL == (WORN_N * (6U + (2U * ENTRY))) + (6U + 2U), "preview journal room");
static uint32_t preview_one(Merge *mg, const uint8_t *p, uint32_t pass) {
    const uint32_t at = rd32(p);
    const uint32_t m = rd16(p + 4);
    const uint32_t copy = m == ENTRY && at >= COPIES && at < COPIES + (COPY_STEP * WORN_N) ? 1U : 0U;
    const uint32_t cls = m == 1U && at == CLASS_AT0 ? 1U : 0U;
    const uint32_t mine = pass == 0U ? copy : cls;
    if (mine == 0U || follows(at, m) == NONE || same(mg->slot + at, p + 6 + m, m) == 0U ||
        same(mg->slot + at, p + 6, m) != 0U || mg->n + 6U + (2U * m) > GEAR_PREVIEW_JOURNAL) {
        return 0U;  // not this pass's, GU's slot changed it since, already so, or no journal room
    }
    if (copy != 0U && is_added(p + 6) != 0U && is_defined(p + 6) == 0U) {
        return 0U;  // a piece this session's tables lack: never drawn
    }
    wr32(mg->j + mg->n, at);
    wr16(mg->j + mg->n + 4, m);
    cpy(mg->j + mg->n + 6, mg->slot + at, m);
    cpy(mg->j + mg->n + 6 + m, p + 6, m);
    cpy(mg->slot + at, p + 6, m);
    mg->n += 6U + (2U * m);
    return 1U;
}

uint32_t gear_unpreview(uint8_t *slot, const uint8_t *journal, uint32_t n) {
    uint32_t c = 0U;
    for (uint32_t o = 0U; o + 6U <= n && o + 6U + (2U * rd16(journal + o + 4)) <= n;
         o += 6U + (2U * rd16(journal + o + 4))) {
        const uint32_t m = rd16(journal + o + 4);
        uint8_t *at = slot + rd32(journal + o);
        if (same(at, journal + o + 6 + m, m) != 0U) {
            cpy(at, journal + o + 6, m);
            c++;
        }
    }
    return c;
}

uint32_t gear_preview(uint8_t *slot, const uint8_t *in, uint32_t n, uint8_t *journal) {
    Merge mg = {slot, journal, 0U};
    uint32_t weapon = 0U;
    for (uint32_t o = 0U; o + REC <= n && o + REC + rd16(in + o + 2) <= n; o += REC + rd16(in + o + 2)) {
        if (in[o] == K_BYTES && preview_one(&mg, in + o + REC, 0U) != 0U && rd32(in + o + REC) == COPIES) {
            weapon = 1U;
        }
    }
    for (uint32_t o = 0U; weapon != 0U && o + REC <= n && o + REC + rd16(in + o + 2) <= n;
         o += REC + rd16(in + o + 2)) {
        if (in[o] == K_BYTES) {
            (void)preview_one(&mg, in + o + REC, 1U);  // the class byte only with the weapon's copy
        }
    }
    return mg.n;
}

uint32_t gear_scrub(uint8_t *slot, const uint8_t *previewed) {
    uint32_t c = 0U;
    for (uint32_t k = 0U; k < WORN_N; k++) {
        uint8_t *e = slot + COPIES + (COPY_STEP * k);
        if (is_added(e) == 0U || same(e, previewed + COPIES + (COPY_STEP * k), ENTRY) == 0U) {
            continue;
        }
        zero(e, ENTRY);
        wr16(e, k == 0U ? WEAPON_FIRST + STARTER_CLASS : k);
        wr16(e + 2, k == 0U ? STARTER_ID : 0U);
        slot[CLASS_AT0] = k == 0U ? (uint8_t)STARTER_CLASS : slot[CLASS_AT0];
        c++;
    }
    return c;
}
