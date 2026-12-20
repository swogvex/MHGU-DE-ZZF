"""Check ZZF's ID registry (``allocations.toml``) against the game and Magnet Spike.

Every ZZF entry must sit in a space marked ``ready``, inside its limit, and clear of every
number the game, Magnet Spike + Tonfa and the other ZZF entries hold. With ``--de`` (bench
work beside Definitive Edition only: ZZF does not run with DE), DE's own ``allocations.toml``
is held too: its pools and every entry. With
``--previous`` (the registry as released, e.g. from ``main``), a released entry that changed or
disappeared is refused: players' saves keep its numbers. A key DE's file gains that this tool
does not know is refused too, so a new kind of DE ID is never missed.

Usage::

    python tools/check_allocations.py [--de DE_allocations.toml] [--registry allocations.toml]
        [--previous OLD.toml] [--free]

Exit code 0 means clean, 1 means at least one problem.
"""

from __future__ import annotations

import argparse
import re
import sys
import tomllib
from collections.abc import Iterator
from dataclasses import dataclass
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parent.parent
MAX_TOML_BYTES = 4 * 1024 * 1024
DE_SECTIONS = ("monster", "shared", "map")

# DE keys holding one number, a [first, last] range, or a list of single numbers -> ZZF space.
DE_SINGLE = {
    "registry_index": "registry_index",
    "em_id": "em_id",
    "save_index": "save_index",
    "name_entry": "monster_name_entry",
    "notes_entry": "notes_entry",
    "ui_icon": "ui_icon",
}
DE_RANGE = {
    "file_ids": "file_id",
    "items": "item",
    "decorations": "item",
    "em_number": "em_id",
    "registry_index": "registry_index",
    "save_index": "save_index",
    "name_entry": "monster_name_entry",
    "notes_entry": "notes_entry",
    "ui_icon": "ui_icon",
    "bgm_ids": "bgm_id",
    "stage_folder": "stage_folder",
}
DE_LIST = {
    "quests": "quest_id",
    "quest_slots": "quest_id",
    "bgm_ids": "bgm_id",
    "armor_models": "armor_model",
}
# DE entry keys that hold no ID of their own (names, flags, GU numbers DE reuses, links).
DE_NO_ID = frozenset(
    {
        "name", "title", "package", "companion_of", "append_after", "board_after",
        "donor_index", "standin_id", "standin_alt", "guest_add", "guest_in", "guest_no_standin",
        "notes", "quest_append", "quest_maps", "ai_stage_maps", "stage_alias_quests", "icon_4u",
        "mapicon_class", "save", "variant_alias", "upgrade_in", "upgrade_only",
    }
)  # fmt: skip
# DE append table -> ZZF space (per-class tables: the space of the class).
DE_APPEND = {"items": "item", "weapons": "weapon", "decoration": "decoration"}
# DE append tables whose GU count ZZF knows: records go from that count on.
GU_TABLE_COUNT = {
    "armor_series": ("armor_series", 1287),
    **{
        f"weapons.w{c:02d}": (f"weapon.w{c:02d}", n)
        for c, n in enumerate(
            (137, 129, 132, 127, 109, 0, 110, 127, 110, 115, 108, 126, 112, 83, 81)
        )
    },
}


@dataclass(frozen=True)
class Hold:
    space: str
    first: int
    last: int
    by: str  # GU, MS, DE, ZZF
    what: str


def load(path: Path) -> dict[str, Any]:
    if path.stat().st_size > MAX_TOML_BYTES:
        raise ValueError(f"{path} is too big to be an allocations file")
    with path.open("rb") as f:
        return tomllib.load(f)


def number(value: object, where: str) -> int:
    if type(value) is not int or value < 0:  # bool is an int subclass: refused too
        raise ValueError(f"{where}: expected a number, got {value!r}")
    return value


def span(value: object, where: str) -> tuple[int, int]:
    if not isinstance(value, list) or len(value) != 2:  # noqa: PLR2004 (first, last)
        raise ValueError(f"{where}: expected [first, last], got {value!r}")
    first, last = number(value[0], where), number(value[1], where)
    if first > last:
        raise ValueError(f"{where}: expected [first, last], got {value!r}")
    return first, last


def text(entry: dict[str, Any], key: str, where: str) -> str:
    value = entry.get(key)
    if not isinstance(value, str) or not value:
        raise ValueError(f"{where}: {key} is required")
    return value


def _de_values(key: str, value: object, where: str, pool: bool) -> Iterator[tuple[str, int, int]]:
    """(space, first, last) for one DE key; pools are all ranges except the quest lists."""
    if key in DE_LIST and (key != "bgm_ids" or not pool):
        if not isinstance(value, list):
            raise ValueError(f"{where}: expected a list of numbers")
        yield from ((DE_LIST[key], n, n) for n in (number(v, where) for v in value))
    elif key in DE_RANGE and (pool or key not in DE_SINGLE):
        yield (DE_RANGE[key], *span(value, where))
    elif key in DE_SINGLE:
        n = number(value, where)
        yield DE_SINGLE[key], n, n
    elif key == "stage_alias":  # [GU stage, folder]
        folder = span(value, where)[1]
        yield "stage_folder", folder, folder
    else:
        raise ValueError(f"{where}: DE key {key!r} is new to this tool: decide its space")


def _count_appended(
    tables: dict[str, Any], where: str, spaces: dict[str, Any], appended: dict[str, int]
) -> None:
    """Add one DE entry's appended record counts (per table, per class) to ``appended``."""
    for table, n in tables.items():
        if table == "weapons" and (
            not isinstance(n, dict) or any(f"weapons.{s}" not in GU_TABLE_COUNT for s in n)
        ):
            raise ValueError(f"{where}: weapons {n!r} has a class this tool does not know")
        space = DE_APPEND.get(table, table)
        if space != "weapon" and space not in spaces:
            raise ValueError(f"{where}: table {table!r} has no space: add one")
        for sub, count in n.items() if isinstance(n, dict) else [(None, n)]:
            full = table if sub is None else f"{table}.{sub}"
            appended[full] = appended.get(full, 0) + number(count, where)


def de_holds(de: dict[str, Any], spaces: dict[str, Any]) -> list[Hold]:
    """Every number DE's allocations.toml holds: pools, entries and appended records."""
    unknown = set(de) - {"pools", *DE_SECTIONS}
    if unknown:
        raise ValueError(f"DE section(s) {sorted(unknown)} are new to this tool: map them")
    holds = [
        Hold(space, a, b, "DE", f"pool {key}")
        for key, value in de.get("pools", {}).items()
        for space, a, b in _de_values(key, value, f"DE pools.{key}", pool=True)
    ]
    appended: dict[str, int] = {}
    for section in DE_SECTIONS:
        for entry in de.get(section, []):
            name = f"{section} {entry.get('name', '?')}"
            for key, value in entry.items():
                where = f"DE {name}.{key}"
                if key in DE_NO_ID:
                    continue
                if key == "append":
                    _count_appended(value, where, spaces, appended)
                elif key == "weapon_models":  # wNN / gNN: a model of class NN
                    bad = [k for k in value if not re.fullmatch(r"[wg]\d{2}", k)]
                    if bad:
                        raise ValueError(f"{where}: model keys {bad} are new to this tool")
                    holds += [
                        Hold(f"weapon_model.w{k[1:]}", m, m, "DE", name)
                        for k, m in ((k, number(v, where)) for k, v in value.items())
                    ]
                else:
                    holds += [
                        Hold(space, a, b, "DE", name)
                        for space, a, b in _de_values(key, value, where, pool=False)
                    ]
    for table, count in appended.items():
        if table in GU_TABLE_COUNT and count:
            space, base = GU_TABLE_COUNT[table]
            holds.append(
                Hold(space, base, base + count - 1, "DE", f"{count} appended {table} records")
            )
    return holds


def taken_holds(reg: dict[str, Any]) -> list[Hold]:
    return [
        Hold(
            text(t, "space", "taken"),
            *span(t.get("range"), f"taken {t.get('space')}"),
            text(t, "by", f"taken {t.get('space')}"),
            text(t, "source", f"taken {t.get('space')}"),
        )
        for t in reg.get("taken", [])
    ]


def problems(reg: dict[str, Any], de: dict[str, Any], previous: dict[str, Any] | None) -> list[str]:
    out: list[str] = []
    spaces: dict[str, dict[str, Any]] = reg.get("spaces", {})
    held = taken_holds(reg) + de_holds(de, spaces)
    out += [f"{h.by} {h.what}: unknown space {h.space!r}" for h in held if h.space not in spaces]
    mine: list[Hold] = []
    seen: set[tuple[str, str]] = set()
    for z in reg.get("zzf", []):
        name, space = text(z, "name", "zzf"), text(z, "space", "zzf")
        text(z, "source", f"zzf {name}")
        first, last = span(z.get("range"), f"zzf {name}")
        if (space, name) in seen:
            out.append(f"zzf {name}: two entries share this name in {space}")
        seen.add((space, name))
        info = spaces.get(space)
        if info is None:
            out.append(f"zzf {name}: unknown space {space!r}")
            continue
        if info.get("status") != "ready":
            out.append(
                f"zzf {name}: space {space} is not ready ({info.get('status')}): research it first"
            )
            continue
        low, high = span(info.get("limit"), f"space {space}")
        if first < low or last > high:
            out.append(f"zzf {name}: [{first}, {last}] is outside {space}'s limit [{low}, {high}]")
        mine.append(Hold(space, first, last, "ZZF", name))
    for i, m in enumerate(mine):
        for other in held + mine[:i]:
            if other.space == m.space and other.first <= m.last and m.first <= other.last:
                out.append(
                    f"zzf {m.what}: [{m.first:#x}, {m.last:#x}] overlaps {other.by} {other.what} "
                    f"[{other.first:#x}, {other.last:#x}] in {m.space}"
                )
    if previous is not None:
        now = {(z.get("space"), z.get("name")): z for z in reg.get("zzf", [])}
        for z in previous.get("zzf", []):
            if z.get("released") and now.get((z.get("space"), z.get("name"))) != z:
                out.append(f"zzf {z.get('name')}: released entry changed or removed: saves keep it")
    return out


def free(reg: dict[str, Any], de: dict[str, Any]) -> Iterator[str]:
    """The free numbers of each ready space."""
    spaces = reg.get("spaces", {})
    held = taken_holds(reg) + de_holds(de, spaces)
    held += [Hold(z["space"], *span(z["range"], "zzf"), "ZZF", "") for z in reg.get("zzf", [])]
    for space, info in sorted(spaces.items()):
        if info.get("status") != "ready":
            continue
        low, high = span(info.get("limit"), space)
        at = low
        for h in sorted((h for h in held if h.space == space), key=lambda h: h.first):
            if h.first > at and at <= high:
                yield f"{space}: free [{at}, {min(h.first - 1, high)}]"
            at = max(at, h.last + 1)
        if at <= high:
            yield f"{space}: free [{at}, {high}]"


def main(argv: list[str]) -> int:
    p = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    p.add_argument("--de", type=Path, help="Definitive Edition's allocations.toml (bench only)")
    p.add_argument("--registry", type=Path, default=ROOT / "allocations.toml")
    p.add_argument(
        "--previous", type=Path, help="the registry as released, to protect released entries"
    )
    p.add_argument(
        "--free", action="store_true", help="also list the free numbers of each ready space"
    )
    args = p.parse_args(argv)
    reg, de = load(args.registry), load(args.de) if args.de else {}
    found = problems(reg, de, load(args.previous) if args.previous else None)
    for line in found:
        print(f"PROBLEM {line}")
    if args.free:
        for line in free(reg, de):
            print(line)
    if found:
        return 1
    print("Allocations clean.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
