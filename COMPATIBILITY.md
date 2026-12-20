<div align="center">

# Compatibility

**English** · [Español](COMPATIBILITY.es.md)

</div>

ZZF adds to the game and never replaces a base-game or Definitive Edition file. Clashes come from two mods taking the same free spot: the same ID, table row, stage folder, menu row or code bytes. This page lists what ZZF needs and what it stays clear of.

## Tested versions

| Piece | Version | Status |
|---|---|:-:|
| MHGU | 1.4.0, build `FB08F1D20FD1204FE7070672777F869B` | ![required](https://img.shields.io/badge/-required-c0392b?style=flat-square) |
| MHGU Recomp | 0.22.4 | ![tested](https://img.shields.io/badge/-test%20bench-f5b93a?style=flat-square) |
| MHGU Definitive Edition | 5.0.0, for ZZF 0.1.0 only. From 0.4.0 ZZF does not use Definitive Edition and is not compatible with it | ![required](https://img.shields.io/badge/-required-c0392b?style=flat-square) |
| Magnet Spike + Tonfa (403JT) | v0.5.2 | ![required](https://img.shields.io/badge/-required-c0392b?style=flat-square) |

**Definitive Edition updates.** ZZF follows Definitive Edition. When a new Definitive Edition comes out, ZZF stays off (and says so in `log.txt`) until a matching ZZF update is tested and released. ZZF recognises each tested release by the code it patches. The one part not switched off is ZZF's title screen picture: it is a plain file, so it still shows. In `log.txt`, look for:

- `zzf: <version> on, beside Definitive Edition <DE version>`: ZZF found the Definitive Edition version it was tested with. It checks only Definitive Edition, so the Recomp and Magnet Spike versions are still up to you: use the ones in the table above.
- `zzf: <version> off: no tested Definitive Edition found`: Definitive Edition is missing or is a version ZZF was not tested with. ZZF changes nothing until you install the matching versions.

ZZF can only notice a Definitive Edition update that changes the code Definitive Edition patches into the game. An update that changes only its other files looks the same to ZZF, so always use the versions in the table above.

**Online.** Everyone in a lobby needs the same Recomp, Definitive Edition, Magnet Spike and ZZF versions.

**Language.** ZZF's in-game text follows the game's language (its `log.txt` lines are always English). With Magnet Spike + Tonfa v0.5.2 and the game in Spanish, Magnet Spike's shop text shows in Spanish, and ZZF shows the Tonfa names and descriptions in Spanish (some Frontier names stay as they are). ZZF also gives each Magnet Spike weapon a description of its own, in English or Spanish. ZZF recognises v0.5.2 word by word: with any other version of Magnet Spike + Tonfa it leaves that mod's text alone, in English, until a ZZF update is tested with it.

## Spots ZZF stays clear of

| What | Taken by | ZZF |
|---|---|---|
| Stage folders `m28`–`m99` | Definitive Edition | Not used; ZZF's folders are chosen and published before the first map |
| File IDs `0x10700`–`0x13fff` (6.0.1; `0x1ffff` in 5.0.0) | Definitive Edition | Not used; ZZF's range will come from the space Definitive Edition leaves free, away from Magnet Spike's |
| File IDs `0x1f000`–`0x1f7ff` | Magnet Spike + Tonfa | Not used |
| Equipment types 12 and 25 | Magnet Spike and Tonfa | Not used |
| Records appended to the item, armour and weapon tables | Definitive Edition | Appended **after** Definitive Edition's, for the tested version only |
| Item Box menu rows | Definitive Edition and other mods | Checked before adding any row |
| Title screen picture `nativeNX/mhgu_de/title.tex` | Definitive Edition 6.0.0 and later | ZZF ships its own picture at this path, so with ZZF loaded after Definitive Edition the Press A screen shows ZZF's title. Removing ZZF brings Definitive Edition's back |

ZZF's exact ID ranges are published here with the first version that takes them, and never move afterwards. Every ID ZZF takes is first written in [`allocations.toml`](allocations.toml), which CI checks against the game, Definitive Edition and Magnet Spike.

## Not tested

Emulators, a real Switch, and mods other than the ones above. Reports are welcome: [open an issue](https://github.com/swogvex/MHGU-ZZF/issues/new?template=bug_report.yml) with your full mod list and `log.txt`.
