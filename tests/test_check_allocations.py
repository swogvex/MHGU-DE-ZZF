from __future__ import annotations

from typing import Any

import check_allocations as ca
import pytest

REG: dict[str, Any] = {
    "spaces": {
        "item": {"status": "ready", "limit": [0, 4095]},
        "file_id": {"status": "research", "limit": []},
        "weapon.w00": {"status": "ready", "limit": [0, 999]},
        "quest_id": {"status": "research", "limit": []},
        "stage_folder": {"status": "research", "limit": []},
        "weapon_model.w00": {"status": "research", "limit": []},
        "bgm_id": {"status": "research", "limit": []},
    },
    "taken": [{"space": "item", "by": "GU", "range": [0, 2990], "source": "test"}],
}
DE: dict[str, Any] = {
    "pools": {"items": [2977, 2990], "quests": [1023, 1024], "bgm_ids": [0x900, 0x9FF]},
    "monster": [
        {
            "name": "a",
            "title": "A",
            "items": [2991, 3020],
            "file_ids": [0x10700, 0x1073F],
            "stage_alias": [26, 28],
            "weapon_models": {"w00": 97, "g00": 104},
            "bgm_ids": [0x900, 0x902],
            "quests": [11491],
            "append": {"items": 30, "weapons": {"w00": 2}},
        }
    ],
}


def with_zzf(*entries: dict[str, Any]) -> dict[str, Any]:
    return {**REG, "zzf": [{"source": "test", **e} for e in entries]}


def holds(space: str) -> set[tuple[int, int]]:
    return {(h.first, h.last) for h in ca.de_holds(DE, REG["spaces"]) if h.space == space}


def test_de_keys_map_to_the_right_spaces() -> None:
    assert holds("stage_folder") == {(28, 28)}  # stage_alias = [GU stage 26, folder 28]
    assert holds("bgm_id") == {(0x900, 0x9FF), (0x900, 0x900), (0x902, 0x902)}  # pool range, list
    assert holds("quest_id") == {(1023, 1023), (1024, 1024), (11491, 11491)}
    assert holds("weapon_model.w00") == {(97, 97), (104, 104)}  # gNN counts as class NN


def test_new_de_section_or_append_table_is_refused() -> None:
    with pytest.raises(ValueError, match="section"):
        ca.de_holds({"weapon": []}, REG["spaces"])
    with pytest.raises(ValueError, match="has no space"):
        ca.de_holds({"monster": [{"name": "a", "append": {"new_table": 7}}]}, REG["spaces"])
    for weapons in ({"w15": 1}, 4):
        with pytest.raises(ValueError, match="class this tool does not know"):
            ca.de_holds({"monster": [{"name": "a", "append": {"weapons": weapons}}]}, REG["spaces"])
    with pytest.raises(ValueError, match="model keys"):
        ca.de_holds({"monster": [{"name": "a", "weapon_models": {"x00": 1}}]}, REG["spaces"])


@pytest.mark.parametrize("bad", [[True, True], ["1", 2], [-1, 2]])
def test_bad_numbers_are_refused(bad: list[Any]) -> None:
    with pytest.raises(ValueError):
        ca.span(bad, "x")


def test_source_is_required_and_names_are_unique() -> None:
    reg = {**REG, "zzf": [{"space": "item", "name": "x", "range": [4000, 4000]}]}
    with pytest.raises(ValueError, match="source is required"):
        ca.problems(reg, DE, None)
    z = {"space": "item", "name": "x", "range": [4000, 4000]}
    found = ca.problems(with_zzf(z, {**z, "range": [4001, 4001]}), DE, None)
    assert any("share this name" in p for p in found)


def test_ms_and_gu_holds_are_refused() -> None:
    reg = {
        **with_zzf({"space": "item", "name": "x", "range": [4000, 4000]}),
        "taken": [
            *REG["taken"],
            {"space": "item", "by": "MS", "range": [4000, 4000], "source": "test"},
        ],
    }
    assert any("overlaps MS" in p for p in ca.problems(reg, DE, None))


def test_free_skips_holds_past_the_limit() -> None:
    reg = {
        "spaces": {"item": {"status": "ready", "limit": [0, 10]}},
        "taken": [{"space": "item", "by": "GU", "range": [20, 30], "source": "t"}],
    }
    assert list(ca.free(reg, {})) == ["item: free [0, 10]"]


def test_clean_registry_passes() -> None:
    z = {"space": "item", "name": "test", "range": [4000, 4010], "released": False}
    assert ca.problems(with_zzf(z), DE, None) == []


@pytest.mark.parametrize(
    ("first", "last", "who"),
    [(2900, 2900, "GU"), (3000, 3000, "DE monster a"), (2980, 2980, "DE pool items")],
)
def test_overlaps_are_refused(first: int, last: int, who: str) -> None:
    z = {"space": "item", "name": "x", "range": [first, last]}
    found = ca.problems(with_zzf(z), DE, None)
    assert any(who in p for p in found), found


def test_de_appended_weapons_are_held() -> None:
    z = {"space": "weapon.w00", "name": "x", "range": [137, 137]}  # GU 0..136, DE appends 137, 138
    assert any("appended weapons.w00" in p for p in ca.problems(with_zzf(z), DE, None))


def test_two_zzf_entries_may_not_overlap() -> None:
    a = {"space": "item", "name": "a", "range": [4000, 4010]}
    b = {"space": "item", "name": "b", "range": [4010, 4020]}
    assert any("overlaps ZZF a" in p for p in ca.problems(with_zzf(a, b), DE, None))


def test_space_not_ready_or_unknown_is_refused() -> None:
    found = ca.problems(
        with_zzf(
            {"space": "file_id", "name": "f", "range": [0x20000, 0x20000]},
            {"space": "nope", "name": "n", "range": [1, 1]},
        ),
        DE,
        None,
    )
    assert any("not ready" in p for p in found) and any("unknown space 'nope'" in p for p in found)


def test_outside_limit_is_refused() -> None:
    z = {"space": "item", "name": "x", "range": [4095, 4096]}
    assert any("outside" in p for p in ca.problems(with_zzf(z), DE, None))


def test_released_entry_must_not_change() -> None:
    old = with_zzf({"space": "item", "name": "x", "range": [4000, 4010], "released": True})
    new = with_zzf({"space": "item", "name": "x", "range": [4000, 4011], "released": True})
    assert any("released entry" in p for p in ca.problems(new, DE, old))
    assert ca.problems(old, DE, old) == []
    assert any("released entry" in p for p in ca.problems(with_zzf(), DE, old))


def test_new_de_key_is_refused() -> None:
    de = {"monster": [{"name": "a", "new_ids": [1, 2]}]}
    with pytest.raises(ValueError, match="new to this tool"):
        ca.de_holds(de, REG["spaces"])


def test_bad_range_is_refused() -> None:
    with pytest.raises(ValueError, match="first, last"):
        ca.span([5, 1], "x")


def test_free_lists_gaps() -> None:
    assert list(ca.free(REG, DE)) == [
        "item: free [3021, 4095]",
        "weapon.w00: free [0, 136]",  # no GU weapons in this test registry
        "weapon.w00: free [139, 999]",  # DE appends 137 and 138
    ]


def test_real_registry_is_clean(tmp_path: Any) -> None:
    de = tmp_path / "de.toml"
    de.write_text("[pools]\nitems = [2977, 2990]\n", encoding="utf-8")
    assert ca.main([]) == 0
    assert ca.main(["--de", str(de)]) == 0
