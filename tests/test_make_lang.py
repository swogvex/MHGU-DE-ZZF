from __future__ import annotations

import hashlib
from pathlib import Path

import make_lang
import pytest


def table(tmp_path: Path, body: str) -> Path:
    p = tmp_path / "es.toml"
    p.write_text("format = 1\n" + body, encoding="utf-8")
    return p


def test_repo_table_loads_and_header_is_current() -> None:
    entries = make_lang.load(make_lang.TABLE)
    assert (1, "description") in entries
    assert make_lang.HEADER.read_text(encoding="utf-8") == make_lang.header(entries)


def test_lines_become_crlf_and_offsets_count_utf8_bytes(tmp_path: Path) -> None:
    p = table(
        tmp_path,
        '[text."tonfa.001.name"]\nen = "00000000"\nes = "Peña"\n'
        '[text."tonfa.002.description"]\nen = "00000000"\nes = "a\\nb"\n',
    )
    entries = make_lang.load(p)
    assert entries[(2, "description")][1] == "a\r\nb"
    h = make_lang.header(entries)
    assert '"Peña\\0"' in h and '"a\\r\\nb\\0"' in h
    name = h.split("LANG_ES_TONFA_NAME")[1]
    desc = h.split("LANG_ES_TONFA_DESCRIPTION")[1]
    assert "0xffff, 0x0000," in name  # family 0 none, family 1 at 0
    assert "0xffff, 0xffff, 0x0006," in desc  # "Peña" is 5 bytes + its 0


@pytest.mark.parametrize(
    "body",
    [
        '[text."tonfa.205.name"]\nen = "00000000"\nes = "x"\n',  # no such family
        '[text."tonfa.000.name"]\nen = "00000000"\nes = "x"\n',  # family 0 is unused
        '[text."weapon.001.name"]\nen = "00000000"\nes = "x"\n',
        '[text."tonfa.001.name"]\nen = "XYZ"\nes = "x"\n',
        '[text."tonfa.001.name"]\nen = "00000000"\nes = "  "\n',
        '[text."tonfa.001.name"]\nen = "00000000"\nes = "a\\tb"\n',
        '[text."tonfa.001.name"]\nen = "00000000"\nes = "x"\nextra = 1\n',
        "other = 2\n",
        '[text."tonfa.001.description"]\nen = "00000000"\nes = "' + "x" * 39 + '"\n',  # too wide
        '[text."tonfa.001.description"]\nen = "00000000"\nes = "ok\\n' + "x" * 39 + '"\n',
    ],
)
def test_bad_tables_are_refused(tmp_path: Path, body: str) -> None:
    with pytest.raises(ValueError):
        make_lang.load(table(tmp_path, body))


def test_stale_finds_changed_english(tmp_path: Path) -> None:
    names = ", ".join(['""', '"Rose"'] + ['"x"'] * 203)
    descs = ", ".join(['""', '"A\\r\\n" "B"'] + ['"y"'] * 203)
    src = tmp_path / "s.inc"
    src.write_text(
        f"static const char *tf_catalog_names[205] = {{{names}}};\n"
        f"static const char *tf_catalog_descriptions[205] = {{{descs}}};\n",
        encoding="utf-8",
    )
    sha = hashlib.sha1(b"A\r\nB").hexdigest()[:8]
    entries = {(1, "name"): ("00000000", "Rosa"), (1, "description"): (sha, "A\r\nB")}
    assert make_lang.stale(entries, src) == ["tonfa.001.name"]
