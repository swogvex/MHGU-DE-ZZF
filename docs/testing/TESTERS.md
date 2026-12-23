<div align="center">

# Tester guide

**Thank you for testing ZZF.** A good report is worth more than a long one.

</div>

## Before you test

- [ ] Back up your save. Use a **new character** for tests when the release notes ask for one.
- [ ] Install the exact versions the release notes list (Recomp, ZZF and your player files; from 0.4.0 never Definitive Edition or 403JT's Magnet Spike + Tonfa beside ZZF).
- [ ] Turn on Recomp's FPS counter: in `mhgurecomp.ini`, `ShowFPS = On`.

> [!TIP]
> The settings menu opens with **F1**, or with **Enter and Backspace together** on a keyboard (Start + Back on a controller). On laptops where F1 mutes the sound, use the second way or **Fn + F1**.

## The three scenes

Measure the same way every time, so results can be compared.

| Scene | What to do | Note down |
|---|---|---|
| A · Village | Walk the main village for one minute | Average and lowest FPS |
| B · One large monster | A short hunt against one large monster | Average and lowest FPS, stutters |
| C · A monster with heavy effects | A hunt against a monster with many explosions, such as Brachydios | Average and lowest FPS, stutters |

Do each scene at **FPS = 30** and again at **FPS = 60**.

These hand-played scenes are close to, but not the same as, the automatic ones in [FPS-BASELINE.md](FPS-BASELINE.md), so compare your numbers with your own earlier runs, not with that table.

## The feature test

Each release lists a short script, for example: craft the weapon, equip it, hunt, save, load, uninstall. Follow it and note anything that looks or feels wrong: a T-pose, a hitbox that misses, an effect left floating, a combo that behaves differently at 60 FPS.

## Report

1. Close the game and copy `log.txt` from the Recomp folder.
2. [Open a bug report](https://github.com/swogvex/MHGU-ZZF/issues/new?template=bug_report.yml) with the versions, the scene, the FPS limit, what you expected and what happened.
3. If your save broke, say so in the title. Never attach a save someone else made.
