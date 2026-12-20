"""Make ZZF's title screen picture, ``title.tex``, the Press A screen's picture with ZZF installed.

The picture is ``assets/branding/title-background.png`` scaled to 1920 x 1080, ZZF's logo
(``assets/branding/logo.png``) on top and a copyright line at the bottom. Definitive Edition shows
its own picture there from ``romfs/nativeNX/mhgu_de/title.tex`` (its module/title.c); ZZF's zip
holds a file at that same path, and ZZF loads after DE, so ZZF's picture shows. Removing ZZF brings
DE's back.

The format follows Definitive Edition's tools/title.py: an MHGU texture (MT Framework TEX, version
0xA0), 2048 x 2048, BC1, one mip, the picture in the top-left corner. The BC1 encoder and the
block-linear layout below are trimmed from Definitive Edition's tools/tex.py (by Scrimas,
GPL-3.0-or-later).

Usage::

    python tools/make_title.py [--out DIR]

writes ``title.tex`` and ``title.png`` (a preview) into DIR (default ``build/title``).
"""

from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path

import numpy as np
from numpy.typing import NDArray
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
BACKGROUND = ROOT / "assets" / "branding" / "title-background.png"
LOGO = ROOT / "assets" / "branding" / "logo.png"
WIDTH, HEIGHT, CANVAS = 1920, 1080, 2048
LOGO_SCALE = 1.15  # the logo covers about the area of Definitive Edition's
LOGO_TOP = 110
COPYRIGHT = "\u00a9 CAPCOM CO., LTD. 2015, 2017 ALL RIGHTS RESERVED."
COPYRIGHT_Y = 1048  # centre of the line, below the game's own "Press A"
COPYRIGHT_SIZE = 30
BC1 = 0x13  # MHGU TEX format byte
BC1_BLOCK = 8  # bytes per 4 x 4 block
GOB_HEIGHT = 8
MAX_BLOCK_HEIGHT = 16

U8 = NDArray[np.uint8]


def compose(background: Path = BACKGROUND, logo: Path = LOGO) -> Image.Image:
    """The 1920 x 1080 picture: background, logo, copyright line (Pillow's own font)."""
    with Image.open(background) as bg_file, Image.open(logo) as logo_file:
        pic = bg_file.convert("RGB").resize((WIDTH, HEIGHT), Image.Resampling.LANCZOS)
        mark = logo_file.convert("RGBA")
    pic = pic.convert("RGBA")
    size = (round(mark.width * LOGO_SCALE), round(mark.height * LOGO_SCALE))
    mark = mark.resize(size, Image.Resampling.LANCZOS)
    pic.alpha_composite(mark, ((WIDTH - mark.width) // 2, LOGO_TOP))
    font = ImageFont.load_default(COPYRIGHT_SIZE)
    ImageDraw.Draw(pic).text(
        (WIDTH // 2, COPYRIGHT_Y),
        COPYRIGHT,
        font=font,
        anchor="mm",
        fill=(235, 235, 235),
        stroke_width=3,
        stroke_fill=(0, 0, 0),
    )
    return pic.convert("RGB")


def _rgb565(c: NDArray[np.int64]) -> NDArray[np.uint32]:
    r, g, b = (c[..., i].astype(np.uint32) for i in range(3))
    return (((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)).astype(np.uint32)


def _unpack565(v: NDArray[np.uint32]) -> NDArray[np.int64]:
    w = v.astype(np.int64)
    r, g, b = (w >> 11) & 31, (w >> 5) & 63, w & 31
    return np.stack([(r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)], -1)


def bc1_blocks(rgb: U8) -> U8:
    """(h, w, 3) with h, w multiples of 4 -> (h/4, w/4, 8) BC1 blocks, 4-colour mode, endpoints
    on each block's principal colour axis."""
    h, w = rgb.shape[:2]
    hb, wb = h // 4, w // 4
    p = rgb.reshape(hb, 4, wb, 4, 3).transpose(0, 2, 1, 3, 4).reshape(-1, 16, 3).astype(np.int64)
    n = len(p)
    mean = p.mean(1, keepdims=True)
    cov = np.einsum("nki,nkj->nij", p - mean, p - mean)
    axis = np.ones((n, 3))
    for _ in range(8):  # power iteration
        axis = np.einsum("nij,nj->ni", cov, axis)
        axis /= np.maximum(np.linalg.norm(axis, axis=1, keepdims=True), 1e-9)
    proj = np.einsum("nki,ni->nk", p - mean, axis)
    lo = (mean[:, 0] + axis * proj.min(1, keepdims=True)).clip(0, 255).astype(np.int64)
    hi = (mean[:, 0] + axis * proj.max(1, keepdims=True)).clip(0, 255).astype(np.int64)
    c0, c1 = _rgb565(hi), _rgb565(lo)
    c0, c1 = np.maximum(c0, c1), np.minimum(c0, c1)  # c0 >= c1: 4-colour mode
    p0, p1 = _unpack565(c0), _unpack565(c1)
    pal = np.stack([p0, p1, (2 * p0 + p1) // 3, (p0 + 2 * p1) // 3], 1)
    idx = ((p[:, :, None, :] - pal[:, None, :, :]) ** 2).sum(-1).argmin(-1).astype(np.uint32)
    idx[c0 == c1] = 0
    bits = np.zeros(n, np.uint32)
    for i in range(16):
        bits |= idx[:, i] << np.uint32(2 * i)
    out = np.zeros((n, BC1_BLOCK), np.uint8)
    out[:, 0], out[:, 1] = c0 & 0xFF, c0 >> 8
    out[:, 2], out[:, 3] = c1 & 0xFF, c1 >> 8
    out[:, 4:] = bits.astype("<u4").view(np.uint8).reshape(n, 4)
    return out.reshape(hb, wb, BC1_BLOCK)


def block_height(height_blocks: int) -> int:
    """GOBs per block (Tegra X1 block-linear), as the game's textures use for one mip."""
    bh = 1
    while bh < MAX_BLOCK_HEIGHT and bh * GOB_HEIGHT < height_blocks:
        bh <<= 1
    return bh


def swizzle(blocks: U8, bh: int) -> bytes:
    """Block-linear layout of (h, w, bpp) elements (the X1's 64-byte x 8-row GOBs)."""
    h, w, bpp = blocks.shape
    gobs_w = -(-w * bpp // 64)
    rows = -(-h // (GOB_HEIGHT * bh)) * GOB_HEIGHT * bh
    x = np.arange(w)[None, :] * bpp
    y = np.arange(h)[:, None]
    gob = (y // (8 * bh)) * gobs_w * bh * 512 + (x // 64) * bh * 512 + ((y % (8 * bh)) // 8) * 512
    offs = gob + ((x % 64) // 32) * 256 + ((y % 8) // 2) * 64 + ((x % 32) // 16) * 32
    offs = offs + (y % 2) * 16 + (x % 16)
    out = np.zeros(gobs_w * 64 * rows, np.uint8)
    out[offs[..., None] + np.arange(bpp)] = blocks
    return out.tobytes()


def tex_bc1(pic: Image.Image) -> bytes:
    """MHGU TEX: the picture in the top-left of a black CANVAS x CANVAS, BC1, one mip."""
    full = np.zeros((CANVAS, CANVAS, 3), np.uint8)
    rgb = np.asarray(pic.convert("RGB"), np.uint8)
    full[: rgb.shape[0], : rgb.shape[1]] = rgb
    blocks = bc1_blocks(full)
    data = swizzle(blocks, block_height(blocks.shape[0]))
    tier0 = 0xA0 | (2 << 14) | (2 << 28)  # version 0xA0, as DE's gu_header
    tier1 = 1 | (CANVAS << 6) | (CANVAS << 19)  # 1 mip, width, height
    header = struct.pack("<4sIIBBH", b"TEX\0", tier0, tier1, 1, BC1, 1)
    return header + struct.pack("<II", len(data), 0) + data


def build(out: Path) -> Path:
    out.mkdir(parents=True, exist_ok=True)
    pic = compose()
    pic.save(out / "title.png")
    tex = out / "title.tex"
    tex.write_bytes(tex_bc1(pic))
    print(f"{tex}: {tex.stat().st_size} bytes")
    return tex


def main(argv: list[str]) -> int:
    p = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    p.add_argument("--out", type=Path, default=ROOT / "build" / "title")
    build(p.parse_args(argv).out)
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
