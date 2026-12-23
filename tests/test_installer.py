"""installer/install-zzf.ps1 on a fake Recomp folder with fake player files."""

import hashlib
import re
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
SHELL = shutil.which("pwsh") or shutil.which("powershell")
pytestmark = pytest.mark.skipif(SHELL is None, reason="no PowerShell")
PLUGINS = "romfs/nativeNX/plugins"


def setup(tmp: Path) -> tuple[Path, Path]:
    """An extracted release with its player files, and a Recomp folder with older mods."""
    rel = tmp / "release"
    (rel / "MHGU-ZZF" / PLUGINS).mkdir(parents=True)
    (rel / "MHGU-ZZF" / PLUGINS / "zzf.nro").write_bytes(b"new zzf")
    shutil.copy(ROOT / "installer" / "install-zzf.ps1", rel)
    names = (f"{PLUGINS}/tonfa.nro", "romfs/nativeNX/arc/frontier/tonfa.arc")
    for name in names:
        file = rel / "player-files" / name
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_bytes(name.encode())
    lines = [f"{hashlib.sha256(n.encode()).hexdigest()}  {n}\n" for n in names]
    (rel / "player-files.sha256").write_text("".join(lines), encoding="ascii")
    recomp = tmp / "recomp"
    for mod in ("MHGU-ZZF", "Magnet-Spike"):
        (recomp / "mods" / mod).mkdir(parents=True)
        (recomp / "mods" / mod / "old.txt").write_bytes(b"old")
    (recomp / "mhgurecomp.exe").write_bytes(b"")
    (recomp / "mods" / "load_order.txt").write_bytes(
        "Cañón\nMagnet-Spike\n# off: MHGU-ZZF\n".encode()
    )
    return rel, recomp


def run(rel: Path, recomp: Path, *more: str) -> tuple[int, str]:
    script = str(rel / "install-zzf.ps1")
    args = [str(SHELL), "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", script]
    args += ["-RecompDir", str(recomp), *more]
    done = subprocess.run(
        args, stdin=subprocess.DEVNULL, capture_output=True, check=False, timeout=120
    )
    return done.returncode, done.stdout.decode(errors="replace")


def snapshot(folder: Path) -> dict[str, bytes]:
    files = (p for p in folder.rglob("*") if p.is_file())
    return {p.relative_to(folder).as_posix(): p.read_bytes() for p in files}


def test_installs_one_mod_and_keeps_backups(tmp_path: Path) -> None:
    rel, recomp = setup(tmp_path)
    code, out = run(rel, recomp, "-Yes")
    assert code == 0
    assert "NOTE" not in out
    mods = recomp / "mods"
    assert (mods / "MHGU-ZZF" / PLUGINS / "zzf.nro").read_bytes() == b"new zzf"
    assert (mods / "MHGU-ZZF" / PLUGINS / "tonfa.nro").exists()
    assert (mods / "MHGU-ZZF/romfs/nativeNX/arc/frontier/tonfa.arc").exists()
    assert not (mods / "MHGU-ZZF" / "old.txt").exists()
    assert not (mods / "Magnet-Spike").exists()
    assert (mods / "load_order.txt").read_bytes() == "Cañón\nMHGU-ZZF\n".encode()
    assert sorted(p.name for p in mods.iterdir()) == ["MHGU-ZZF", "load_order.txt"]
    (backup,) = (recomp / "zzf-backups").iterdir()
    assert sorted(p.name for p in backup.iterdir()) == [
        "MHGU-ZZF",
        "Magnet-Spike",
        "load_order.txt",
    ]


def test_lists_the_other_mods_when_there_was_no_load_order(tmp_path: Path) -> None:
    rel, recomp = setup(tmp_path)
    mods = recomp / "mods"
    (mods / "load_order.txt").unlink()
    (mods / "Other").mkdir()
    assert run(rel, recomp, "-Yes")[0] == 0
    assert (mods / "load_order.txt").read_bytes() == b"Other\nMHGU-ZZF\n"


def test_asks_before_taking_the_old_magnet_spike_out(tmp_path: Path) -> None:
    rel, recomp = setup(tmp_path)
    before = snapshot(recomp)
    assert run(rel, recomp)[0] == 1
    assert snapshot(recomp) == before


def test_says_when_a_player_file_is_another_version(tmp_path: Path) -> None:
    rel, recomp = setup(tmp_path)
    (rel / "player-files" / PLUGINS / "tonfa.nro").write_bytes(b"other version")
    code, out = run(rel, recomp, "-Yes")
    assert code == 0
    assert "NOTE" in out
    assert "tonfa.nro" in out


@pytest.mark.parametrize("case", ["missing file", "Definitive Edition", "inside mods"])
def test_refuses_and_changes_nothing(tmp_path: Path, case: str) -> None:
    rel, recomp = setup(tmp_path)
    if case == "missing file":
        (rel / "player-files" / PLUGINS / "tonfa.nro").unlink()
    elif case == "Definitive Edition":
        (recomp / "mods" / "MHGU Definitive Edition").mkdir()
    else:
        rel = Path(shutil.copytree(rel, recomp / "mods" / "zzf-zip"))
    before = snapshot(recomp)
    assert run(rel, recomp, "-Yes")[0] == 1
    assert snapshot(recomp) == before


def test_puts_everything_back_when_a_step_fails(tmp_path: Path) -> None:
    rel, recomp = setup(tmp_path)
    order = recomp / "mods" / "load_order.txt"
    order.unlink()
    order.mkdir()  # reading it fails after the mod was installed
    before = snapshot(recomp)
    assert run(rel, recomp, "-Yes")[0] == 1
    assert snapshot(recomp) == before


def test_list_names_only_files_inside_the_mod() -> None:
    lines = (ROOT / "installer" / "player-files.sha256").read_text(encoding="ascii").splitlines()
    names = [line[66:] for line in lines]
    assert len(names) == len(set(names)) > 0
    for line, name in zip(lines, names, strict=True):
        assert re.fullmatch(r"[0-9a-f]{64}  ", line[:66])
        assert name.startswith("romfs/nativeNX/")
        assert ".." not in name
