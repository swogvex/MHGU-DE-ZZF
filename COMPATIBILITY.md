<div align="center">

# Compatibility

**English** · [Español](COMPATIBILITY.es.md)

</div>

ZZF adds to the game and never replaces a base-game file. It stands alone: it does not use Definitive Edition and is not compatible with it. Clashes come from two mods taking the same free spot: the same ID, table row, stage folder, menu row or code bytes. This page lists what ZZF needs and what it stays clear of.

## Tested versions

| Piece | Version | Status |
|---|---|:-:|
| MHGU | 1.4.0, build `FB08F1D20FD1204FE7070672777F869B` | ![required](https://img.shields.io/badge/-required-c0392b?style=flat-square) |
| MHGU Recomp | 0.22.4 | ![tested](https://img.shields.io/badge/-test%20bench-f5b93a?style=flat-square) |
| Player files | the 168 files that ZZF cannot include ([INSTALL.md](INSTALL.md), section 2); SHA-256 in [`player-files.sha256`](installer/player-files.sha256) | ![required](https://img.shields.io/badge/-required-c0392b?style=flat-square) |
| MHGU SDK | mhgu-mods `bb7437a` with ZZF's changes (`sdk/zzf.patch`), in the ZZF zip | ![required](https://img.shields.io/badge/-required-c0392b?style=flat-square) |
| Magnet Spike + Tonfa (403JT) | any | ![not compatible](https://img.shields.io/badge/-not%20compatible-555?style=flat-square) |
| MHGU Definitive Edition | any | ![not compatible](https://img.shields.io/badge/-not%20compatible-555?style=flat-square) |

ZZF stays on these versions on purpose: it moves to a newer one only after testing it. In `log.txt`, look for:

- `zzf: <version> on`: ZZF is running.
- `zzf: title: ZZF's picture ready`: the Press A screen will show ZZF's title. If a `zzf: title:` line says the game's own title shows, another mod (or a Recomp change) got in the way: ZZF still runs, with the game's title. Report it with your `log.txt`.

**Never beside ZZF:** Definitive Edition, 403JT's Magnet Spike + Tonfa, or another copy of mhgu-mods' plugins. They change the same game code. The installer refuses the first and takes the second out.

**Online.** Everyone in a lobby needs the same Recomp and ZZF versions and the same player files.

**Voljang's health.** It is set for MHGU Recomp's default `HubHP = 1.5` (`[Village Quests]` in `mhgurecomp.ini`), which also applies to Fists of Fire and The Lion That Swallowed the Sun. The quests new in 0.6.0 do not depend on it. With another value, Voljang has more or less health than intended; in a lobby, the host's value counts.

**Language.** The names, descriptions, control lists and hunt prompts of ZZF's weapons and styles are in every language MHGU has, and always follow the language of the save ([INSTALL.md](INSTALL.md)). French, German, Italian and Chinese have not been checked by native speakers yet. ZZF's `log.txt` lines are always English.

## What ZZF adds, and its numbers

| What | Numbers |
|---|---|
| Magnet Spike | weapon type 16, weapons 4097 and 4098, and ZZF's own in 50300 to 50399 |
| Tonfa | weapon type 17, weapons 4353 and 4354, and ZZF's own in 50000 to 50299 |
| Accel Axe | weapon type 18, weapons 4609 to 4611 and 4865 to 4867 |
| Voljang's gear | weapons 13530, 24735, 24741, 24750 and 24756, and ZZF's own Accel Axe 50400, armour sets 11877 and 11878 |
| Zinogre's gear | Tonfa 50170 and ZZF's own Accel Axe 50401 |
| Maps | 71 (Fortress Ruins) and 72 (volcanic arena) |
| Quests | 11000011 and 11000012, and ZZF's own 11020011 to 11020013 |
| Extreme styles | styles 10 to 15: Great Sword, Dual Blades, Long Sword, Switch Axe, Sword & Shield, Gunlance |

Except for ZZF's own weapons, maps and quests and Voljang's gear, these are mhgu-mods' numbers, so its saves and ZZF's agree on them. mhgu-mods alone does not know ZZF's own gear: do not play a save that has it without ZZF. Weapons and items are kept in the save folder in `mhgu-sdk-<slot>.json`, beside the game's save; the armour is in the game's own save, so follow [UNINSTALL.md](UNINSTALL.md) before you remove ZZF.

## Not tested

Emulators, a real Switch, and mods other than the ones above. Reports are welcome: [open an issue](https://github.com/swogvex/MHGU-ZZF/issues/new?template=bug_report.yml) with your full mod list and `log.txt`.
