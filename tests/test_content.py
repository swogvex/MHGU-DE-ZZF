"""content/: the tables ZZF ships for the MHGU SDK."""

import json
import re
from collections import Counter
from itertools import pairwise
from pathlib import Path
from typing import Any

CONTENT = Path(__file__).resolve().parent.parent / "content"
MAX_ROWS = 9  # rows under a heading on a control page
MAX_LINE = 38  # the smithy box (CONTRIBUTING.md, "Text and languages")
MAX_MATERIALS = 4  # the smithy has four rows
MAX_STYLE_LINE = 39  # the Change Style box
# every language MHGU has: English for the rest, so nothing falls back to Chinese
LANGUAGES = {"default", "fre", "spa", "ger", "ita", "chT", "chS"}
COLOURS, FULL_BAR = 7, 450  # of a sharpness bar
GREEN, WHITE = 3, 5  # red is 0
HIGH_RANK, G_RANK = (5, 6), (7, 8)  # rarities of materials, from 0 as GU stores them
G4, FULL = 4, 100  # the reward rank of G-star 4; what a reward group's weights add up to
MAX_QUEST_LINES = 7
LOW_RANK_RARITY = 3  # these start in Low Rank, where GU has almost no blue


ZINOGRE_PARTS = range(1238, 1259)
TONFA_MODELS = (
    *(20, 24, 28, 40, 42, 49, 64, 69, 73, 88),
    *(105, 108, 109, 110, 118, 126, 144, 170),
)


def test_every_weapon_has_its_own_id_and_text_in_every_language() -> None:
    ids: list[int] = []
    for path in sorted((CONTENT / "equipment" / "weapon").rglob("*.json")):
        table = json.loads(path.read_text(encoding="utf-8"))
        assert path.parent.name == f"w{table['weapon']:02}"
        for weapon in table["equipments"]:
            ids.append(weapon["id"])
            for text in (weapon["name"], weapon["details"]):
                assert set(text) == LANGUAGES
                for value in text.values():
                    assert all(0 < len(x) <= MAX_LINE for x in value.split("\n")), value
    # the SDK's own numbers for these weapons: a save keeps them, so they never move
    prototypes = [4097, 4098, 4353, 4354, 4609, 4610, 4611, 4865, 4866, 4867]
    # mhgu-mods gives out 10000-49999 (its tools/weapon_ids.py), so ZZF starts at 50000
    tonfas = [50000 + model for model in TONFA_MODELS]
    magnet_spikes = [50300 + model for model in (2, 3, 5, 8, 19, 26, 37, 38, 39)]
    # game classes: 10000 + Frontier's number (Heavy Bowgun, Dual Blades, Long Sword, Horn, Axe)
    voljang = [13530, 24735, 24741, 24750, 24756]
    accel_axes = [50400, 50401]  # ZZF's own designs, one per monster
    assert sorted(ids) == prototypes + voljang + tonfas + magnet_spikes + accel_axes


def test_every_weapon_level_costs_materials_and_hits_harder() -> None:
    potion = 9  # what mhgu-mods' placeholder recipes ask for
    for path in sorted((CONTENT / "equipment" / "weapon").rglob("*.json")):
        for weapon in json.loads(path.read_text(encoding="utf-8"))["equipments"]:
            *steps, last = weapon["levels"]
            recipes = [weapon["forge_recipe"], *(level["upgrade_recipe"] for level in steps)]
            assert "upgrade_recipe" not in last
            for recipe in recipes:
                items = [item for item, _ in recipe["materials"]]
                assert 0 < len(items) == len(set(items)) <= MAX_MATERIALS and potion not in items
            attack = [level["attack"] for level in weapon["levels"]]
            assert attack == sorted(set(attack)), weapon["id"]


def top_colour(level: dict[str, Any]) -> tuple[int, int]:
    """The best sharpness colour a level shows (0 red ... 6 purple) and how long it is."""
    bar = 150 + 25 * level["sharpness_level"]  # GU's own bar length
    colour = next(i for i, end in enumerate(level["sharpness"]) if end >= bar)
    return colour, bar - level["sharpness"][colour - 1]


def test_every_upgrade_improves_the_sharpness_and_loses_nothing() -> None:
    for path in sorted((CONTENT / "equipment" / "weapon").rglob("*.json")):
        for weapon in json.loads(path.read_text(encoding="utf-8"))["equipments"]:
            levels = weapon["levels"]
            for key in ("slots", "affinity", "element_value"):
                values = [level.get(key, 0) for level in levels]
                assert values == sorted(values), (weapon["id"], key)
            if path.parent.name == "w04":  # no sharpness: each level loads as much or more
                loads = [level["load_shell_count"] for level in levels]
                assert all(a <= b for x, y in pairwise(loads) for a, b in zip(x, y, strict=True))
                continue
            for level in levels:
                bounds = level["sharpness"]
                assert bounds == sorted(bounds)
                assert (len(bounds), bounds[-1]) == (COLOURS, FULL_BAR)
            tops = [top_colour(level) for level in levels]
            assert tops == sorted(set(tops)), weapon["id"]
            if weapon["rarity"] <= LOW_RANK_RARITY:
                assert tops[0][0] <= GREEN, weapon["id"]
            assert tops[-1][0] >= WHITE, weapon["id"]  # all of them end in G Rank


def used_ranks(recipes: list[dict[str, Any]]) -> set[int]:
    """The rarities of the Voljang materials these recipes ask for."""
    file = json.loads((CONTENT / "item" / "voljang.json").read_text(encoding="utf-8"))
    rarity = {item["id"]: item["rarity"] for item in file["items"]}
    return {rarity[i] for recipe in recipes for i, _ in recipe["materials"] if i in rarity}


def test_voljang_weapons_ask_for_the_parts_of_their_rank() -> None:
    for path in sorted((CONTENT / "equipment" / "weapon").rglob("voljang.json")):
        weapon = json.loads(path.read_text(encoding="utf-8"))["equipments"][0]
        recipes = [weapon["forge_recipe"], *(x["upgrade_recipe"] for x in weapon["levels"][:-1])]
        assert used_ranks(recipes[:2]) <= set(HIGH_RANK), path
        assert used_ranks(recipes[2:]) <= set(G_RANK), path


def test_zinogre_weapons_ask_for_the_parts_of_their_rank() -> None:
    high, g_rank = {1239, 1242, 1245, 1248, 1253, 1256}, {1240, 1243, 1246, 1249, 1251, 1254, 1257}
    for path, number in (("w17/frontier_tonfa.json", 50170), ("w18/zinogre.json", 50401)):
        table = json.loads((CONTENT / "equipment" / "weapon" / path).read_text(encoding="utf-8"))
        weapon = next(x for x in table["equipments"] if x["id"] == number)
        recipes = [weapon["forge_recipe"], *(x["upgrade_recipe"] for x in weapon["levels"][:-1])]
        parts = [{i for i, _ in x["materials"] if i in ZINOGRE_PARTS} for x in recipes]
        assert all(p and p <= high for p in parts[:2])
        assert all(p and p <= g_rank for p in parts[2:])


def test_voljang_armour_has_whole_sets_that_reach_g_rank() -> None:
    skill_points, activates = 30, 10  # a set of GU's of this rarity; the points a skill needs
    for name, number, gunner in (("blademaster", 11877, False), ("gunner", 11878, True)):
        path = CONTENT / "equipment" / "armor" / f"voljang_{name}.json"
        parts = json.loads(path.read_text(encoding="utf-8"))["equipments"]
        assert [(part["id"], part["part"]) for part in parts] == [(number, i) for i in range(5)]
        points: Counter[int] = Counter()
        for part in parts:
            assert (part["gunner_wearable"], part["blade_wearable"]) == (gunner, not gunner)
            for text in (part["name"], part["details"]):
                assert set(text) == LANGUAGES
                for value in text.values():
                    assert all(0 < len(x) <= MAX_LINE for x in value.split("\n")), value
            points.update(dict(part["skills"]))
            *steps, last = part["levels"]
            recipes = [part["forge_recipe"], *(level["upgrade_recipe"] for level in steps)]
            assert "upgrade_recipe" not in last
            assert all(0 < len(recipe["materials"]) <= MAX_MATERIALS for recipe in recipes)
            defense = [level["defense"] for level in part["levels"]]
            assert defense == sorted(set(defense))
            assert part["levels"] == parts[0]["levels"]  # the SDK refuses a set with two ladders
            # as in GU: High Rank parts up to the limit break, G Rank ones after it
            high = next(i for i, level in enumerate(part["levels"]) if level.get("limit"))
            assert used_ranks(recipes[:high]) == set(HIGH_RANK)
            assert used_ranks(recipes[high:]) == set(G_RANK)
        assert points.total() == skill_points
        assert set(points.values()) == {activates}


def test_every_style_has_text_and_controls_in_every_language() -> None:
    file = json.loads((CONTENT / "style" / "text.json").read_text(encoding="utf-8"))
    styles = file["styles"]
    assert [s["id"] for s in styles] == list(range(10, 19))  # mhgu-mods' style numbers
    for style in styles:
        for text in (style["name"], style["details"], style["manual"]):
            assert set(text) == LANGUAGES
        for value in style["details"].values():
            assert all(0 < len(x) <= MAX_STYLE_LINE for x in value.split("\r\n")), value
        for lines in style["manual"].values():
            for page in "\n".join(lines).split("\n\n"):
                heading, *rows = page.split("\n")
                assert "\u3010" in heading, heading
                assert 1 <= len(rows) <= MAX_ROWS, page
                if "\t" in page:  # a button page: the SDK refuses the whole manual otherwise
                    assert all(re.fullmatch(r"[^\t]+\t[^\t]+", row) for row in rows), page
        # the same buttons in every language; the Chinese lists are their author's own
        manual = [m for code, m in style["manual"].items() if not code.startswith("ch")]
        keys = [[sorted(re.findall(r"\{\w+\}", line)) for line in m] for m in manual]
        assert all(k == keys[0] for k in keys)
    assert file["prompts"]  # the Magnet Spike's, by their Chinese text in its plugin
    for source, text in file["prompts"].items():
        assert set(text) == LANGUAGES
        assert all(0 < len(x) <= MAX_LINE for x in text.values()), source


def test_voljang_items_quests_and_rewards_fit_the_game() -> None:
    def table(name: str) -> Any:
        return json.loads((CONTENT / name / "voljang.json").read_text(encoding="utf-8"))

    languages = LANGUAGES - {"default"} | {"eng"}  # the SDK's item tables name English
    items = {item["id"]: item for item in table("item")["items"]}
    # mhgu-mods' own numbers for these materials: a save keeps them, so they never move
    assert sorted(items) == [31714, *range(33346, 33360)]
    for item in items.values():
        assert item["rarity"] in HIGH_RANK + G_RANK
        for text, lines, latin, chinese in (
            (item["name"], 1, 25, 8),
            (item["description"], 3, 36, 17),
        ):
            assert set(text) == languages
            for language, value in text.items():
                rows = value.split("\n")
                assert len(rows) <= lines, value
                limit = chinese if language[:2] == "ch" else latin
                assert all(0 < len(row) <= limit for row in rows), value
    quests = {quest["quest_id"]: quest for quest in table("quest")["quests"]}
    assert {number: quest["star"] for number, quest in quests.items()} == {
        11000011: 7,
        11000012: 14,
        11020011: 7,
        11020012: 14,
        11020013: 14,
    }
    for texts in table("quest_text").values():
        assert set(texts) == languages
        for language, text in texts.items():
            rows = text["description"].split("\n")
            assert len(rows) <= MAX_QUEST_LINES and all(
                len(x) <= (17 if language[:2] == "ch" else 40) for x in rows
            )
    assert {int(number) for number in table("quest_text")} == set(quests)
    for row in table("monster_reward")["rewards"]:
        for group in row["groups"]:
            assert sum(entry["weight"] for entry in group["entries"]) == FULL
            for entry in group["entries"]:  # High Rank pays High Rank materials
                assert (items[entry["item"]]["rarity"] in G_RANK) == (row["rank"] == G4)


def test_howling_zinogre_s_breaks_pay_no_g_rank_material_in_high_rank() -> None:
    g_rank = {1240, 1243, 1246, 1249, 1251, 1254, 1257}  # GU's Zinogre Cortex to Skymerald
    path = CONTENT / "monster_reward" / "howling_zinogre.json"
    rewards = json.loads(path.read_text(encoding="utf-8"))["rewards"]
    assert [row["rank"] for row in rewards] == [2, G4]
    for row in rewards:
        for group in row["groups"]:
            assert sum(entry["weight"] for entry in group["entries"]) == FULL
            paid = {entry["item"] for entry in group["entries"]}
            assert bool(paid & g_rank) == (row["rank"] == G4)
