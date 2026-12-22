// ZZF's gear out of GU's save and back (S3.2b): pure code on one character's slot bytes (no game call), so the tests
// can run it on a PC (tests/test_gear_save.py).
#pragma once

#include <stdint.h>

#include "quest.h"

// shortcut: 16 KiB of records per character: about 300 pieces when every My Set uses them (records past it leave the
// pieces in GU's save, WARN); grow with the file version when real Frontier gear fills it
#define GEAR_CAP 16384U
// A merge's journal: its gear and bytes changes (no larger than their records), and one change per smithy map
// (15 weapon classes x 2 maps, each at most 6 + 20 B; 5 armour parts: listed at most 6 + 36 B, NEW 6 + 128 B), and
// one change per quest map (3: cleared, seen, failed), the bytes that hold ZZF's quests.
#define QUEST_SPAN (((GU_QUESTS + ZZF_QUEST_N + 7U) / 8U) - (GU_QUESTS / 8U))
#define GEAR_JOURNAL (GEAR_CAP + (30U * 26U) + (5U * 42U) + (5U * 134U) + (3U * (6U + QUEST_SPAN)))

typedef struct {  // pieces and byte records, and quests aside: smithy marks and quest bits are not counted
    uint32_t placed;  // records put back
    uint32_t moved;   // pieces put back in another box entry (theirs was taken)
    uint32_t kept;    // byte records left as GU's slot has them (changed without ZZF)
    uint32_t aside;   // records with no place now: kept for the next save
} GearStats;

#define GEAR_WEAPONS 1U
#define GEAR_ARMOUR 2U

// The kinds the game's tables hold this session (gear_ready); a piece of another kind goes aside in gear_merge.
void gear_kinds(uint32_t kinds);

// 1 once quest.c has put ZZF's quests at list index GU_QUESTS this session: until then (and never in a list that
// is not GU's) the split and merge leave the quest maps alone and keep the records of ZZF's quests aside.
void gear_quests_in(uint32_t in);

// 1 when the slot's equipment box holds a ZZF piece.
uint32_t gear_held(const uint8_t *slot);

// Takes ZZF's pieces out of the slot: each into a record of out (at most GEAR_CAP bytes), the slot getting vanilla
// bytes. aside: records an earlier merge could not place, written again. Returns the bytes used; *left counts the
// pieces that found no room (they stay in the slot).
uint32_t gear_split(uint8_t *slot, const uint8_t *aside, uint32_t aside_n, uint8_t *out, uint32_t *left);

// Puts the records of a split back into the slot. Records with no place now (box full, or a piece this build does not
// have) go to aside (GEAR_CAP bytes), *aside_n bytes. Every change goes into journal (GEAR_JOURNAL bytes); returns its
// bytes, for gear_restore.
uint32_t gear_merge(uint8_t *slot, const uint8_t *in, uint32_t n, uint8_t *aside, uint32_t *aside_n, uint8_t *journal,
                    GearStats *st);

// The slot select's look only (U51): the slot header's copies of the worn pieces and its weapon class byte as the
// split found them, where the slot still holds what the split left and the piece is one this session's tables hold.
// Every change goes into journal (GEAR_PREVIEW_JOURNAL bytes: offset, length, the bytes before and after); returns
// its bytes. Undo with gear_unpreview before GU writes or parses the slot.
#define GEAR_PREVIEW_JOURNAL ((7U * (6U + 72U)) + (6U + 2U))  // 7 copies (2 x 36 B) and the class byte (2 x 1 B)
uint32_t gear_preview(uint8_t *slot, const uint8_t *in, uint32_t n, uint8_t *journal);

// The slot select's look undone where the slot still shows it: bytes GU wrote since (a pack of the live character
// between a read and a write) stay GU's. Returns how many changes were undone.
uint32_t gear_unpreview(uint8_t *slot, const uint8_t *journal, uint32_t n);

// Another slot holding a previewed slot's look (GU copied it in memory): each header copy that is a ZZF piece and the
// same as the previewed slot's copy k becomes GU's empty piece of the part, the weapon's the starter weapon (and the
// class byte its class). Never touches a piece ZZF did not put there. Returns how many copies changed.
uint32_t gear_scrub(uint8_t *slot, const uint8_t *previewed);

// The slot back as it was before gear_merge (its journal).
void gear_restore(uint8_t *slot, const uint8_t *journal, uint32_t n);

// 1 when in[0..n) is a list of well-formed records (a file's, before any merge).
uint32_t gear_valid(const uint8_t *in, uint32_t n);

// ZZF's store of smithy "listed" marks past GU's arrays (S3.2d; DE's gear_listed_set_c, kept in ZZF's file instead of
// DE's store): weapons (categories 7..21) bits 160..255, armour (categories 1..5) bits 2304..6399, a bitmap each.
#define STORE_BYTES ((15U * 12U) + (5U * 512U))
#define STORE_GU 0xFFFFFFFFU    // a bit inside GU's arrays (or a category the setters do not take): GU's own
#define STORE_PAST 0xFFFFFFFEU  // past the store too: never written anywhere

// Where GU's smithy bit (category, bit) lives: its byte in the store (*mask its bit), STORE_GU or STORE_PAST.
uint32_t store_at(uint32_t cat, uint32_t mark, uint8_t *mask);
