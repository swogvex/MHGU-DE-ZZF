from pathlib import Path

import make_items
import pytest

ITEM = """
template = 1
name_en = "A"
description_en = "B\\nC"
name_es = "D"
description_es = "E"
"""


def table(tmp_path: Path, body: str) -> Path:
    p = tmp_path / "items.toml"
    p.write_text("format = 1\n" + body, encoding="utf-8")
    return p


def test_header_is_up_to_date() -> None:
    items = make_items.load(make_items.TABLE, *make_items.block())
    assert make_items.HEADER.read_text(encoding="utf-8") == make_items.header(items)


def test_block_is_the_allocation() -> None:
    assert make_items.block() == (3000, 4095)


def test_release_items_first_and_bench_items_only_in_the_bench_build(tmp_path: Path) -> None:
    body = f"[item.3001]\nbench = true\n{ITEM}\n[item.3000]\n{ITEM}"
    items = make_items.load(table(tmp_path, body), 3000, 4095)
    assert [(i.id, i.bench) for i in items] == [(3000, False), (3001, True)]
    assert items[0].text[1] == "B\r\nC"
    h = make_items.header(items)
    assert "#define ITEMS_RELEASE_N 1U" in h
    assert h.index("3000U,") < h.index("#ifdef ZZF_ITEM_SPIKE\n    3001U,")


def test_no_items_no_tables() -> None:
    h = make_items.header([])
    assert "#define ITEMS_RELEASE_N 0U" in h
    assert "ITEM_ID" not in h


@pytest.mark.parametrize(
    ("body", "message"),
    [
        (f"[item.2999]\n{ITEM}", "item block"),
        (f"[item.4096]\n{ITEM}", "item block"),
        (f"[item.3000]\n{ITEM.replace('template = 1', 'template = 2991')}", "template"),
        (f"[item.3000]\n{ITEM.replace('template = 1', 'template = true')}", "template"),
        (f"[item.3000]\n{ITEM.replace('name_en = "A"', 'name_en = "A\\nB"')}", "one line"),
        (f"[item.3000]\n{ITEM.replace('name_es = "D"', 'name_es = ""')}", "name_es"),
        (f"[item.3000]\n{ITEM.replace('name_es = "D"', 'name_es = "D\\t"')}", "control"),
        (f"[item.3000]\n{ITEM}\nprice = 5", "needs template"),
        (f"[item.3000]\nbench = 1\n{ITEM}", "bench"),
        ("[thing]\na = 1", "format = 1"),
    ],
)
def test_refuses(tmp_path: Path, body: str, message: str) -> None:
    with pytest.raises(ValueError, match=message):
        make_items.load(table(tmp_path, body), 3000, 4095)
