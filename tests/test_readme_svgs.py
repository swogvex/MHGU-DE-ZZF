import xml.etree.ElementTree as ET
from pathlib import Path

import pytest
import readme_svgs

THEMES, LANGUAGES = 2, 2


def test_writes_every_diagram_as_valid_svg(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    monkeypatch.setattr(readme_svgs, "OUT", tmp_path)
    readme_svgs.main()
    files = sorted(p.name for p in tmp_path.iterdir())
    assert len(files) == len(readme_svgs.PICTURES) * THEMES * LANGUAGES
    for p in tmp_path.iterdir():
        assert ET.parse(p).getroot().tag.endswith("svg")


def test_committed_diagrams_match_the_script(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    committed = readme_svgs.OUT
    monkeypatch.setattr(readme_svgs, "OUT", tmp_path)
    readme_svgs.main()
    for p in tmp_path.iterdir():
        msg = f"run tools/readme_svgs.py: {p.name}"
        assert p.read_bytes() == (committed / p.name).read_bytes(), msg
