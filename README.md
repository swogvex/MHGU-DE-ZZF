<a id="top"></a>
<div align="center">

<img src="assets/branding/logo.png" width="760" alt="Monster Hunter Generations Ultimate ZZF Hunting Legacy title art">

### Monster Hunter Generations Ultimate ZZF (Zenith Zone Frontier) Hunting Legacy

**An unofficial, free expansion for [MHGU Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition) that brings Monster Hunter Frontier into Generations Ultimate.**<br>
Made by one person · Needs Definitive Edition to play · Not made by Capcom or by Definitive Edition's author

<p>
<img alt="Status: pre-alpha" src="https://img.shields.io/badge/status-pre--alpha-c13cff?style=for-the-badge">
<img alt="Version 0.0.0" src="https://img.shields.io/badge/version-0.0.0-f5b93a?style=for-the-badge">
<img alt="License GPL-3.0-or-later" src="https://img.shields.io/badge/license-GPL--3.0--or--later-3d8bff?style=for-the-badge">
</p>
<p>
<img alt="Game MHGU 1.4.0" src="https://img.shields.io/badge/MHGU-1.4.0-c0392b?style=flat-square">
<img alt="Requires Definitive Edition 5.0.0" src="https://img.shields.io/badge/requires-Definitive%20Edition%205.0.0-8e44ad?style=flat-square">
<img alt="Runs on MHGU Recomp for Windows" src="https://img.shields.io/badge/runs%20on-MHGU%20Recomp%20(Windows)-555?style=flat-square">
<img alt="Languages English and Spanish" src="https://img.shields.io/badge/languages-EN%20%C2%B7%20ES%20from%200.2.0-2e8b57?style=flat-square">
<a href="https://github.com/swogvex/MHGU-DE-ZZF/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/swogvex/MHGU-DE-ZZF/actions/workflows/ci.yml/badge.svg"></a>
</p>

[What it adds](#what-zzf-adds) · [Roadmap](#roadmap) · [How it works](#how-it-fits-together) · [Install](#install) · [Compatibility](#compatibility) · [FAQ](#faq) · [Contributing](#contributing)

<img src="assets/readme/divider.svg" width="100%" alt="">

</div>

> [!IMPORTANT]
> **Nothing to download yet.** ZZF is in its first steps: the test bench works, and version 0.0.x measures the game's frame rate before any change. Watch the repository to know when the first build comes out.

> [!WARNING]
> ZZF will need **[MHGU Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition)** installed. It is a separate project by another author. ZZF is an unofficial expansion made by one person, and Definitive Edition's author does not support it. Please report ZZF problems here, never to Definitive Edition.

## What ZZF adds

ZZF keeps Generations Ultimate and Definitive Edition intact and **adds** the content of Monster Hunter Frontier, the PC game whose servers closed in 2019. Nothing from the base game is replaced.

<p align="center"><img src="assets/readme/pillars.svg" width="100%" alt="Four pillars: new weapon types, Frontier monsters, maps and Mezeporta, two-track progression"></p>

| | Feature | Status |
|:-:|---|:-:|
| ⚔️ | **Tonfa and Magnet Spike**, crafted and upgraded with materials you earn, from Low Rank to G Rank | ![planned](https://img.shields.io/badge/0.1.0-planned-lightgrey?style=flat-square) |
| 🗣️ | **Spanish** for every new text, on top of English | ![planned](https://img.shields.io/badge/0.2.0-planned-lightgrey?style=flat-square) |
| 📈 | **A progression that makes sense**: Frontier opens after the village 3★ quests and grows with you | ![planned](https://img.shields.io/badge/0.3.0-planned-lightgrey?style=flat-square) |
| 🪓 | **Accel Axe** from Monster Hunter Explore, Guild style first | ![planned](https://img.shields.io/badge/0.4.0-planned-lightgrey?style=flat-square) |
| 🐉 | **Frontier monsters** that GU lacks, whole: model, moves, intro scene, quests, materials, gear and Hunter's Notes | ![planned](https://img.shields.io/badge/0.5.0+-planned-lightgrey?style=flat-square) |
| 🗺️ | **Frontier arenas and maps**, unlocked through the progression | ![planned](https://img.shields.io/badge/0.6.0-planned-lightgrey?style=flat-square) |
| 🏛️ | **Mezeporta**, Frontier's hub, with its smithy, quest counter, shops and NPCs | ![planned](https://img.shields.io/badge/0.7.0-planned-lightgrey?style=flat-square) |
| 🌐 | **Online hunts** with Frontier monsters, for groups that use the same versions | ![planned](https://img.shields.io/badge/tested%20from-0.5.0-lightgrey?style=flat-square) |

<div align="right"><a href="#top">back to top ↑</a></div>

## Roadmap

<p align="center"><img src="assets/readme/roadmap.svg" width="100%" alt="Roadmap from Phase 0 to 1.0.0; Phase 0 is done and 0.0.x is in progress"></p>

Each version is small and has one goal. It ships only after it passes the in-game test at **30 FPS and at 60 FPS**, the automatic checks and a review that tries to break it.

<details>
<summary><b>What each version must pass</b></summary>

| Version | Goal | Done when |
|---|---|---|
| 0.0.x | Frame-rate baseline | Three fixed scenes measured at 30 and 60 FPS, without mods and with each test install |
| 0.1.0 | Tonfa, Magnet Spike and Definitive Edition together | New character crafts both weapons, hunts, saves, loads and uninstalls without a broken save; only one Magnet Spike in the forge |
| 0.2.0 | Spanish | Every new text in English and Spanish; the language follows the game's |
| 0.3.0 | Progression and economy | Approved Low, High and G table; every material has a real source; tested in each rank |
| 0.4.0 | Accel Axe | Moveset table approved before coding; Guild style first |
| Gate | Ready for Frontier | Frontier files and tools ready; MHGU's monster limit researched |
| 0.5.0 | First Frontier monster | Quest, materials, a weapon, an armour set and a Hunter's Notes entry; online tested |
| 0.6.0 | First Frontier map | Collisions, zones, gathering, music and minimap |
| 0.7.0 | Mezeporta | Travel there like any village; the main NPCs work |
| 0.8.0+ | One monster per version | Each pack installs and uninstalls on its own |
| 1.0.0 | The whole loop | From Low Rank to Frontier, in English and Spanish, stable |

Later versions add the lighter "Zenith" tiers first and the full ones after, one small version at a time.

</details>

## How it fits together

ZZF is a separate mod. It loads after Definitive Edition and never edits its files. The Frontier data is generated on each player's own PC, so the repository holds code only.

```mermaid
flowchart LR
  subgraph PC["Your PC · MHGU Recomp"]
    direction LR
    DE["Definitive Edition<br/>loads 1st"] --> MS["Magnet Spike + Tonfa<br/>by 403JT · loads 2nd"] --> ZZF["ZZF<br/>Forge plugin · loads 3rd"]
    GAME[("Your MHGU 1.4.0")]
    SAVE[("Saves<br/>system + mhgu_de + zzf")]
  end
  subgraph LOCAL["Generated on your PC"]
    direction LR
    FR["Your Frontier files"] --> RF["ReFrontier"] --> BL["Blender add-on"] --> CV["ZZF converters"]
  end
  CV -- "local data" --> ZZF
  REPO["This repository<br/>code only, no game data"] -. "git" .-> CV
  classDef zzf fill:#2a1238,stroke:#c13cff,color:#fff
  classDef ext fill:#1a1a1a,stroke:#888,color:#eee
  classDef data fill:#2a1f0a,stroke:#f5b93a,color:#fff
  class ZZF,CV,REPO zzf
  class DE,MS,RF,BL ext
  class GAME,SAVE,FR data
```

### Two tracks, one game

```mermaid
flowchart TB
  L["Low Rank"] --> H["High Rank"] --> G["G Rank"]
  L -. "village 3★ done" .-> FL["Frontier · first hunts"]
  FL --> FH["Frontier · elite monsters"] --> FG["Frontier · G and Zenith"]
  H -. "unlocks" .-> FH
  G -. "unlocks" .-> FG
  classDef base fill:#1a1a1a,stroke:#888,color:#eee
  classDef fr fill:#2a1238,stroke:#c13cff,color:#fff
  class L,H,G base
  class FL,FH,FG fr
```

<details>
<summary><b>Mezeporta: who you will meet</b></summary>

| NPC | What they do | Planned |
|---|---|:-:|
| Guild receptionists | Frontier quests | 0.7.0 |
| Guildmaster | Key quests and weapon licences | 0.7.0 |
| Smithy | Forge and upgrade Frontier gear | 0.7.0 |
| General store | Items and materials | 0.7.0 |
| Grocery and food | Meals before a hunt | 0.7.0 |
| Combiner | Combines items in bulk | 0.7.0 |
| Guide | Rewards for milestones | 0.7.0 |
| Hunter Navi | A checklist of what to do next | 0.7.0 |
| Minigames, hair stylist, furniture | Life in the square | after 1.0 |

</details>

<div align="right"><a href="#top">back to top ↑</a></div>

## Install

There is no ZZF build yet. When there is, installing will look like this:

1. Install **MHGU Recomp** with your own dump of MHGU 1.4.0 ([guide](INSTALL.md#1-mhgu-recomp)).
2. Install **Definitive Edition** in `mods\` ([its README](https://github.com/Scrimas/MHGU-Definitive-Edition#install)).
3. Install **Magnet Spike + Tonfa** by 403JT ([its install guide](https://github.com/403JT/MHGURecomp-Magnet-Spike/blob/main/INSTALL.md)).
4. Install **ZZF** after them and start the game once. The log must show ZZF as ready.

> [!CAUTION]
> Back up your save first. To remove ZZF later, follow [UNINSTALL.md](UNINSTALL.md): removing the folder while wearing ZZF gear makes the game crash.

Full steps: [INSTALL.md](INSTALL.md) · [UNINSTALL.md](UNINSTALL.md) · [CHANGELOG.md](CHANGELOG.md)

## Compatibility

| Piece | Version tested | Notes |
|---|---|---|
| MHGU | 1.4.0 (build `FB08F1D20FD1204F…`) | Your own dump only |
| MHGU Recomp | 0.22.4 | ZZF follows the latest stable after testing it |
| Definitive Edition | 5.0.0 | Required. A new DE version gets a matching ZZF update before ZZF turns on with it |
| Magnet Spike + Tonfa | v0.5.2 | Required for the two weapons |
| Emulators, Switch | — | Not tested before 1.0 |

More in [COMPATIBILITY.md](COMPATIBILITY.md).

## FAQ

<details>
<summary><b>Do I need Monster Hunter Frontier?</b></summary>

For the Frontier monsters, maps and Mezeporta, yes: ZZF never ships Frontier files. Its converters build the data from the copy on your PC. The weapons and the progression do not need it.
</details>

<details>
<summary><b>Will my save break?</b></summary>

ZZF keeps everything it adds in its own save file and leaves vanilla stand-ins in `system`, as Definitive Edition does. Back up your save anyway, and uninstall with [UNINSTALL.md](UNINSTALL.md).
</details>

<details>
<summary><b>Can I play online?</b></summary>

Yes, once a version says so. Everyone in the group needs the same versions of Recomp, Definitive Edition and ZZF.
</details>

<details>
<summary><b>Will it run at 60 FPS?</b></summary>

MHGU Recomp runs the game from 30 to 240 FPS. Every ZZF feature is tested at 30 and at 60 FPS before release.
</details>

<details>
<summary><b>Does it work on an emulator or a Switch?</b></summary>

Not before 1.0. The code follows Forge's rules so that it can work there later.
</details>

<details>
<summary><b>Is it free?</b></summary>

Yes. No payments, no donations, no paywalls.
</details>

## Contributing

ZZF is a one-person project that welcomes help: bug reports, test runs, translations and code. Start with [CONTRIBUTING.md](CONTRIBUTING.md) and [the tester guide](docs/testing/TESTERS.md). Please read the [Code of Conduct](CODE_OF_CONDUCT.md).

| | |
|---|---|
| 🐛 Found a bug | [Open a bug report](https://github.com/swogvex/MHGU-DE-ZZF/issues/new?template=bug_report.yml) |
| 💡 Have an idea | [Suggest a feature](https://github.com/swogvex/MHGU-DE-ZZF/issues/new?template=feature_request.yml) |
| 🔒 Security problem | [SECURITY.md](SECURITY.md) |
| ♿ Accessibility | [ACCESSIBILITY.md](ACCESSIBILITY.md) |
| 🙋 Need help | [SUPPORT.md](SUPPORT.md) |

## Built with

<p>
<img alt="C17" src="https://img.shields.io/badge/C17-in--game%20code-00599C?style=flat-square&logo=c&logoColor=white">
<img alt="Python 3.12+" src="https://img.shields.io/badge/Python-3.12%2B-3776AB?style=flat-square&logo=python&logoColor=white">
<img alt="Forge plugins" src="https://img.shields.io/badge/Forge-plugins-6a1b9a?style=flat-square">
<img alt="TOML and JSON data" src="https://img.shields.io/badge/data-TOML%20%C2%B7%20JSON-9c4221?style=flat-square">
<img alt="GitHub Actions" src="https://img.shields.io/badge/CI-GitHub%20Actions-2088FF?style=flat-square&logo=githubactions&logoColor=white">
</p>

## Acknowledgements

ZZF stands on the work of these projects. Licences and details: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

| Project | Author | What it gives ZZF |
|---|---|---|
| [MHGU Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition) | Scrimas and contributors | The base ZZF builds on |
| [MHGU Recomp](https://github.com/morerokk/MHGURecomp) | morerokk and contributors | The native PC port ZZF runs on |
| [Magnet Spike + Tonfa](https://github.com/403JT/MHGURecomp-Magnet-Spike) | 403JT and contributors | The two Frontier weapons |
| [Forge](https://github.com/Fexty12573/forge) | Fexty | The plugin loader |
| [ReFrontier](https://github.com/Houmgaor/ReFrontier) | Houmgaor, mhvuze | Reading Frontier files |
| [MHFrontier Blender Add-on](https://github.com/Houmgaor/MHFrontier-Blender-Addon) | Houmgaor | Frontier models and motions |
| [MHGU Modding wiki](https://github.com/RTHKKona/MHGU-Modding/wiki) | RTHKKona and the community | MHGU file and ID references |

## Legal

ZZF is an unofficial, non-profit fan project. It is not affiliated with or endorsed by Capcom, by Nintendo or by the authors of Definitive Edition or MHGU Recomp. "Monster Hunter" and the game names are trademarks of Capcom. The repository contains no game code, assets, keys or saves: you need your own copy of the game.

## License

ZZF is free software under the [GNU General Public License v3.0 or later](LICENSE). It has to be: it builds on GPL code. Game data and assets stay their owners'.

<div align="center">

<img src="assets/readme/divider.svg" width="100%" alt="">

Made by **[swogvex](https://github.com/swogvex)**, one hunt at a time · <a href="#top">back to top ↑</a>

</div>
