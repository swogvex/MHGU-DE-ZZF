"""installer/install-zzf.ps1 on a fake Recomp folder with a fake Magnet Spike zip."""

import hashlib
import shutil
import subprocess
import zipfile
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
SHELL = shutil.which("pwsh") or shutil.which("powershell")
pytestmark = pytest.mark.skipif(SHELL is None, reason="no PowerShell")


def setup(tmp: Path) -> tuple[Path, Path, Path, str]:
    """A release folder, a Recomp folder, and a fake Magnet Spike zip with its SHA-256."""
    rel = tmp / "release"
    (rel / "MHGU-ZZF" / "romfs" / "nativeNX" / "plugins").mkdir(parents=True)
    (rel / "MHGU-ZZF" / "romfs" / "nativeNX" / "plugins" / "zzf.nro").write_bytes(b"new zzf")
    shutil.copy(ROOT / "installer" / "install-zzf.ps1", rel)
    recomp = tmp / "recomp"
    (recomp / "mods" / "MHGU-ZZF").mkdir(parents=True)
    (recomp / "mhgurecomp.exe").write_bytes(b"")
    (recomp / "mods" / "MHGU-ZZF" / "old.txt").write_bytes(b"old zzf")
    (recomp / "mods" / "load_order.txt").write_bytes(b"MHGU-ZZF\nOther\n")
    ms = tmp / "ms.zip"
    with zipfile.ZipFile(ms, "w") as z:
        z.writestr("Magnet-Spike/romfs/nativeNX/plugins/magnet_spike.nro", b"fake ms")
    return rel, recomp, ms, hashlib.sha256(ms.read_bytes()).hexdigest()


def run(rel: Path, recomp: Path, ms: Path, sha: str) -> int:
    script = str(rel / "install-zzf.ps1")
    args = [str(SHELL), "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", script]
    args += ["-RecompDir", str(recomp), "-MsZip", str(ms), "-MsSha256", sha]
    return subprocess.run(args, capture_output=True, check=False, timeout=120).returncode


def test_installs_both_mods_keeps_backups_and_puts_zzf_last(tmp_path: Path) -> None:
    rel, recomp, ms, sha = setup(tmp_path)
    assert run(rel, recomp, ms, sha) == 0
    mods = recomp / "mods"
    assert (
        mods / "Magnet-Spike/romfs/nativeNX/plugins/magnet_spike.nro"
    ).read_bytes() == b"fake ms"
    assert (mods / "MHGU-ZZF/romfs/nativeNX/plugins/zzf.nro").read_bytes() == b"new zzf"
    assert (mods / "load_order.txt").read_bytes() == b"Other\nMagnet-Spike\nMHGU-ZZF\n"
    backups = sorted(p.name.split(".backup-")[0] for p in mods.iterdir() if ".backup-" in p.name)
    assert backups == ["MHGU-ZZF", "load_order.txt"]


@pytest.mark.parametrize("case", ["wrong sha", "Definitive Edition"])
def test_refuses_and_changes_nothing(tmp_path: Path, case: str) -> None:
    rel, recomp, ms, sha = setup(tmp_path)
    if case == "wrong sha":
        sha = "0" * 64
    else:
        (recomp / "mods" / "MHGU Definitive Edition").mkdir()
    before = sorted(str(p.relative_to(recomp)) for p in recomp.rglob("*"))
    assert run(rel, recomp, ms, sha) == 1
    assert sorted(str(p.relative_to(recomp)) for p in recomp.rglob("*")) == before
    assert (recomp / "mods" / "load_order.txt").read_bytes() == b"MHGU-ZZF\nOther\n"
