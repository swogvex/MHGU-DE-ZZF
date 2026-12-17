from __future__ import annotations

from pathlib import Path

import make_lang
import pytest


def table(tmp_path: Path, body: str, name: str = "es.toml") -> Path:
    p = tmp_path / name
    p.write_text("format = 1\n" + body, encoding="utf-8")
    return p


def test_repo_tables_load_and_header_is_current() -> None:
    es, en = make_lang.load(make_lang.ES_TABLE, "es"), make_lang.load(make_lang.EN_TABLE, "en")
    assert ("tonfa", 1, "description") in es and ("magnet_spike", 1, "description") in en
    assert make_lang.own_english_problems(es, en) == []
    assert make_lang.HEADER.read_text(encoding="utf-8") == make_lang.header(es, en)


def test_lines_become_crlf_and_offsets_count_utf8_bytes(tmp_path: Path) -> None:
    es = make_lang.load(
        table(
            tmp_path,
            '[text."tonfa.001.name"]\nen = "00000000"\nes = "Peña"\n'
            '[text."tonfa.002.description"]\nen = "00000000"\nes = "a\\nb"\n',
        ),
        "es",
    )
    assert es[("tonfa", 2, "description")][1] == "a\r\nb"
    h = make_lang.header(es, {})
    assert '"Peña\\0"' in h and '"a\\r\\nb\\0"' in h
    name = h.split("LANG_ES_TONFA_NAME")[1]
    desc = h.split("LANG_ES_TONFA_DESCRIPTION")[1]
    assert "0xffff, 0x0000," in name  # family 0 none, family 1 at 0
    assert "0xffff, 0xffff, 0x0006," in desc  # "Peña" is 5 bytes + its 0


def test_magnet_spike_keys_and_english_after_spanish(tmp_path: Path) -> None:
    es = make_lang.load(
        table(
            tmp_path,
            '[text."magnet_spike.description"]\nen = "00000000"\nes = "g"\n'
            '[text."magnet_spike.136.description"]\nen = "00000000"\nes = "s"\n',
        ),
        "es",
    )
    en = make_lang.load(
        table(tmp_path, '[text."magnet_spike.136.description"]\ntext = "e"\n', "en.toml"), "en"
    )
    assert set(es) == {("magnet_spike", 0, "description"), ("magnet_spike", 136, "description")}
    h = make_lang.header(es, en)
    es_ms = h.split("LANG_ES_MS_DESCRIPTION")[1].split("};")[0]
    en_ms = h.split("LANG_EN_MS_DESCRIPTION")[1].split("};")[0]
    assert es_ms.split("{")[1].strip().startswith("0x0000,")  # generic first
    assert en_ms.split("{")[1].strip().startswith("0xffff,")  # no own English generic
    assert "0x0004," in en_ms  # after "g\0s\0"


def test_own_english_pairs_and_staleness() -> None:
    k = ("magnet_spike", 5, "description")
    en = {k: ("", "Light\r\nblade")}
    good = {k: (make_lang.sha8("Light\r\nblade"), "Hoja")}
    assert make_lang.own_english_problems(good, en) == []
    assert make_lang.own_english_problems({k: ("00000000", "Hoja")}, en) == [
        "stale: magnet_spike.005.description"
    ]
    assert make_lang.own_english_problems({}, en) == ["magnet_spike.005.description: no Spanish"]
    assert make_lang.own_english_problems(good, {}) == [
        "magnet_spike.005.description: no English in en.toml"
    ]


@pytest.mark.parametrize(
    "body",
    [
        '[text."tonfa.205.name"]\nen = "00000000"\nes = "x"\n',  # no such family
        '[text."tonfa.000.name"]\nen = "00000000"\nes = "x"\n',  # family 0 is unused
        '[text."magnet_spike.137.description"]\nen = "00000000"\nes = "x"\n',
        '[text."magnet_spike.000.description"]\nen = "00000000"\nes = "x"\n',
        '[text."magnet_spike.001.name"]\nen = "00000000"\nes = "x"\n',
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
def test_bad_spanish_tables_are_refused(tmp_path: Path, body: str) -> None:
    with pytest.raises(ValueError):
        make_lang.load(table(tmp_path, body), "es")


@pytest.mark.parametrize(
    "body",
    [
        '[text."tonfa.001.name"]\ntext = "x"\n',  # English Tonfa text is Magnet Spike's own
        '[text."magnet_spike.description"]\ntext = "x"\n',  # so is its generic description
        '[text."magnet_spike.001.description"]\ntext = "' + "x" * 39 + '"\n',  # too wide
        '[text."magnet_spike.001.description"]\nen = "00000000"\ntext = "x"\n',
    ],
)
def test_bad_english_tables_are_refused(tmp_path: Path, body: str) -> None:
    with pytest.raises(ValueError):
        make_lang.load(table(tmp_path, body, "en.toml"), "en")


def test_stale_finds_changed_magnet_spike_english(tmp_path: Path) -> None:
    names = ", ".join(['""', '"Rose"'] + ['"x"'] * 203)
    descs = ", ".join(['""', '"A\\r\\n" "B"'] + ['"y"'] * 203)
    (tmp_path / "tf_catalog_strings.inc").write_text(
        f"static const char *tf_catalog_names[205] = {{{names}}};\n"
        f"static const char *tf_catalog_descriptions[205] = {{{descs}}};\n",
        encoding="utf-8",
    )
    (tmp_path / "smithy.c").write_text(
        'static const char *w_desc(void) { return "One.\\r\\nTwo."; }\n', encoding="utf-8"
    )
    es = {
        ("tonfa", 1, "name"): ("00000000", "Rosa"),
        ("tonfa", 1, "description"): (make_lang.sha8("A\r\nB"), "A\r\nB"),
        ("magnet_spike", 0, "description"): (make_lang.sha8("One.\r\nTwo."), "Uno."),
    }
    assert make_lang.stale(es, tmp_path) == ["stale: tonfa.001.name"]
