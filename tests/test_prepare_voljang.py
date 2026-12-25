"""tools/prepare_voljang.py, on made-up files."""

import struct
import zlib

import pytest
from fix_weapon_models import ENTRY, SIZE, fix_archive
from prepare_voljang import MESSAGE, PARTS, QUEST, ROWS, change, prepared
from test_fix_weapon_models import archive


def parts(*rows: tuple[int, int]) -> bytes:
    data = bytearray(ROWS)
    data[:4], data[8] = b"DTP\0", len(rows)
    for part, hits in rows:
        data += bytes((part, hits, hits, 0))
    return bytes(data) + b"rest"


def text(*fields: str) -> bytes:
    label, body = b"questData_1", ("\0".join(fields) + "\0").encode()
    head = struct.pack("<4s20x4I", b"GMD\0", len(fields), 0, len(body), len(label))
    return head + label + b"\0" + body


def test_each_broken_part_gets_its_reward_slot() -> None:
    before = parts((0, 2), (2, 1), (1, 1), (6, 2))
    after = change("em111", PARTS, before)
    assert [after[ROWS + 4 * i + 3] for i in range(4)] == [1, 2, 2, 3]
    assert [i for i, (a, b) in enumerate(zip(before, after, strict=True)) if a != b] == [
        ROWS + 4 * i + 3 for i in range(4)
    ]


def test_another_monster_is_refused() -> None:
    with pytest.raises(ValueError, match="Voljang"):
        change("em001", PARTS, parts((0, 2), (3, 1)))
    with pytest.raises(ValueError, match="Voljang"):
        change("em001", PARTS, b"none")


def test_quest_text_changes_and_the_game_s_own_lines_stay() -> None:
    before = text("t", "c", "d", "No sub", "o", "Time up", "None")
    after = change("spa\\quest\\questData_11000011_spa", MESSAGE, before)
    start = 41 + struct.unpack_from("<I", after, 36)[0]
    assert struct.unpack_from("<I", after, 32)[0] == len(after) - start
    fields = after[start:].decode().split("\0")
    assert (fields[3], fields[5], fields[6], fields[7]) == ("No sub", "Time up", "None", "")
    assert fields[4] == "Abate un Voljang" and "\r\n" in fields[2]
    with pytest.raises(ValueError, match="quest text"):
        change("questData_11000011_spa", MESSAGE, text("t", "c"))


def test_quest_ranks_change_and_nothing_else() -> None:
    def quest(number: int, *ranks: int) -> bytes:
        return struct.pack("<12xI89x3B111x", number, *ranks)

    for number, theirs, ours in (
        (11000011, (47, 69, 62), (30, 69, 62)),
        (11000012, (80, 122, 118), (52, 105, 118)),
        (11000001, (24, 26, 20), (24, 26, 20)),
    ):
        after = change("questData_x", QUEST, quest(number, *theirs))
        assert after == quest(number, *ours)
        assert change("questData_x", QUEST, after) == after
    with pytest.raises(ValueError, match="quest data"):
        change("questData_11000012", QUEST, quest(11000012, 80, 7, 118))


def test_an_archive_with_nothing_of_voljang_is_refused() -> None:
    with pytest.raises(ValueError, match="nothing to change"):
        prepared("arc/x.arc", archive((5, b"other")))


def test_archive_keeps_the_rest_and_the_new_size() -> None:
    raw = parts((0, 2), (2, 1), (1, 1), (6, 2))
    before = archive((5, b"other"), (PARTS, raw))
    after = fix_archive(before, lambda _name, kind, data: data + b"++" if kind == PARTS else data)
    head = 8 if before[8] else 12
    for i, (old, new) in enumerate(((b"other", b"other"), (raw, raw + b"++"))):
        _, size, flags, at = struct.unpack_from("<4I", after, head + ENTRY * i + 64)
        assert zlib.decompress(after[at : at + size]) == new and flags & SIZE == len(new), old
