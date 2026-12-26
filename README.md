<p align="center"><img src="assets/branding/logo.png" width="560" alt="Monster Hunter Generations Ultimate ZZF Hunting Legacy"></p>
<p align="center"><b>Monster Hunter Frontier, brought into Generations Ultimate</b></p>
<p align="center"><img src="https://img.shields.io/badge/status-pre--alpha-orange" alt="Status: pre-alpha"> <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0--or--later-blue" alt="License: GPL-3.0-or-later"></a> <img src="https://img.shields.io/badge/MHGU-1.4.0-c0392b" alt="MHGU 1.4.0"> <img src="https://img.shields.io/badge/runs%20on-MHGU%20PC%20Recomp-555" alt="Runs on MHGU PC Recomp"> <a href="https://github.com/swogvex/MHGU-ZZF/actions/workflows/ci.yml?query=branch%3Amain"><img src="https://github.com/swogvex/MHGU-ZZF/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI"></a> <a href="https://discord.gg/Gqjgq5bZWg"><img src="https://img.shields.io/badge/Discord-join-5865F2" alt="Join the Discord server"></a></p>
<p align="center"><b>English</b> · <a href="README.es.md">Español</a></p>
<p align="center"><a href="#how-it-works">How it works</a> · <a href="#monsters">Monsters</a> · <a href="#new-ways-to-hunt">Weapons and styles</a> · <a href="#install">Install</a> · <a href="#roadmap">Roadmap</a> · <a href="#contributing">Contributing</a></p>

MHGU ZZF (Zenith Zone Frontier) is an unofficial, free expansion for Monster Hunter Generations Ultimate on [MHGU Recomp](https://github.com/morerokk/MHGURecomp) that adds the content of Monster Hunter Frontier: its weapon types (Magnet Spike and Tonfa built in), its monsters (whole, with their moves, effects, music, quests, gear and Hunter's Notes), its maps and Mezeporta. It adds, never replaces: the base game stays intact.

> [!IMPORTANT]
> ZZF is made by one person. Report ZZF problems here, never to Definitive Edition, MHGU Recomp or 403JT.

## How it works

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/how-it-works-dark.svg">
  <img src="assets/readme/how-it-works-light.svg" width="100%" alt="How it works. 1, your files: MHGU 1.4.0, MHGU Recomp and the player files. 2, INSTALL-ZZF.bat checks them and builds one mod. 3, play. UPDATE-ZZF.bat brings each new version and never touches your save">
</picture>

ZZF is one mod that runs by itself on MHGU Recomp. The zip holds ZZF's own work; the files that belong to Capcom or to other authors are added by each player, and the installer checks them one by one.

<details>
<summary><b>What changed since 0.1.0?</b></summary>

Version 0.1.0 was a first step inside another mod. ZZF is now a mod of its own:

| | 0.1.0 | From 0.5.0 |
|---|---|---|
| **Needs** | Definitive Edition and 403JT's Magnet Spike + Tonfa | Neither: ZZF runs without them, never beside them |
| **Built on** | Definitive Edition | [mhgu-mods](https://github.com/super-wzk/mhgu-mods), with ZZF's own changes |
| **Adds** | Nothing yet, only a line in `log.txt` | A monster, three weapon types, six styles, gear and quests |
| **Installed** | By hand, third in the load order | `INSTALL-ZZF.bat`, everything in one folder |
| **Updated** | By hand | `UPDATE-ZZF.bat` |

Moving from 0.1.0: [Coming from Definitive Edition](INSTALL.md#coming-from-definitive-edition).
</details>

## Monsters

<table>
<tr>
<td align="center" valign="top" width="110"><a href="MONSTERS.md#voljang"><img src="assets/monsters/voljang.png" width="72" alt=""><br>Voljang</a></td>
<td align="center" valign="top" width="110"><a href="MONSTERS.md#howling-zinogre"><img src="assets/monsters/howling_zinogre.png" width="72" alt=""><br>Howling Zinogre</a></td>
</tr>
</table>

Each monster comes complete, with its quests, materials, gear and Hunter's Notes. The details are in **[MONSTERS.md](MONSTERS.md)**.

Frontier opens beside the base game and grows with it:

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/way-up-dark.svg">
  <img src="assets/readme/way-up-light.svg" width="100%" alt="The way up. Frontier opens beside the base game: Frontier Low after Village 2-star, planned; Frontier High with High Rank, Voljang at Hub 7-star; Frontier G with G Rank, Voljang at G4; Supremacy and Zenith after G4, planned">
</picture>

## New ways to hunt

- **Three weapon types:** Magnet Spike, Tonfa and Accel Axe, each with weapons to forge and upgrade up to G Rank.
- **Six Extreme styles:** Great Sword, Dual Blades, Long Sword, Switch Axe, Sword & Shield and Gunlance.
- **Every language MHGU has**, always the one the game is set to.

## Install

1. Install **MHGU Recomp** with your own copy of MHGU 1.4.0.
2. Get the **player files** (below).
3. Extract ZZF's zip, open **`INSTALL-ZZF.bat`** and play.

**The free DLC comes by itself:** MHGU Recomp puts the 125 event quests, the 40 challenge quests and the item packs in your save. There is nothing to download or add.

Every step is in **[INSTALL.md](INSTALL.md)**, and the tested versions in [COMPATIBILITY.md](COMPATIBILITY.md).

### Player files: two ways

ZZF's releases hold no Capcom files, so the player files come separately:

| | For whom | How |
|---|---|---|
| **1 · Make them** | Anyone happy to use a few tools | [Make them yourself](INSTALL.md#make-the-player-files-yourself), step by step |
| **2 · The files page** | Anyone who feels lazy, or cannot find or make them | A web page to find them: [ZZF Hunting Legacy](https://zzf-hunting-legacy.vercel.app/). Its password is on [Discord](https://discord.gg/Gqjgq5bZWg) |

Either way, the game itself has to be your own copy.

> [!WARNING]
> - **Back up your save first.** Remove ZZF only with [UNINSTALL.md](UNINSTALL.md): deleting the folder while you wear, store or keep ZZF gear in an equipment set makes the game crash or the hunter fail to load.
> - **Online:** everyone in the group needs the same versions of Recomp and ZZF, and the same player files.

## Roadmap

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/roadmap-dark.svg">
  <img src="assets/readme/roadmap-light.svg" width="100%" alt="Roadmap. Done: 0.1 to 0.4 foundations, 0.5.0 Voljang with three weapon types and six styles. Next: 0.6.0 first maps, new quests and weapons. Planned: 0.7.0 Mezeporta and Palico gear, 0.8.0 and later more monsters, 1.0.0 the full journey">
</picture>

A version ships only after the in-game test at **30 and 60 FPS**, the automatic checks and a review that tries to break it. What each one brought is in the [CHANGELOG](CHANGELOG.md).

## Contributing

- **A bug or an idea?** Open an [issue](../../issues/new/choose), or see [SUPPORT.md](SUPPORT.md) first.
- **Testing or writing code?** Start with [CONTRIBUTING.md](CONTRIBUTING.md) and the [tester guide](docs/testing/TESTERS.md).
- **Your own models?** The zip has an optional [model converter](converter/README.md) for `.glb` weapons and armour.
- **Talking or finding a group?** Join the [Discord server](https://discord.gg/Gqjgq5bZWg).
- **A security problem?** Follow [SECURITY.md](SECURITY.md), never a public issue.

## Credits

ZZF builds on [MHGU Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition) (Scrimas; ZZF's title screen comes from its GPL code), [MHGU Recomp](https://github.com/morerokk/MHGURecomp) (morerokk), [mhgu-mods](https://github.com/super-wzk/mhgu-mods) (super-wzk and contributors: the base ZZF is built on), [Magnet Spike + Tonfa](https://github.com/403JT/MHGURecomp-Magnet-Spike) (403JT), [Forge](https://github.com/Fexty12573/forge) (Fexty), [ReFrontier](https://github.com/Houmgaor/ReFrontier) (Houmgaor, mhvuze) and the [MHFrontier Blender Add-on](https://github.com/Houmgaor/MHFrontier-Blender-Addon) (Houmgaor), and the [MHGU Modding wiki](https://github.com/RTHKKona/MHGU-Modding/wiki) community. Details in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## License

GNU General Public License v3.0 or later: see [LICENSE](LICENSE). ZZF is a non-profit fan project, not affiliated with Capcom, Nintendo or the authors of Definitive Edition, MHGU Recomp and Magnet Spike + Tonfa. "Monster Hunter" is a trademark of Capcom. The repository holds no game code, assets, keys or saves; game data stays its owners'.
