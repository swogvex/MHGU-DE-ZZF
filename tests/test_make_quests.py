from pathlib import Path

import make_quests
import pytest

QUEST = """
template = 106
after = 0
title_en = "A"
client_en = "B"
description_en = "C\\nD"
title_es = "E"
client_es = "F"
description_es = "G"
"""
BLOCKS = [(199, 199), (11131, 11199)]


def table(tmp_path: Path, body: str) -> Path:
    p = tmp_path / "quests.toml"
    p.write_text("format = 1\n" + body, encoding="utf-8")
    return p


def after(quest: int) -> str:
    return QUEST.replace("after = 0", f"after = {quest}")


def test_header_is_up_to_date() -> None:
    quests = make_quests.load(make_quests.TABLE, make_quests.blocks())
    assert make_quests.HEADER.read_text(encoding="utf-8") == make_quests.header(quests)


def test_blocks_are_the_allocations() -> None:
    assert sorted(make_quests.blocks()) == BLOCKS


def test_release_quests_first_and_bench_quests_only_in_the_bench_build(tmp_path: Path) -> None:
    body = f"[quest.199]\nbench = true\n{after(11131)}\n[quest.11131]\n{QUEST}"
    quests = make_quests.load(table(tmp_path, body), BLOCKS)
    assert [(q.id, q.after, q.bench) for q in quests] == [(11131, 0, False), (199, 11131, True)]
    h = make_quests.header(quests)
    assert "#else\n#define ZZF_QUEST_N 1U" in h and "C\\r\\nD" in h
    assert h.index("    11131U,") < h.index("#ifdef ZZF_ITEM_SPIKE\n    199U,")


def test_no_quests_no_tables() -> None:
    h = make_quests.header([])
    assert "#define ZZF_QUEST_N 0U" in h and "QUEST_ID" not in h


@pytest.mark.parametrize(
    ("body", "message"),
    [
        (f"[quest.200]\n{QUEST}", "quest blocks"),
        (f"[quest.0199]\n{QUEST}", "quest blocks"),
        (f"[quest.199]\n{QUEST.replace('106', '11140')}", "template"),
        (f"[quest.199]\n{QUEST.replace('106', 'true')}", "template"),
        (f"[quest.199]\n{after(-1)}", "after must"),
        (f"[quest.199]\n{after(11131)}", "not in its build"),
        (f"[quest.199]\n{after(11131)}\n[quest.11131]\nbench = true\n{QUEST}", "not in its build"),
        (f"[quest.199]\n{after(199)}", "never opens"),
        (f"[quest.199]\n{after(11131)}\n[quest.11131]\n{after(199)}", "never opens"),
        (f"[quest.199]\n{QUEST.replace('= "A"', '= "' + 'A' * 37 + '"')}", "title_en must fit"),
        (f"[quest.199]\n{QUEST.replace('G', 'G' + 7 * '\\nG')}", "description_es must fit"),
        (f"[quest.199]\n{QUEST}\nstar = 5", "needs template"),
        (f"[quest.199]\n{QUEST}\nicon = 196", "icon must"),
        ("[thing]\na = 1", "format = 1"),
    ],
)
def test_refuses(tmp_path: Path, body: str, message: str) -> None:
    with pytest.raises(ValueError, match=message):
        make_quests.load(table(tmp_path, body), BLOCKS)
