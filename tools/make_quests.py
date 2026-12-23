"""Turn ZZF's quest list, ``quests/quests.toml``, into ``plugin/src/quests_data.h``.

Each quest has an ID inside ZZF's quest blocks (``allocations.toml``, the ``[[zzf]]`` entries of
space "quest_id"), a game quest whose files it reads at run time (``template``), the quest that
opens it (``after``) and ZZF's own English and Spanish title, client and description. Quests with
``bench = true`` come last and only in the bench build (``build_plugin.py --item-spike``). The
header has the same shape as ``make_items.py``'s. Commit it with the list: CI runs ``--check``.

Usage::

    python tools/make_quests.py [--check]
"""

from __future__ import annotations

import argparse
import sys
import tomllib
from dataclasses import dataclass
from pathlib import Path

import make_items
from make_lang import c_string

TABLE = make_items.ROOT / "quests" / "quests.toml"
HEADER = make_items.ROOT / "plugin" / "src" / "quests_data.h"
# The longest line and most lines of the game's own quests in Spanish: its boxes hold them.
LIMITS = {"title": (36, 1), "client": (37, 1), "description": (43, 7)}
TEXT_FIELDS = tuple(f"{f}_{lang}" for lang in ("en", "es") for f in LIMITS)
ICON_TO_BYTE = 4  # icons.h: BOARD_FIRST - ICON_FIRST
ID_LAST = 9999999  # quest files are named with 7 digits
ROOM = 0x100 * 8 - 1509  # bits left in the game's quest maps (gear_save.c asserts it)


@dataclass(frozen=True)
class Quest:
    id: int
    template: int
    after: int
    bench: bool
    icon: int  # 0: the template's
    text: tuple[str, ...]  # TEXT_FIELDS order, CR LF line ends


def blocks() -> list[tuple[int, int]]:
    """ZZF's quest ID blocks, from allocations.toml."""
    data = tomllib.loads(make_items.ALLOCATIONS.read_text(encoding="utf-8"))
    return [tuple(z["range"]) for z in data.get("zzf", []) if z.get("space") == "quest_id"]


def icons() -> list[tuple[int, int]]:
    """ZZF's icon blocks, from allocations.toml."""
    data = tomllib.loads(make_items.ALLOCATIONS.read_text(encoding="utf-8"))
    return [tuple(z["range"]) for z in data.get("zzf", []) if z.get("space") == "ui_icon"]


def text_value(where: str, field: str, value: object, limits: dict[str, tuple[int, int]]) -> str:
    text = make_items.text_value(where, field, value)
    width, count = limits[field.rsplit("_", 1)[0]]
    lines = text.split("\r\n")
    if len(lines) > count or max(map(len, lines)) > width:
        raise ValueError(f"{where}: {field} must fit {count} line(s) of {width} characters")
    return text


def load(table: Path, allowed: list[tuple[int, int]]) -> list[Quest]:
    """The list, release quests first. Refuses anything unexpected."""
    data = tomllib.loads(table.read_text(encoding="utf-8"))
    if data.get("format") != 1 or not set(data) <= {"format", "quest"}:
        raise ValueError(f"{table}: expected format = 1 and [quest.ID] entries only")
    quests = []
    for key, entry in data.get("quest", {}).items():
        where = f"{table}: quest.{key}"
        if not is_id(key) or not zzf_id(int(key), allowed):
            raise ValueError(f"{where}: the ID must be in one of ZZF's quest blocks")
        if not isinstance(entry, dict) or set(entry) - {"bench", "icon"} != {
            "template",
            "after",
            *TEXT_FIELDS,
        }:
            raise ValueError(
                f"{where}: needs template, after, {', '.join(TEXT_FIELDS)} (and bench, icon)"
            )
        template, after, bench = entry["template"], entry["after"], entry.get("bench", False)
        if type(template) is not int or not 1 <= template <= ID_LAST or zzf_id(template, allowed):
            raise ValueError(f"{where}: template must be a game quest")
        if type(after) is not int or not 0 <= after <= ID_LAST:
            raise ValueError(f"{where}: after must be a quest ID, or 0")
        if not isinstance(bench, bool):
            raise ValueError(f"{where}: bench must be true or false")
        icon = entry.get("icon", 0)
        if type(icon) is not int or (icon != 0 and not zzf_id(icon, icons())):
            raise ValueError(f"{where}: icon must be one of ZZF's")
        text = tuple(text_value(where, f, entry[f], LIMITS) for f in TEXT_FIELDS)
        quests.append(Quest(int(key), template, after, bench, icon, text))
    if len(quests) > ROOM:
        raise ValueError(f"{table}: more than {ROOM} quests do not fit the game's quest marks")
    check_unlocks(table, quests, allowed)
    return sorted(quests, key=lambda q: (q.bench, q.id))


def is_id(key: str) -> bool:
    return key.isascii() and key.isdigit() and str(int(key)) == key


def zzf_id(quest: int, allowed: list[tuple[int, int]]) -> bool:
    return any(first <= quest <= last for first, last in allowed)


def check_unlocks(table: Path, quests: list[Quest], allowed: list[tuple[int, int]]) -> None:
    """Every quest can open: `after` exists in the same build, and no quests wait for each other."""
    by_id = {q.id: q for q in quests}
    for quest in quests:
        seen, q = {quest.id}, quest
        while zzf_id(q.after, allowed):
            after = by_id.get(q.after)
            if after is None or (after.bench and not q.bench):
                raise ValueError(f"{table}: quest.{q.id}: after = {q.after} is not in its build")
            if after.id in seen:
                raise ValueError(f"{table}: quest.{quest.id}: its unlock chain never opens")
            seen.add(after.id)
            q = after


def release_count(quests: list[Quest]) -> int:
    return sum(not q.bench for q in quests)


def header(quests: list[Quest]) -> str:
    blob, pieces, text_at = 0, [], []
    for q in quests:
        at = []
        for s in q.text:
            at.append(f"{blob}U")
            pieces.append((q.bench, c_string(s)))
            blob += len(s.encode("utf-8")) + 1
        text_at.append((q.bench, "{" + ", ".join(at) + "},"))
    if blob >= make_items.NO_OFFSET:
        raise ValueError(f"the text is {blob} bytes: offsets are 16-bit")
    lines = make_items.bench_lines
    out = (
        "// Generated by tools/make_quests.py from quests/quests.toml. Do not edit.\n"
        "// ZZF's own quests (GPL-3.0-or-later): IDs, the game quest each reads, ZZF's own text.\n"
        "#pragma once\n\n#include <stdint.h>\n\n"
        "#ifdef ZZF_ITEM_SPIKE\n"
        f"#define ZZF_QUEST_N {len(quests)}U  // release quests, then the bench's\n"
        f"#else\n#define ZZF_QUEST_N {release_count(quests)}U\n#endif\n"
    )
    if not quests:
        return out
    ids = lines([(q.bench, f"{q.id}U,") for q in quests])
    templates = lines([(q.bench, f"{q.template}U,") for q in quests])
    icon_bytes = lines([(q.bench, f"{q.icon + ICON_TO_BYTE if q.icon else 0}U,") for q in quests])
    afters = lines([(q.bench, f"{q.after}U,") for q in quests])
    return out + (
        "\n#if ZZF_QUEST_N > 0\n"
        "// The quest's ID, the game quest it reads, the quest that opens it (0: none).\n"
        f"static const uint32_t QUEST_ID[ZZF_QUEST_N] = {{\n{ids}\n}};\n"
        f"static const uint32_t QUEST_TEMPLATE[ZZF_QUEST_N] = {{\n{templates}\n}};\n"
        f"static const uint32_t QUEST_AFTER[ZZF_QUEST_N] = {{\n{afters}\n}};\n"
        "// The board's icon byte (icons.h), 0: the template's.\n"
        f"static const uint8_t QUEST_ICON[ZZF_QUEST_N] = {{\n{icon_bytes}\n}};\n"
        "// Offsets in QUEST_TEXT: English title, client, description, then the Spanish ones.\n"
        f"static const uint16_t QUEST_TEXT_AT[ZZF_QUEST_N][6] = {{\n{lines(text_at)}\n}};\n"
        '#pragma clang diagnostic push\n#pragma clang diagnostic ignored "-Woverlength-strings"\n'
        f"static const char QUEST_TEXT[] =\n{lines(pieces)}\n    ;\n"
        "#pragma clang diagnostic pop\n#endif\n"
    )


def main(argv: list[str]) -> int:
    p = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    p.add_argument("--check", action="store_true", help="fail if the header is not up to date")
    args = p.parse_args(argv)
    quests = load(TABLE, blocks())
    text = header(quests)
    if args.check:
        if not HEADER.is_file() or HEADER.read_text(encoding="utf-8") != text:
            print(f"{HEADER} is out of date: run python tools/make_quests.py")
            return 1
        print(f"{HEADER} is up to date.")
        return 0
    HEADER.write_text(text, encoding="utf-8", newline="\n")
    print(f"{HEADER}: {release_count(quests)} release quest(s), {len(quests)} with the bench's")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
