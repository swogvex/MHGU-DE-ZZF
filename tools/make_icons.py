"""Make ZZF's monster icon atlas, ``micon_sd.tex`` and ``micon_hd.tex``.

``assets/icons/N.png`` (72 x 72, ZZF's own art) is UI icon N: cell N - 196 of the atlas, 7 cells a
row. The atlas has the size and cells of the game's second one, because the game keeps that one's
layout when ZZF's plugin (plugin/src/icons.c) shows ZZF's: 512 x 512, or 1024 x 1024 with a mod
that doubles the game's.

Usage::

    python tools/make_icons.py [--out DIR]
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

import make_title
from PIL import Image

ICONS = make_title.ROOT / "assets" / "icons"
FIRST, CELLS, COLUMNS, CELL = 196, 49, 7, 72
ATLASES = {"micon_sd.tex": 1, "micon_hd.tex": 2}  # scale
SIZE = 512


def compose(folder: Path = ICONS) -> Image.Image:
    """The 512 x 512 atlas."""
    atlas = Image.new("RGB", (SIZE, SIZE))
    for path in sorted(folder.glob("*.png")):
        cell = int(path.stem) - FIRST
        with Image.open(path) as art:
            if not 0 <= cell < CELLS or (art.size, art.mode) != ((CELL, CELL), "RGB"):
                raise ValueError(
                    f"{path}: needs a {CELL} x {CELL} picture, RGB without alpha, named {FIRST}.."
                )
            atlas.paste(art, (cell % COLUMNS * CELL, cell // COLUMNS * CELL))
    return atlas


def build(out: Path) -> None:
    out.mkdir(parents=True, exist_ok=True)
    atlas = compose()
    atlas.save(out / "micon.png")
    for name, scale in ATLASES.items():
        side = SIZE * scale
        pic = atlas.resize((side, side), Image.Resampling.NEAREST)
        (out / name).write_bytes(make_title.tex_bc1(pic, side))
        print(f"{out / name}: {(out / name).stat().st_size} bytes")


def main(argv: list[str]) -> int:
    p = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    p.add_argument("--out", type=Path, default=make_title.ROOT / "build" / "icons")
    build(p.parse_args(argv).out)
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
