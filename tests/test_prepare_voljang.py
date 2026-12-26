"""tools/prepare_voljang.py, on made-up files."""

import struct
import zlib

import pytest
from fix_weapon_models import ENTRY, SIZE, fix_archive
from prepare_voljang import (
    ARENA,
    BOSS,
    BOSSES,
    CARVES,
    LINK,
    MESSAGE,
    PARTS,
    QUEST,
    REWARDS,
    ROWS,
    RUINS,
    SPOT,
    SUPPLIES,
    VOLCANO,
    VOLJANG,
    ZINOGRE,
    alone_archive,
    change,
    entries,
    pack,
    pair_archive,
    pair_data,
    prepared,
)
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
    def ranks(number: int, map_id: int, *ranks: int) -> bytes:
        return struct.pack("<12xI4xB84x3B111x", number, map_id, *ranks)

    for number, theirs, ours in (
        (11000011, (16, 47, 69, 62), (19, 30, 69, 62)),
        (11000012, (16, 80, 122, 118), (19, 52, 105, 118)),
        (11000001, (70, 24, 26, 20), (70, 24, 26, 20)),
    ):
        after = change("questData_x", QUEST, ranks(number, *theirs))
        assert after == ranks(number, *ours)
        assert change("questData_x", QUEST, after) == after
    with pytest.raises(ValueError, match="quest data"):
        change("questData_11000012", QUEST, ranks(11000012, 16, 80, 7, 118))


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


def quest(number: int, *monsters: tuple[int, int, int]) -> bytes:
    data = bytearray(369)
    struct.pack_into("<I", data, 12, number)
    for i, (monster, health, attack) in enumerate(monsters):
        struct.pack_into("<HB2x2B", data, BOSSES + BOSS * i, monster, 0, health, attack)
    return bytes(data)


def test_voljang_s_quests_go_to_the_volcano_with_cool_drinks() -> None:
    after = change("questData_11000012", QUEST, quest(11000012, (VOLJANG, 80, 122)))
    assert after[20] == VOLCANO
    place = change("quest\\boss\\setEmMain\\b_m16em111_00", SPOT, bytes(32))
    assert struct.unpack_from("<3f", place, 0x14) == (226.0, -23.0, 2647.0)
    assert change("b_m00em000_00", SPOT, bytes(32)) == bytes(32)
    box = struct.pack("<8x2H", 1716, 3) + bytes(156)
    after = change("supp_11000011", SUPPLIES, box)
    assert struct.unpack_from("<12H", after, 8) == (1716, 3, *(23, 1) * 4, 0, 0)
    assert change("supp_11000011", SUPPLIES, after) == after


def test_a_quest_with_both_monsters() -> None:
    lines = text("t", "c", "d", "No sub", "o", "Time up", "None").replace(b"questData_1\0", b"")
    lines = lines[:36] + struct.pack("<I", 0) + b"\0" + lines[40:]
    name = "questData_11000011"
    his = struct.pack("<8x2B14x", 1, 1) + struct.pack("<H2B", 1240, 1, 100)
    voljang = pack(
        {
            "quest\\boss\\setEmMain\\b_m16em111_00": (SPOT, bytes(32)),
            f"loc\\quest\\questData\\{name}": (QUEST, quest(11000011, (VOLJANG, 47, 69))),
            "loc\\quest\\questLink\\questLink_11000011": (
                LINK,
                bytes(192) + b"rem_800011" + b"rem_900011",
            ),
            "quest\\rem\\rem_700011": (REWARDS, b"his"),
            "quest\\rem\\rem_800011": (REWARDS, bytes(28)),
            "quest\\rem\\rem_900011": (REWARDS, bytes(28)),
            f"spa\\quest\\questData\\{name}_spa": (MESSAGE, lines),
            "quest\\supp\\supp_11000011": (SUPPLIES, bytes(168)),
        }
    )
    zinogre = pack(
        {
            "quest\\boss\\setEmMain\\b_m70em057_11": (SPOT, bytes(32)),
            "loc\\quest\\questData\\q": (QUEST, quest(11000002, (ZINOGRE, 47, 69))),
            "quest\\rem\\rem_700002": (REWARDS, his.ljust(184, b"\0")),
        }
    )
    number = 11020011
    files = pair_archive(voljang, zinogre, number)
    assert not any("11000011" in name for name in files)
    assert "quest\\supp\\supp_11020011" in files
    assert "quest\\boss\\setEmMain\\b_m70em057_11" in files
    # each monster has its own row of rewards, his with High Rank materials
    assert files["quest\\rem\\rem_700011"][1] == b"his"
    row = struct.pack("<H2B", 1239, 1, 100)
    assert files["quest\\rem\\rem_820011"][1][24:28] == row
    # and four that are always given, as the game rolls the second row less
    fixed = files["quest\\rem\\rem_920011"][1]
    assert (len(fixed), fixed[8:24]) == (184, bytes([3, 1] * 4 + [0] * 8))
    assert fixed[24:].rstrip(b"\0") == (row + b"\0\0\0\xff") * 4
    assert files["loc\\quest\\questLink\\questLink_11020011"][1].endswith(b"rem_820011rem_920011")
    data = files["loc\\quest\\questData\\questData_11020011"][1]
    assert struct.unpack_from("<I", data, 12)[0] == number
    # Zinogre waits: a quest with waves, hunt all, one monster at a time
    assert (data[16], data[20], data[29], data[178]) == (5, RUINS, 0, 0)
    assert data[31:40] == b"\3" + bytes(8)
    assert [data[BOSSES + BOSS * i + 5 : BOSSES + BOSS * i + 7] for i in (0, 1)] == [
        b"\x24\x45"
    ] * 2
    assert data[179:189] == bytes(10)
    base = quest(11000012, (VOLJANG, 1, 1)), 11020012, quest(11000003, (ZINOGRE, 1, 1))
    data = pair_data(*base)  # both at once
    assert (data[16], data[20], data[29]) == (0, RUINS, 1)
    assert struct.unpack_from("<BHBxBHB", data, 31) == (1, VOLJANG, 1, 1, ZINOGRE, 1)
    assert b"Voljang" in files["spa\\quest\\questData\\questData_11020011_spa"][1]
    assert [(n, k, d) for n, (k, d) in files.items()] == entries(pack(files))
    with pytest.raises(ValueError, match="quest data"):
        pair_archive(pack({"q": (QUEST, quest(1, (5, 1, 1)))}), zinogre, 11020011)


def test_zinogre_gives_high_rank_carves_in_high_rank() -> None:
    rows = struct.pack("<26x2BH2BH4B", 12, 1, 1240, 68, 1, 1251, 255, 255, 0, 0)
    high = change("enemy\\hagi\\hagi_s2_em057_11", CARVES, rows)
    assert struct.unpack("<26x2BH2BH4B", high) == (12, 1, 1239, 68, 1, 1250, 255, 255, 0, 0)
    assert change("enemy\\hagi\\hagi_s4_em057_11", CARVES, rows) == rows


def test_a_quest_archive_must_be_whole_and_voljang_s() -> None:
    archive = bytearray(pack({"q": (QUEST, quest(11000012, (5, 1, 1)))}))
    with pytest.raises(ValueError, match="quest data"):
        alone_archive(bytes(archive), 11020013)
    (at,) = struct.unpack_from("<I", archive, (8 if archive[8] else 12) + 76)
    archive[at] = 0
    with pytest.raises(ValueError, match="compressed"):
        entries(bytes(archive))


def test_voljang_alone_in_the_volcanic_arena() -> None:
    name = "loc\\quest\\questData\\questData_11000012"
    link = b"\0questData_11000012\0"
    voljang = pack(
        {
            "quest\\boss\\setEmMain\\b_m16em111_00": (SPOT, bytes(32)),
            name: (QUEST, quest(11000012, (VOLJANG, 80, 122))),
            "loc\\quest\\questLink\\questLink_11000012": (LINK, link),
            "quest\\supp\\supp_11000012": (SUPPLIES, bytes(168)),
        }
    )
    number = 11020013
    files = alone_archive(voljang, number)
    data = files[name.replace("11000012", "11020013")][1]
    assert (struct.unpack_from("<I", data, 12)[0], data[20]) == (number, ARENA)
    assert data[BOSSES + 5 : BOSSES + 7] == bytes((80, 105))
    link = files["loc\\quest\\questLink\\questLink_11020013"][1]
    assert link == b"\0questData_11020013\0"
    assert "quest\\supp\\supp_11020013" in files  # the link asks for it: else the blue box is empty
