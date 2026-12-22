from pathlib import Path

import make_icons
import make_title
import pytest
from PIL import Image


def test_an_icon_lands_in_its_cell(tmp_path: Path) -> None:
    Image.new("RGB", (72, 72), "red").save(tmp_path / "204.png")
    atlas = make_icons.compose(tmp_path)
    assert atlas.size == (512, 512)
    assert atlas.getbbox() == (72, 72, 144, 144)  # cell 8: second row, second column


@pytest.mark.parametrize(("name", "size"), [("195", 72), ("245", 72), ("197", 36)])
def test_refuses(tmp_path: Path, name: str, size: int) -> None:
    Image.new("RGB", (size, size)).save(tmp_path / f"{name}.png")
    with pytest.raises(ValueError, match="needs a 72 x 72 picture"):
        make_icons.compose(tmp_path)


def test_texture_has_the_game_atlas_header() -> None:
    tex = make_title.tex_bc1(make_icons.compose(), 512)
    assert tex[:12].hex() == "54455800a080002001800010"  # the game's micon01: 512 x 512, one mip
    assert len(tex) == 24 + 512 * 512 // 2
