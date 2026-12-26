"""Make ZZF's Voljang files and quests from the player's own files (mhgu-mods).

usage: python prepare_voljang.py <player nativeNX folder> <output folder>

mhgu-mods breaks the head, arms and tail without a reward: this names a reward slot for each, which
content/monster_reward/voljang.json fills. The texts are in content/quest_text/voljang.json.
Its G-star 4 quest also hits twice as hard as the game's own, and MHGU Recomp gives both quests
half as much health again: this brings them to the level of the game's own quests. Both are sent
to the game's volcano island (map 19), with its Cool Drinks. Two new quests join Voljang and Howling
Zinogre in the Fortress Ruins (map 71), built like the game's own quests with two monsters. A third
one is Voljang alone in Frontier's volcanic arena (map 72).
mhgu-mods gives Howling Zinogre's G Rank carves in High Rank too: there it gets the High Rank ones.
The files are the player's own: neither folder belongs in this repository.
"""

import json
import struct
import sys
from pathlib import Path

from fix_weapon_models import ENTRY, fix_archive, stored

TEXTS = Path(__file__).resolve().parent.parent / "content" / "quest_text" / "voljang.json"
PARTS = 0x1BBC291E  # GU's resource types: a monster's parts table (.dtp), a text (.gmd),
MESSAGE = 0x242BB29A
QUEST = 0x1BBFD18E  # a quest's data (.ext), its links (.qdl), where a monster stands
LINK = 0x00E0BB1C
SPOT = 0x2553701D
SUPPLIES = 0x54539AEE  # and what the blue box holds
CARVES = 0x33A84E14  # and what a monster's body and tail give
REWARDS = 0x5B3C302D  # and what completing a quest gives
ROWS = 77  # where the break rows of a .dtp start: part, hits, hits, reward slot
BREAKS = {(0, 2): 1, (2, 1): 2, (1, 1): 2, (6, 2): 3}  # head, one arm, other arm, tail
LABEL = 40  # where the label of a .gmd starts; the texts follow it
LINES = 7  # texts of a quest
QUEST_ID, KIND, MAP = 12, 16, 20  # in a quest's data; kind 5 has waves
BOTH = 29  # 1: both objectives are needed
FIRST, SECOND = 31, 36  # objectives: kind, monster, how many
BOSSES, BOSS = 100, 13  # rows: monster, ...
HEALTH, ATTACK = 105, 106  # the first row's ranks: rows of the game's em_nando_tbl
WAVES = 178  # how many monsters each wave brings: 0 is one at a time
ARRIVALS = 179  # rows of 5: when a monster comes (0: from the start or with its wave)
VOLJANG, ZINOGRE = 0x6F, 0xB39
VOLJANG_SPOT, ZINOGRE_SPOT = "em111_00", "b_m70em057_11"  # how their places end
POSITION = 0x14  # in a place
HIGH_CARVES, FIRST_CARVE = "_s2_em057_11", 26  # rows of 4: chance, how many, item
HIGH_ITEM = {  # Zinogre's G Rank material: its High Rank one
    1240: 1239,
    1243: 1242,
    1246: 1245,
    1249: 1248,
    1251: 1250,
    1254: 1253,
    1257: 1256,
}
FIRST_REWARD = 24  # rows of 4: item, how many, chance
# GU pays the first monster in one row, the second in the other, and in a third what is always given
MAIN, SECOND_LANE, FIXED_LANE = "rem_7", "rem_8", "rem_9"
ROLLS, ALWAYS, FIXED = 8, 3, 4  # where a table says how each roll goes; one always given; how many
SUPPLY_ROWS, SUPPLY_COUNT = 8, 40  # item and quantity
COOL_DRINK = struct.pack("<2H", 23, 1)
VOLCANO, VOLCANO_SPOT = 19, (226.0, -23.0, 2647.0)  # where the game's own quests put theirs
RUINS, ARENA = 71, 72
# Rank 122 is x12.8. The game's G-star 4 quests go from 97 (x6.2) to 120, and Voljang's own hits
# are about 40 % stronger than its monsters': 105 (x7.0) leaves it a little above their Rajang.
# MHGU Recomp takes a quest number like 11000012 for a village quest and multiplies its health by
# 1.5 in the Hub ([Village Quests] HubHP): 30 (x1.0) and 52 (x1.66) give back mhgu-mods' x1.5 and
# x2.5, in line with the game's own 7-star and G-star 4 quests.
RANKS = {  # quest: rank: mhgu-mods' value, ZZF's
    11000011: {HEALTH: (47, 30)},
    11000012: {HEALTH: (80, 52), ATTACK: (122, 105)},
}
# New quest: Voljang's quest and Zinogre's it is made from, whether Zinogre is a second wave,
# health and attack. Recomp leaves these numbers alone; the ranks are the middle of the
# game's own quests with two monsters: 7-star (36 health) and G-star 4 (62 health, 105 attack).
PAIRS = {
    11020011: (11000011, 11000002, True, 36, 69),
    11020012: (11000012, 11000003, False, 62, 105),
}
ALONE = {11020013: (11000012, 80, 105)}  # the G-star 4 quest again, free of that x1.5
SOURCES = {x for pair in PAIRS.values() for x in pair[:2]} | {x for x, *_ in ALONE.values()}
LOOSE = {QUEST: ".ext", LINK: ".qdl", MESSAGE: ".gmd"}  # files that also go outside the archive


def entries(archive: bytes) -> list[tuple[str, int, bytes]]:
    """Name, resource type and contents of all that an archive holds."""
    found: list[tuple[str, int, bytes]] = []

    def keep(name: str, kind: int, data: bytes) -> bytes:
        found.append((name, kind, data))
        return data

    fix_archive(archive, keep)
    if len(found) != struct.unpack_from("<H", archive, 6)[0]:
        raise ValueError("an archive entry is not compressed as the game does")
    return found


def pack(files: dict[str, tuple[int, bytes]]) -> bytes:
    """A GU archive (version 17, like the game's quests)."""
    table, body = bytearray(), bytearray()
    start = -(-(12 + ENTRY * len(files)) // 0x8000) * 0x8000
    for name, (kind, data) in files.items():
        blob = stored(data)
        table += struct.pack(
            "<64s4I", name.encode(), kind, len(blob), 0x40000000 | len(data), start + len(body)
        )
        body += blob
    head = struct.pack("<4sHHI", b"ARC\0", 17, len(files), 0) + table
    return head.ljust(start, b"\0") + bytes(body)


def reward_breaks(data: bytes) -> bytes:
    rows = [ROWS + 4 * i for i in range(data[8])] if data[:4] == b"DTP\0" else []
    if {(data[at], data[at + 1]) for at in rows} != set(BREAKS):
        raise ValueError("not Voljang's parts table")
    out = bytearray(data)
    for at in rows:
        out[at + 3] = BREAKS[data[at], data[at + 1]]
    return bytes(out)


def quest_text(data: bytes, text: dict[str, str]) -> bytes:
    count, length, label = struct.unpack_from("<I4xII", data, 24)
    start = LABEL + label + 1
    fields = data[start:].decode("utf-8").split("\0")
    if count != LINES or len(data) != start + length or len(fields) != LINES + 1:
        raise ValueError("not a quest text")
    fields[0], fields[1], fields[4] = text["title"], text["client"], text["objective"]
    fields[2] = text["description"].replace("\n", "\r\n")
    body = "\0".join(fields).encode("utf-8")
    out = bytearray(data[:start]) + body
    struct.pack_into("<I", out, 32, len(body))
    return bytes(out)


def quest_data(data: bytes) -> bytes:
    (quest,) = struct.unpack_from("<I", data, QUEST_ID)
    out = bytearray(data)
    for at, (theirs, ours) in RANKS.get(quest, {}).items():
        if data[at] not in (theirs, ours):
            raise ValueError("not the quest data ZZF knows")
        out[at] = ours
    if quest in RANKS:
        out[MAP] = VOLCANO
    return bytes(out)


def moved(data: bytes, spot: tuple[float, float, float]) -> bytes:
    return data[:POSITION] + struct.pack("<3f", *spot) + data[POSITION + 12 :]


def high_rank(data: bytes, first: int) -> bytes:
    """The table with High Rank items: one every 4 bytes, starting at the first."""
    out = bytearray(data)
    for at in range(first, len(data) - 1, 4):
        (item,) = struct.unpack_from("<H", data, at)
        struct.pack_into("<H", out, at, HIGH_ITEM.get(item, item))
    return bytes(out)


def cool_drinks(data: bytes) -> bytes:
    """Four Cool Drinks in the first free rows of the blue box, as the game does on that map."""
    rows = [SUPPLY_ROWS + 4 * i for i in range(SUPPLY_COUNT)]
    if any(data[at : at + 4] == COOL_DRINK for at in rows):
        return data
    out = bytearray(data)
    for at in [at for at in rows if not any(data[at : at + 4])][:4]:
        out[at : at + 4] = COOL_DRINK
    return bytes(out)


def pair_data(data: bytes, quest: int, zinogre: bytes) -> bytes:
    """Voljang's quest with Howling Zinogre's row next to his, both needed."""
    _, _, waits, health, attack = PAIRS[quest]
    row = zinogre[BOSSES : BOSSES + BOSS]
    if data[BOSSES] != VOLJANG or struct.unpack_from("<H", row)[0] != ZINOGRE:
        raise ValueError("not the quest data ZZF knows")
    out = bytearray(data)
    struct.pack_into("<I", out, QUEST_ID, quest)
    out[MAP], out[BOTH] = RUINS, 1
    struct.pack_into("<BHB", out, FIRST, 1, VOLJANG, 1)
    struct.pack_into("<BHB", out, SECOND, 1, ZINOGRE, 1)
    out[BOSSES + BOSS : BOSSES + 2 * BOSS] = row
    out[ARRIVALS : ARRIVALS + 10] = bytes(10)
    if waits:  # as the game's arena quests: hunt all, and each comes once the body before is gone
        out[KIND], out[BOTH], out[WAVES] = 5, 0, 0
        out[FIRST : FIRST + 9] = bytes((3,)).ljust(9, b"\0")
    for at in (HEALTH, HEALTH + BOSS):
        out[at : at + 2] = bytes((health, attack))
    return bytes(out)


def alone_archive(voljang: bytes, quest: int) -> dict[str, tuple[int, bytes]]:
    """What the archive of Voljang's quest in the volcanic arena holds, by name."""
    source, health, attack = ALONE[quest]
    old, new = str(source), str(quest)
    out = {}
    for theirs, kind, original in entries(voljang):
        name, content = theirs.replace(old, new), original
        if kind in LOOSE:
            content = content.replace(old.encode(), new.encode())
        if kind == QUEST:
            data = bytearray(content)
            if data[BOSSES] != VOLJANG:
                raise ValueError("not the quest data ZZF knows")
            struct.pack_into("<I", data, QUEST_ID, quest)
            data[MAP], data[HEALTH], data[ATTACK] = ARENA, health, attack
            content = bytes(data)
        out[name] = (kind, change(name, kind, content))
    return out


def fixed_rewards(table: bytes) -> bytes:
    """A table that always gives some of the items of another: GU rolls the second row less."""
    count = table[ROLLS + 1]
    rows = table[FIRST_REWARD : FIRST_REWARD + 4 * count] + b"\0\0\0\xff"
    out = table[:ROLLS] + (bytes([ALWAYS, count]) * FIXED).ljust(FIRST_REWARD - ROLLS, b"\0")
    out += rows * FIXED
    if not count or len(out) > len(table):
        raise ValueError("not the rewards ZZF knows")
    return out.ljust(len(table), b"\0")


def pair_archive(voljang: bytes, zinogre: bytes, quest: int) -> dict[str, tuple[int, bytes]]:
    """What the archive of a quest with both monsters holds, by name."""
    theirs = entries(zinogre)
    data = next(content for _, kind, content in theirs if kind == QUEST)
    spot = next(x for x in theirs if x[0].endswith(ZINOGRE_SPOT))
    pay = next(x[2] for x in theirs if x[1] == REWARDS and MAIN in x[0])
    if PAIRS[quest][2]:  # the High Rank one: his table has G Rank materials in both
        pay = high_rank(pay, FIRST_REWARD)
    old, new = str(PAIRS[quest][0]), str(quest)
    lanes = {  # empty in Voljang's own quest: the new name and what it gives now
        f"{SECOND_LANE}{old[3:]}": (f"{SECOND_LANE}{new[3:]}", pay),
        f"{FIXED_LANE}{old[3:]}": (f"{FIXED_LANE}{new[3:]}", fixed_rewards(pay)),
    }
    out = {}
    for source, kind, original in entries(voljang):
        name, content = source.replace(old, new), original
        if kind in LOOSE:
            content = content.replace(old.encode(), new.encode())
        if kind == QUEST:
            content = pair_data(content, quest, data)
        elif kind == LINK:  # the first row names Voljang's place, the second an empty one
            content = content[:32] + ZINOGRE_SPOT.encode().ljust(16, b"\0") + content[48:]
            for lane, (his_lane, _) in lanes.items():
                if content.count(lane.encode()) != 1:
                    raise ValueError("not the quest links ZZF knows")
                content = content.replace(lane.encode(), his_lane.encode())
        elif kind == MESSAGE:
            content = change(name, kind, content)
        elif (lane := name.rpartition("\\")[2]) in lanes:
            name, content = name.replace(lane, lanes[lane][0]), lanes[lane][1]
        elif name.endswith(VOLJANG_SPOT):
            content = moved(content, (0, 16, 900))
        out[name] = (kind, content)
        if name.endswith(VOLJANG_SPOT):
            out[spot[0]] = (SPOT, moved(spot[2], (-600, 16, -1100)))
    return out


def change(name: str, kind: int, data: bytes) -> bytes:
    if kind == PARTS and "em057_11" not in name:  # Zinogre's breaks have their slots already
        return reward_breaks(data)
    if kind == QUEST:
        return quest_data(data)
    if kind == MESSAGE:  # its name ends in questData_<quest>_<language>
        _, quest, language = name.rsplit("_", 2)
        return quest_text(data, json.loads(TEXTS.read_text(encoding="utf-8"))[quest][language])
    if kind == SPOT and name.endswith(VOLJANG_SPOT):
        return moved(data, VOLCANO_SPOT)
    if kind == CARVES and name.endswith(HIGH_CARVES):
        data = high_rank(data, FIRST_CARVE + 2)
    if kind == SUPPLIES:
        return cool_drinks(data)
    return data


def prepared(path: str, data: bytes) -> bytes:
    file = Path(path)
    kind = QUEST if file.suffix == ".ext" else MESSAGE
    out = fix_archive(data, change) if file.suffix == ".arc" else change(file.stem, kind, data)
    if out == data:
        raise ValueError(f"{path}: nothing to change, is it an original mhgu-mods file?")
    return out


def main() -> int:
    try:
        source, target = map(Path, sys.argv[1:])
    except ValueError:
        print(__doc__)
        return 2
    if source.resolve() == target.resolve():
        print("the output folder must be another one")
        return 2
    quests = json.loads(TEXTS.read_text(encoding="utf-8"))
    files = [source / "arc/enemy/em111_00.arc", source / "arc/enemy/em057_11.arc"]
    files += [source / f"loc/quest/questData/questData_{quest}.ext" for quest in RANKS]
    for quest in map(str, RANKS):
        texts = quests[quest]
        files.append(source / f"loc/arc/quest/q{quest}.arc")
        files += [source / f"{x}/quest/questData/questData_{quest}_{x}.gmd" for x in texts]
    done = {file.relative_to(source): prepared(str(file), file.read_bytes()) for file in files}
    archives = {x: (source / f"loc/arc/quest/q{x}.arc").read_bytes() for x in SOURCES}
    made = {q: pair_archive(archives[a], archives[b], q) for q, (a, b, *_) in PAIRS.items()}
    made |= {q: alone_archive(archives[a], q) for q, (a, *_) in ALONE.items()}
    for number, inside in made.items():
        done[Path(f"loc/arc/quest/q{number}.arc")] = pack(inside)
        for entry, (kind, data) in inside.items():
            if kind in LOOSE:
                done[Path(entry.replace("\\", "/") + LOOSE[kind])] = data
    root = target.resolve()
    if not all((root / name).resolve().is_relative_to(root) for name in done):
        raise ValueError("a quest archive names a file outside the output folder")
    for name, data in done.items():  # written only once every file is right
        (target / name).parent.mkdir(parents=True, exist_ok=True)
        (target / name).write_bytes(data)
    print(f"{len(done)} files prepared")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
