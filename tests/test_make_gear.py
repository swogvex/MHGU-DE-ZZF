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
    assert make_gear.HEADER.read_text(encoding="utf-8") == make_gear.header(make_gear.load_all())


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


def test_forge_records_stop_at_the_smithy_bits(tmp_path: Path) -> None:
    assert make_gear.blocks("weapon_create")["w00"] == (95, 159, 95)
    room = 160 - 95  # Great Sword: GU's 95 forge records of 160 smithy bits
    ok = "".join(f"[weapon.w00.{137 + i}]\nbench = true\n{WEAPON}\n" for i in range(room))
    assert len(make_gear.load(table(tmp_path, ok), ITEMS)) == room
    over = ok + f"[weapon.w00.202]\nbench = true\n{WEAPON}\n"
    with pytest.raises(ValueError, match="65 forgeable weapons at most"):
        make_gear.load(table(tmp_path, over), ITEMS)
