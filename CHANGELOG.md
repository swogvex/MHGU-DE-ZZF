# Changelog

All notable changes to ZZF are listed here, newest first. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and versions follow [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Changed

- ZZF is now built on [mhgu-mods](https://github.com/super-wzk/mhgu-mods) (super-wzk and contributors, MIT). Its SDK does what ZZF's own item, gear, quest, Hunter's Notes, icon and save code did, so that code and its tables are gone; none of it was ever released. ZZF's plugin keeps the title screen only.
- The installer puts ZZF and the player's own files (`installer/player-files.sha256` lists them) into one mod folder, `MHGU-ZZF`, keeps backups of what it replaces and takes 403JT's Magnet Spike + Tonfa out, since both add the same weapons. It no longer downloads anything.
- ZZF ships its own build of the MHGU SDK (`sdk/zzf.patch` on mhgu-mods, `tools/build_sdk.py`), so `mhgu-sdk.nro` is no longer a player file. The release zip also carries the licences.
- The development version is now `0.4.0-dev`, so a build from `main` is never mistaken for 0.1.0. The install guides say `MHGU-ZZF` must be the last line of `load_order.txt`.
- The project is now called **MHGU ZZF** (repository `swogvex/MHGU-ZZF`, release folder `MHGU-ZZF`). Old links to `MHGU-DE-ZZF` redirect.
- New direction: ZZF becomes stand-alone. From the next release it no longer needs Definitive Edition and is not compatible with Definitive Edition. The roadmap and README diagrams show the new plan (`tools/readme_svgs.py` writes them, in English and Spanish).
- ZZF starts without Definitive Edition. The Definitive Edition version table is gone. The install, uninstall, compatibility and support guides describe the stand-alone setup; the 0.1.0 guides stay at the `v0.1.0` tag.
- The prototypes and the Accel Axes cost real materials at every level, never Potions. Three Accel Axes start in Low Rank, one in High Rank and two in G Rank, and all reach G Rank. Five of them grow with one monster's parts each: Glavenus, Astalos, Barioth, Teostra and Valstrax. The Prototype Accel Axe and Prototype Tonfa ask for ore, the Prototype Magnet Spike mostly for bone. Attack, element and slots of the five now follow GU's own scale, so an axe made with an earlier development build can be weaker or lose a slot until it is upgraded. Every Tonfa, Magnet Spike and Accel Axe now has a base price in line with GU's own weapons of the same rarity, with GU's price jump on the cheap ones that grow past Low Rank. The weapon shop sells only the three prototypes of these; the smithy forges the rest.
- Critical Element, Offensive Guard and the status screen's skill list now treat the Tonfa like Dual Blades, the Magnet Spike like a Charge Blade and the Accel Axe like a Switch Axe. Before, all three counted as a Great Sword in a quest: Critical Element now multiplies by 1.35, 1.25 and 1.25 (it was 1.2), and Offensive Guard gives back 15, 16 and 14 sharpness (it was 4). The status screen marks the skills each weapon can use, whatever weapon was equipped before. Its skill points page heads the weapon column with the icon of the new weapon, not with that of the last weapon of the game's own classes.

### Added

- Voljang's gear for the game's own weapon classes, with its Frontier looks: Volja Irapto (Dual Blades), Volja Ignik (Long Sword), Volja Punikes (Hunting Horn), Volja Tenak (Switch Axe, Element Phial) and Volja Charla (Heavy Bowgun), Fire and rarity 7, and two armour sets, Blademaster (Attack, Expert, Guts) and Gunner (Attack, Expert, Potential), for both bodies. All of it is forged with Voljang's materials, starts in High Rank and is upgraded into G Rank on GU's own scale. The Blademaster cape moves with the hunter, on the game's own cloth system. Chest pieces worn without gloves show the hunter's own arms, in the hunter's skin colour. On the back the bowgun folds and the switch axe closes like the game's own, because ZZF's SDK now gives added weapons of the game's classes their class's own motions. ZZF's SDK now gives the game the rarity its tables name: gear of the game's own classes showed one more. The smithy's upgrade screen now shows the rarity and count of the Tonfa, Magnet Spike or Accel Axe you upgrade, not those of the last weapon seen in the forge list. None of it can be forged until the installer covers Voljang's files and these models.
- Volja Carmeli, Voljang's Fire Tonfa (rarity 7), forged with Voljang's own materials: two levels in High Rank and three in G Rank. Players need one more weapon model (INSTALL, section 2). It cannot be forged until the installer covers Voljang's files.
- The hunting log of your own Guild Card lists the monsters mods add, such as Voljang, after the game's own, with their hunts and captures, and their sizes and crowns when their usual length is known. Hunts from before this change count. The log now has room for 255 monsters instead of 87, so they show even when every monster of the game is in it. Voljang's size is in centimetres in the log and in the Hunter's Notes; its usual length, 1418.67 cm, is worked out from the small gold crown the Monster Hunter Wiki gives for it (1276.8 cm), with the crown limits the game uses for Rajang.
- Voljang, the first monster from Frontier, with mhgu-mods' own Voljang files: two Hub quests in the Sanctuary, "Fists of Fire" (7★) and "The Lion That Swallowed the Sun" (G★4), and 15 materials for High Rank and G Rank, with ZZF's own texts in every language MHGU has and prices like Rajang's. Breaking its head, arms and tail now gives rewards. `tools/prepare_voljang.py` prepares the player's files; the installer and the guides do not cover them yet, so in a normal install the quests stay hidden.
- Ten more Tonfas (Caravan Strike, Neko Punch, Venham Seeker, Red Neko Knuckle, Black Neko Fluffy, Rubino Ende, Justice Croix, Stormgear, Vrage Nightshade, Excited Felyne) and five more Magnet Spikes (Wish Master, Demon Flamespike, Aquaspike, Stormspike and Frostspike), rarity 1 to 3. All start in Low Rank and reach G Rank in seven or eight levels, on GU's own scale. Players need 15 more weapon models (INSTALL, section 2).
- Attack, sharpness and affinity of every Tonfa, Magnet Spike and Accel Axe follow GU's own scale, with one or two slots on most finished weapons. Every upgrade gives a better sharpness: mostly green in Low Rank, blue in High Rank, white by the end of G Rank and purple only on a few. A weapon made with an earlier development build can be weaker, less sharp or lose a slot until it is upgraded.
- Six Tonfas (Steel Ende, Kut-Ku Jember, Excited Melynx, Flaming Rathalos Tonfa, Brachy Feeling, Fatalis Tonfa) and four Magnet Spikes (Iron, Carp, Sandwich, Frost), from rarity 1 to 10, forged and upgraded with the game's own materials up to the end of G Rank. Their looks are 403JT's models, which the player prepares with `fix_weapon_models.py` (INSTALL, section 2).
- Names, descriptions, control lists and hunt prompts of the new weapons and Extreme styles in every language MHGU has (`content/style/text.json`), with the game's own names for moves. They follow the language of the save. Also a colour of its own for each new weapon in the Guild Card's weapon usage chart.
- The shop and smithy pictures of the Magnet Spikes and Accel Axes are centred, whatever weapon the hunter carries.
- The weapon gauges of the Magnet Spike, Tonfa and Accel Axe stay up while the in-quest menu is open, and leave the screen with the rest of the HUD when a quest ends.
- The smithy shows the description page of the new weapons, as it does for the game's own.
- The Accel Axe, and the Extreme styles of Great Sword, Dual Blades, Long Sword, Switch Axe, Sword & Shield and Gunlance, with the Magnet Spike and Tonfa of mhgu-mods. Their tables are in `content/`.
- ZZF's own title screen: the Press A screen shows ZZF's logo over its own background, in place of the game's picture, in every language (`tools/make_title.py`, in the release zip as `romfs/nativeNX/zzf/title.tex`; `plugin/src/title.c`, ported from Definitive Edition's title swap).
- ZZF's ID registry, `allocations.toml`, and `tools/check_allocations.py`, which CI runs: no ZZF ID may touch the game's, and a released ID never moves.
- Spanish versions of the README and of the install, uninstall and compatibility guides, linked from the English ones.
- How to play in another language (INSTALL).

### Development

- Bench support for Definitive Edition 6.0.1 beside 5.0.0. Replaced by the stand-alone start; it never shipped.

## [0.1.0] - 2026-12-16

### Added

- ZZF's Forge plugin, `zzf.nro`: it writes one line to `log.txt` and stays off unless it runs beside a Definitive Edition version ZZF was tested with (5.0.0). Built with LLVM by `tools/build_plugin.py`. Tested in game with Recomp 0.22.4, Definitive Edition 5.0.0 and Magnet Spike + Tonfa v0.5.2 at 30 and 60 FPS, with no measurable FPS cost ([FPS-BASELINE.md](docs/testing/FPS-BASELINE.md)). `python tools/build_plugin.py --package` writes the release zip.
- Project documents: README, install and uninstall guides (with the steps for ZZF 0.1.0), compatibility, contributing, security, accessibility and support pages.
- An FPS measuring tool, `tools/measure_fps.py`, and the FPS baseline without ZZF: three scenes at 30 and 60 FPS on three installs ([FPS-BASELINE.md](docs/testing/FPS-BASELINE.md)).
- A check that refuses game data in the repository, with tests, and a CI workflow that runs it with lint, type checks, tests and a secret scan.
