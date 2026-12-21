"""Turn ZZF's weapon list, ``gear/weapons.toml``, into ``plugin/src/gear_data.h``.

Each weapon has a class (``w00`` .. ``w14``) and an ID inside ZZF's block of that class
(``allocations.toml``, ``[[zzf]]`` space ``weapon.wNN``), a game weapon of the class whose records
ZZF copies at run time (``template``: stats, levels, model), up to three forge materials, and ZZF's
own English and Spanish name and description. Items with ``bench = true`` come last and only in the
bench build. As items_data.h: one UTF-8 text block with CR LF line ends and per weapon the offsets
of its strings, no table of pointers. Commit the header with the list: CI runs ``--check``.

Usage::

    python tools/make_gear.py [--check]
"""

from __future__ import annotations

import argparse
import sys
import tomllib
from dataclasses import dataclass
from pathlib import Path

import make_items
from make_lang import c_string

ROOT = Path(__file__).resolve().parent.parent
TABLE = ROOT / "gear" / "weapons.toml"
HEADER = ROOT / "plugin" / "src" / "gear_data.h"
CLASSES = ("w00",)  # the classes plugin/src/gear.c knows the tables of (S3.2a: Great Sword only)
MATERIALS = 3  # create record slots 1..3 (slot 0 keeps the template's key material: gear.c)
MAX_COUNT = 99
PAIR = 2  # [item, count]
DESC_LINE = 38  # the smithy box (CONTRIBUTING.md)
N_CLASSES = 15  # weapon classes w00..w14 (box types 7..21)


@dataclass(frozen=True)
class Weapon:
    cls: int
    id: int
    template: int
    bench: bool
    materials: tuple[tuple[int, int], ...]
    text: tuple[str, str, str, str]  # make_items.TEXT_FIELDS order, CR LF line ends


def blocks(kind: str = "weapon") -> dict[str, tuple[int, int, int]]:
    """Per class: (ZZF's first number, last, GU's count) of a space kind (weapon IDs, or
    weapon_create: forge records, whose number is a smithy bit), from allocations.toml."""
    data = tomllib.loads(make_items.ALLOCATIONS.read_text(encoding="utf-8"))
    gu = {t["space"]: t["range"][1] + 1 for t in data["taken"] if t["by"] == "GU"}
    return {
        z["space"].split(".")[1]: (z["range"][0], z["range"][1], gu[z["space"]])
        for z in data.get("zzf", [])
        if z["space"].startswith(f"{kind}.")
    }


def item_ok(item: object, zzf_items: dict[int, bool], bench: bool) -> bool:
    """A game item, or a ZZF item this weapon may use (a release weapon: no bench item)."""
    if type(item) is not int:
        return False
    return 1 <= item <= make_items.GU_LAST or (item in zzf_items and (bench or not zzf_items[item]))


def load(table: Path, zzf_items: dict[int, bool]) -> list[Weapon]:
    """The list, release weapons first (zzf_items: ZZF's item IDs -> bench). Refuses anything
    unexpected."""
    data = tomllib.loads(table.read_text(encoding="utf-8"))
    if data.get("format") != 1 or not set(data) <= {"format", "weapon"}:
        raise ValueError(f"{table}: expected format = 1 and [weapon.wNN.ID] entries only")
    known = blocks()
    fields = {"template", "materials", *make_items.TEXT_FIELDS}
    weapons = []
    for cls, entries in data.get("weapon", {}).items():
        if cls not in CLASSES or cls not in known or not isinstance(entries, dict):
            raise ValueError(
                f"{table}: weapon.{cls}: classes ZZF can add today: {', '.join(CLASSES)}"
            )
        first, last, gu = known[cls]
        for key, entry in entries.items():
            where = f"{table}: weapon.{cls}.{key}"
            if not key.isdigit() or not first <= int(key) <= last:
                raise ValueError(f"{where}: the ID must be in ZZF's {cls} block {first}..{last}")
            if not isinstance(entry, dict) or set(entry) - {"bench"} != fields:
                raise ValueError(f"{where}: needs {', '.join(sorted(fields))} (and bench)")
            template, bench, mats = entry["template"], entry.get("bench", False), entry["materials"]
            if not isinstance(bench, bool):
                raise ValueError(f"{where}: bench must be true or false")
            if type(template) is not int or not 0 <= template < gu:
                raise ValueError(f"{where}: template must be a game weapon of {cls}, 0..{gu - 1}")
            if (
                not isinstance(mats, list)
                or not 1 <= len(mats) <= MATERIALS
                or any(
                    not isinstance(m, list)
                    or len(m) != PAIR
                    or not item_ok(m[0], zzf_items, bench)
                    or type(m[1]) is not int
                    or not 1 <= m[1] <= MAX_COUNT
                    for m in mats
                )
            ):
                raise ValueError(
                    f"{where}: materials must be 1..{MATERIALS} [item, count] pairs: a game item "
                    "or an item of items.toml (a bench item only for a bench weapon), "
                    f"count 1..{MAX_COUNT}"
                )
            text = tuple(make_items.text_value(where, f, entry[f]) for f in make_items.TEXT_FIELDS)
            if any(len(line) > DESC_LINE for s in text[1::2] for line in s.splitlines()):
                raise ValueError(f"{where}: description lines: {DESC_LINE} characters at most")
            weapons.append(
                Weapon(int(cls[1:]), int(key), template, bench, tuple(map(tuple, mats)), text)  # type: ignore[arg-type]
            )
    weapons.sort(key=lambda w: (w.bench, w.cls, w.id))
    check_classes(table, weapons, known)
    return weapons


def check_classes(
    table: Path, weapons: list[Weapon], known: dict[str, tuple[int, int, int]]
) -> None:
    """gear.c appends one weapon and one forge record per ID in list order: no gap, and the forge
    records (each one smithy mark: GU's arrays, then ZZF's store) inside ZZF's weapon_create
    block."""
    create = blocks("weapon_create")
    for cls in {w.cls for w in weapons}:
        ids = [w.id for w in weapons if w.cls == cls]
        gu = known[f"w{cls:02d}"][2]
        if ids != list(range(gu, gu + len(ids))):
            raise ValueError(
                f"{table}: w{cls:02d} IDs must run from {gu} with no gap (release, then bench)"
            )
        first, last, _ = create[f"w{cls:02d}"]
        if len(ids) > last - first + 1:
            raise ValueError(
                f"{table}: w{cls:02d}: {last - first + 1} forgeable weapons at most "
                f"(forge records {first}..{last}: the smithy marks reach record {last})"
            )


def gu_counts(kind: str) -> str:
    """GU's count per class as a C list (0xFFFF: never ZZF's class)."""
    known = blocks(kind)
    return ", ".join(
        f"{known[f'w{c:02d}'][2]}U" if f"w{c:02d}" in known else "0xFFFFU" for c in range(N_CLASSES)
    )


def header(weapons: list[Weapon]) -> str:
    blob, pieces, rows = 0, [], []
    for w in weapons:
        at = []
        for s in w.text:
            at.append(blob)
            pieces.append((w.bench, c_string(s)))
            blob += len(s.encode("utf-8")) + 1
        rows.append((w, at))
    if blob >= make_items.NO_OFFSET:
        raise ValueError(f"the text is {blob} bytes: offsets are 16-bit")

    def lines(values: list[tuple[bool, str]]) -> str:
        out, in_bench = [], False
        for bench, line in values:
            if bench and not in_bench:
                out.append("#ifdef ZZF_ITEM_SPIKE")
                in_bench = True
            out.append("    " + line)
        if in_bench:
            out.append("#endif")
        return "\n".join(out)

    def mats(w: Weapon) -> str:
        pairs = list(w.materials) + [(0, 0)] * (MATERIALS - len(w.materials))
        return "{" + ", ".join(f"{{{i}U, {n}U}}" for i, n in pairs) + "},"

    n = sum(not w.bench for w in weapons)
    known = blocks()
    out = (
        "// Generated by tools/make_gear.py from gear/weapons.toml. Do not edit.\n"
        "// ZZF's own weapons (GPL-3.0-or-later): class, ID, the game weapon each copies,\n"
        "// materials, ZZF's own text.\n"
        "#pragma once\n\n#include <stdint.h>\n\n"
        f"#define WEAPONS_RELEASE_N {n}U\n"
        "#ifdef ZZF_ITEM_SPIKE\n"
        f"#define ZZF_WEAPON_N {len(weapons)}U  // release weapons, then the bench's\n"
        "#else\n#define ZZF_WEAPON_N WEAPONS_RELEASE_N\n#endif\n"
        f"#define WEAPON_MATERIALS {MATERIALS}U\n"
        f"#define GU_W00 {known['w00'][2]}U  // the game's Great Swords (allocations.toml)\n"
        "// Per class, GU's weapon count: ZZF's weapons from there (0xFFFF: never ZZF's class).\n"
        f"static const uint16_t GU_WEAPONS[{N_CLASSES}] = {{{gu_counts('weapon')}}};\n"
        "// Per class, GU's forge record count: ZZF's records (and their smithy bits) from there.\n"
        f"static const uint16_t GU_CREATE[{N_CLASSES}] = {{{gu_counts('weapon_create')}}};\n"
    )
    if not weapons:
        return out
    return out + (
        "\n#if ZZF_WEAPON_N > 0\n"
        "// Class (NN of wNN), ID, and the game weapon of the class whose records it copies.\n"
        "static const uint8_t WEAPON_CLASS[ZZF_WEAPON_N] = {\n"
        + lines([(w.bench, f"{w.cls}U,") for w, _ in rows])
        + "\n};\nstatic const uint8_t WEAPON_ID[ZZF_WEAPON_N] = {\n"
        + lines([(w.bench, f"{w.id}U,") for w, _ in rows])
        + "\n};\nstatic const uint8_t WEAPON_TEMPLATE[ZZF_WEAPON_N] = {\n"
        + lines([(w.bench, f"{w.template}U,") for w, _ in rows])
        + "\n};\n// Forge materials {item, count} (0: none), create record slots 1..3.\n"
        "static const uint16_t WEAPON_MATERIAL[ZZF_WEAPON_N][WEAPON_MATERIALS][2] = {\n"
        + lines([(w.bench, mats(w)) for w, _ in rows])
        + "\n};\n// Offsets in WEAPON_TEXT: English name, description, Spanish name, description.\n"
        "static const uint16_t WEAPON_TEXT_AT[ZZF_WEAPON_N][4] = {\n"
        + lines([(w.bench, "{" + ", ".join(f"{v}U" for v in at) + "},") for w, at in rows])
        + "\n};\n"
        '#pragma clang diagnostic push\n#pragma clang diagnostic ignored "-Woverlength-strings"\n'
        f"static const char WEAPON_TEXT[] =\n{lines(pieces)}\n    ;\n"
        "#pragma clang diagnostic pop\n#endif\n"
    )


def load_all() -> list[Weapon]:
    items = make_items.load(make_items.TABLE, *make_items.block())
    return load(TABLE, {i.id: i.bench for i in items})


def main(argv: list[str]) -> int:
    p = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    p.add_argument("--check", action="store_true", help="fail if the header is not up to date")
    args = p.parse_args(argv)
    text = header(load_all())
    if args.check:
        if not HEADER.is_file() or HEADER.read_text(encoding="utf-8") != text:
            print(f"{HEADER} is out of date: run python tools/make_gear.py")
            return 1
        print(f"{HEADER} is up to date.")
        return 0
    HEADER.write_text(text, encoding="utf-8", newline="\n")
    print(f"{HEADER}: written")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
