<p align="center"><img src="assets/branding/logo.png" width="560" alt="Monster Hunter Generations Ultimate ZZF Hunting Legacy"></p>
<p align="center"><b>Monster Hunter Frontier, brought into Generations Ultimate</b></p>
<p align="center"><img src="https://img.shields.io/badge/status-pre--alpha-orange" alt="Status: pre-alpha"> <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0--or--later-blue" alt="License: GPL-3.0-or-later"></a> <img src="https://img.shields.io/badge/MHGU-1.4.0-c0392b" alt="MHGU 1.4.0"> <a href="https://github.com/Scrimas/MHGU-Definitive-Edition"><img src="https://img.shields.io/badge/requires-Definitive%20Edition%205.0.0-8e44ad" alt="Requires Definitive Edition 5.0.0"></a> <img src="https://img.shields.io/badge/runs%20on-MHGU%20PC%20Recomp-555" alt="Runs on MHGU PC Recomp"> <a href="https://github.com/swogvex/MHGU-DE-ZZF/actions/workflows/ci.yml?query=branch%3Amain"><img src="https://github.com/swogvex/MHGU-DE-ZZF/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI"></a></p>
<p align="center"><a href="#roadmap">Roadmap</a> · <a href="#how-it-works">How it works</a> · <a href="#monsters">Monsters</a> · <a href="#install">Install</a> · <a href="COMPATIBILITY.md">Compatibility</a> · <a href="#contributing">Contributing</a></p>

ZZF (Zenith Zone Frontier) is an unofficial, free expansion for [MHGU Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition) that adds the content of Monster Hunter Frontier: its weapon types, its monsters (whole, with their moves, quests, gear and Hunter's Notes), its maps and Mezeporta. It adds, never replaces: the base game and Definitive Edition stay intact.

> [!NOTE]
> **Nothing to download yet.** Version 0.0.x measures the game's frame rate before any change. Watch the repository to hear about the first build.

> [!IMPORTANT]
> ZZF is made by one person and is not supported by Definitive Edition's author. Report ZZF problems here, never to Definitive Edition.

## Roadmap

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/roadmap-dark.svg">
  <img src="assets/readme/roadmap-light.svg" width="100%" alt="Roadmap: Phase 0, the 0.0.x FPS baseline and 0.1.0 Tonfa and Magnet Spike done, next 0.2.0 Spanish, 0.3.0 progression, 0.4.0 Accel Axe, a Frontier tools gate, 0.5.0 first monster, 0.6.0 first map, 0.7.0 Mezeporta, 0.8.0 and later monster packs, 1.0.0 full loop">
</picture>

Each version is small and ships only after it passes the in-game test at **30 and 60 FPS**, the automatic checks and a review that tries to break it.

## How it works

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/how-it-works-dark.svg">
  <img src="assets/readme/how-it-works-light.svg" width="100%" alt="ZZF loads third, after Definitive Edition and Magnet Spike and Tonfa, on top of your own MHGU 1.4.0; Frontier files on your PC are converted into local data for ZZF; each mod keeps its own save file">
</picture>

Frontier runs as a second track next to the base game: it opens after the village 3★ quests and grows as you climb.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/two-tracks-dark.svg">
  <img src="assets/readme/two-tracks-light.svg" width="100%" alt="Base game: Low, High and G Rank. Frontier: first hunts after village 3-star, elite monsters unlocked by High Rank, G and Zenith unlocked by G Rank">
</picture>

## Monsters

None yet: the first Frontier monster arrives in 0.5.0. Each one appears here when its version ships.

<!-- Add one cell per released monster, five per row. Icons are fan art used with the artist's permission and
credited in THIRD_PARTY_NOTICES.md, never icons taken from a Capcom game:
<table>
<tr>
<td align="center"><img src="assets/monsters/Name.png" width="72" alt=""><br>Name</td>
</tr>
</table>
-->

## Install

ZZF 0.1.0 adds no content yet: it checks that it runs beside a tested Definitive Edition and says so in `log.txt`. The Frontier content comes in later versions.

1. Install **MHGU Recomp** with your own dump of MHGU 1.4.0.
2. Install **[Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition#install)**, then **[Magnet Spike + Tonfa](https://github.com/403JT/MHGURecomp-Magnet-Spike/blob/main/INSTALL.md)** by 403JT.
3. Install **ZZF** after them.

Full steps in [INSTALL.md](INSTALL.md).

> [!WARNING]
> - **Back up your save first.** Remove ZZF only with [UNINSTALL.md](UNINSTALL.md): deleting the folder while you wear, store or keep ZZF gear in an equipment set makes the game crash or the hunter fail to load.
> - **Online:** everyone in the group needs the same versions of Recomp, Definitive Edition, Magnet Spike and ZZF.

## Contributing

- **Found a bug or have an idea?** Open an [issue](../../issues/new/choose).
- **Want to test or write code?** Start with [CONTRIBUTING.md](CONTRIBUTING.md) and the [tester guide](docs/testing/TESTERS.md).
- **Security problem?** Follow [SECURITY.md](SECURITY.md), never a public issue.

## Credits

ZZF builds on [MHGU Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition) (Scrimas), [MHGU Recomp](https://github.com/morerokk/MHGURecomp) (morerokk), [Magnet Spike + Tonfa](https://github.com/403JT/MHGURecomp-Magnet-Spike) (403JT), [Forge](https://github.com/Fexty12573/forge) (Fexty), [ReFrontier](https://github.com/Houmgaor/ReFrontier) (Houmgaor, mhvuze) and the [MHFrontier Blender Add-on](https://github.com/Houmgaor/MHFrontier-Blender-Addon) (Houmgaor), and the [MHGU Modding wiki](https://github.com/RTHKKona/MHGU-Modding/wiki) community. Details in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## License

GNU General Public License v3.0 or later: see [LICENSE](LICENSE). ZZF is a non-profit fan project, not affiliated with Capcom, Nintendo or the authors of Definitive Edition and MHGU Recomp. "Monster Hunter" is a trademark of Capcom. The repository holds no game code, assets, keys or saves; game data stays its owners'.
