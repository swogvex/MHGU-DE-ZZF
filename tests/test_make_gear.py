from pathlib import Path

import make_gear
import pytest

WEAPON = """
template = 1
materials = [[4000, 1]]
name_en = "A"
description_en = "B"
name_es = "C"
description_es = "D"
"""
ITEMS = {4000: True, 3000: False}


def table(tmp_path: Path, body: str) -> Path:
    p = tmp_path / "weapons.toml"
    p.write_text("format = 1\n" + body, encoding="utf-8")
    return p


def test_header_is_up_to_date() -> None:
    assert make_gear.HEADER.read_text(encoding="utf-8") == make_gear.header(*make_gear.load_all())


def test_blocks_follow_the_game() -> None:
    assert make_gear.blocks()["w00"] == (137, 255, 137)
    assert "w05" not in make_gear.blocks()


def test_release_first_and_ids_without_gap(tmp_path: Path) -> None:
    release = WEAPON.replace("4000", "3000")
    body = f"[weapon.w00.138]\nbench = true\n{WEAPON}\n[weapon.w00.137]\n{release}"
    weapons = make_gear.load(table(tmp_path, body), ITEMS)
    assert [(w.id, w.bench) for w in weapons] == [(137, False), (138, True)]
    h = make_gear.header(weapons)
    assert "#define WEAPONS_RELEASE_N 1U" in h
    assert "{{3000U, 1U}, {0U, 0U}, {0U, 0U}}," in h


@pytest.mark.parametrize(
    ("body", "message"),
    [
        (f"[weapon.w00.136]\nbench = true\n{WEAPON}", "block"),
        (f"[weapon.w00.138]\nbench = true\n{WEAPON}", "no gap"),
        (f"[weapon.w01.129]\nbench = true\n{WEAPON}", "classes"),
        (f"[weapon.w00.137]\n{WEAPON}", "materials"),
        (
            f"[weapon.w00.137]\nbench = true\n{WEAPON.replace('template = 1', 'template = 137')}",
            "template",
        ),
        (
            f"[weapon.w00.137]\nbench = true\n{WEAPON.replace('[[4000, 1]]', '[[4000, 100]]')}",
            "materials",
        ),
        (
            f"[weapon.w00.137]\nbench = true\n{WEAPON.replace('[[4000, 1]]', '[[2991, 1]]')}",
            "materials",
        ),
        (f"[weapon.w00.137]\nbench = true\n{WEAPON.replace('[[4000, 1]]', '[]')}", "materials"),
        (f"[weapon.w00.137]\nbench = true\n{WEAPON}\nprice = 1", "needs"),
        (
            f"[weapon.w00.137]\nbench = true\n{WEAPON.replace('"B"', '"' + 'x' * 39 + '"')}",
            "38 characters",
        ),
        (
            f"[weapon.w00.137]\nbench = true\n"
            f"{WEAPON.replace('[[4000, 1]]', '[[1, 1], [2, 1], [3, 1], [4, 1]]')}",
            "materials",
        ),
        (f"[weapon.w00.137]\nbench = 1\n{WEAPON}", "bench"),
    ],
)
def test_refuses(tmp_path: Path, body: str, message: str) -> None:
    with pytest.raises(ValueError, match=message):
        make_gear.load(table(tmp_path, body), ITEMS)


def test_release_only_header(tmp_path: Path) -> None:
    body = f"[weapon.w00.137]\n{WEAPON.replace('4000', '3000')}"
    h = make_gear.header(make_gear.load(table(tmp_path, body), ITEMS))
    assert "#define GU_W00 137U" in h
    assert "ZZF_ITEM_SPIKE\n    " not in h  # no bench rows


def test_every_zzf_id_has_a_forge_record(tmp_path: Path) -> None:
    assert make_gear.blocks("weapon_create")["w00"] == (95, 255, 95)
    room = 256 - 137  # Great Sword: every ID of ZZF's block (137..255) has a forge record (95..213)
    ok = "".join(f"[weapon.w00.{137 + i}]\nbench = true\n{WEAPON}\n" for i in range(room))
    assert len(make_gear.load(table(tmp_path, ok), ITEMS)) == room  # the store holds marks past 159


def five(text: str) -> str:
    return "[" + ", ".join([f'"{text}"'] * 5) + "]"


ARMOR = f"""
template = 1
materials = [[4000, 1]]
name_en = {five("A")}
description_en = {five("B")}
name_es = {five("C")}
description_es = {five("D")}
"""


def armor_table(tmp_path: Path, body: str) -> Path:
    p = tmp_path / "armor.toml"
    p.write_text("format = 1\n" + body, encoding="utf-8")
    return p


def test_armour_ids_and_header(tmp_path: Path) -> None:
    release = ARMOR.replace("4000", "3000")
    body = f"[armor.1288]\nbench = true\n{ARMOR}\n[armor.1287]\n{release}"
    armors = make_gear.load_armor(armor_table(tmp_path, body), ITEMS)
    assert [(a.id, a.bench) for a in armors] == [(1287, False), (1288, True)]
    h = make_gear.header([], armors)
    assert "#define ARMOR_RELEASE_N 1U" in h
    assert "#define GU_ARMOR 1287U" in h and "#define ZZF_ARMOR_LAST 2303U" in h


@pytest.mark.parametrize(
    ("body", "message"),
    [
        (f"[armor.1286]\nbench = true\n{ARMOR}", "armour block"),
        (f"[armor.1288]\nbench = true\n{ARMOR}", "no gap"),
        (f"[armor.1287]\n{ARMOR}", "materials"),
        (
            f"[armor.1287]\nbench = true\n{ARMOR.replace('template = 1', 'template = 1287')}",
            "template",
        ),
        (f"[armor.1287]\nbench = true\n{ARMOR.replace(five('A'), '["A"]')}", "5 texts"),
        (
            f"[armor.1287]\nbench = true\n{ARMOR.replace(five('B'), five('x' * 39))}",
            "38 characters",
        ),
    ],
)
def test_armour_refuses(tmp_path: Path, body: str, message: str) -> None:
    with pytest.raises(ValueError, match=message):
        make_gear.load_armor(armor_table(tmp_path, body), ITEMS)
