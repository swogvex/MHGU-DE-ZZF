<p align="center"><img src="assets/branding/logo.png" width="560" alt="Monster Hunter Generations Ultimate ZZF Hunting Legacy"></p>
<p align="center"><b>Monster Hunter Frontier, brought into Generations Ultimate</b></p>
<p align="center"><img src="https://img.shields.io/badge/status-pre--alpha-orange" alt="Status: pre-alpha"> <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0--or--later-blue" alt="License: GPL-3.0-or-later"></a> <img src="https://img.shields.io/badge/MHGU-1.4.0-c0392b" alt="MHGU 1.4.0"> <img src="https://img.shields.io/badge/runs%20on-MHGU%20PC%20Recomp-555" alt="Runs on MHGU PC Recomp"> <a href="https://github.com/swogvex/MHGU-ZZF/actions/workflows/ci.yml?query=branch%3Amain"><img src="https://github.com/swogvex/MHGU-ZZF/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI"></a> <a href="https://discord.gg/Gqjgq5bZWg"><img src="https://img.shields.io/badge/Discord-join-5865F2" alt="Join the Discord server"></a></p>
<p align="center"><b>English</b> · <a href="README.es.md">Español</a></p>
<p align="center"><a href="#roadmap">Roadmap</a> · <a href="#how-it-works">How it works</a> · <a href="#monsters">Monsters</a> · <a href="#install">Install</a> · <a href="COMPATIBILITY.md">Compatibility</a> · <a href="#contributing">Contributing</a></p>

MHGU ZZF (Zenith Zone Frontier) is an unofficial, free expansion for Monster Hunter Generations Ultimate on [MHGU Recomp](https://github.com/morerokk/MHGURecomp) that adds the content of Monster Hunter Frontier: its weapon types (Magnet Spike and Tonfa built in), its monsters (whole, with their moves, effects, music, quests, gear and Hunter's Notes), its maps and Mezeporta. It adds, never replaces: the base game stays intact.

> [!IMPORTANT]
> ZZF is made by one person. Report ZZF problems here, never to Definitive Edition, MHGU Recomp or 403JT.

## Roadmap

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/roadmap-dark.svg">
  <img src="assets/readme/roadmap-light.svg" width="100%" alt="Roadmap: Phase 0, 0.0.x FPS baseline, 0.1.0 Tonfa and Magnet Spike, 0.2.0 Spanish, 0.3.0 progression, 0.4.0 stand-alone core and 0.5.0 Voljang and Accel Axe done; 0.6.0 map and new quests in progress; then 0.7.0 Mezeporta, 0.8.0 and later monster packs, 1.0.0 full loop">
</picture>

Each version ships only after it passes the in-game test at **30 and 60 FPS**, the automatic checks and a review that tries to break it. 0.5.0 brings 0.2.0 to 0.4.0 with it.

## How it works

ZZF stands alone on [mhgu-mods](https://github.com/super-wzk/mhgu-mods): it does not need Definitive Edition and does not run beside it.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/how-it-works-dark.svg">
  <img src="assets/readme/how-it-works-light.svg" width="100%" alt="Your MHGU 1.4.0 runs on MHGU Recomp with mhgu-mods and ZZF; the installer checks the player files you add and puts everything in one mod; UPDATE-ZZF.bat brings later versions; what ZZF adds is saved in a file of its own">
</picture>

Frontier runs as a second track next to the base game: it opens after the village 2★ quests and grows as you climb, up to Supremacy and Zenith after G★4.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/two-tracks-dark.svg">
  <img src="assets/readme/two-tracks-light.svg" width="100%" alt="Two tracks: the base game goes Low, High and G Rank; Frontier Low opens after village 2-star, Frontier High with High Rank, Frontier G with G Rank 1-star, then Supremacy and Zenith">
</picture>

## Monsters

| Monster | From | Quests | Gear |
|---|:-:|---|---|
| **Voljang** | 0.5.0 | "Fists of Fire" (Hub 7★), "The Lion That Swallowed the Sun" (Hub G★4) | Six weapons and two armour sets, for both bodies |

Every monster arrives whole: quests, materials, rewards, Hunter's Notes, gear and texts in every language MHGU has.

## New ways to hunt

- **Three weapon types:** Magnet Spike, Tonfa and Accel Axe, each with its own weapons to forge and upgrade up to G Rank.
- **Six Extreme styles:** Great Sword, Dual Blades, Long Sword, Switch Axe, Sword & Shield and Gunlance.

## Install

1. Install **MHGU Recomp** with your own copy of MHGU 1.4.0.
2. Get the **player files**, the ones ZZF cannot include.
3. Extract ZZF's zip, open **`INSTALL-ZZF.bat`** and play.

Full steps in [INSTALL.md](INSTALL.md). Later versions: open `UPDATE-ZZF.bat`; your save stays as it is.

> [!WARNING]
> - **Back up your save first.** Remove ZZF only with [UNINSTALL.md](UNINSTALL.md): deleting the folder while you wear, store or keep ZZF gear in an equipment set makes the game crash or the hunter fail to load.
> - **Online:** everyone in the group needs the same versions of Recomp and ZZF.

## Add your own models

The zip also has an optional [model converter](converter/README.md): anyone who wants to add models can turn `.glb` weapons and armour into files the game reads. You do not need it to play.

## Contributing

- **Found a bug or have an idea?** Open an [issue](../../issues/new/choose).
- **Want to test or write code?** Start with [CONTRIBUTING.md](CONTRIBUTING.md) and the [tester guide](docs/testing/TESTERS.md).
- **Want to talk or find a group?** Join the [Discord server](https://discord.gg/Gqjgq5bZWg).
- **Security problem?** Follow [SECURITY.md](SECURITY.md), never a public issue.

## Credits

ZZF builds on [MHGU Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition) (Scrimas; ZZF's title screen comes from its GPL code), [MHGU Recomp](https://github.com/morerokk/MHGURecomp) (morerokk), [mhgu-mods](https://github.com/super-wzk/mhgu-mods) (super-wzk and contributors: the base ZZF is built on), [Magnet Spike + Tonfa](https://github.com/403JT/MHGURecomp-Magnet-Spike) (403JT), [Forge](https://github.com/Fexty12573/forge) (Fexty), [ReFrontier](https://github.com/Houmgaor/ReFrontier) (Houmgaor, mhvuze) and the [MHFrontier Blender Add-on](https://github.com/Houmgaor/MHFrontier-Blender-Addon) (Houmgaor), and the [MHGU Modding wiki](https://github.com/RTHKKona/MHGU-Modding/wiki) community. Details in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## License

GNU General Public License v3.0 or later: see [LICENSE](LICENSE). ZZF is a non-profit fan project, not affiliated with Capcom, Nintendo or the authors of Definitive Edition, MHGU Recomp and Magnet Spike + Tonfa. "Monster Hunter" is a trademark of Capcom. The repository holds no game code, assets, keys or saves; game data stays its owners'.
