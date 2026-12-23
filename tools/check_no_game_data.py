"""Refuse files that look like Capcom game data, keys or saves.

ZZF ships code, data tables and converters only. Game files stay on each player's own PC.
This check runs in CI and before every commit. It looks at three things for each file:

* its path (game folders such as ``romfs``, ``exefs`` or ``nativeNX``),
* its name and extension (archives, models, keys, saves),
* its first bytes (MT Framework, Switch and Frontier container signatures).

Usage: ``python tools/check_no_game_data.py [ROOT]``. With no root it checks the files that git
tracks in the current repository. Exit code 0 means clean, 1 means at least one file was refused.
"""

from __future__ import annotations

import subprocess
import sys
from collections.abc import Iterator
from dataclasses import dataclass
from pathlib import Path, PurePosixPath

# Folder names that only exist in a game dump.
BLOCKED_DIRS = frozenset({"romfs", "exefs", "nativenx", "atmosphere"})

# Extensions of game containers and assets (MHGU, MT Framework, Frontier) and of save files.
BLOCKED_EXTENSIONS = frozenset(
    {
        ".arc", ".lmt", ".mod", ".tex", ".gmd", ".mrl", ".efl", ".sbkr", ".srqr", ".stqr",
        ".nso", ".nca", ".nsp", ".xci", ".npdm",
        ".fmod", ".fskl", ".mot", ".pac", ".jkr", ".ecd",
        ".sav", ".keys",
    }
)  # fmt: skip

# Exact file names of executables, keys and saves.
BLOCKED_NAMES = frozenset(
    {
        "main", "rtld", "sdk", "subsdk0", "subsdk1", "subsdk9",
        "prod.keys", "title.keys", "system", "system_backup", "mhf.exe", "mhfo-hd.dll",
    }
)  # fmt: skip

# Leading bytes of known game containers.
BLOCKED_MAGIC: tuple[tuple[bytes, str], ...] = (
    (b"ARC\x00", "MT Framework archive"),
    (b"NSO0", "Switch executable"),
    (b"MOD\x00", "MT Framework model"),
    (b"LMT\x00", "MT Framework animation bank"),
    (b"TEX\x00", "MT Framework texture"),
    (b"GMD\x00", "MT Framework text table"),
    (b"JKR\x1a", "Frontier compressed file"),
    (b"ecd\x1a", "Frontier encrypted file"),
)

# Files bigger than this are refused unless they sit under an allowed folder.
MAX_BYTES = 1_048_576
LARGE_FILE_DIRS = ("assets/branding/", "assets/readme/")


@dataclass(frozen=True)
class Finding:
    """One refused file and the reason, in plain words."""

    path: str
    reason: str


def _reasons(rel: PurePosixPath, head: bytes, size: int) -> Iterator[str]:
    """Yield every rule ``rel`` breaks, most specific first."""
    blocked_dir = {p.lower() for p in rel.parts[:-1]} & BLOCKED_DIRS
    if blocked_dir:
        yield f"inside a game folder ({sorted(blocked_dir)[0]})"
    name = rel.name.lower()
    if name in BLOCKED_NAMES:
        yield "game executable, key or save file name"
    if (name.startswith(("mhgu_de_", "zzf_")) and name.endswith(".bin")) or (
        name.startswith("mhgu-sdk-") and name.endswith((".json", ".bak", ".tmp"))
    ):
        yield "mod save file"
    if rel.suffix.lower() in BLOCKED_EXTENSIONS:
        yield f"game data extension {rel.suffix.lower()}"
    yield from (label for magic, label in BLOCKED_MAGIC if head.startswith(magic))
    if size > MAX_BYTES and not str(rel).startswith(LARGE_FILE_DIRS):
        yield f"larger than {MAX_BYTES} bytes"


def check_file(rel: PurePosixPath, data_head: bytes, size: int) -> Finding | None:
    """Return why ``rel`` must not be committed, or ``None`` when it is fine."""
    reason = next(_reasons(rel, data_head, size), None)
    return None if reason is None else Finding(str(rel), reason)


def tracked_files(root: Path) -> list[PurePosixPath]:
    """List the files git tracks under ``root``, or every file when it is not a repository."""
    try:
        out = subprocess.run(
            ["git", "-C", str(root), "ls-files", "-z"],
            check=True,
            capture_output=True,
        ).stdout
    except (OSError, subprocess.CalledProcessError):
        return sorted(
            PurePosixPath(p.relative_to(root).as_posix())
            for p in root.rglob("*")
            if p.is_file() and ".git" not in p.relative_to(root).parts
        )
    return [PurePosixPath(p) for p in out.decode("utf-8").split("\0") if p]


def scan(root: Path) -> list[Finding]:
    """Check every tracked file under ``root``."""
    findings: list[Finding] = []
    for rel in tracked_files(root):
        path = root / rel
        if not path.is_file():
            continue
        with path.open("rb") as f:
            head = f.read(8)
        finding = check_file(rel, head, path.stat().st_size)
        if finding is not None:
            findings.append(finding)
    return findings


def main(argv: list[str]) -> int:
    root = Path(argv[1]) if len(argv) > 1 else Path.cwd()
    findings = scan(root)
    for f in findings:
        print(f"REFUSED {f.path}: {f.reason}")
    if findings:
        print(f"{len(findings)} file(s) look like game data: keep game files out of the repo.")
        return 1
    print("No game data found.")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
