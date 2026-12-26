"""Build ZZF's copy of the MHGU SDK, ``build/sdk/mhgu-sdk.nro``, and of its maps plugin,
``frontier_maps.nro``: super-wzk/mhgu-mods (MIT) at the commit below, with ``sdk/zzf.patch`` on top.
They hold no game data: the maps themselves are the player's own files.

Needs Git, Rust's nightly toolchain with ``rust-src``, ``cargo-mhgu-forge`` 2.0.0 and, on Windows,
an LLVM ``dlltool`` on PATH (CONTRIBUTING.md). Usage::

    python tools/build_sdk.py"""

from __future__ import annotations

import hashlib
import os
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PATCH = ROOT / "sdk" / "zzf.patch"
OUT = ROOT / "build" / "sdk"
NRO = OUT / "mhgu-sdk.nro"
MAPS = OUT / "frontier_maps.nro"
PLUGINS = {  # crate of mhgu-mods: the file it builds, where it goes
    "mhgu-sdk-runtime": ("mhgu_sdk_runtime.nro", NRO),
    "frontier-maps": ("frontier_maps.nro", MAPS),
}
REPOSITORY = "https://github.com/super-wzk/mhgu-mods"
COMMIT = "bb7437a2d53996c14dd3019b97c16293096cff9a"


def refuse_paths(nro: bytes, folders: list[Path]) -> None:
    """Panic messages hold source paths: the builder's own folders must not reach a release."""
    for folder in folders:
        if str(folder).encode() in nro:
            raise ValueError(f"the SDK holds this computer's path {folder}")


def up_to_date() -> bool:
    """The built plugins exist and are newer than what they are made from."""
    made = min(p.stat().st_mtime if p.exists() else 0.0 for p in (NRO, MAPS))
    return made > max(PATCH.stat().st_mtime, Path(__file__).stat().st_mtime)


def build() -> None:
    source = OUT / "mhgu-mods"
    if not source.exists():
        clone = ["git", "clone", "--quiet", "-c", "core.autocrlf=false", REPOSITORY, str(source)]
        subprocess.run(clone, check=True)
    git = ["git", "-C", str(source)]
    subprocess.run([*git, "checkout", "--quiet", "--force", COMMIT], check=True)
    subprocess.run([*git, "clean", "-fdq"], check=True)
    subprocess.run([*git, "apply", str(PATCH)], check=True)
    home = Path.home()
    folders = {source: "mhgu-mods", home / ".cargo": "cargo", home / ".rustup": "rustup"}
    flags = [f"--remap-path-prefix={folder}={name}" for folder, name in folders.items()]
    env = {**os.environ, "CARGO_ENCODED_RUSTFLAGS": "\x1f".join(flags)}
    env.pop("CARGO_TARGET_DIR", None)  # cargo-forge looks in the crate's own target folder
    env.setdefault("RUSTUP_TOOLCHAIN", "nightly")
    for name, (file, target) in PLUGINS.items():
        crate = source / "plugins" / name
        subprocess.run(["cargo", "forge", "build", "--release"], cwd=crate, env=env, check=True)
        data = (crate / file).read_bytes()
        refuse_paths(data, [home, ROOT])
        target.write_bytes(data)
        print(f"{target}: {len(data)} bytes, SHA-256 {hashlib.sha256(data).hexdigest()}")


if __name__ == "__main__":
    build()
