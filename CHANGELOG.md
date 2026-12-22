# Changelog

All notable changes to ZZF are listed here, newest first. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and versions follow [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Changed

- The release zip now holds an installer, `INSTALL-ZZF.bat`: it downloads Magnet Spike + Tonfa v0.5.2 from 403JT's own release, checks its SHA-256, installs it and ZZF into `mods\` with backups of what it replaces, and puts both last in `load_order.txt` (`installer/install-zzf.ps1`, Windows PowerShell 5.1 or PowerShell 7).
- The development version is now `0.4.0-dev`, so a build from `main` is never mistaken for 0.1.0. The install guides say `MHGU-ZZF` must be the last line of `load_order.txt`, `log.txt` says so when Magnet Spike + Tonfa is not found, and its start check names a game that is not MHGU 1.4.0 as one cause.
- The project is now called **MHGU ZZF** (repository `swogvex/MHGU-ZZF`, release folder `MHGU-ZZF`). Old links to `MHGU-DE-ZZF` redirect.
- New direction: ZZF becomes stand-alone. From the next release it no longer needs Definitive Edition, carries Magnet Spike and Tonfa itself, and is not compatible with Definitive Edition. The roadmap and README diagrams show the new plan (`tools/readme_svgs.py` writes them, in English and Spanish).
- ZZF now starts without Definitive Edition and turns itself off, saying why in `log.txt`, when Definitive Edition or another mod that raises the game's monster count is installed. The Definitive Edition version table is gone. The install, uninstall, compatibility and support guides describe the stand-alone setup; the 0.1.0 guides stay at the `v0.1.0` tag.

### Added

- ZZF's own monster icons, first step: a third icon atlas after the game's two (`assets/icons`, `tools/make_icons.py`, `plugin/src/icons.c`), shown in every menu that draws a monster's icon and on the quest boards (`icon` in `quests/quests.toml`). Based on Definitive Edition's icon atlas. Only a bench test icon so far: the release carries none.
- ZZF's own Hunter's Notes pages, first step: `notes/notes.toml` lists each page (its number, the game page whose monster, type and threat it copies, the ZZF quest whose clear opens it, English and Spanish name and description); `tools/make_notes.py` turns it into `plugin/src/notes_data.h`. Nothing about them is written to the save. Based on Definitive Edition's Notes entries. Only a bench test page so far: the release carries none.
- ZZF's quests now come from a list, `quests/quests.toml`: each quest's ID in ZZF's blocks, the game quest whose files it reads, the quest that must be cleared before it shows, and ZZF's own English and Spanish title, client and description (`tools/make_quests.py` turns it into `plugin/src/quests_data.h`). The game's own quest keeps its texts. Only two bench test quests so far (199 and 11131): the release carries none.
- ZZF's quests' marks never reach the game's own save: when the game writes its save, ZZF takes the cleared, seen and failed marks of its quests and their lines in the Guild Card's quest history out of it and keeps them in its own file (version 7; versions 1-6 are still read, and a version 6 ZZF leaves a version 7 file as it is). When a character is loaded they go back. Based on Definitive Edition's quest bits in its save store. The bench test quest's clear is now recorded on its own ID.
- Bench only, first step toward ZZF's own quests: a bench build lists a test quest (ID 199, village 1-star board) that reads a game quest's files under its own ID, can be accepted and played, and stays on the board after a clear (`plugin/src/quest.c`). Quest IDs 11131-11199 (hub G1 board) and 199 are ZZF's (`allocations.toml`). The release carries none of it.
- The slot select now shows a hunter's ZZF weapon and armour, not the game's stand-ins: right after the game reads its save, ZZF puts its pieces back into the slot's look in memory only (when the slot is exactly the one ZZF's file was written with), and takes them out again before the game writes its save or loads the character.
- The smithy's marks for ZZF's armour recipes (seen in the smithy, and NEW) are kept out of the game's save too, like the weapons' marks: they go into ZZF's file and come back when the character is loaded. The game's own armour marks are never touched.
- ZZF's own armour, first step: `gear/armor.toml` lists each armour series (ID in ZZF's block 1287-2303, the game series whose stats, skills, look and upgrade levels every part copies, forge materials, five English and five Spanish part names and descriptions); `tools/make_gear.py` turns it into `plugin/src/gear_data.h`, and ZZF adds the series, each part's forge recipe, its upgrade levels and its text to the game's tables when they load. ZZF's armour is kept out of the game's save like its weapons. Only a bench test series so far: the release carries none.
- ZZF's smithy store: the game keeps room for 160 weapon and 576 armour recipe marks per type, and writes past them into other marks when there are more. ZZF now catches every mark past that room and keeps it in its own file (version 6; versions 1-5 are still read), so ZZF's weapons and armour are no longer limited by it (a Great Sword can now use any ID of ZZF's block). Based on Definitive Edition's store for armour marks.
- The smithy's marks for ZZF's forge recipes (seen in the smithy, and NEW) never reach the game's own save either: they go into ZZF's file (version 5; versions 1-4 are still read) and come back when the character is loaded. The game's own marks and Magnet Spike's are never touched. `allocations.toml` holds ZZF's forge recipe blocks per weapon type.
- ZZF's weapons and armour never reach the game's own save: when the game writes its save, ZZF takes its pieces out of the equipment box, the worn gear (a worn ZZF weapon becomes another weapon of the box, or a starter weapon), the slot select's copies, My Sets and the Guild Card, and keeps them in its own file (version 4; versions 1-3 are still read). When a character is loaded they go back where they were. Based on Definitive Edition's save split (`plugin/src/gear_save.c`, tests in `tests/test_gear_save.py`).
- ZZF's own weapons, first step: `gear/weapons.toml` lists each weapon (class, ID in ZZF's block of that class, the game weapon whose stats, levels and model it copies, forge materials, English and Spanish text); `tools/make_gear.py` turns it into `plugin/src/gear_data.h`. Weapon IDs past the game's up to 255 per class are ZZF's (Magnet Spike's class excluded, `allocations.toml`). Only Great Swords so far, and only a bench test weapon: the release carries none.
- ZZF's own items, ready for the first Frontier monster: item IDs 3000-4095 are ZZF's (`allocations.toml`); `items/items.toml` lists each item, the game item whose look and stats it copies, and its English and Spanish text (`tools/make_items.py` turns it into `plugin/src/items_data.h`). The release carries no item yet, and no item code until it does. ZZF's own save file (version 3) also keeps the character's Guild Card weapon-use total: a new character with an old character's name does not get the old character's ZZF items.
- ZZF's own title screen: the Press A screen shows ZZF's logo over its own background, in place of the game's picture, in every language (`tools/make_title.py`, in the release zip as `romfs/nativeNX/zzf/title.tex`; `plugin/src/title.c`, ported from Definitive Edition's title swap).
- ZZF's ID registry, `allocations.toml`, and `tools/check_allocations.py`, which CI runs: no ZZF ID may touch the game's or Magnet Spike's, and a released ID never moves.
- Spanish versions of the README and of the install, uninstall and compatibility guides, linked from the English ones.
- How to play in another language (INSTALL), and a note on Magnet Spike + Tonfa's language: Magnet Spike's shop text shows in Spanish (COMPATIBILITY).
- The rule for ZZF's in-game text: one table per language, the game picks the language (CONTRIBUTING).
- Spanish names and descriptions for Magnet Spike + Tonfa's 204 Tonfa families, shown when the game runs in Spanish, beside Magnet Spike + Tonfa v0.5.2 only (`lang/es.toml`, `tools/make_lang.py`, `plugin/src/ms_text.c`). Nothing is saved: removing ZZF brings back the English text.
- A description of its own for each of Magnet Spike's 136 weapons (that mod gives all of them the same one), in English and Spanish (`lang/en.toml`, `lang/es.toml`), beside Magnet Spike + Tonfa v0.5.2 only. In Spanish, a weapon with none shows Magnet Spike's generic description translated.

### Development

- Bench support for Definitive Edition 6.0.1 beside 5.0.0. Replaced by the stand-alone start; it never shipped.
- A test-bench-only build, `python tools/build_plugin.py --item-spike` (never part of a release): one test item past the game's items, kept out of the game's save in ZZF's own `zzf_<slot>a/b.bin`, across the item box, pouch and item loadouts. It is the groundwork for Frontier items; release builds do not contain it. It runs without Definitive Edition.
- The game's monster tables are now read from ZZF's own copies, with room for 256 monsters (the groundwork for Frontier monsters). They still hold only the game's monsters: nothing changes in play.
- A test-bench-only build, `python tools/build_plugin.py --monster-spike` (never part of a release): a test monster, a copy of the Bulldrome under a new monster number, takes the Bulldrome's place in quests, and melee damage is x10 so the test hunt is short. It proves that a new monster can be added past the game's 137. Its files are now found through ZZF's own file numbers, past the game's last one, the way the monsters of Frontier will bring theirs.

### Fixed

- COMPATIBILITY: Magnet Spike + Tonfa's file IDs end at `0x1f7ff`, not `0x1f6ff`.

## [0.1.0] - 2026-12-16

### Added

- ZZF's Forge plugin, `zzf.nro`: it writes one line to `log.txt` and stays off unless it runs beside a Definitive Edition version ZZF was tested with (5.0.0). Built with LLVM by `tools/build_plugin.py`. Tested in game with Recomp 0.22.4, Definitive Edition 5.0.0 and Magnet Spike + Tonfa v0.5.2 at 30 and 60 FPS, with no measurable FPS cost ([FPS-BASELINE.md](docs/testing/FPS-BASELINE.md)). `python tools/build_plugin.py --package` writes the release zip.
- Project documents: README, install and uninstall guides (with the steps for ZZF 0.1.0), compatibility, contributing, security, accessibility and support pages.
- An FPS measuring tool, `tools/measure_fps.py`, and the FPS baseline without ZZF: three scenes at 30 and 60 FPS on three installs ([FPS-BASELINE.md](docs/testing/FPS-BASELINE.md)).
- A check that refuses game data in the repository, with tests, and a CI workflow that runs it with lint, type checks, tests and a secret scan.
