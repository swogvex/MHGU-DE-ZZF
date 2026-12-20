import xml.etree.ElementTree as ET
from pathlib import Path

import pytest
import readme_svgs

DIAGRAMS, THEMES, LANGUAGES = 3, 2, 2


def test_writes_every_diagram_as_valid_svg(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    monkeypatch.setattr(readme_svgs, "OUT", tmp_path)
    readme_svgs.main()
    files = sorted(p.name for p in tmp_path.iterdir())
    assert len(files) == DIAGRAMS * THEMES * LANGUAGES
    for p in tmp_path.iterdir():
        assert ET.parse(p).getroot().tag.endswith("svg")
