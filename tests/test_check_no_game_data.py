from __future__ import annotations

from pathlib import Path, PurePosixPath

import pytest
from check_no_game_data import MAX_BYTES, check_file, main, scan


@pytest.mark.parametrize(
    ("path", "head", "reason"),
    [
        ("data/romfs/nativeNX/x.txt", b"", "game folder"),
        ("exefs/main", b"", "game folder"),
        ("dump/main", b"", "executable"),
        ("keys/prod.keys", b"", "executable, key or save"),
        ("saves/system", b"", "executable, key or save"),
        ("saves/mhgu_de_0.bin", b"", "mod save"),
        ("saves/mhgu-sdk-0.json", b"", "mod save"),
        ("out/em089.arc", b"", ".arc"),
        ("frontier/em100.fmod", b"", ".fmod"),
        ("blob.dat", b"ARC\x00\x11\x00", "MT Framework archive"),
        ("blob.dat", b"JKR\x1a\x00\x00", "Frontier compressed"),
    ],
)
def test_refuses_game_data(path: str, head: bytes, reason: str) -> None:
    finding = check_file(PurePosixPath(path), head, 10)
    assert finding is not None
    assert reason in finding.reason


@pytest.mark.parametrize(
    "path",
    ["tools/convert.py", "data/weapons/tonfa.toml", "README.md", "assets/readme/roadmap-light.svg"],
)
def test_accepts_project_files(path: str) -> None:
    assert check_file(PurePosixPath(path), b"# text", 100) is None


def test_large_files_only_in_asset_folders() -> None:
    big = MAX_BYTES + 1
    assert check_file(PurePosixPath("assets/branding/logo.png"), b"\x89PNG", big) is None
    finding = check_file(PurePosixPath("tools/blob.png"), b"\x89PNG", big)
    assert finding is not None
    assert "larger" in finding.reason


def test_scan_and_main_on_a_folder(tmp_path: Path, capsys: pytest.CaptureFixture[str]) -> None:
    (tmp_path / "ok.py").write_text("print('hi')\n")
    assert scan(tmp_path) == []
    assert main(["check", str(tmp_path)]) == 0
    (tmp_path / "romfs").mkdir()
    (tmp_path / "romfs" / "a.bin").write_bytes(b"\x00")
    assert main(["check", str(tmp_path)]) == 1
    assert "REFUSED romfs/a.bin" in capsys.readouterr().out
