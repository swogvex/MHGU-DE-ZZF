"""tools/make_icon.py, on a made-up picture."""

import struct
from pathlib import Path

import build_plugin
import make_icon
import numpy as np
from PIL import Image


def test_black_background_goes_and_the_picture_becomes_a_square() -> None:
    picture = Image.new("RGB", (900, 600))
    picture.paste((200, 80, 10), (300, 100, 500, 500))  # 200 x 400, on black
    icon = make_icon.icon(picture)
    assert icon.size == (make_icon.SIZE, make_icon.SIZE)
    alpha = np.asarray(icon)[..., 3]
    assert alpha[128, 128] == make_icon.OPAQUE and alpha[128, 5] == 0  # the drawing, and beside it
    assert alpha[3, 128] == make_icon.OPAQUE  # it fills the height


def test_a_picture_with_its_own_transparency_keeps_it() -> None:
    picture = Image.new("RGBA", (300, 300))
    picture.paste((5, 5, 5, 255), (50, 50, 250, 250))  # black, but drawn
    assert np.asarray(make_icon.icon(picture))[..., 3].min() == make_icon.OPAQUE


def test_game_texture_of_every_icon() -> None:
    for name in build_plugin.ICONS:
        with Image.open(Path(build_plugin.ROOT) / "assets" / "monsters" / name) as icon:
            assert icon.size == (make_icon.SIZE, make_icon.SIZE) and icon.mode == "RGBA"
            tex = make_icon.tex_rgba(icon)
        side = make_icon.GAME_SIZE
        header = struct.unpack_from("<4s5I", tex)
        assert header == (b"TEX\0", 0x200080A0, side << 19 | side << 6 | 1, 0x10701, side**2 * 4, 0)
        assert len(tex) == 24 + side**2 * 4
