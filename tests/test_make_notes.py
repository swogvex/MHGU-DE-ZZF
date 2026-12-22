from pathlib import Path

import make_notes
import pytest

ENTRY = """
template = 34
quest = 199
name_en = "A"
description_en = "B\\nC"
name_es = "D"
description_es = "E"
"""
QUESTS = {199: True, 11131: False}
BENCH = f"[entry.123]\nbench = true\n{ENTRY}"


def load(tmp_path: Path, body: str) -> list[make_notes.Entry]:
    p = tmp_path / "notes.toml"
    p.write_text("format = 1\n" + body, encoding="utf-8")
    return make_notes.load(p, 123, 127, QUESTS)


def test_header_is_up_to_date() -> None:
    text = make_notes.header(make_notes.load_all())
    assert make_notes.HEADER.read_text(encoding="utf-8") == text


def test_block_stays_on_the_free_save_bits() -> None:
    assert make_notes.block() == (123, 127)


def test_release_entries_first_and_bench_entries_only_in_the_bench_build(tmp_path: Path) -> None:
    release = f"[entry.123]\n{ENTRY.replace('199', '11131')}"
    entries = load(tmp_path, BENCH.replace("123", "124") + release)
    assert [(e.id, e.bench) for e in entries] == [(123, False), (124, True)]
    h = make_notes.header(entries)
    assert "#else\n#define ZZF_NOTES_N 1U" in h and "B\\r\\nC" in h
    assert h.index("    11131U,") < h.index("#ifdef ZZF_ITEM_SPIKE\n    199U,")


def test_no_entries_no_tables() -> None:
    h = make_notes.header([])
    assert "#define ZZF_NOTES_N 0U" in h and "NOTES_QUEST" not in h


@pytest.mark.parametrize(
    ("body", "message"),
    [
        (BENCH.replace("123", "122"), "ZZF's block"),
        (BENCH.replace("123", "128"), "ZZF's block"),
        (BENCH.replace("123", "124"), "no gap"),
        (BENCH.replace("= 34", "= 123"), "template"),
        (BENCH.replace("= 34", "= true"), "template"),
        (BENCH.replace("199", "106"), "ZZF quest"),
        (f"[entry.123]\n{ENTRY}", "same build"),
        (BENCH.replace('"A"', '"' + 20 * "A" + '"'), "name_en must fit"),
        (BENCH.replace('"E"', '"E' + 8 * "\\nE" + '"'), "description_es must fit"),
        (f"{BENCH}\nstars = 5", "needs"),
        ("[thing]\na = 1", "format = 1"),
    ],
)
def test_refuses(tmp_path: Path, body: str, message: str) -> None:
    with pytest.raises(ValueError, match=message):
        load(tmp_path, body)
