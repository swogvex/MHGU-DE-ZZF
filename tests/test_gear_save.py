"""plugin/src/gear_save.c on a PC: built as a small library (no C library), run on made-up slots."""

# ruff: noqa: PLR2004  (box indexes and IDs of the made-up slots)

import ctypes
import os
import subprocess
import sys
from pathlib import Path

import build_plugin
import make_gear
import pytest

SRC = build_plugin.ROOT / "plugin" / "src"
API = (
    "gear_kinds",
    "gear_preview",
    "gear_scrub",
    "gear_unpreview",
    "gear_held",
    "gear_split",
    "gear_merge",
    "gear_restore",
    "gear_valid",
    "store_at",
    "gear_quests_in",
)
SLOT = 0x11F8C4
EQBOX, ENTRY = 0x62EE, 36
WORN, CLASS_AT = 0x23B39, (0x240, 0x23B47)
COPIES, CARD, MYSETS = 0x110, 0xC7211, 0x208C8
NONE = 0xFFFF
CAP = 16384
JOURNAL = CAP + 30 * 26 + 5 * 42 + 5 * 134 + 3 * 7  # ZZF's quests in one byte of each quest map
PREVIEW = 7 * 78 + 8


def build(out: Path, *extra: str) -> ctypes.CDLL:
    try:
        llvm = os.environ.get("ZZF_LLVM_BIN")
        clang = build_plugin.find_tool("clang", Path(llvm) if llvm else None)
        build_plugin.find_tool("ld.lld", Path(llvm) if llvm else None)
    except FileNotFoundError:
        pytest.skip("LLVM not found")
    out /= "gear.dll" if sys.platform == "win32" else "gear.so"
    flags = ["-shared", "-nostdlib", "-ffreestanding", "-fno-builtin", "-O1", "-fuse-ld=lld"]
    flags += ["-DZZF_ITEM_SPIKE", f"-I{SRC}", *extra, str(SRC / "gear_save.c"), "-o", str(out)]
    if sys.platform == "win32":
        flags += ["-Wl,-noentry"] + [f"-Wl,-export:{f}" for f in API]
    else:
        flags += ["-fPIC"]
    subprocess.run([str(clang), *flags], check=True)
    return ctypes.CDLL(str(out))


@pytest.fixture(scope="module")
def lib(tmp_path_factory: pytest.TempPathFactory) -> ctypes.CDLL:
    return build(tmp_path_factory.mktemp("gear"))


def put_entry(slot: bytearray, i: int, kind: int, wid: int, extra: int = 0) -> None:
    e = bytearray(ENTRY)
    e[0:2] = kind.to_bytes(2, "little")
    e[2:4] = wid.to_bytes(2, "little")
    e[10] = extra  # anything else in the entry
    slot[EQBOX + ENTRY * i : EQBOX + ENTRY * (i + 1)] = e


def u16(slot: bytearray, at: int) -> int:
    return int.from_bytes(slot[at : at + 2], "little")


def set_u16(slot: bytearray, at: int, v: int) -> None:
    slot[at : at + 2] = v.to_bytes(2, "little")


def hunter(sword_at: int = 5) -> bytearray:
    """A slot: GU's Great Sword 1 at 2, ZZF's test sword (class 0, ID 137) at sword_at, worn, in
    My Set 3, on the slot header's copy and the Guild Card."""
    slot = bytearray(SLOT)
    put_entry(slot, 2, 7, 1, 9)
    put_entry(slot, sword_at, 7, 137, 7)
    for x in range(7):
        set_u16(slot, WORN + 2 * x, NONE)
    set_u16(slot, WORN, sword_at)
    slot[COPIES : COPIES + ENTRY] = slot[EQBOX + ENTRY * sword_at : EQBOX + ENTRY * (sword_at + 1)]
    slot[CARD : CARD + 4] = slot[COPIES : COPIES + 4]
    slot[CARD + 10] = 5
    set_u16(slot, MYSETS + 3 * 0x88 + 0x30, sword_at)
    slot[MYSETS + 3 * 0x88 + 0x3E] = 44  # a jewel in the sword's copy
    return slot


def split(lib: ctypes.CDLL, slot: bytearray, aside: bytes = b"") -> tuple[bytes, int]:
    buf = (ctypes.c_uint8 * SLOT).from_buffer(slot)
    out = (ctypes.c_uint8 * CAP)()
    left = ctypes.c_uint32()
    n = lib.gear_split(buf, aside, len(aside), out, ctypes.byref(left))
    return bytes(out[:n]), left.value


def merge(lib: ctypes.CDLL, slot: bytearray, rec: bytes) -> tuple[bytes, list[int]]:
    buf = (ctypes.c_uint8 * SLOT).from_buffer(slot)
    before = bytes(slot)
    aside = (ctypes.c_uint8 * CAP)()
    aside_n = ctypes.c_uint32()
    journal = (ctypes.c_uint8 * JOURNAL)()
    stats = (ctypes.c_uint32 * 4)()
    jn = lib.gear_merge(buf, rec, len(rec), aside, ctypes.byref(aside_n), journal, stats)
    after = bytes(slot)
    lib.gear_restore(buf, journal, jn)  # the journal puts the slot back exactly
    assert bytes(slot) == before
    slot[:] = after
    return bytes(aside[: aside_n.value]), list(stats)


def test_vanilla_slot_untouched(lib: ctypes.CDLL) -> None:
    slot = hunter()
    put_entry(slot, 5, 7, 136)  # GU's last Great Sword
    before = bytes(slot)
    assert split(lib, slot) == (b"", 0)
    assert bytes(slot) == before
    assert lib.gear_held(bytes(slot)) == 0


def test_only_zzf_blocks_are_zzf(lib: ctypes.CDLL) -> None:
    slot = bytearray(SLOT)
    put_entry(slot, 0, 12, 200)  # class 5: Magnet Spike's
    put_entry(slot, 1, 25, 3)  # Tonfa's type
    put_entry(slot, 2, 7, 256)  # past the u8 upgrade IDs
    put_entry(slot, 3, 1, 1286)  # GU's last armour series
    put_entry(slot, 4, 5, 2304)  # past ZZF's armour block
    put_entry(slot, 6, 6, 1287)  # type 6: not an armour part
    assert lib.gear_held(bytes(slot)) == 0
    assert split(lib, slot) == (b"", 0)


def test_split_then_merge_is_exact(lib: ctypes.CDLL) -> None:
    slot = hunter()
    before = bytes(slot)
    assert lib.gear_held(before) == 1
    rec, left = split(lib, slot)
    assert left == 0 and lib.gear_valid(rec, len(rec)) == 1
    assert not any(slot[EQBOX + ENTRY * 5 : EQBOX + ENTRY * 6])  # the sword is out of GU's slot
    assert u16(slot, WORN) == 2 and slot[CLASS_AT[0]] == 0  # GU's sword 1 worn instead
    assert slot[COPIES : COPIES + ENTRY] == slot[EQBOX + ENTRY * 2 : EQBOX + ENTRY * 3]
    assert not any(slot[CARD : CARD + 44])
    assert u16(slot, MYSETS + 3 * 0x88 + 0x30) == NONE and slot[MYSETS + 3 * 0x88 + 0x3E] == 0
    assert lib.gear_held(bytes(slot)) == 0
    aside, stats = merge(lib, slot, rec)
    assert aside == b"" and stats[0] == 5 and stats[1:] == [0, 0, 0]  # sword, worn, copy, card, set
    assert bytes(slot) == before


def test_starter_when_no_vanilla_weapon(lib: ctypes.CDLL) -> None:
    slot = hunter()
    put_entry(slot, 2, 1, 4)  # an armour piece instead of GU's sword
    slot[CLASS_AT[0]] = slot[CLASS_AT[1]] = 0
    before = bytes(slot)
    rec, left = split(lib, slot)
    assert left == 0
    assert u16(slot, WORN) == 0  # the starter, in entry 0
    assert u16(slot, EQBOX) == 8 and u16(slot, EQBOX + 2) == 1
    assert slot[CLASS_AT[0]] == 1 and slot[CLASS_AT[1]] == 1
    merge(lib, slot, rec)
    assert bytes(slot) == before


def test_nothing_to_hold_keeps_everything(lib: ctypes.CDLL) -> None:
    slot = hunter()
    for i in range(2000):
        if i != 5:
            put_entry(slot, i, 1, 4)
    before = bytes(slot)
    assert split(lib, slot) == (b"", 1)
    assert bytes(slot) == before


def test_taken_entry_moves_and_references_follow(lib: ctypes.CDLL) -> None:
    slot = hunter()
    rec, _ = split(lib, slot)
    put_entry(slot, 5, 1, 9)  # played without ZZF: entry 5 now holds an armour piece
    _, stats = merge(lib, slot, rec)
    assert stats[1] == 1  # moved
    assert u16(slot, EQBOX + ENTRY * 0 + 2) == 137  # first empty entry
    assert u16(slot, WORN) == 0 and u16(slot, MYSETS + 3 * 0x88 + 0x30) == 0


def test_changed_without_zzf_is_kept(lib: ctypes.CDLL) -> None:
    slot = hunter()
    rec, _ = split(lib, slot)
    set_u16(slot, WORN, NONE)  # the hunter took GU's sword off
    _, stats = merge(lib, slot, rec)
    assert stats[2] >= 1 and u16(slot, WORN) == NONE


def test_unknown_piece_goes_aside_and_back(lib: ctypes.CDLL) -> None:
    slot = hunter()
    put_entry(slot, 5, 7, 140)  # a Great Sword this build does not have
    slot[COPIES : COPIES + 4] = slot[EQBOX + ENTRY * 5 : EQBOX + ENTRY * 5 + 4]
    rec, _ = split(lib, slot)
    aside, stats = merge(lib, slot, rec)
    assert stats[3] == 1 and len(aside) == 4 + 2 + ENTRY
    assert u16(slot, WORN) == 2 and slot[COPIES : COPIES + 4] == slot[EQBOX + 72 : EQBOX + 76]
    rec2, _ = split(lib, slot, aside)  # the next save keeps it
    assert aside in rec2


def test_valid_refuses_bad_records(lib: ctypes.CDLL) -> None:
    slot = hunter()
    rec, _ = split(lib, slot)
    assert lib.gear_valid(rec, len(rec)) == 1
    assert lib.gear_valid(rec, len(rec) - 1) == 0
    assert lib.gear_valid(b"\x09\x00\x00\x00", 4) == 0
    big = b"\x03\x00" + (8).to_bytes(2, "little") + SLOT.to_bytes(4, "little")  # past the slot
    assert lib.gear_valid(big + b"\x01\x00\x00\x00", 12) == 0


def test_worn_changed_without_zzf_keeps_class_and_starter(lib: ctypes.CDLL) -> None:
    slot = hunter()
    put_entry(slot, 2, 10, 4)  # a Lance (class 3) is the only other weapon
    rec, _ = split(lib, slot)
    assert u16(slot, WORN) == 2 and slot[CLASS_AT[0]] == 3
    set_u16(slot, WORN + 2, 2)  # played without ZZF: a helmet changed
    merge(lib, slot, rec)
    assert u16(slot, WORN) == 2 and slot[CLASS_AT[0]] == 3 and slot[CLASS_AT[1]] == 3
    slot = hunter()
    put_entry(slot, 2, 1, 4)  # no other weapon: the starter in entry 0
    rec, _ = split(lib, slot)
    set_u16(slot, WORN + 2, 2)
    merge(lib, slot, rec)
    assert u16(slot, WORN) == 0 and u16(slot, EQBOX) == 8  # the starter stays where it is worn


def test_magnet_spike_weapon_never_the_replacement(lib: ctypes.CDLL) -> None:
    slot = hunter()
    put_entry(slot, 2, 12, 3)  # only Magnet Spike's weapon besides ZZF's sword
    split(lib, slot)
    assert u16(slot, WORN) == 0 and slot[CLASS_AT[0]] == 1  # the starter, not class 5


def test_asides_come_first_when_full(lib: ctypes.CDLL) -> None:
    slot = hunter()
    put_entry(slot, 5, 7, 140)
    rec, _ = split(lib, slot)
    aside, _ = merge(lib, slot, rec)
    full = bytearray(SLOT)
    for i in range(1000):
        put_entry(full, i, 7, 137)
    out, left = split(lib, full, aside)
    assert out.startswith(aside) and left > 0


SMITHY, BY_ID = 0x36AF, 0x45DF  # per class: listed + NEW (40 B), by ID (128 B, never split)


def set_bit(slot: bytearray, at: int, b: int) -> None:
    slot[at + b // 8] |= 1 << (b % 8)


def bits_rec(at: int, first: int, n: int) -> bytes:
    payload = at.to_bytes(4, "little") + first.to_bytes(2, "little") + n.to_bytes(2, "little")
    return b"\x04\x00\x08\x00" + payload


def test_smithy_bits_out_and_back(lib: ctypes.CDLL) -> None:
    slot = bytearray(SLOT)  # no gear held: the marks still go
    for b in (94, 95, 96, 159):
        set_bit(slot, SMITHY, b)  # w00 listed: GU's records 0..94
    for b in (136, 137):
        set_bit(slot, SMITHY + 20, b)  # w00 NEW: ZZF's from 137
    for b in (136, 188, 252, 922):
        set_bit(slot, BY_ID, b)  # by ID: a save that never ran a mod has bits past GU's count here
    set_bit(slot, SMITHY + 40 * 5, 120)  # Magnet Spike's class: never touched
    set_bit(slot, BY_ID + 128 * 5, 200)
    before = bytes(slot)
    rec, left = split(lib, slot)
    assert left == 0 and lib.gear_valid(rec, len(rec)) == 1
    assert rec.count(b"\x04\x00\x08\x00") == 3  # 95..96, 159, NEW 137
    vanilla = bytearray(SLOT)
    marks = [(SMITHY, 94), (SMITHY + 20, 136), *((BY_ID, b) for b in (136, 188, 252, 922))]
    for at, b in marks:
        set_bit(vanilla, at, b)
    set_bit(vanilla, SMITHY + 40 * 5, 120)
    set_bit(vanilla, BY_ID + 128 * 5, 200)
    assert bytes(slot) == bytes(vanilla)
    aside, stats = merge(lib, slot, rec)
    assert aside == b"" and stats == [0, 0, 0, 0]  # marks are not pieces
    assert bytes(slot) == before


def test_bits_sharing_a_byte_restore_exactly(lib: ctypes.CDLL) -> None:
    slot = bytearray(SLOT)
    for b in (96, 98):  # two runs in one byte
        set_bit(slot, SMITHY, b)
    before = bytes(slot)
    rec, _ = split(lib, slot)
    assert rec.count(b"\x04\x00\x08\x00") == 2
    merge(lib, slot, rec)  # checks the journal puts the slot back exactly
    assert bytes(slot) == before


def test_valid_refuses_bits_outside_zzf(lib: ctypes.CDLL) -> None:
    assert lib.gear_valid(bits_rec(SMITHY, 95, 65), 12) == 1  # ZZF's whole w00 listed block
    for bad in (
        bits_rec(SMITHY, 94, 1),  # GU's record 94
        bits_rec(SMITHY, 95, 66),  # past bit 159
        bits_rec(BY_ID, 137, 1),  # the by-ID map is never split
        bits_rec(SMITHY, 95, 0),
        bits_rec(SMITHY + 40 * 5, 100, 1),  # Magnet Spike's class
        bits_rec(SMITHY + 1, 100, 1),  # not a map
    ):
        assert lib.gear_valid(bad, 12) == 0


def store(lib: ctypes.CDLL, cat: int, bit: int) -> tuple[int, int]:
    mask = ctypes.c_uint8()
    return lib.store_at(cat, bit, ctypes.byref(mask)) & 0xFFFFFFFF, mask.value


def test_store_takes_only_marks_past_the_game_arrays(lib: ctypes.CDLL) -> None:
    gu, past = 0xFFFFFFFF, 0xFFFFFFFE
    assert store(lib, 7, 159)[0] == gu and store(lib, 1, 2303)[0] == gu
    # categories GU's setters refuse
    assert store(lib, 0, 9000)[0] == gu and store(lib, 22, 9000)[0] == gu
    assert store(lib, 7, 160) == (0, 1) and store(lib, 7, 255) == (11, 0x80)
    assert store(lib, 21, 160) == (14 * 12, 1)  # class 14
    assert store(lib, 1, 2304) == (180, 1) and store(lib, 5, 6399) == (180 + 4 * 512 + 511, 0x80)
    assert store(lib, 7, 256)[0] == past and store(lib, 3, 6400)[0] == past
    seen = {store(lib, c, b) for c in range(1, 22) for b in range(0, 6400)} - {(gu, 0), (past, 0)}
    assert len(seen) == 15 * 96 + 5 * 4096  # one place per mark, none shared
    assert max(at for at, _ in seen) == 2740 - 1  # STORE_BYTES


def test_armour_split_then_merge_is_exact(lib: ctypes.CDLL) -> None:
    slot = hunter()
    put_entry(slot, 5, 7, 1, 9)  # no ZZF sword: only the armour
    put_entry(slot, 6, 1, 4)  # GU's head piece
    put_entry(slot, 8, 1, 1287, 3)  # ZZF's test head, worn
    set_u16(slot, WORN + 2, 8)
    before = bytes(slot)
    assert lib.gear_held(before) == 1
    rec, left = split(lib, slot)
    assert left == 0 and lib.gear_valid(rec, len(rec)) == 1
    assert not any(slot[EQBOX + ENTRY * 8 : EQBOX + ENTRY * 9])  # out of GU's box
    assert u16(slot, WORN + 2) != 8  # not worn in GU's save
    merge(lib, slot, rec)
    assert bytes(slot) == before


def test_undefined_armour_goes_aside(lib: ctypes.CDLL) -> None:
    slot = hunter()
    put_entry(slot, 8, 2, 1300)  # a ZZF series this build does not have
    rec, _ = split(lib, slot)
    aside, stats = merge(lib, slot, rec)
    assert stats[3] >= 1 and len(aside) >= 4 + 2 + ENTRY


def test_armour_aside_when_its_tables_are_not_in(lib: ctypes.CDLL) -> None:
    slot = hunter()
    put_entry(slot, 8, 1, 1287)  # ZZF's test head
    rec, _ = split(lib, slot)
    lib.gear_kinds(1)  # only the weapon tables hold ZZF's this session
    try:
        aside, stats = merge(lib, slot, rec)
    finally:
        lib.gear_kinds(3)
    assert (
        stats[3] == 1 and len(aside) == 4 + 2 + ENTRY
    )  # the head waits aside, the sword goes back
    assert u16(slot, EQBOX + ENTRY * 5 + 2) == 137


ARMOUR_SMITHY, ARMOUR_BY_ID = 0x3907, 0x4D5F  # per part: listed + NEW (576 B); by ID (never split)
GU_ACREATE = (563, 554, 538, 517, 548)


def test_armour_marks_out_and_back(lib: ctypes.CDLL) -> None:
    slot = bytearray(SLOT)
    for p, c in enumerate(GU_ACREATE):
        at = ARMOUR_SMITHY + 576 * p
        set_bit(slot, at, 4 * c - 1)  # GU's last record's last sub: stays
        set_bit(slot, at, 4 * c)  # ZZF's first record ([V] the bench save: 2252 for heads)
        set_bit(slot, at, 2303)
        set_bit(slot, at + 288, 1286)  # NEW of GU's last series: stays
        set_bit(slot, at + 288, 1287)  # NEW of ZZF's first series
        set_bit(slot, at + 288, 2303)  # NEW's last bit, beside the next part's map
    for b in (2052, 3267):
        set_bit(slot, ARMOUR_BY_ID, b)  # vanilla bits past 1287 (U49)
    before = bytes(slot)
    rec, left = split(lib, slot)
    assert left == 0 and lib.gear_valid(rec, len(rec)) == 1
    assert rec.count(b"\x04\x00\x08\x00") == 20
    vanilla = bytearray(SLOT)
    for p, c in enumerate(GU_ACREATE):
        set_bit(vanilla, ARMOUR_SMITHY + 576 * p, 4 * c - 1)
        set_bit(vanilla, ARMOUR_SMITHY + 576 * p + 288, 1286)
    for b in (2052, 3267):
        set_bit(vanilla, ARMOUR_BY_ID, b)
    assert bytes(slot) == bytes(vanilla)
    merge(lib, slot, rec)  # the journal (sized for every map) puts it back exactly
    assert bytes(slot) == before


def test_armour_journal_room() -> None:
    gu = make_gear.blocks("armor_create")
    assert tuple(gu[f"a{p:02d}"][2] for p in range(5)) == GU_ACREATE
    assert all(288 - (4 * c) // 8 <= 36 for c in GU_ACREATE)  # gear_save.h's 5 x (6 + 36)


def test_valid_refuses_armour_bits_outside_zzf(lib: ctypes.CDLL) -> None:
    assert lib.gear_valid(bits_rec(ARMOUR_SMITHY, 2252, 52), 12) == 1
    assert lib.gear_valid(bits_rec(ARMOUR_SMITHY, 2251, 1), 12) == 0  # GU's
    assert lib.gear_valid(bits_rec(ARMOUR_SMITHY + 288, 1286, 1), 12) == 0  # GU's NEW
    assert lib.gear_valid(bits_rec(ARMOUR_SMITHY, 2303, 2), 12) == 0  # past the map
    assert lib.gear_valid(bits_rec(ARMOUR_BY_ID, 1287, 1), 12) == 0


def preview(lib: ctypes.CDLL, slot: bytearray, rec: bytes) -> int:
    buf = (ctypes.c_uint8 * SLOT).from_buffer(slot)
    journal = (ctypes.c_uint8 * PREVIEW)()
    before = bytes(slot)
    n = int(lib.gear_preview(buf, rec, len(rec), journal))
    after = bytes(slot)
    lib.gear_unpreview(buf, journal, n)  # undone exactly
    assert bytes(slot) == before
    slot[:] = after
    return n


def test_preview_shows_only_the_header(lib: ctypes.CDLL) -> None:
    slot = hunter()
    put_entry(slot, 8, 1, 1287)  # ZZF's test head, worn, on the header copy
    set_u16(slot, WORN + 2, 8)
    slot[COPIES + 44 : COPIES + 44 + ENTRY] = slot[EQBOX + ENTRY * 8 : EQBOX + ENTRY * 9]
    original = bytes(slot)
    rec, _ = split(lib, slot)
    stand_in = bytes(slot)
    assert preview(lib, slot, rec) > 0
    for k in (0, 1):  # the sword's and the head's copies as before the split
        at = COPIES + 44 * k
        assert slot[at : at + ENTRY] == original[at : at + ENTRY]
    assert slot[CLASS_AT[0]] == original[CLASS_AT[0]]
    changed = [i for i in range(SLOT) if slot[i] != stand_in[i]]
    assert all(COPIES <= i < COPIES + 7 * 44 or i == CLASS_AT[0] for i in changed)  # nothing else
    copied = bytearray(slot)  # GU copied the previewed slot in memory
    other = bytearray(slot)
    set_u16(
        other, COPIES + 2, 138
    )  # another ZZF sword than the previewed one: not ZZF's look, never touched
    src = bytes(slot)
    assert lib.gear_scrub((ctypes.c_uint8 * SLOT).from_buffer(copied), src) == 2
    assert (
        u16(copied, COPIES) == 8 and u16(copied, COPIES + 44) == 1 and u16(copied, COPIES + 46) == 0
    )
    assert lib.gear_scrub((ctypes.c_uint8 * SLOT).from_buffer(other), src) == 1  # only the head


def test_preview_skips_what_is_not_in(lib: ctypes.CDLL) -> None:
    slot = hunter()
    rec, _ = split(lib, slot)
    lib.gear_kinds(2)  # the weapon tables do not hold ZZF's this session
    try:
        assert preview(lib, slot, rec) == 0
    finally:
        lib.gear_kinds(3)
    set_u16(slot, COPIES + 2, 3)  # GU changed the copy since the split
    assert preview(lib, slot, rec) == 0


def test_preview_class_byte_with_the_weapon(lib: ctypes.CDLL) -> None:
    slot = hunter()
    put_entry(slot, 2, 1, 4)  # no GU weapon: the split's stand-in is the starter (class 1)
    original = bytes(slot)
    rec, _ = split(lib, slot)
    assert slot[CLASS_AT[0]] == 1
    preview(lib, slot, rec)
    assert slot[CLASS_AT[0]] == original[CLASS_AT[0]] == 0  # back with the sword's copy
    assert slot[CLASS_AT[1]] == 1  # the player record's: not the slot select's


def test_unpreview_keeps_what_gu_wrote_since(lib: ctypes.CDLL) -> None:
    slot = hunter()
    put_entry(slot, 8, 1, 1287)
    set_u16(slot, WORN + 2, 8)
    slot[COPIES + 44 : COPIES + 44 + ENTRY] = slot[EQBOX + ENTRY * 8 : EQBOX + ENTRY * 9]
    original = bytes(slot)
    rec, _ = split(lib, slot)
    buf = (ctypes.c_uint8 * SLOT).from_buffer(slot)
    journal = (ctypes.c_uint8 * PREVIEW)()
    n = lib.gear_preview(buf, rec, len(rec), journal)
    set_u16(slot, COPIES + 44 + 2, 5)  # GU wrote the head's copy since (another head): it stays
    assert lib.gear_unpreview(buf, journal, n) == 1  # only the sword's copy is undone
    assert u16(slot, COPIES + 44 + 2) == 5 and u16(slot, COPIES + 2) != 137
    assert original[COPIES + 2 : COPIES + 4] == (137).to_bytes(2, "little")


QUESTS = 0x2C77  # the cleared, seen and failed maps, 0x100 B each
HISTORY = 0xC7AD5  # the card's quest history, 10 x 160 B
ZZF_INDEX, ZZF_QUEST = 1509, 199  # the bench build's quest: GU's 1509 entries, then ZZF's


def quests_rec(m: int, *ids: int) -> bytes:
    payload = bytes([m, 0]) + len(ids).to_bytes(2, "little")
    payload += b"".join(i.to_bytes(4, "little") for i in ids)
    return bytes([5, 0]) + len(payload).to_bytes(2, "little") + payload


def test_quest_bits_out_and_back(lib: ctypes.CDLL) -> None:
    lib.gear_quests_in(1)
    slot = bytearray(SLOT)
    for m in (0, 1):  # cleared and seen
        set_bit(slot, QUESTS + 0x100 * m, ZZF_INDEX)
        set_bit(slot, QUESTS + 0x100 * m, 1508)  # GU's last quest: never touched
        set_bit(slot, QUESTS + 0x100 * m, 1510)  # past ZZF's quests: not known to be ZZF's
    set_u16(slot, HISTORY + 160 * 3 + 6, ZZF_QUEST)
    slot[HISTORY + 160 * 3 + 20] = 7  # something else in that history record
    set_u16(slot, HISTORY + 160 * 4 + 6, 106)  # GU's quest: stays
    before = bytes(slot)
    rec, left = split(lib, slot)
    assert left == 0 and lib.gear_valid(rec, len(rec)) == 1
    assert quests_rec(0, ZZF_QUEST) in rec and quests_rec(1, ZZF_QUEST) in rec
    vanilla = bytearray(before)
    for m in (0, 1):
        vanilla[QUESTS + 0x100 * m + ZZF_INDEX // 8] &= ~(1 << (ZZF_INDEX % 8)) & 0xFF
    vanilla[HISTORY + 160 * 3 : HISTORY + 160 * 4] = bytes(160)
    assert bytes(slot) == bytes(vanilla)
    aside, _ = merge(lib, slot, rec)
    assert aside == b""
    assert bytes(slot) == before


def test_unknown_quest_goes_aside(lib: ctypes.CDLL) -> None:
    lib.gear_quests_in(1)
    slot = bytearray(SLOT)
    before = bytes(slot)
    # 11131: a quest this build lacks
    aside, stats = merge(lib, slot, quests_rec(2, 11131, ZZF_QUEST, ZZF_QUEST))
    assert aside == quests_rec(2, 11131) and stats[3] == 1
    after = bytearray(before)
    set_bit(after, QUESTS + 0x200, ZZF_INDEX)  # failed: set once, the second ID changes nothing
    assert bytes(slot) == bytes(after)
    rec, _ = split(lib, slot, aside)  # the aside is written again, first
    assert rec.startswith(quests_rec(2, 11131)) and quests_rec(2, ZZF_QUEST) in rec


def test_items_save_keeps_the_asides_after_a_save() -> None:
    # a second save with no load between must write them again: nothing in a pack may drop them
    src = (SRC / "items_save.c").read_text(encoding="utf-8")
    body = src[src.index("static void split_slot(") :]
    assert "aside_n = " not in body[: body.index("\n}\n")]


def test_quests_sharing_a_byte_restore_exactly(tmp_path: Path) -> None:
    two = tmp_path / "two.h"  # the bench quest and a second one, bits 1509 and 1510
    two.write_text(
        '#include "quest.h"\n#undef ZZF_QUEST_N\n#undef ZZF_QUEST_IDS\n'
        "#define ZZF_QUEST_N 2U\n#define ZZF_QUEST_IDS {199U, 11131U}\n",
        encoding="utf-8",
    )
    lib2 = build(tmp_path, "-include", str(two))
    lib2.gear_quests_in(1)
    slot = bytearray(SLOT)
    for b in (ZZF_INDEX, ZZF_INDEX + 1):
        set_bit(slot, QUESTS, b)
    before = bytes(slot)
    rec, _ = split(lib2, slot)
    assert rec == quests_rec(0, ZZF_QUEST, 11131) and not any(slot)
    merge(lib2, slot, rec)  # checks the journal puts the slot back exactly
    assert bytes(slot) == before


def test_valid_refuses_bad_quest_records(lib: ctypes.CDLL) -> None:
    assert lib.gear_valid(quests_rec(1, ZZF_QUEST), 12) == 1
    for bad in (
        quests_rec(3, ZZF_QUEST),  # no fourth map
        quests_rec(0, ZZF_QUEST)[:-1],  # the count says more than the record holds
        bytes([5, 0, 4, 0, 0, 1, 0, 0]),  # the byte after the map is not 0
    ):
        assert lib.gear_valid(bad, len(bad)) == 0


def test_quests_left_alone_until_zzf_quests_are_in(lib: ctypes.CDLL) -> None:
    lib.gear_quests_in(0)  # ZZF's quest not at index 1509 (another list, or none loaded yet)
    try:
        slot = bytearray(SLOT)
        set_bit(slot, QUESTS, ZZF_INDEX)  # another mod's quest at that index
        set_u16(slot, HISTORY + 6, ZZF_QUEST)
        before = bytes(slot)
        assert split(lib, slot) == (b"", 0)
        assert bytes(slot) == before
        aside, stats = merge(lib, bytearray(SLOT), quests_rec(1, ZZF_QUEST))
        assert aside == quests_rec(1, ZZF_QUEST) and stats[3] == 1  # kept, not set
        lib.gear_quests_in(1)
        rec, _ = split(lib, slot)  # its history record: aside too, never in the slot
        lib.gear_quests_in(0)
        target = bytearray(SLOT)
        aside, stats = merge(lib, target, rec)
        assert aside == rec and stats[3] == 2 and not any(target)
    finally:
        lib.gear_quests_in(1)
