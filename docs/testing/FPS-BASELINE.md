# FPS baseline

Before ZZF adds anything, we measured how fast the game runs without it. Every later version is measured the same way and compared with these numbers, so a slowdown caused by ZZF shows up at once.

## Method

[`tools/measure_fps.py`](../../tools/measure_fps.py) starts the game straight into a fixed scene with MHGU Recomp's own debug switches, waits, measures, and closes the game. No input is needed and nothing is saved.

1. The game starts in the scene (`MHGU_QUICKHUNT`). In scenes B and C, the hunter starts in area 1 with the quest's large monster placed 7 m in front (`MHGU_START_AREA`, `MHGU_SUMMON`), so the monster fights from the first second.
2. Recomp logs the frame rate every 2 s (`MHGU_FPS=1`).
3. The first 15 s after the scene is reached are skipped (loading, shader building). The next 60 s, 30 samples, are measured.
4. One row per run goes to `results.csv`: mean, lowest and highest 2-s sample, how many samples fell under 90 % of the cap, and whether the laptop was on its charger.

Rules for a fair comparison:

- The laptop is on its charger: the tool refuses to measure on battery unless `--allow-battery` is given.
- The same save, the same settings, the same game files and the same language (Spanish, `es`) for every install; only the mods change.
- Let the laptop cool for about a minute between runs. Heat alone moves the numbers by about ±4 FPS.
- A run that is far from its repeats is measured again and the outlier is not counted.

`MHGU_SUMMON` keeps the hunter's HP at 5000, so the HP bar is drawn far too long. That is a test artefact, not a bug. Recomp 0.18 has no other mode, so every install is measured with it.

## Scenes

| Scene | Where | What it loads |
|---|---|---|
| A | The village the save is in, standing still | Town, NPCs, no fight |
| B | Quest 206, Great Maccao, area 1 | One fast monster with small minions |
| C | Quest 610, Brachydios, area 1 | One heavy monster with many explosions and effects |

Each scene is measured with the frame rate cap at 30 and at 60.

## Reference results

Laptop: Intel Core i7-1165G7, Iris Xe graphics, 32 GB RAM, Windows 11, on its charger. Game 1.4.0.

| Install | What it has |
|---|---|
| No mods | MHGU Recomp 0.22.4 alone |
| Install 1 | MHGU Recomp 0.18.0 + Magnet Spike and Tonfa v0.5.2 |
| Install 2 | MHGU Recomp 0.22.4 + Definitive Edition 5.0.0 + Magnet Spike and Tonfa |

These runs were made with the bench's first script, which uses the same method; every kept log was read again with `measure_fps.py analyze` and gives the same numbers.

Mean FPS / lowest 2-s sample, over 60 s. Where a run was repeated, each run is listed. Scene A shows means only; its 60 FPS rows are the runs after a cool-down (back-to-back runs gave 51–53).

| Scene | Cap | No mods | Install 1 | Install 2 |
|---|---|---|---|---|
| A | 30 | 30.0, 29.2 (one 16.0 sample) | 29.9, 29.9 | 30.0 |
| A | 60 | 55.5 | 54.8 | 59.6, 57.9 |
| B | 30 | 30.0 / 30.0 | 29.2 / 19.0 | 30.0 / 30.0 |
| C | 30 | 29.4 / 19.8 | 30.0 / 30.0 | 30.0 / 29.9 |
| B | 60 | 49.8 / 40.5 | 48.6 / 41.7 | 48.6 / 43.0, 48.8 / 44.3 |
| C | 60 | 49.8 / 41.1 | 51.0 / 44.7 | 50.4 / 45.0 |

What this tells us:

- Definitive Edition and Magnet Spike cost nothing we can measure: all three installs are within the laptop's own noise.
- At 30 FPS the game holds its cap. A few single slow 2-s samples (16–20 FPS) happened once each, in different installs, and did not repeat.
- At 60 FPS this laptop does not reach the cap in a fight: about 49–51 FPS. ZZF's budget is to stay within this noise of the baseline, not to reach 60 on this hardware.

## ZZF 0.1.0

Install 2 with ZZF 0.1.0 added, same laptop, measured in the evening after a long play session. The runs used the `0.1.0-dev` build, which differs from 0.1.0 only in the version text it logs. These six runs were made back to back, with less cool-down than the method asks for.

| Scene | Cap | Install 2 + ZZF |
|---|---|---|
| A | 30 | 29.8 / 26.2 |
| B | 30 | 30.0 / 29.9 |
| C | 30 | 30.0 / 29.8 |
| A | 60 | 46.5 / 22.4 |
| B | 60 | 37.8 / 17.7 |
| C | 60 | 42.1 / 34.8 |

The 60 FPS runs came out lower than the baseline, so scene B at 60 was measured again, alternating with and without ZZF (its line removed from `load_order.txt`) and letting the laptop cool for 2 minutes between runs:

| Run | ZZF | Mean / lowest |
|---|---|---|
| 1 | no | 38.3 / 22.3 |
| 2 | yes | 41.0 / 29.8 |
| 3 | no | 39.9 / 18.1 |
| 4 | yes | 43.5 / 31.9 |

What this tells us:

- ZZF 0.1.0 costs nothing we can measure in scene B at 60 FPS, the only scene compared with and without it in the same session. The runs with ZZF even came out a little faster; that is noise, as the numbers also rose run after run. It fits what ZZF 0.1.0 does: one check when the game starts, then nothing.
- At 30 FPS the game holds its cap with ZZF.
- The whole laptop ran slower that evening, with or without ZZF. When results move like this, compare against runs made in the same session, not against an older table.

## Running it

Python 3.12 or newer, no extra packages.

```sh
python tools/measure_fps.py run \
  --exe "<install>/mhgurecomp.exe" --workdir "<install>" --data-dir "<game files>" \
  --install vanilla --cap 60 --scene B --out-dir "<results folder>"
```

- `--home <folder>` sets `MHGU_HOME`, to run an install with its own settings, caches and mods (for example a copy with no mods).
- `--bonus-dir`, `--lang` (default `es`, as in the baseline), `--settle` and `--window` match Recomp's switches and the method above.
- `--allow-battery` measures on battery anyway; the CSV says so, and such rows do not compare with the baseline.
- `--install` takes letters, digits, `-` and `_` only, because it becomes part of a file name.
- `analyze <log>` reads a kept log again without starting the game.

The tool clears every inherited `MHGU_*` variable before starting the game, so one run's settings never leak into the next. It exits with 1 when a run did not produce a valid measurement.
