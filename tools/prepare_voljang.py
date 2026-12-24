"""Give the player's own Voljang files (mhgu-mods) ZZF's quest texts and part-break rewards.

usage: python prepare_voljang.py <player nativeNX folder> <output folder>

mhgu-mods breaks the head, arms and tail without a reward: this names a reward slot for each, which
content/monster_reward/voljang.json fills. The texts are in content/quest_text/voljang.json.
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
ROWS = 77  # where the break rows of a .dtp start: part, hits, hits, reward slot
BREAKS = {(0, 2): 1, (2, 1): 2, (1, 1): 2, (6, 2): 3}  # head, one arm, other arm, tail
LABEL = 40  # where the label of a .gmd starts; the texts follow it
LINES = 7  # texts of a quest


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


def change(name: str, kind: int, data: bytes) -> bytes:
    if kind == PARTS:
        return reward_breaks(data)
    if kind == MESSAGE:  # its name ends in questData_<quest>_<language>
        _, quest, language = name.rsplit("_", 2)
        return quest_text(data, json.loads(TEXTS.read_text(encoding="utf-8"))[quest][language])
    return data


def prepared(path: str, data: bytes) -> bytes:
    file = Path(path)
    out = fix_archive(data, change) if file.suffix == ".arc" else change(file.stem, MESSAGE, data)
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
