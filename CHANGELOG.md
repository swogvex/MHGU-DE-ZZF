# Changelog

All notable changes to ZZF are listed here, newest first. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and versions follow [Semantic Versioning](https://semver.org/).

## [Unreleased] - 0.6.0

The first maps from Frontier. **This version needs new player files:** put them in a `player-files` folder next to `mhgurecomp.exe` before you update, or the updater stops and changes nothing.

### Added

- **Two Frontier maps:** the Fortress Ruins, with its whole camp (tent, bed, both boxes, fire and decoration), and Frontier's volcanic arena.
- **Howling Zinogre**, beside Voljang in two hunts: "When Thunder Answers Fire" (Hub 7★), one after the other with a minute to carve in between, and "A Storm of Fire and Thunder" (Pub G★4), both at once. Breaking its parts gives the game's Zinogre materials, and both hunts pay with the materials of the two monsters. When both are out at once, they hurt each other as much as the game's own monsters do. It has its own icon.
- **"The Forge Beneath the Clouds"** (Pub G★4), a Voljang hunt in the volcanic arena.
- **Volja Kaldera**, Voljang's Accel Axe, from High Rank to the end of G Rank. Frontier has none: this one is ZZF's own design, from the blade to the grip.
- **Two weapons of Zinogre**, forged with the game's Zinogre materials from High Rank to the end of G Rank: **Despot's Tusks**, the Tonfa Frontier made for it, and **Howling Boltaxe**, an Accel Axe of ZZF's own design.

### Changed

- Online, everyone needs 0.6.0: Voljang's quests changed place.
- Voljang's two first quests moved to the game's volcano, Ingle Isle, where he belongs. The blue box brings Cool Drinks.

### Fixed

- **The installer no longer loses files** when another program has a file of the mod open: it stops and leaves everything as it was.
- The installer refuses damaged player files, and an update asks for the player files that changed instead of keeping the old ones.

### Fixed in ZZF's SDK

- The body of a slain Frontier monster fades away, after one minute or three as the game's own do.
- The quest pages of the menu name Frontier's maps, not a map of the game.

## [0.5.0] - 2026-12-25

The first version with content. It brings together everything planned from 0.2.0 to 0.5.0, and it stands alone: ZZF no longer needs Definitive Edition and does not run beside it.

### Added

- **Voljang**, the first monster from Frontier: two quests, "Fists of Fire" (Hub 7★) and "The Lion That Swallowed the Sun" (Pub G★4), 15 materials for High and G Rank, rewards for breaking its head, arms and tail, and its size and crowns in the Hunter's Notes and the Guild Card's hunting log. Its health and its G Rank attack are set to the level of the game's own quests.
- Voljang has its own icon, the same one in the game and in the guides.
- **Voljang's gear**, with its Frontier looks: Volja Irapto (Dual Blades), Volja Ignik (Long Sword), Volja Punikes (Hunting Horn), Volja Tenak (Switch Axe), Volja Charla (Heavy Bowgun) and Volja Carmeli (Tonfa), and two armour sets, Blademaster (Attack, Expert, Guts) and Gunner (Attack, Expert, Potential), for both bodies. It is forged with Voljang's materials in High Rank and grows into G Rank.
- **Magnet Spike, Tonfa and Accel Axe**, with 18 Tonfas (Volja Carmeli among them), ten Magnet Spikes and five Accel Axes besides the prototypes. They are forged with the game's own materials, cost and hit like the game's own weapons of the same rarity, and reach the end of G Rank.
- **Six Extreme styles:** Great Sword, Dual Blades, Long Sword, Switch Axe, Sword & Shield and Gunlance.
- Names, descriptions, control lists and hunt prompts in every language MHGU has, always in the language of the save.
- ZZF's own title screen.
- `INSTALL-ZZF.bat` puts ZZF and the player files into one mod folder, checks them and keeps a backup of what it replaces. `UPDATE-ZZF.bat` downloads and installs later versions without touching the save, the game or the player files.
- An optional [model converter](converter/README.md) for anyone who wants to add models: it turns `.glb` weapons and armour into archives the game reads.
- `IMPORTANT.txt` and `INSTRUCCIONES.txt` in the release zip, and Spanish versions of the README and the install, uninstall and compatibility guides.
- [MONSTERS.md](MONSTERS.md), with every monster's quests, materials and gear, and new README pictures.

### Changed

- ZZF is built on [mhgu-mods](https://github.com/super-wzk/mhgu-mods) (super-wzk and contributors, MIT) and ships its own build of its SDK (`sdk/zzf.patch`, `tools/build_sdk.py`).
- The project is now called **MHGU ZZF** (repository `swogvex/MHGU-ZZF`, mod folder `MHGU-ZZF`). Old links to `MHGU-DE-ZZF` redirect.
- 403JT's Magnet Spike + Tonfa is no longer needed: it adds the same weapons, so the installer takes it out.

### Fixed in ZZF's SDK

- Added weapons of the game's own classes show the right rarity, fold or close on the hunter's back and stay visible, folded and with their sheath, on the character select screen and to other players online. A missing weapon model no longer hides the reason: the game goes on, and the weapon is invisible.
- Chest pieces worn without gloves show the hunter's own arms, and Voljang's cape moves with the hunter.
- Critical Element, Offensive Guard and the status screen treat the Tonfa like Dual Blades, the Magnet Spike like a Charge Blade and the Accel Axe like a Switch Axe, not like a Great Sword.
- ZZF's part of the save (`mhgu-sdk-<slot>.json`) keeps its previous version as `mhgu-sdk-<slot>.bak`, and the game reads it when the main file is cut short. A file the player took out is no longer brought back from an old copy.
- A hunter who leaves an online session and comes back shows their added weapons again.
- The new weapons' gauges stay up while the in-quest menu is open and leave with the rest of the HUD when a quest ends. The smithy shows their description page, and their pictures are centred.

### Development

- ZZF's ID registry, `allocations.toml`, and `tools/check_allocations.py`: no ZZF ID may touch the game's, and a released ID never moves.
- `tools/make_icon.py` turns a picture into a monster's icon, for the guides and for the game.
- `tools/prepare_voljang.py` and `tools/fix_weapon_models.py` prepare a player's own files.

## [0.1.0] - 2026-12-16

### Added

- ZZF's Forge plugin, `zzf.nro`: it writes one line to `log.txt` and stays off unless it runs beside a Definitive Edition version ZZF was tested with (5.0.0). Built with LLVM by `tools/build_plugin.py`. Tested in game with Recomp 0.22.4, Definitive Edition 5.0.0 and Magnet Spike + Tonfa v0.5.2 at 30 and 60 FPS, with no measurable FPS cost ([FPS-BASELINE.md](docs/testing/FPS-BASELINE.md)). `python tools/build_plugin.py --package` writes the release zip.
- Project documents: README, install and uninstall guides (with the steps for ZZF 0.1.0), compatibility, contributing, security, accessibility and support pages.
- An FPS measuring tool, `tools/measure_fps.py`, and the FPS baseline without ZZF: three scenes at 30 and 60 FPS on three installs ([FPS-BASELINE.md](docs/testing/FPS-BASELINE.md)).
- A check that refuses game data in the repository, with tests, and a CI workflow that runs it with lint, type checks, tests and a secret scan.
