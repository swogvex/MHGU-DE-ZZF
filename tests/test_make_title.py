from __future__ import annotations

import struct

import make_title
import numpy as np
from PIL import Image


def test_solid_block_is_one_565_colour() -> None:
    rgb = np.zeros((4, 4, 3), np.uint8)
    rgb[...] = (255, 0, 0)
    block = make_title.bc1_blocks(rgb)[0, 0]
    assert block.tolist() == [0x00, 0xF8, 0x00, 0xF8, 0, 0, 0, 0]  # c0 = c1 = red, every index 0


def test_title_texture_header_and_size() -> None:
    tex = make_title.tex_bc1(Image.new("RGB", (make_title.WIDTH, make_title.HEIGHT), "white"))
    magic, tier0, tier1, faces, fmt, depth, size, offset = struct.unpack_from("<4sIIBBHII", tex)
    canvas = make_title.CANVAS
    assert (magic, tier0 & 0xFF, faces, fmt, depth, offset) == (b"TEX\0", 0xA0, 1, 0x13, 1, 0)
    assert (tier1 & 0x3F, (tier1 >> 6) & 0x1FFF, tier1 >> 19) == (1, canvas, canvas)
    assert size == canvas * canvas // 2 == len(tex) - 24  # BC1: half a byte per pixel


def test_compose_is_full_hd() -> None:
    assert make_title.compose().size == (make_title.WIDTH, make_title.HEIGHT)
