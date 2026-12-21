"""Turn ZZF's weapon and armour lists, ``gear/weapons.toml`` and ``gear/armor.toml``, into
``plugin/src/gear_data.h``.

Each weapon has a class (``w00`` .. ``w14``) and an ID inside ZZF's block of that class
(``allocations.toml``, ``[[zzf]]`` space ``weapon.wNN``), a game weapon of the class whose records
ZZF copies at run time (``template``: stats, levels, model), up to three forge materials, and ZZF's
own English and Spanish name and description. Items with ``bench = true`` come last and only in the
bench build. An armour series (``armor.toml``) has an ID in ZZF's armour block, a game series it
copies (``template``: every part's stats, skills, look, levels), up to three forge materials
(the same for each of its parts), and per language five part names and five descriptions.
As items_data.h: one UTF-8 text block per kind with CR LF line ends and the offsets of its
strings, no table of pointers.
Commit the header with the lists: CI runs ``--check``.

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
ARMOR_TABLE = ROOT / "gear" / "armor.toml"
PARTS = 5  # head, body, arms, waist, legs (armorCreateA00..A04)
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


@dataclass(frozen=True)
class Armor:
    id: int
    template: int
    bench: bool
    materials: tuple[tuple[int, int], ...]
    text: tuple[tuple[str, ...], ...]  # make_items.TEXT_FIELDS order, PARTS strings each


def blocks(kind: str = "weapon") -> dict[str, tuple[int, int, int]]:
    """Per class or part: (ZZF's first number, last, GU's count) of a space kind (weapon IDs,
    weapon_create / armor_create: forge records, whose number gives a smithy mark; armor_series:
    one entry under its own name), from allocations.toml."""
    data = tomllib.loads(make_items.ALLOCATIONS.read_text(encoding="utf-8"))
    gu = {t["space"]: t["range"][1] + 1 for t in data["taken"] if t["by"] == "GU"}
    return {
        z["space"].split(".")[-1]: (z["range"][0], z["range"][1], gu[z["space"]])
        for z in data.get("zzf", [])
        if z["space"] == kind or z["space"].startswith(f"{kind}.")
    }


def item_ok(item: object, zzf_items: dict[int, bool], bench: bool) -> bool:
    """A game item, or a ZZF item this weapon may use (a release weapon: no bench item)."""
    if type(item) is not int:
        return False
    return 1 <= item <= make_items.GU_LAST or (item in zzf_items and (bench or not zzf_items[item]))


def check_materials(where: str, mats: object, zzf_items: dict[int, bool], bench: bool) -> None:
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
            "or an item of items.toml (a bench item only for a bench piece), "
            f"count 1..{MAX_COUNT}"
        )


def check_lines(where: str, descriptions: tuple[str, ...]) -> None:
    if any(len(line) > DESC_LINE for s in descriptions for line in s.splitlines()):
        raise ValueError(f"{where}: description lines: {DESC_LINE} characters at most")


def load_armor(table: Path, zzf_items: dict[int, bool]) -> list[Armor]:
    """The armour list, release series first, IDs from GU's count with no gap (gear.c appends one
    series record and one name block per ID, in this order)."""
    data = tomllib.loads(table.read_text(encoding="utf-8"))
    if data.get("format") != 1 or not set(data) <= {"format", "armor"}:
        raise ValueError(f"{table}: expected format = 1 and [armor.ID] entries only")
    first, last, gu = blocks("armor_series")["armor_series"]
    fields = {"template", "materials", *make_items.TEXT_FIELDS}
    out = []
    for key, entry in data.get("armor", {}).items():
        where = f"{table}: armor.{key}"
        if not key.isdigit() or not first <= int(key) <= last:
            raise ValueError(f"{where}: the ID must be in ZZF's armour block {first}..{last}")
        if not isinstance(entry, dict) or set(entry) - {"bench"} != fields:
            raise ValueError(f"{where}: needs {', '.join(sorted(fields))} (and bench)")
        template, bench, mats = entry["template"], entry.get("bench", False), entry["materials"]
        if not isinstance(bench, bool):
            raise ValueError(f"{where}: bench must be true or false")
        if type(template) is not int or not 1 <= template < gu:
            raise ValueError(f"{where}: template must be a game series, 1..{gu - 1}")
        check_materials(where, mats, zzf_items, bench)
        text = []
        for f in make_items.TEXT_FIELDS:
            v = entry[f]
            if not isinstance(v, list) or len(v) != PARTS:
                raise ValueError(
                    f"{where}: {f} must list {PARTS} texts (head, body, arms, waist, legs)"
                )
            text.append(tuple(make_items.text_value(where, f, s) for s in v))
        check_lines(where, text[1] + text[3])
        out.append(Armor(int(key), template, bench, tuple(map(tuple, mats)), tuple(text)))
    out.sort(key=lambda a: (a.bench, a.id))
    if [a.id for a in out] != list(range(gu, gu + len(out))):
        raise ValueError(f"{table}: IDs must run from {gu} with no gap (release, then bench)")
    return out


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
            check_materials(where, mats, zzf_items, bench)
            text = tuple(make_items.text_value(where, f, entry[f]) for f in make_items.TEXT_FIELDS)
            check_lines(where, text[1::2])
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


def lines(values: list[tuple[bool, str]]) -> str:
    """C initializer lines, the bench's (last) inside #ifdef ZZF_ITEM_SPIKE."""
    out, in_bench = [], False
    for bench, line in values:
        if bench and not in_bench:
            out.append("#ifdef ZZF_ITEM_SPIKE")
            in_bench = True
        out.append("    " + line)
    if in_bench:
        out.append("#endif")
    return "\n".join(out)


def mats(materials: tuple[tuple[int, int], ...]) -> str:
    pairs = list(materials) + [(0, 0)] * (MATERIALS - len(materials))
    return "{" + ", ".join(f"{{{i}U, {n}U}}" for i, n in pairs) + "},"


def text_block(
    name: str, pieces: list[tuple[bool, tuple[str, ...]]]
) -> tuple[str, list[list[int]]]:
    """One text block (its C definition) and each piece's string offsets in it."""
    blob, strings, offsets = 0, [], []
    for bench, texts in pieces:
        at = []
        for s in texts:
            at.append(blob)
            strings.append((bench, c_string(s)))
            blob += len(s.encode("utf-8")) + 1
        offsets.append(at)
    if blob >= make_items.NO_OFFSET:
        raise ValueError(f"{name}: the text is {blob} bytes: offsets are 16-bit")
    return (
        '#pragma clang diagnostic push\n#pragma clang diagnostic ignored "-Woverlength-strings"\n'
        f"static const char {name}[] =\n{lines(strings)}\n    ;\n"
        "#pragma clang diagnostic pop\n"
    ), offsets


def weapon_arrays(weapons: list[Weapon]) -> str:
    text, offsets = text_block("WEAPON_TEXT", [(w.bench, w.text) for w in weapons])
    return (
        "\n#if ZZF_WEAPON_N > 0\n"
        "// Class (NN of wNN), ID, and the game weapon of the class whose records it copies.\n"
        "static const uint8_t WEAPON_CLASS[ZZF_WEAPON_N] = {\n"
        + lines([(w.bench, f"{w.cls}U,") for w in weapons])
        + "\n};\nstatic const uint8_t WEAPON_ID[ZZF_WEAPON_N] = {\n"
        + lines([(w.bench, f"{w.id}U,") for w in weapons])
        + "\n};\nstatic const uint8_t WEAPON_TEMPLATE[ZZF_WEAPON_N] = {\n"
        + lines([(w.bench, f"{w.template}U,") for w in weapons])
        + "\n};\n// Forge materials {item, count} (0: none), create record slots 1..3.\n"
        "static const uint16_t WEAPON_MATERIAL[ZZF_WEAPON_N][WEAPON_MATERIALS][2] = {\n"
        + lines([(w.bench, mats(w.materials)) for w in weapons])
        + "\n};\n// Offsets in WEAPON_TEXT: English name, description, Spanish name, description.\n"
        "static const uint16_t WEAPON_TEXT_AT[ZZF_WEAPON_N][4] = {\n"
        + lines(
            [
                (w.bench, "{" + ", ".join(f"{v}U" for v in at) + "},")
                for w, at in zip(weapons, offsets, strict=True)
            ]
        )
        + "\n};\n"
        + text
        + "#endif\n"
    )


def armor_arrays(armors: list[Armor]) -> str:
    flat = [(a.bench, tuple(s for field in a.text for s in field)) for a in armors]
    text, offsets = text_block("ARMOR_TEXT", flat)

    def at_row(at: list[int]) -> str:
        groups = [at[f * PARTS : (f + 1) * PARTS] for f in range(len(make_items.TEXT_FIELDS))]
        return "{" + ", ".join("{" + ", ".join(f"{v}U" for v in g) + "}" for g in groups) + "},"

    return (
        "\n#if ZZF_ARMOR_N > 0\n"
        "// Series ID, and the game series whose records (every part's) it copies.\n"
        "static const uint16_t ARMOR_ID[ZZF_ARMOR_N] = {\n"
        + lines([(a.bench, f"{a.id}U,") for a in armors])
        + "\n};\nstatic const uint16_t ARMOR_TEMPLATE[ZZF_ARMOR_N] = {\n"
        + lines([(a.bench, f"{a.template}U,") for a in armors])
        + "\n};\n// Forge materials {item, count} (0: none) of every part,"
        + " create record slots 1..3.\n"
        "static const uint16_t ARMOR_MATERIAL[ZZF_ARMOR_N][WEAPON_MATERIALS][2] = {\n"
        + lines([(a.bench, mats(a.materials)) for a in armors])
        + "\n};\n// Offsets in ARMOR_TEXT: English names, descriptions,"
        + " Spanish names, descriptions, per part.\n"
        f"static const uint16_t ARMOR_TEXT_AT[ZZF_ARMOR_N][4][{PARTS}] = {{\n"
        + lines([(a.bench, at_row(at)) for a, at in zip(armors, offsets, strict=True)])
        + "\n};\n"
        + text
        + "#endif\n"
    )


def header(weapons: list[Weapon], armors: list[Armor] | None = None) -> str:
    armors = armors or []
    known = blocks()
    series = blocks("armor_series")["armor_series"]
    out = (
        "// Generated by tools/make_gear.py from gear/weapons.toml and gear/armor.toml."
        " Do not edit.\n"
        "// ZZF's own weapons and armour (GPL-3.0-or-later): IDs, the game piece each copies,\n"
        "// materials, ZZF's own text.\n"
        "#pragma once\n\n#include <stdint.h>\n\n"
        f"#define WEAPONS_RELEASE_N {sum(not w.bench for w in weapons)}U\n"
        f"#define ARMOR_RELEASE_N {sum(not a.bench for a in armors)}U\n"
        "#ifdef ZZF_ITEM_SPIKE\n"
        f"#define ZZF_WEAPON_N {len(weapons)}U  // release weapons, then the bench's\n"
        f"#define ZZF_ARMOR_N {len(armors)}U\n"
        "#else\n#define ZZF_WEAPON_N WEAPONS_RELEASE_N\n"
        "#define ZZF_ARMOR_N ARMOR_RELEASE_N\n#endif\n"
        f"#define WEAPON_MATERIALS {MATERIALS}U\n"
        f"#define GU_W00 {known['w00'][2]}U  // the game's Great Swords (allocations.toml)\n"
        f"#define GU_ARMOR {series[2]}U"
        f"  // the game's armour series; ZZF's from there to {series[1]}\n"
        f"#define ZZF_ARMOR_LAST {series[1]}U\n"
        "// Per class, GU's weapon count: ZZF's weapons from there (0xFFFF: never ZZF's class).\n"
        f"static const uint16_t GU_WEAPONS[{N_CLASSES}] = {{{gu_counts('weapon')}}};\n"
        "// Per class, GU's forge record count: ZZF's records (and their smithy bits) from there.\n"
        f"static const uint16_t GU_CREATE[{N_CLASSES}] = {{{gu_counts('weapon_create')}}};\n"
        "// Per armour part (head, body, arms, waist, legs), GU's forge record count.\n"
        f"static const uint16_t GU_ACREATE[{PARTS}] = {{"
        + ", ".join(f"{blocks('armor_create')[f'a{k:02d}'][2]}U" for k in range(PARTS))
        + "};\n"
    )
    return (
        out + (weapon_arrays(weapons) if weapons else "") + (armor_arrays(armors) if armors else "")
    )


def load_all() -> tuple[list[Weapon], list[Armor]]:
    items = make_items.load(make_items.TABLE, *make_items.block())
    zzf = {i.id: i.bench for i in items}
    return load(TABLE, zzf), load_armor(ARMOR_TABLE, zzf)


def main(argv: list[str]) -> int:
    p = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    p.add_argument("--check", action="store_true", help="fail if the header is not up to date")
    args = p.parse_args(argv)
    text = header(*load_all())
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
