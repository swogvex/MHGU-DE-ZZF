"""content/: the tables ZZF ships for the MHGU SDK."""

import json
import re
from pathlib import Path

CONTENT = Path(__file__).resolve().parent.parent / "content"
MAX_ROWS = 9  # rows under a heading on a control page
MAX_LINE = 38  # the smithy box (CONTRIBUTING.md, "Text and languages")
MAX_MATERIALS = 4  # the smithy has four rows
MAX_STYLE_LINE = 39  # the Change Style box
# every language MHGU has: English for the rest, so nothing falls back to Chinese
LANGUAGES = {"default", "fre", "spa", "ger", "ita", "chT", "chS"}


def test_every_weapon_has_its_own_id_and_text_in_every_language() -> None:
    ids: list[int] = []
    for path in sorted((CONTENT / "equipment" / "weapon").rglob("*.json")):
        table = json.loads(path.read_text(encoding="utf-8"))
        assert path.parent.name == f"w{table['weapon']}"
        for weapon in table["equipments"]:
            ids.append(weapon["id"])
            for text in (weapon["name"], weapon["details"]):
                assert set(text) == LANGUAGES
                for value in text.values():
                    assert all(0 < len(x) <= MAX_LINE for x in value.split("\n")), value
    # the SDK's own numbers for these weapons: a save keeps them, so they never move
    prototypes = [4097, 4098, 4353, 4354, 4609, 4610, 4611, 4865, 4866, 4867]
    # mhgu-mods gives out 10000-49999 (its tools/weapon_ids.py), so ZZF starts at 50000
    tonfas = [
        50000 + model
        for model in (20, 24, 28, 40, 42, 49, 64, 69, 73, 105, 108, 109, 110, 118, 126, 144)
    ]
    magnet_spikes = [50300 + model for model in (2, 3, 5, 8, 19, 26, 37, 38, 39)]
    assert sorted(ids) == prototypes + tonfas + magnet_spikes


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
