<div align="center">

# Compatibility

**English** · [Español](COMPATIBILITY.es.md)

</div>

ZZF adds to the game and never replaces a base-game file. It stands alone (from 0.4.0): it does not use Definitive Edition and is not compatible with it. Clashes come from two mods taking the same free spot: the same ID, table row, stage folder, menu row or code bytes. This page lists what ZZF needs and what it stays clear of.

## Tested versions

| Piece | Version | Status |
|---|---|:-:|
| MHGU | 1.4.0, build `FB08F1D20FD1204FE7070672777F869B` | ![required](https://img.shields.io/badge/-required-c0392b?style=flat-square) |
| MHGU Recomp | 0.22.4 | ![tested](https://img.shields.io/badge/-test%20bench-f5b93a?style=flat-square) |
| Magnet Spike + Tonfa (403JT) | v0.5.2 | ![required](https://img.shields.io/badge/-required-c0392b?style=flat-square) |
| MHGU Definitive Edition | any | ![not compatible](https://img.shields.io/badge/-not%20compatible-555?style=flat-square) |

ZZF stays on these versions on purpose: it does not have to follow each Recomp or Magnet Spike + Tonfa release, and moves to a newer one only after testing it. In `log.txt`, look for:

- `zzf: <version> on, stand-alone (no Definitive Edition)`: ZZF is running.
- `zzf: <version> off: Definitive Edition or another monster mod is installed`: ZZF found Definitive Edition (5.0.0 or later) or another mod that raises the game's monster count (it checks that count when the game starts; a mod that only replaces monsters is not noticed). Both would take the same new monster slots, so ZZF changes nothing. Remove Definitive Edition ([INSTALL.md](INSTALL.md), *Coming from Definitive Edition*).
- `zzf: title: ZZF's picture ready`: the Press A screen will show ZZF's title. If a `zzf: title:` line says the game's own title shows, another mod (or a Recomp change) got in the way: ZZF still runs, with the game's title. Report it with your `log.txt`.
- `zzf: <version> off: the game's monster lookup ... is not what ZZF expects`: another mod changed the code ZZF checks. Try without other mods and report it.

**Online.** Everyone in a lobby needs the same Recomp, Magnet Spike + Tonfa and ZZF versions, and nobody may run Definitive Edition.

**Language.** ZZF's in-game text follows the game's language (its `log.txt` lines are always English). With Magnet Spike + Tonfa v0.5.2 and the game in Spanish, Magnet Spike's shop text shows in Spanish, and ZZF shows the Tonfa names and descriptions in Spanish (some Frontier names stay as they are). ZZF also gives each Magnet Spike weapon a description of its own, in English or Spanish. ZZF recognises v0.5.2 word by word: with any other version of Magnet Spike + Tonfa it leaves that mod's text alone, in English, until a ZZF update is tested with it.

## Spots ZZF stays clear of

| What | Taken by | ZZF |
|---|---|---|
| File IDs `0x1f000`–`0x1f7ff` | Magnet Spike + Tonfa | Not used |
| Equipment types 12 and 25 | Magnet Spike and Tonfa | Not used |
| Item Box menu rows | Other mods | Checked before adding any row |

ZZF's exact ID ranges are published here with the first version that takes them, and never move afterwards. Every ID ZZF takes is first written in [`allocations.toml`](allocations.toml), which CI checks against the game and Magnet Spike.

## Not tested

Emulators, a real Switch, and mods other than the ones above. Reports are welcome: [open an issue](https://github.com/swogvex/MHGU-ZZF/issues/new?template=bug_report.yml) with your full mod list and `log.txt`.
