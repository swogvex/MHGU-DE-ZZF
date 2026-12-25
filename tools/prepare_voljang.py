"""Give the player's own Voljang files (mhgu-mods) ZZF's quest texts, rewards, health and attack.

usage: python prepare_voljang.py <player nativeNX folder> <output folder>

mhgu-mods breaks the head, arms and tail without a reward: this names a reward slot for each, which
content/monster_reward/voljang.json fills. The texts are in content/quest_text/voljang.json.
Its G-star 4 quest also hits twice as hard as the game's own, and MHGU Recomp gives both quests
half as much health again: this brings them to the level of the game's own quests.
The files are the player's own: neither folder belongs in this repository.
"""

import json
import struct
import sys
from pathlib import Path

from fix_weapon_models import fix_archive

TEXTS = Path(__file__).resolve().parent.parent / "content" / "quest_text" / "voljang.json"
PARTS = 0x1BBC291E  # GU's resource types: a monster's parts table (.dtp) and a text (.gmd)
MESSAGE = 0x242BB29A
QUEST = 0x1BBFD18E
ROWS = 77  # where the break rows of a .dtp start: part, hits, hits, reward slot
BREAKS = {(0, 2): 1, (2, 1): 2, (1, 1): 2, (6, 2): 3}  # head, one arm, other arm, tail
LABEL = 40  # where the label of a .gmd starts; the texts follow it
LINES = 7  # texts of a quest
QUEST_ID = 12  # in a quest's data
HEALTH, ATTACK = 105, 106  # its ranks: rows of the game's em_nando_tbl
# Rank 122 is x12.8. The game's G-star 4 quests go from 97 (x6.2) to 120, and Voljang's own hits
# are about 40 % stronger than its monsters': 105 (x7.0) leaves it a little above their Rajang.
# MHGU Recomp takes a quest number like 11000012 for a village quest and multiplies its health by
# 1.5 in the Hub ([Village Quests] HubHP): 30 (x1.0) and 52 (x1.66) give back mhgu-mods' x1.5 and
# x2.5, in line with the game's own 7-star and G-star 4 quests.
RANKS = {  # quest: rank: mhgu-mods' value, ZZF's
    11000011: {HEALTH: (47, 30)},
    11000012: {HEALTH: (80, 52), ATTACK: (122, 105)},
}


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
    return bytes(out)


def change(name: str, kind: int, data: bytes) -> bytes:
    if kind == PARTS:
        return reward_breaks(data)
    if kind == QUEST:
        return quest_data(data)
    if kind == MESSAGE:  # its name ends in questData_<quest>_<language>
        _, quest, language = name.rsplit("_", 2)
        return quest_text(data, json.loads(TEXTS.read_text(encoding="utf-8"))[quest][language])
    return data


def prepared(path: str, data: bytes) -> bytes:
    file = Path(path)
    kind = QUEST if file.suffix == ".ext" else MESSAGE
    out = fix_archive(data, change) if file.suffix == ".arc" else change(file.stem, kind, data)
    if out == data:
        raise ValueError(f"{path}: nothing to change, is it an original Voljang file?")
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
    files = [source / "arc/enemy/em111_00.arc"]
    files += [source / f"loc/quest/questData/questData_{quest}.ext" for quest in RANKS]
    for quest, texts in quests.items():
        files.append(source / f"loc/arc/quest/q{quest}.arc")
        files += [source / f"{x}/quest/questData/questData_{quest}_{x}.gmd" for x in texts]
    done = {file.relative_to(source): prepared(str(file), file.read_bytes()) for file in files}
    for name, data in done.items():  # written only once every file is right
        (target / name).parent.mkdir(parents=True, exist_ok=True)
        (target / name).write_bytes(data)
    print(f"{len(files)} files prepared")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
