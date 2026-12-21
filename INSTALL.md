<div align="center">

# Install

**English** · [Español](INSTALL.es.md)

</div>

> [!NOTE]
> This guide is for ZZF from 0.4.0, which stands alone: it does **not** use Definitive Edition. Installing the released 0.1.0, which runs beside Definitive Edition? Follow [its own guide](https://github.com/swogvex/MHGU-ZZF/blob/v0.1.0/INSTALL.md).

```mermaid
flowchart LR
  A["Your MHGU 1.4.0"] --> B["1 · MHGU Recomp"] --> C["2 · Magnet Spike + Tonfa"] --> D["3 · ZZF"]
  classDef next fill:#2a1238,stroke:#c13cff,color:#fff
  class D next
```

## Before you start

- [ ] Windows 10 or 11, 64-bit, with a GPU that supports Vulkan 1.2.
- [ ] Your **own** copy of Monster Hunter Generations Ultimate with the **1.4.0** update. Never download game files.
- [ ] A backup of your save. Keep it outside the game folders.
- [ ] **No Definitive Edition.** From 0.4.0 they never run together: with Definitive Edition in `mods\`, ZZF stays off. Use one or the other.

## 1. MHGU Recomp

1. Download the release named in [COMPATIBILITY.md](COMPATIBILITY.md) from [MHGU Recomp](https://github.com/morerokk/MHGURecomp/releases) and extract it to a folder of your choice.
2. Extract `exefs` and `romfs` from **your** game with the 1.4.0 update applied (Recomp's README explains it; on Ryujinx: right-click the game, *Extract Data*).
3. Put them in Recomp's `data` folder: `data\exefs\main` and `data\romfs\nativeNX\…` (about 35,500 files, 12.3 GB).
4. Start `mhgurecomp.exe` once. If it reaches the title screen, the base works.

<details>
<summary><b>Tip: keep updates under control</b></summary>

In `mhgurecomp.ini`, `Updates = Off` stops automatic updates. ZZF says in [COMPATIBILITY.md](COMPATIBILITY.md) which Recomp version it was tested with.
</details>

<details>
<summary><b>Play in Spanish</b></summary>

MHGU has no in-game language option: it uses the language Recomp gives it. To play in Spanish, start the game with `MHGU_LANG=es` (for example a `.bat` file next to `mhgurecomp.exe` with `set MHGU_LANG=es`, then `mhgurecomp.exe`). With Magnet Spike + Tonfa v0.5.2, Magnet Spike's shop text shows in Spanish, and ZZF shows the Tonfa names and descriptions, and a description of its own for each Magnet Spike weapon, in Spanish too.
</details>

## 2. ZZF and Magnet Spike + Tonfa

Close the game. Extract the whole ZZF zip into a new empty folder (not inside `mods\`), double-click `INSTALL-ZZF.bat` and, when it asks, paste the MHGU Recomp folder (the one with `mhgurecomp.exe`). When it says it is done, that extracted folder can be deleted. The installer:

- downloads Magnet Spike + Tonfa, in the version in [COMPATIBILITY.md](COMPATIBILITY.md), from [403JT's own release](https://github.com/403JT/MHGURecomp-Magnet-Spike/releases) and checks its SHA-256 before it changes anything (skipped when that version is already installed);
- puts `Magnet-Spike` and `MHGU-ZZF` into `mods\` and makes them the last two lines of `mods\load_order.txt`, the other mods keeping their order;
- keeps what it replaces as `<name>.backup-<date-time>` in `mods\` (the old folders, and a copy of `load_order.txt`); you can delete them once the game works;
- stops, changing nothing, if the game is running, Definitive Edition is installed or the download is not the tested version, and puts everything back if a step fails halfway.

To do it by hand instead: install Magnet Spike + Tonfa with [403JT's INSTALL.md](https://github.com/403JT/MHGURecomp-Magnet-Spike/blob/main/INSTALL.md) into `mods\Magnet-Spike`, then extract the `MHGU-ZZF` folder from the zip into `mods\` and make sure `mods\load_order.txt` lists, in this order:

```text
Magnet-Spike
MHGU-ZZF
```

`MHGU-ZZF` must be the **last** line: a mod loaded after ZZF that hooks the same game code could crash the game; loaded before, ZZF sees it and leaves that code alone.

Start the game once, close it and open `log.txt`. Look for this line:

```text
[forge] [INFO] zzf: <version> on, stand-alone (no Definitive Edition)
```

If it says `off` instead, see [COMPATIBILITY.md](COMPATIBILITY.md): ZZF found Definitive Edition or another mod that raises the game's monster count, and it changes nothing. If there is no `zzf:` line at all, ZZF did not load: check the folder name and its line in `load_order.txt`.

## Coming from Definitive Edition

1. Back up your save.
2. Unequip Definitive Edition's armour and weapons before you remove it: [its README](https://github.com/Scrimas/MHGU-Definitive-Edition#install) warns that the game crashes otherwise.
3. Remove the `MHGU Definitive Edition` folder and its line in `load_order.txt`, and the old `MHGU-DE-ZZF` folder if you had ZZF 0.1.0.
4. Install ZZF as above. Definitive Edition's monsters, items and gear are not part of ZZF.

## Update

1. Back up your save.
2. Read the release notes: they say which Recomp and Magnet Spike + Tonfa versions the update needs.
3. Extract the new zip into a new empty folder and run its `INSTALL-ZZF.bat`: it keeps the old `MHGU-ZZF` folder as a backup and puts the new one in its place. By hand: delete the old `MHGU-ZZF` folder, then extract the new one. Never copy a new version over an old one.

## Something went wrong?

See [SUPPORT.md](SUPPORT.md). Include your `log.txt` when you report a problem.
