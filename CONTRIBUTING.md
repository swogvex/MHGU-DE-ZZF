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

1. **Add, don't replace.** Never overwrite base-game or Definitive Edition content when adding is possible.
2. **Every ID is reserved first** in [`allocations.toml`](allocations.toml), with its source, clear of the game, Definitive Edition and Magnet Spike. `python tools/check_allocations.py --de <DE's allocations.toml>` checks it (CI does too). A space still marked `research` takes no ZZF ID, and a released ID never moves.
3. **Saves are sacred.** Anything that changes the save format comes with a migration and a test.
4. **30 and 60 FPS.** Timers, combo windows and effects are time-based, never "N frames at 30".
5. **Respect licences.** Keep the notices of reused GPL code; code without a licence is reference only.

## Text and languages

- **Player documents** come in English and Spanish (`README.md` and `README.es.md`, and so on). A change to one changes the other in the same pull request.
- **In-game text** never sits in code. It goes in one table per language, `lang/<code>.toml`, keyed by stable IDs, with each translation marked by a short hash of the English it translates, so a changed English string shows which translations are stale. English and Spanish are complete for every version; other languages are welcome. The game picks the language: ZZF shows the text of the language the game loaded, and English when it has none.
- Tables hold only ZZF's own text, never text copied from a Capcom game.
- Translations of another mod's text (today: Magnet Spike + Tonfa's Tonfa names and descriptions, and its generic weapon description) take their English from that mod's source, checked with `python tools/make_lang.py --english PATH`; a name with no entry keeps the original. ZZF's own English lives in `lang/en.toml`; its Spanish in `lang/es.toml` carries the hash of that English, and CI fails when one changes without the other. Description lines stay at 38 characters or fewer (the smithy box).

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
cppcheck --enable=warning,style,performance,portability --std=c11 --platform=unix32 --inline-suppr --error-exitcode=1 --suppress=missingIncludeSystem -DZZF_VERSION='"dev"' -I plugin/src plugin/src/zzf.c
clang-tidy plugin/src/zzf.c -- --target=armv7a-none-eabi -marm -mfloat-abi=softfp -std=c17 -ffreestanding -DZZF_VERSION='"dev"'
```

Copy `zzf.nro` to `mods/MHGU-ZZF/romfs/nativeNX/plugins/` (and the title picture of `python tools/make_title.py`,
`build/title/title.tex`, to `mods/MHGU-ZZF/romfs/nativeNX/mhgu_de/`) and add `MHGU-ZZF` as the last line of
`mods/load_order.txt`. When a new Definitive Edition release is tested, regenerate the version table with every supported release's patch
(one left out stops being recognised):

```bash
python tools/make_de_table.py plugin/src/de_versions.h <each supported version>=<its exefs .ips> ...
```

A release ships the exact `zzf.nro` and `title.tex` that were tested in game (the picture needs the pinned Pillow and
numpy of `requirements-dev.txt`). `python tools/build_plugin.py --package` builds both and
writes `build/plugin/MHGU-ZZF-<version>.zip` (the `MHGU-ZZF` folder of [INSTALL.md](INSTALL.md)), then prints
its SHA-256 for the release notes. Check that the `zzf.nro` and `title.tex` hashes match the ones on the test bench. CI builds the plugin
with Ubuntu's LLVM 18 only to check it; that file differs byte for byte and is never released.

Before every commit, run the same checks as CI:

```bash
python tools/check_no_game_data.py
ruff check . && ruff format --check .
mypy
pytest -q
```

## README diagrams

The roadmap, how-it-works and two-tracks pictures in `assets/readme/` (light and dark, English and Spanish) are written by `python tools/readme_svgs.py`. Change the roadmap there, never by hand.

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
