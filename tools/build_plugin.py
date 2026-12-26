"""Build ZZF's Forge plugin, ``build/plugin/zzf.nro``, with LLVM (Clang and LLD).

Forge plugins are 32-bit ARM shared objects with the soft-float calling convention (as Forge itself;
MHGU Recomp ``runtime/forge.c``), turned into an NRO by ``tools/elf2nro.py``. Warnings are errors.

Usage::

    python tools/build_plugin.py [--llvm-bin DIR] [--out DIR] [--package]

LLVM is looked for on PATH, then in its default Windows folder. ``--package`` also writes the
release zip, ``MHGU-ZZF-<version>.zip``: the ``MHGU-ZZF`` folder (the plugin, the SDK and maps
plugin of tools/build_sdk.py, which must be built first, the title picture of
tools/make_title.py, the monster icons of ``assets/monsters`` and the tables of ``content/``),
the installer and the licences, and prints its SHA-256."""

from __future__ import annotations

import argparse
import hashlib
import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

import build_sdk
import elf2nro

ROOT = Path(__file__).resolve().parent.parent
PLUGIN = ROOT / "plugin"
VERSION_FILE = PLUGIN / "VERSION"
INSTALLER = ROOT / "installer"
CONVERTER = ROOT / "converter"
CONVERTER_FILES = ("CONVERT-MODELS.bat", "models.json", "README.md")
LICENCES = ("LICENSE", "THIRD_PARTY_NOTICES.md")
FILES = "zzf-files"  # everything of the zip that the player does not open
GUIDES = ("INSTALL-ZZF.bat", "INSTRUCCIONES.txt", "IMPORTANT.txt")
INSTALLER_FILES = ("install-zzf.ps1", "player-files.sha256", "UPDATE-ZZF.bat")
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
# The release folder and where the plugin sits in it (INSTALL.md, section 4).
MOD_FOLDER = "MHGU-ZZF"
PLUGIN_PATH = "romfs/nativeNX/plugins/zzf.nro"
SDK_PATH = "romfs/nativeNX/plugins/mhgu-sdk.nro"
MAPS_PATH = "romfs/nativeNX/plugins/frontier_maps.nro"
# ZZF's title picture (tools/make_title.py), where plugin/src/title.c points the Press A screen.
TITLE_PATH = "romfs/nativeNX/zzf/title.tex"
# The monsters' icons, where their plugins look for them.
ICONS = {
    "voljang.png": "romfs/nativeNX/GUI/frontier/species/em111_00.tex",
    "howling_zinogre.png": "romfs/nativeNX/GUI/frontier/species/em057_11.tex",
}
# The tables the MHGU SDK reads (weapons, styles, texts); in the repository, without game folders.
CONTENT = ROOT / "content"
CONTENT_PATH = "romfs/nativeNX/table"
QUEST_TEXT = CONTENT / "quest_text"  # tools/prepare_voljang.py writes it into the quest files
UPDATER = "update-zzf.ps1"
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


def run(cmd: list[str]) -> None:
    print(" ".join(cmd))
    subprocess.run(cmd, check=True)


def build(llvm_bin: Path | None, out: Path) -> Path:
    clang = str(find_tool("clang", llvm_bin))
    lld = str(find_tool("ld.lld", llvm_bin))
    out.mkdir(parents=True, exist_ok=True)
    defines = [f'-DZZF_VERSION="{version()}"']
    sources = [PLUGIN / "src" / name for name in ("start.S", "zzf.c", "title.c")]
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
    unknown = sorted(set(elf2nro.imports(linked)) - ALLOWED_IMPORTS)
    if unknown:
        raise ValueError(f"the plugin imports functions Forge does not give: {', '.join(unknown)}")
    nro = out / "zzf.nro"
    nro.write_bytes(elf2nro.build_nro(linked))
    print(f"{nro}: {nro.stat().st_size} bytes")
    return nro


def build_converter() -> Path:
    """Build ``converter/``: it turns .glb models into game archives (Windows, Rust)."""
    flags = [f"--remap-path-prefix={folder}=zzf" for folder in (ROOT, Path.home())]
    env = {**os.environ, "CARGO_ENCODED_RUSTFLAGS": "\x1f".join(flags)}
    subprocess.run(["cargo", "build", "--release", "--locked"], cwd=CONVERTER, env=env, check=True)
    exe = CONVERTER / "target" / "release" / "zzf-convert.exe"
    build_sdk.refuse_paths(exe.read_bytes(), [ROOT, Path.home()])
    return exe


def package(built: dict[str, Path], converter: Path, out: Path, ver: str) -> Path:
    """Write the release zip. ``built``: path in the mod folder -> built file."""
    archive = out / f"{MOD_FOLDER}-{ver}.zip"
    mod = f"{FILES}/{MOD_FOLDER}"
    files = [(name, (INSTALLER / name).read_bytes()) for name in GUIDES]
    files += [(f"{mod}/{path}", src.read_bytes()) for path, src in built.items()]
    files += [
        (f"{mod}/{CONTENT_PATH}/{src.relative_to(CONTENT).as_posix()}", src.read_bytes())
        for src in sorted(CONTENT.rglob("*.json"))
        if src.parent != QUEST_TEXT
    ]
    files.append((f"{mod}/version.txt", f"{ver}\n".encode()))
    files.append((f"{mod}/{UPDATER}", (INSTALLER / UPDATER).read_bytes()))
    files += [(f"{FILES}/{name}", (INSTALLER / name).read_bytes()) for name in INSTALLER_FILES]
    files += [(f"{FILES}/{name}", (ROOT / name).read_bytes()) for name in LICENCES]
    files.append((f"converter/{converter.name}", converter.read_bytes()))
    files += [(f"converter/{name}", (CONVERTER / name).read_bytes()) for name in CONVERTER_FILES]
    with zipfile.ZipFile(archive, "w") as z:
        for path, data in files:
            entry = zipfile.ZipInfo(path, date_time=ZIP_DATE)
            entry.compress_type = zipfile.ZIP_DEFLATED
            entry.external_attr = 0o644 << 16
            if path.endswith((".bat", ".ps1", ".txt")):  # Windows line ends, whatever Git left
                z.writestr(entry, data.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n"))
            else:
                z.writestr(entry, data)
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    print(f"{archive}: SHA-256 {digest}")
    return archive


def main(argv: list[str]) -> int:
    p = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    p.add_argument("--llvm-bin", type=Path, help="the folder holding clang and ld.lld")
    p.add_argument("--out", type=Path, default=ROOT / "build" / "plugin")
    p.add_argument("--package", action="store_true", help="also write the release zip")
    args = p.parse_args(argv)
    if args.package and not build_sdk.up_to_date():
        p.error("run tools/build_sdk.py first: the release zip ships its SDK")
    nro = build(args.llvm_bin, args.out)
    if args.package:
        import make_icon  # noqa: PLC0415 - Pillow and numpy, needed only for a release
        import make_title  # noqa: PLC0415
        from PIL import Image  # noqa: PLC0415

        title = make_title.build(args.out / "title")
        built = {
            PLUGIN_PATH: nro,
            SDK_PATH: build_sdk.NRO,
            MAPS_PATH: build_sdk.MAPS,
            TITLE_PATH: title,
        }
        for picture, path in ICONS.items():
            built[path] = args.out / Path(path).name
            with Image.open(ROOT / "assets" / "monsters" / picture) as icon:
                built[path].write_bytes(make_icon.tex_rgba(icon))
        package(built, build_converter(), args.out, version())
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
