"""content/: the tables ZZF ships for the MHGU SDK."""

import json
from pathlib import Path

CONTENT = Path(__file__).resolve().parent.parent / "content"
MAX_LINE = 38  # the smithy box (CONTRIBUTING.md, "Text and languages")


def test_every_weapon_has_its_own_id_and_text_in_english_and_spanish() -> None:
    ids: list[int] = []
    for path in sorted((CONTENT / "equipment" / "weapon").rglob("*.json")):
        table = json.loads(path.read_text(encoding="utf-8"))
        assert path.parent.name == f"w{table['weapon']}"
        for weapon in table["equipments"]:
            ids.append(weapon["id"])
            for text in (weapon["name"], weapon["details"]):
                assert set(text) == {"default", "spa"}
                for value in text.values():
                    assert all(0 < len(x) <= MAX_LINE for x in value.split("\n")), value
    # the SDK's own numbers for these weapons: a save keeps them, so they never move
    assert sorted(ids) == [4097, 4098, 4353, 4354, 4609, 4610, 4611, 4865, 4866, 4867]
