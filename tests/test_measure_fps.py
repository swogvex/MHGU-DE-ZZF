from __future__ import annotations

import csv
import subprocess
import time
from datetime import datetime
from pathlib import Path
from typing import ClassVar

import measure_fps as m
import pytest

# Log lines as MHGU Recomp writes them: 0.22.4 prefixes a time, 0.18.0 does not.
NEW = [
    "[12:00:00.000] [quickhunt] pressing A to the town",
    "[12:00:01.000] [vk] 12.0 fps (frame 10)",
    "[12:00:30.000] [quickhunt] in town",
    *(f"[12:00:{32 + 2 * i:02}.000] [vk] {30.0 - i % 2:.1f} fps (frame {i})" for i in range(12)),
]
OLD = [
    "MHGU Recomp 0.18.0",
    "[vk] 25.0 fps (frame 50)",
    "[dummy] summoned the large monster 700 cm in front of the hunter, zone 1",
    "[vk] 60.0 fps (frame 120)",
    "[dummy] apart: monster in zone 2, hunter in zone 1",
    "[vk] 50.0 fps (frame 220)",
    "[vk] 40.0 fps (frame 300)",
]
WHEN = datetime(2026, 12, 16, 12, 0, 30)
RUN_ARGS = ["run", "--exe", "g.exe", "--workdir", "w", "--data-dir", "d", "--out-dir", "o"]


def test_samples_start_after_the_scene_and_skip_the_settle_period() -> None:
    samples = m.fps_samples(NEW, "[quickhunt] in town", settle_s=4, window_s=10)
    assert samples == [30.0, 29.0, 30.0, 29.0, 30.0]


def test_old_log_without_times_is_read_the_same_way() -> None:
    assert m.fps_samples(OLD, "[dummy] summoned", settle_s=0, window_s=6) == [60.0, 50.0, 40.0]


def test_odd_settle_rounds_up_to_whole_samples() -> None:
    assert m.fps_samples(OLD, "[dummy] summoned", settle_s=3, window_s=4) == [40.0]


def test_no_scene_mark_gives_no_samples() -> None:
    assert m.fps_samples(OLD, "[quickhunt] in town", 0, 60) == []


def test_apart_is_counted_only_after_the_scene() -> None:
    assert m.count_apart(OLD, "[dummy] summoned") == 1
    assert m.count_apart(OLD, "never there") == 0


def test_summary() -> None:
    s = m.summarize([60.0, 50.0, 40.0], cap=60)
    assert (s.samples, s.mean, s.minimum, s.maximum, s.slow) == (3, 50.0, 40.0, 60.0, 2)


def test_summary_refuses_no_samples() -> None:
    with pytest.raises(ValueError, match="no frame rate samples"):
        m.summarize([], cap=30)


def test_oversized_log_is_refused(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    log = tmp_path / "log.txt"
    log.write_text("x" * 20)
    monkeypatch.setattr(m, "MAX_LOG_BYTES", 10)
    with pytest.raises(ValueError, match="more than a game log"):
        m.read_log(log)


def test_record_appends_rows_with_one_header(tmp_path: Path) -> None:
    log = tmp_path / "run.log"
    log.write_text("\n".join(NEW), encoding="utf-8")
    info = m.RunInfo("vanilla", 30, "A", 0, 20, WHEN, "yes")
    assert m.record(log, info, tmp_path)
    assert m.record(log, info, tmp_path)
    header, first, second = list(csv.reader((tmp_path / "results.csv").open(encoding="utf-8")))
    assert header == list(m.CSV_HEADER)
    assert first == second
    assert first[5:10] == ["10", "29.5", "29.0", "30.0", "0"]


def test_record_refuses_a_short_log(tmp_path: Path) -> None:
    log = tmp_path / "run.log"
    log.write_text("\n".join(OLD), encoding="utf-8")
    assert not m.record(log, m.RunInfo("x", 60, "B", 0, 60, WHEN, "yes"), tmp_path)
    assert not (tmp_path / "results.csv").exists()


def test_game_env_drops_inherited_switches(monkeypatch: pytest.MonkeyPatch) -> None:
    monkeypatch.setenv("MHGU_HOME", "left over")
    monkeypatch.setenv("MHGU_SUMMON", "left over")
    args = m.parse_args([*RUN_ARGS, "--install", "i2", "--cap", "60", "--scene", "A"])
    env = m.game_env(args, m.SCENES["A"])
    assert "MHGU_HOME" not in env
    assert "MHGU_SUMMON" not in env
    assert env["MHGU_QUICKHUNT"] == "town"
    assert env["MHGU_FRAMERATE"] == "60"


def test_game_env_for_a_fight_scene() -> None:
    extra = ["--home", "h", "--bonus-dir", "b"]
    args = m.parse_args([*RUN_ARGS, "--install", "v", "--cap", "30", "--scene", "C", *extra])
    env = m.game_env(args, m.SCENES["C"])
    assert (env["MHGU_QUICKHUNT"], env["MHGU_START_AREA"], env["MHGU_SUMMON"]) == (
        "610",
        "1",
        "700",
    )
    assert (env["MHGU_HOME"], env["MHGU_BONUS_DIR"]) == ("h", "b")


def test_bad_window_is_refused() -> None:
    with pytest.raises(SystemExit):
        m.parse_args([*RUN_ARGS, "--install", "i", "--cap", "30", "--scene", "A", "--window", "5"])


def test_bad_install_name_is_refused() -> None:
    for name in ("../x", "a:b", "a/b", "=1+1", ""):
        with pytest.raises(SystemExit):
            m.parse_args(["analyze", "x.log", "--install", name, "--cap", "30", "--scene", "A"])


def test_huge_numbers_in_a_log_are_dropped() -> None:
    lines = ["[dummy] summoned", f"[vk] {'9' * 400} fps (frame 1)", "[vk] 30.0 fps (frame 2)"]
    assert m.fps_samples(lines, "[dummy] summoned", 0, 4) == [30.0]


class FakeGame:
    """Stands in for the game: writes a log to stderr, then runs until it is closed."""

    log = ""
    exits_at_once = False
    started = 0
    running: ClassVar[list[FakeGame]] = []

    def __init__(self, cmd: list[str], cwd: Path, env: dict[str, str], stderr: object) -> None:
        type(self).started += 1
        type(self).running.append(self)
        self.code: int | None = 0 if self.exits_at_once else None
        stderr.write(self.log.encode())  # type: ignore[attr-defined]
        stderr.flush()  # type: ignore[attr-defined]

    def poll(self) -> int | None:
        return self.code

    def terminate(self) -> None:
        self.code = 0

    def kill(self) -> None:
        self.code = 1

    def wait(self, timeout: float) -> int:
        return self.code or 0


@pytest.fixture
def game(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> type[FakeGame]:
    fake = type("Game", (FakeGame,), {"log": "\n".join(NEW) + "\n", "started": 0, "running": []})
    monkeypatch.setattr(subprocess, "Popen", fake)
    monkeypatch.setattr(m, "on_ac_power", lambda: "yes")
    monkeypatch.setattr(m, "game_running", lambda exe: False)
    monkeypatch.setattr(time, "sleep", lambda s: None)
    (tmp_path / "w").mkdir()
    return fake


def run_args(tmp_path: Path) -> list[str]:
    return [
        "run", "--exe", "g.exe", "--workdir", str(tmp_path / "w"), "--data-dir", "d",
        "--out-dir", str(tmp_path / "o"), "--install", "i2", "--cap", "30", "--scene", "A",
        "--settle", "0", "--window", "20",
    ]  # fmt: skip


def test_run_records_one_measurement(tmp_path: Path, game: type[FakeGame]) -> None:
    (tmp_path / "w" / "log.txt").write_text("an older run")
    assert m.main(run_args(tmp_path)) == 0
    assert (tmp_path / "w" / "log.txt.previous").read_text() == "an older run"
    kept = list((tmp_path / "o").glob("*-i2-30fps-A.log"))
    assert len(kept) == 1
    assert (tmp_path / "o" / "results.csv").exists()


def test_run_refuses_on_battery(
    tmp_path: Path, game: type[FakeGame], monkeypatch: pytest.MonkeyPatch
) -> None:
    monkeypatch.setattr(m, "on_ac_power", lambda: "no")
    assert m.main(run_args(tmp_path)) == 1
    assert game.started == 0
    assert m.main([*run_args(tmp_path), "--allow-battery"]) == 0


def test_run_refuses_when_the_game_is_open(
    tmp_path: Path, game: type[FakeGame], monkeypatch: pytest.MonkeyPatch
) -> None:
    monkeypatch.setattr(m, "game_running", lambda exe: True)
    assert m.main(run_args(tmp_path)) == 1
    assert game.started == 0


def test_run_stops_when_the_game_never_reaches_the_scene(
    tmp_path: Path, game: type[FakeGame], monkeypatch: pytest.MonkeyPatch
) -> None:
    game.log = "[quickhunt] pressing A\n"
    clock = iter(range(0, 10_000, 100))
    monkeypatch.setattr(time, "monotonic", lambda: next(clock))
    assert m.main(run_args(tmp_path)) == 1
    assert not (tmp_path / "o").exists()


def test_run_stops_when_the_game_exits_early(tmp_path: Path, game: type[FakeGame]) -> None:
    game.log = ""
    game.exits_at_once = True
    assert m.main(run_args(tmp_path)) == 1


def test_run_drops_a_measurement_when_the_game_closes(
    tmp_path: Path, game: type[FakeGame], monkeypatch: pytest.MonkeyPatch
) -> None:
    def crash(seconds: float) -> None:
        for g in game.running:
            g.code = 3

    monkeypatch.setattr(time, "sleep", crash)
    assert m.main(run_args(tmp_path)) == 1
    assert not (tmp_path / "o").exists()


def test_fps_lines_must_be_whole_and_plausible() -> None:
    lines = [
        "[dummy] summoned",
        "noise [vk] 30.0 fps (frame 1)",
        "[vk] 5000 fps (frame 2)",
        "[12:00:00.000] [vk] 29.5 fps (frame 3)",
        "[vk] 30.0 fps (frame 4)",
    ]
    assert m.fps_samples(lines, "[dummy] summoned", 0, 10) == [29.5, 30.0]


def test_csv_cells_cannot_become_formulas(tmp_path: Path) -> None:
    log = tmp_path / "=1+1.log"
    log.write_text("\n".join(NEW), encoding="utf-8")
    assert m.record(log, m.RunInfo("v", 30, "A", 0, 20, WHEN, "yes"), tmp_path)
    row = list(csv.reader((tmp_path / "results.csv").open(encoding="utf-8")))[1]
    assert row[11] == "'=1+1.log"
