<div align="center">

# Contributing to ZZF

**Thank you for helping.** ZZF is made by one person, so every report, test run and fix counts.

</div>

## Ways to help

| You can | Start here | Skills needed |
|---|---|---|
| Report a bug | [Bug report form](https://github.com/swogvex/MHGU-ZZF/issues/new?template=bug_report.yml) | Play the game, attach `log.txt` |
| Test a version | [Tester guide](docs/testing/TESTERS.md) | Follow a short script at 30 and 60 FPS |
| Suggest an idea | [Feature form](https://github.com/swogvex/MHGU-ZZF/issues/new?template=feature_request.yml) | Describe what you want and why |
| Translate | An issue first, then the text tables | Fluent English plus the language |
| Write code | This page | C17 and Python 3.12, other languages when a task needs them |

## Golden rules

> [!CAUTION]
> **No game data, ever.** No dumps, models, textures, sounds, text tables, saves, keys, executables or decompiled code from any Capcom game, Frontier included. The repository ships code, our own data tables and converters that run on each player's own files. CI refuses anything that looks like game data.

1. **Add, don't replace.** Never overwrite base-game content when adding is possible.
2. **Every ID of ZZF's own is reserved first** in [`allocations.toml`](allocations.toml), with its source, clear of the game. ZZF's own weapons start at 50000; the other weapons, styles, monsters and quests use mhgu-mods' numbers ([COMPATIBILITY.md](COMPATIBILITY.md)). `python tools/check_allocations.py` checks it (CI does too). A space still marked `research` takes no ZZF ID, and a released ID never moves.
3. **Saves are sacred.** Anything that changes the save format comes with a migration and a test.
4. **30 and 60 FPS.** Timers, combo windows and effects are time-based, never "N frames at 30".
5. **Respect licences.** Keep the notices of reused GPL code; code without a licence is reference only.

## Text and languages

- **Player documents** come in English and Spanish (`README.md` and `README.es.md`, and so on). A change to one changes the other in the same pull request.
- **In-game text** never sits in code. It sits in the tables of `content/`, next to what it names, as `{"default": English, "fre": …, "spa": …, "ger": …, "ita": …, "chT": …, "chS": …}`: every text has all the languages MHGU has, with the game's own names for moves, weapons and menus. English and Spanish are proofread; corrections to the others are welcome. The game picks the language, and shows English when a table has none for it. Description lines stay at 38 characters or fewer (the smithy box; 39 for a style, in the Change Style box); `tests/test_content.py` checks it.
- Tables hold only ZZF's own text, never text copied from a Capcom game.

## Set up

```bash
git clone https://github.com/swogvex/MHGU-ZZF.git
cd MHGU-ZZF
python -m venv .venv
.venv\Scripts\activate            # Windows (on Linux: source .venv/bin/activate)
python -m pip install -r requirements-dev.txt
```

To build the Forge plugin you also need [LLVM](https://llvm.org/) (Clang and LLD; tested with 23.1.7, on Windows
`winget install LLVM.LLVM`) and [cppcheck](https://cppcheck.sourceforge.io/) (2.22.0, `winget install Cppcheck.Cppcheck`):

```bash
python tools/build_plugin.py                  # writes build/plugin/zzf.nro
cppcheck --enable=warning,style,performance,portability --std=c11 --platform=unix32 --inline-suppr --error-exitcode=1 --suppress=missingIncludeSystem -DZZF_VERSION='"dev"' -I plugin/src plugin/src/zzf.c plugin/src/title.c
clang-tidy plugin/src/zzf.c plugin/src/title.c -- --target=armv7a-none-eabi -marm -mfloat-abi=softfp -std=c17 -ffreestanding -DZZF_VERSION='"dev"'
```

The release zip also ships ZZF's build of the MHGU SDK: mhgu-mods at a fixed commit with `sdk/zzf.patch` on top. It
needs Rust's nightly toolchain (tested: rustc of 2026-12-22) with `rust-src` and `cargo install cargo-mhgu-forge
--version 2.0.0`; on Windows with the GNU toolchain, put a copy of LLVM's `llvm-dlltool.exe` named `dlltool.exe` on
PATH. The first build takes about six minutes. CI does not build it:

```bash
python tools/build_sdk.py                     # writes build/sdk/mhgu-sdk.nro and frontier_maps.nro
```

To change the SDK, edit the clone in `build/sdk/mhgu-mods` and run `git add -N . && git diff > ../../../sdk/zzf.patch`
there before building again: the tool resets the clone.

To try it, run `python tools/build_plugin.py --package`, extract the zip, put your own `player-files` folder next to its
`INSTALL-ZZF.bat` and run it ([INSTALL.md](INSTALL.md)). The bench install must not have Definitive Edition.

A release ships the exact `zzf.nro`, `mhgu-sdk.nro`, `frontier_maps.nro` and `title.tex` that were tested in game (the picture needs the
pinned Pillow and numpy of `requirements-dev.txt`). `python tools/build_plugin.py --package` builds the plugin, the
picture and the converter, and writes
`build/plugin/MHGU-ZZF-<version>.zip` (installer, mod and converter), then prints its SHA-256 for
the release notes. The SDK must be built first. Check that the `zzf.nro`, `mhgu-sdk.nro`, `frontier_maps.nro` and `title.tex` hashes match the ones on the test bench. CI
builds the plugin with Ubuntu's LLVM 18 only to check it; that file differs byte for byte and is never released.

Before every commit, run the same checks as CI:

```bash
python tools/check_no_game_data.py
ruff check . && ruff format --check .
mypy
pytest -q
```

## The model converter

[`converter/`](converter/README.md) is an optional Rust program for people who want to add models. `build_plugin.py --package` builds it for the release zip; to work on it, run `cargo build --release` and `cargo test --release` in that folder (CI runs the tests).

## Monster icons

One picture serves the game and the guides. `python tools/make_icon.py <picture> assets/monsters/<monster>.png` cuts it, removes its black background and saves it at 256 x 256; add its game path to `ICONS` in `tools/build_plugin.py`. The picture must not come from a Capcom game, and `THIRD_PARTY_NOTICES.md` says who made it. In the README tables, keep `valign="top"` on every cell, so a long name does not push its icon up.

## README diagrams

The roadmap, how-it-works and way-up pictures in `assets/readme/` (light and dark, English and Spanish) are written by `python tools/readme_svgs.py`. Change the roadmap there, never by hand.

## Code style

| Area | Rules |
|---|---|
| In-game code | C17, `-Wall -Wextra -Werror`, SEI CERT C as reference; a Forge plugin that follows [MHGU Recomp's mod guidance](https://github.com/morerokk/MHGURecomp/blob/master/modmaker-guidance.md): offsets from `forge_mem_getMainTextAddr()`, check the code before hooking, small memory |
| Tools | Python 3.12+, fully typed, `ruff` and `mypy --strict` clean, tested with `pytest` |
| Other languages | Rust, HTML, Slint, ARM32 assembly or others only where a task needs them; each with its usual formatter and linter clean, warnings as errors, and tests. A new toolchain or library is a new dependency: ask first, pin its version, and its licence must fit GPL-3.0-or-later. In-game code still loads as a Forge plugin with a C interface |
| Data | TOML or JSON tables; every string in the text tables, never in code |
| Always | No dead code, no duplicated code, no `TODO` without an issue |

## Commits and pull requests

- One idea per commit. Plain English, imperative, about 60 characters: `Add the safe uninstall guide`, `Fix a crash when selling a Magnet Spike`.
- No milestone names, no `WIP`, no `misc fixes`, no tool or assistant signatures.
- One branch and one pull request per change. Fill in the [pull request template](.github/PULL_REQUEST_TEMPLATE.md), including the in-game test at 30 and 60 FPS.
- `main` always builds and passes CI.

## Project memory

The maintainer keeps working notes (decisions, unknowns, test logs) outside this repository. Everything a contributor needs is in the public documents.

## Licence

By contributing you agree that your work is released under [GPL-3.0-or-later](LICENSE), like the rest of ZZF.
