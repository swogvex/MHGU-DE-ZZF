"""Build ZZF's Forge plugin, ``build/plugin/zzf.nro``, with LLVM (Clang and LLD).

Forge plugins are 32-bit ARM shared objects with the soft-float calling convention (as Forge itself;
MHGU Recomp ``runtime/forge.c``), turned into an NRO by ``tools/elf2nro.py``. Warnings are errors.

Usage::

    python tools/build_plugin.py [--llvm-bin DIR] [--out DIR]

LLVM is looked for on PATH, then in its default Windows folder."""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

import elf2nro

ROOT = Path(__file__).resolve().parent.parent
PLUGIN = ROOT / "plugin"
VERSION_FILE = PLUGIN / "VERSION"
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
ALLOWED_IMPORTS = frozenset({"forge_log", "forge_mem_getMainTextAddr"})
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
    objects = []
    for src in (PLUGIN / "src" / "start.S", PLUGIN / "src" / "zzf.c"):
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


def main(argv: list[str]) -> int:
    p = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    p.add_argument("--llvm-bin", type=Path, help="the folder holding clang and ld.lld")
    p.add_argument("--out", type=Path, default=ROOT / "build" / "plugin")
    args = p.parse_args(argv)
    build(args.llvm_bin, args.out)
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
