## What this changes

<!-- One idea per pull request. Say what changes for players, in plain words. -->

## Checks

- [ ] `python tools/check_no_game_data.py` passes (no game data, keys or saves)
- [ ] `ruff check .`, `ruff format --check .`, `mypy` and `pytest -q` pass
- [ ] No dead or duplicated code, no `TODO` without an issue
- [ ] New IDs are reserved in the allocation file, clear of Definitive Edition and Magnet Spike
- [ ] Saves: no format change, or a migration with a test
- [ ] Texts are in the text tables, in English (and Spanish from 0.2.0)

## In-game test

| | 30 FPS | 60 FPS |
|---|:-:|:-:|
| Feature works | ☐ | ☐ |
| No new errors in `log.txt` | ☐ | ☐ |
| Save, load and uninstall safe | ☐ | ☐ |
