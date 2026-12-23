"""Build ZZF's Forge plugin, ``build/plugin/zzf.nro``, with LLVM (Clang and LLD).

Forge plugins are 32-bit ARM shared objects with the soft-float calling convention (as Forge itself;
MHGU Recomp ``runtime/forge.c``), turned into an NRO by ``tools/elf2nro.py``. Warnings are errors.

Usage::

    python tools/build_plugin.py [--llvm-bin DIR] [--out DIR] [--package]

LLVM is looked for on PATH, then in its default Windows folder. ``--package`` also writes the
release zip, ``MHGU-ZZF-<version>.zip``, with the folder INSTALL.md tells players to extract
into ``mods`` (the plugin and the title picture of tools/make_title.py), and prints its SHA-256."""

from __future__ import annotations

import argparse
import hashlib
import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

import elf2nro
import make_gear
import make_items
import make_notes
import make_quests

ROOT = Path(__file__).resolve().parent.parent
PLUGIN = ROOT / "plugin"
VERSION_FILE = PLUGIN / "VERSION"
INSTALLER = ROOT / "installer"
INSTALLER_FILES = ("INSTALL-ZZF.bat", "install-zzf.ps1")
WINDOWS_LLVM = Path(os.environ.get("PROGRAMFILES", r"C:\Program Files")) / "LLVM" / "bin"
TARGET = "armv7a-none-eabi"
CFLAGS = [
    f"--target={TARGET}",
    "-marm",
    "-mfloat-abi=softfp",
    "-std=c17",
    "-O2",
    "-fPIC",
    "-ffreestanding",
    "-fno-builtin",
    "-nostdlib",
    "-fno-stack-protector",
    "-fvisibility=hidden",
    "-fno-unwind-tables",
    "-fno-asynchronous-unwind-tables",
    "-Wall",
    "-Wextra",
    "-Wpedantic",
    "-Werror",
]
# Every Forge function the plugin may import (plugin/src/forge_api.h). Anything else, such as a
# memcpy the compiler adds or a misspelt name, would only fail when the game loads the plugin: the
# build refuses it instead.
ALLOWED_IMPORTS = frozenset({"forge_log", "forge_mem_getMainTextAddr", "forge_hook_create"})
# The bench build (--item-spike) also reads the keyboard and the controller for its test key.
SPIKE_IMPORTS = frozenset({"forge_input_isKeyDown", "forge_input_isDown"})
# The release folder and where the plugin sits in it (INSTALL.md, section 4).
MOD_FOLDER = "MHGU-ZZF"
PLUGIN_PATH = "romfs/nativeNX/plugins/zzf.nro"
# ZZF's title picture (tools/make_title.py), where plugin/src/title.c points the Press A screen.
TITLE_PATH = "romfs/nativeNX/zzf/title.tex"
# A fixed date makes the zip depend on its files only.
ZIP_DATE = (2026, 1, 1, 0, 0, 0)
LDFLAGS = ["-shared", "--hash-style=sysv", "-z", "max-page-size=0x1000", "--no-undefined-version"]


def find_tool(name: str, llvm_bin: Path | None) -> Path:
    exe = name + (".exe" if sys.platform == "win32" else "")
    for folder in ([llvm_bin] if llvm_bin else []) + [None, WINDOWS_LLVM]:
        found = shutil.which(exe, path=str(folder) if folder else None)
        if found:
            return Path(found)
    raise FileNotFoundError(f"{name} not found: install LLVM or pass --llvm-bin")


def version() -> str:
    text = VERSION_FILE.read_text(encoding="utf-8").strip()
    if not text or any(not (c.isalnum() or c in ".-") for c in text):
        raise ValueError(f"{VERSION_FILE} must hold a plain version such as 0.1.0")
    return text


def has_release_items() -> bool:
    """ZZF's item, gear and quest code goes in a release once one of its lists has one."""
    items = make_items.load(make_items.TABLE, *make_items.block())
    if make_items.HEADER.read_text(encoding="utf-8") != make_items.header(items):
        raise ValueError(f"{make_items.HEADER} is out of date: run python tools/make_items.py")
    weapons, armors = make_gear.load_all()
    if make_gear.HEADER.read_text(encoding="utf-8") != make_gear.header(weapons, armors):
        raise ValueError(f"{make_gear.HEADER} is out of date: run python tools/make_gear.py")
    gear = any(not w.bench for w in weapons) or any(not a.bench for a in armors)
    quests = make_quests.load(make_quests.TABLE, make_quests.blocks())
    if make_quests.HEADER.read_text(encoding="utf-8") != make_quests.header(quests):
        raise ValueError(f"{make_quests.HEADER} is out of date: run python tools/make_quests.py")
    notes = make_notes.load_all()
    if make_notes.HEADER.read_text(encoding="utf-8") != make_notes.header(notes):
        raise ValueError(f"{make_notes.HEADER} is out of date: run python tools/make_notes.py")
    # a release page needs a release quest, so the quests' count covers the pages
    return make_items.release_count(items) + make_quests.release_count(quests) > 0 or gear


def run(cmd: list[str]) -> None:
    print(" ".join(cmd))
    subprocess.run(cmd, check=True)


def build(
    llvm_bin: Path | None, out: Path, item_spike: bool = False, monster_spike: bool = False
) -> Path:
    clang = str(find_tool("clang", llvm_bin))
    lld = str(find_tool("ld.lld", llvm_bin))
    out.mkdir(parents=True, exist_ok=True)
    defines = [f'-DZZF_VERSION="{version()}"']
    sources = [
        PLUGIN / "src" / "start.S",
        PLUGIN / "src" / "zzf.c",
        PLUGIN / "src" / "ms_text.c",
        PLUGIN / "src" / "title.c",
        PLUGIN / "src" / "registry.c",
    ]
    if item_spike or has_release_items():
        defines.append("-DZZF_ITEMS")
        names = ["items", "items_save", "gear", "gear_save", "quest", "notes", "icons"]
        sources += [PLUGIN / "src" / f"{name}.c" for name in names]
    if item_spike:  # bench only (D59): the bench's items and test key, never in a release
        defines.append("-DZZF_ITEM_SPIKE")
    if monster_spike:  # bench only: never in a release
        defines.append("-DZZF_MONSTER_SPIKE")
        sources += [PLUGIN / "src" / "monster_spike.c", PLUGIN / "src" / "files.c"]
    objects = []
    for src in sources:
        obj = out / (src.stem + ".o")
        run([clang, *CFLAGS, *defines, "-c", str(src), "-o", str(obj)])
        objects.append(str(obj))
    elf = out / "zzf.elf"
    run(
        [
            lld,
            *LDFLAGS,
            "-T",
            str(PLUGIN / "nro.ld"),
            "-soname",
            "zzf.nro",
            *objects,
            "-o",
            str(elf),
        ]
    )
    linked = elf.read_bytes()
    allowed = ALLOWED_IMPORTS | (SPIKE_IMPORTS if item_spike else frozenset())
    unknown = sorted(set(elf2nro.imports(linked)) - allowed)
    if unknown:
        raise ValueError(f"the plugin imports functions Forge does not give: {', '.join(unknown)}")
    nro = out / "zzf.nro"
    nro.write_bytes(elf2nro.build_nro(linked))
    print(f"{nro}: {nro.stat().st_size} bytes")
    return nro


def package(nro: Path, title: Path, out: Path, ver: str) -> Path:
    """Write the release zip: plugin and title picture in ``MHGU-ZZF/``, the installer beside it."""
    archive = out / f"{MOD_FOLDER}-{ver}.zip"
    files = [(f"{MOD_FOLDER}/{PLUGIN_PATH}", nro), (f"{MOD_FOLDER}/{TITLE_PATH}", title)]
    files += [(name, INSTALLER / name) for name in INSTALLER_FILES]
    with zipfile.ZipFile(archive, "w") as z:
        for path, src in files:
            entry = zipfile.ZipInfo(path, date_time=ZIP_DATE)
            entry.compress_type = zipfile.ZIP_DEFLATED
            entry.external_attr = 0o644 << 16
            z.writestr(entry, src.read_bytes())
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    print(f"{archive}: SHA-256 {digest}")
    return archive


def main(argv: list[str]) -> int:
    p = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    p.add_argument("--llvm-bin", type=Path, help="the folder holding clang and ld.lld")
    p.add_argument("--out", type=Path, default=ROOT / "build" / "plugin")
    p.add_argument("--package", action="store_true", help="also write the release zip")
    p.add_argument(
        "--item-spike",
        action="store_true",
        help="bench only: ZZF's items with the bench's test items and test key",
    )
    p.add_argument(
        "--monster-spike",
        action="store_true",
        help="bench only: a test monster in the Bulldrome's place, melee damage x10",
    )
    args = p.parse_args(argv)
    if (args.item_spike or args.monster_spike) and args.package:
        p.error("spike builds are for the bench only and are never packaged")
    nro = build(args.llvm_bin, args.out, args.item_spike, args.monster_spike)
    if args.package:
        import make_title  # noqa: PLC0415 - Pillow and numpy, needed only for a release

        package(nro, make_title.build(args.out / "title"), args.out, version())
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
