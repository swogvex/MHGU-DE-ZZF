"""Measure MHGU Recomp's frame rate in a fixed scene, the same way every time.

The game is started straight into a scene with MHGU Recomp's own debug switches, left alone for a
settle period, measured for a window, then closed. Recomp writes the frame rate to its log every
2 s (``MHGU_FPS=1``); this tool reads those samples and appends one row per run to a CSV file.
Nothing in the game's settings or saves is changed: Recomp's quick start does not save.

Scenes:

* ``A``: the town the save is in (``MHGU_QUICKHUNT=town``).
* ``B``: quest 206, Vaulting Outlaw (Great Maccao), area 1, the monster in front of the hunter.
* ``C``: quest 610, Brachydios Mio!, area 1, the monster in front of the hunter.

In B and C, Recomp's ``MHGU_SUMMON`` keeps the hunter's HP at 5000, so the HP bar is drawn very
long: a test artefact only (``runtime/hle/dummy.c``; Recomp 0.18 has no other mode, so every
install is measured the same way).

Every switch used here was checked in MHGU Recomp's source at tags 0.18.0 and 0.22.4:
``MHGU_QUICKHUNT`` and ``MHGU_START_AREA`` (``runtime/hle/quickhunt.c``), ``MHGU_SUMMON``
(``runtime/hle/dummy.c``), ``MHGU_FPS`` (``runtime/nvn/vulkan/device.c``), ``MHGU_FRAMERATE``
(``runtime/config_store.c``), ``MHGU_HOME`` and the log (``runtime/platform/windows.c``,
``runtime/main.c``), ``MHGU_DATA_DIR``, ``MHGU_BONUS_DIR`` and ``MHGU_LANG``.

Usage::

    python tools/measure_fps.py run --exe PATH --workdir PATH --data-dir PATH
        --install NAME --cap 60 --scene B --out-dir PATH
        [--home PATH] [--bonus-dir PATH] [--lang es] [--settle 15] [--window 60]
    python tools/measure_fps.py analyze LOG --install NAME --cap 60 --scene B --out-dir PATH

Exit code 0 means a valid measurement was recorded, 1 means it was not.
"""

from __future__ import annotations

import argparse
import csv
import os
import re
import shutil
import subprocess
import sys
import time
from collections.abc import Sequence
from dataclasses import dataclass
from datetime import datetime
from pathlib import Path

# Recomp logs "[vk] <fps> fps (frame <n>)" every 2 s with MHGU_FPS set
# (0.22.4 prefixes a time, 0.18.0 does not).
FPS_LINE = re.compile(r"(?:\[[\d:.]+\] )?\[vk\] (\d{1,4}(?:\.\d+)?) fps \(frame \d+\)")
# No real frame rate is above this: a bigger number is not a game sample.
MAX_FPS = 1000.0
SAMPLE_PERIOD_S = 2
# Logged when the summoned monster and the hunter are in different areas (dummy.c).
APART_MARK = "[dummy] apart"
# A log is text written by the game; anything bigger than this is not one of its logs.
MAX_LOG_BYTES = 16 * 1024 * 1024
# A sample under this share of the cap counts as a slow 2-s stretch.
SLOW_SHARE = 0.9
# How long the game may take to reach the scene, and how often the log is checked meanwhile.
REACH_TIMEOUT_S = 240
POLL_S = 2
CLOSE_TIMEOUT_S = 30
# Accepted ranges for the settle period and the measuring window, in seconds.
SETTLE_RANGE_S = (0, 600)
WINDOW_RANGE_S = (10, 600)
# Distance in cm at which Recomp places the monster in front of the hunter (dummy.c).
SUMMON_CM = "700"
START_AREA = "1"
# The language the baseline was measured in; a different one may load other text and fonts.
DEFAULT_LANG = "es"
# The install name goes into file names and CSV cells, so it stays plain.
INSTALL_NAME = re.compile(r"[A-Za-z0-9_-]{1,32}")
# The last sample of the window may be cut off when the game is closed.
SAMPLES_MAY_MISS = 1

CSV_HEADER = (
    "date", "install", "cap_fps", "scene", "window_s", "samples", "mean_fps", "min_fps",
    "max_fps", "slow_samples", "on_ac_power", "log", "monster_apart",
)  # fmt: skip


@dataclass(frozen=True)
class Scene:
    quest: str  # MHGU_QUICKHUNT value
    ready_mark: str  # log text that says the scene is reached
    summon: bool


SCENES = {
    "A": Scene(quest="town", ready_mark="[quickhunt] in town", summon=False),
    "B": Scene(quest="206", ready_mark="[dummy] summoned", summon=True),
    "C": Scene(quest="610", ready_mark="[dummy] summoned", summon=True),
}


@dataclass(frozen=True)
class Summary:
    samples: int
    mean: float
    minimum: float
    maximum: float
    slow: int


@dataclass(frozen=True)
class RunInfo:
    install: str
    cap: int
    scene: str
    settle_s: int
    window_s: int
    when: datetime
    power: str


def read_log(path: Path) -> list[str]:
    """Return the log's lines, refusing files too big to be a Recomp log."""
    size = path.stat().st_size
    if size > MAX_LOG_BYTES:
        raise ValueError(f"{path} is {size} bytes, more than a game log can be")
    return path.read_bytes().decode("utf-8", errors="replace").splitlines()


def after_mark(lines: Sequence[str], ready_mark: str) -> Sequence[str] | None:
    """The lines after the first one holding ``ready_mark``, or None when it is not there."""
    start = next((i for i, line in enumerate(lines) if ready_mark in line), None)
    return None if start is None else lines[start + 1 :]


def fps_samples(lines: Sequence[str], ready_mark: str, settle_s: int, window_s: int) -> list[float]:
    """The window's samples: after ``ready_mark``, skip the settle period, take the window."""
    rest = after_mark(lines, ready_mark)
    if rest is None:
        return []
    values = [float(m.group(1)) for line in rest if (m := FPS_LINE.fullmatch(line.strip()))]
    values = [v for v in values if 0 < v <= MAX_FPS]
    skip = -(-settle_s // SAMPLE_PERIOD_S)  # ceiling division
    return values[skip : skip + window_s // SAMPLE_PERIOD_S]


def count_apart(lines: Sequence[str], ready_mark: str) -> int:
    """How often the summoned monster left the hunter's area after the scene was reached."""
    rest = after_mark(lines, ready_mark)
    return 0 if rest is None else sum(APART_MARK in line for line in rest)


def summarize(samples: Sequence[float], cap: int) -> Summary:
    if not samples:
        raise ValueError("no frame rate samples")
    return Summary(
        samples=len(samples),
        mean=sum(samples) / len(samples),
        minimum=min(samples),
        maximum=max(samples),
        slow=sum(s < cap * SLOW_SHARE for s in samples),
    )


def on_ac_power() -> str:
    """'yes', 'no' or 'unknown': on battery a laptop slows down, so its numbers do not compare."""
    if sys.platform != "win32":
        return "unknown"
    import ctypes  # noqa: PLC0415 (Windows only)

    class SystemPowerStatus(ctypes.Structure):
        _fields_ = (
            ("ACLineStatus", ctypes.c_ubyte),
            ("BatteryFlag", ctypes.c_ubyte),
            ("BatteryLifePercent", ctypes.c_ubyte),
            ("SystemStatusFlag", ctypes.c_ubyte),
            ("BatteryLifeTime", ctypes.c_ulong),
            ("BatteryFullLifeTime", ctypes.c_ulong),
        )

    status = SystemPowerStatus()
    if not ctypes.windll.kernel32.GetSystemPowerStatus(ctypes.byref(status)):
        return "unknown"
    return {0: "no", 1: "yes"}.get(status.ACLineStatus, "unknown")


def game_running(exe: Path) -> bool:
    if sys.platform != "win32":
        return False
    # Full path: a tasklist.exe in the current folder must never run instead.
    tasklist = Path(os.environ.get("SYSTEMROOT", r"C:\Windows"), "System32", "tasklist.exe")
    out = subprocess.run(
        [str(tasklist), "/FI", f"IMAGENAME eq {exe.name}", "/NH"],
        capture_output=True,
        text=True,
        check=False,
    )
    return exe.name.lower() in out.stdout.lower()


def game_env(args: argparse.Namespace, scene: Scene) -> dict[str, str]:
    """The environment for one run: no MHGU_* switch is inherited, so runs never leak."""
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith("MHGU_")}
    env |= {
        "MHGU_DATA_DIR": str(args.data_dir),
        "MHGU_LANG": args.lang,
        "MHGU_QUICKHUNT": scene.quest,
        "MHGU_FRAMERATE": str(args.cap),
        "MHGU_FPS": "1",
    }
    if scene.summon:
        env |= {"MHGU_START_AREA": START_AREA, "MHGU_SUMMON": SUMMON_CM}
    if args.home:
        env["MHGU_HOME"] = str(args.home)
    if args.bonus_dir:
        env["MHGU_BONUS_DIR"] = str(args.bonus_dir)
    return env


def cell(text: str) -> str:
    """Text for a CSV cell that a spreadsheet will never run as a formula."""
    return "'" + text if text.startswith(("=", "+", "-", "@", "\t", "\r")) else text


def record(log: Path, info: RunInfo, out_dir: Path) -> bool:
    """Analyse a saved log and append its row to results.csv. False when it has too few samples."""
    scene = SCENES[info.scene]
    lines = read_log(log)
    samples = fps_samples(lines, scene.ready_mark, info.settle_s, info.window_s)
    if len(samples) < info.window_s // SAMPLE_PERIOD_S - SAMPLES_MAY_MISS:
        print(f"Too few frame rate samples in {log} ({len(samples)}): not recorded.")
        return False
    s = summarize(samples, info.cap)
    apart = count_apart(lines, scene.ready_mark)
    results = out_dir / "results.csv"
    new = not results.exists()
    with results.open("a", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        if new:
            w.writerow(CSV_HEADER)
        w.writerow((
            info.when.strftime("%Y-%m-%d %H:%M:%S"), cell(info.install), info.cap, info.scene,
            info.window_s, s.samples, f"{s.mean:.1f}", f"{s.minimum:.1f}", f"{s.maximum:.1f}",
            s.slow, info.power, cell(log.name), apart,
        ))  # fmt: skip
    print(
        f"Mean {s.mean:.1f} fps, lowest 2-s sample {s.minimum:.1f}, slow {s.slow} of {s.samples}."
    )
    if apart:
        print(f"Warning: the monster left the hunter's area {apart} times.")
    return True


def reached(log: Path, ready_mark: str) -> bool:
    """True once the log says the scene is reached; False while it is not, or too big to read."""
    if log.stat().st_size > MAX_LOG_BYTES:
        return False
    return ready_mark in log.read_bytes().decode("utf-8", errors="replace")


def close(proc: subprocess.Popen[bytes]) -> None:
    """Close the game if it still runs, and kill it if it does not close in time."""
    if proc.poll() is not None:
        return
    proc.terminate()
    try:
        proc.wait(CLOSE_TIMEOUT_S)
    except subprocess.TimeoutExpired:
        proc.kill()
        proc.wait(CLOSE_TIMEOUT_S)


def run(args: argparse.Namespace) -> int:
    scene = SCENES[args.scene]
    power = on_ac_power()
    if power == "no" and not args.allow_battery:
        print("On battery: plug the charger in, or the numbers will not compare.")
        return 1
    if game_running(args.exe):
        print(f"{args.exe.name} is already running: close it first.")
        return 1
    log = args.workdir / "log.txt"
    if log.exists():
        log.replace(log.with_suffix(".txt.previous"))  # only this run's log can be read
    print(
        f"Measuring {args.install}, cap {args.cap} fps, scene {args.scene}. Do not touch anything."
    )
    # Recomp writes log.txt itself only when it owns its console, else it logs to stderr: catch it.
    with log.open("wb") as err:
        proc = subprocess.Popen(
            [str(args.exe)], cwd=args.workdir, env=game_env(args, scene), stderr=err
        )
        try:
            deadline = time.monotonic() + REACH_TIMEOUT_S
            while not reached(log, scene.ready_mark):
                if proc.poll() is not None or time.monotonic() > deadline:
                    print("The game did not reach the scene: see its log.txt.")
                    return 1
                time.sleep(POLL_S)
            when = datetime.now()
            time.sleep(args.settle + args.window + POLL_S)
            if proc.poll() is not None:
                print("The game closed during the measurement: not recorded.")
                return 1
        finally:
            close(proc)
    if log.stat().st_size > MAX_LOG_BYTES:
        print(f"{log} is too big to be a game log: not recorded.")
        return 1
    args.out_dir.mkdir(parents=True, exist_ok=True)
    kept = args.out_dir / f"{when:%Y%m%d-%H%M%S}-{args.install}-{args.cap}fps-{args.scene}.log"
    shutil.copyfile(log, kept)
    info = RunInfo(args.install, args.cap, args.scene, args.settle, args.window, when, power)
    return 0 if record(kept, info, args.out_dir) else 1


def analyze(args: argparse.Namespace) -> int:
    when = datetime.fromtimestamp(args.log.stat().st_mtime)
    info = RunInfo(args.install, args.cap, args.scene, args.settle, args.window, when, "unknown")
    return 0 if record(args.log, info, args.out_dir) else 1


def parse_args(argv: Sequence[str]) -> argparse.Namespace:
    p = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    sub = p.add_subparsers(dest="command", required=True)
    common = argparse.ArgumentParser(add_help=False)
    common.add_argument("--install", required=True, help="letters, digits, - or _, e.g. vanilla")
    common.add_argument("--cap", type=int, choices=(30, 60), required=True)
    common.add_argument("--scene", choices=sorted(SCENES), required=True)
    common.add_argument("--out-dir", type=Path, required=True)
    common.add_argument("--settle", type=int, default=15, help="seconds left alone first")
    common.add_argument("--window", type=int, default=60, help="seconds measured")
    r = sub.add_parser("run", parents=[common], help="start the game, measure, close it")
    r.add_argument("--exe", type=Path, required=True)
    r.add_argument(
        "--workdir", type=Path, required=True, help="the game's folder; log.txt is written here"
    )
    r.add_argument("--data-dir", type=Path, required=True, help="the folder with exefs/, romfs/")
    r.add_argument("--home", type=Path, help="MHGU_HOME: settings, caches, mods and log here")
    r.add_argument("--bonus-dir", type=Path)
    r.add_argument("--lang", default=DEFAULT_LANG, help=f"MHGU_LANG (default {DEFAULT_LANG})")
    r.add_argument("--allow-battery", action="store_true", help="measure on battery anyway")
    a = sub.add_parser("analyze", parents=[common], help="read a saved log again")
    a.add_argument("log", type=Path)
    args = p.parse_args(argv)
    settle_ok = SETTLE_RANGE_S[0] <= args.settle <= SETTLE_RANGE_S[1]
    window_ok = WINDOW_RANGE_S[0] <= args.window <= WINDOW_RANGE_S[1]
    if not (settle_ok and window_ok):
        p.error(f"--settle must be {SETTLE_RANGE_S} and --window {WINDOW_RANGE_S} seconds")
    if not INSTALL_NAME.fullmatch(args.install):
        p.error("--install must be 1-32 letters, digits, - or _")
    return args


def main(argv: Sequence[str] | None = None) -> int:
    args = parse_args(sys.argv[1:] if argv is None else argv)
    return run(args) if args.command == "run" else analyze(args)


if __name__ == "__main__":
    raise SystemExit(main())
