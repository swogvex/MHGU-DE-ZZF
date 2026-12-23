<div align="center">

# Install

**English** · [Español](INSTALL.es.md)

</div>

> [!NOTE]
> This guide is for ZZF from 0.4.0, which stands alone: it does **not** use Definitive Edition. Installing the released 0.1.0, which runs beside Definitive Edition? Follow [its own guide](https://github.com/swogvex/MHGU-ZZF/blob/v0.1.0/INSTALL.md).

```mermaid
flowchart LR
  A["Your MHGU 1.4.0"] --> B["1 · MHGU Recomp"] --> C["2 · Your player files"] --> D["3 · ZZF"]
  classDef next fill:#2a1238,stroke:#c13cff,color:#fff
  class D next
```

## Before you start

- [ ] Windows 10 or 11, 64-bit, with a GPU that supports Vulkan 1.2.
- [ ] Your **own** copy of Monster Hunter Generations Ultimate with the **1.4.0** update. Never download game files.
- [ ] A backup of your save. Keep it outside the game folders.
- [ ] **No Definitive Edition.** From 0.4.0 they never run together: use one or the other.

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

MHGU has no in-game language option: a new save takes the language Recomp gives the game, and keeps it. To play in Spanish, start the game with `MHGU_LANG=es` (for example a `.bat` file next to `mhgurecomp.exe` with `set MHGU_LANG=es`, then `mhgurecomp.exe`). ZZF's texts always follow the language of the save, in every language MHGU has (English, French, Spanish, German, Italian, Traditional and Simplified Chinese). MHGU has no Japanese or Korean and shows English for them, and so does ZZF.
</details>

## 2. Your player files

The new weapons and styles need files made from Monster Hunter Frontier and Monster Hunter Explore (the Accel Axe). They belong to Capcom, so **ZZF never ships them**: except for the weapon models at the end of this section, you make them on your PC from your own copies, with the tools of [mhgu-mods](https://github.com/super-wzk/mhgu-mods) (ZZF's weapon tables follow its commit `bb7437a`; its `docs/build.md`, in Chinese, explains it).

First extract the whole ZZF zip into a new folder (not inside `mods\`). Next to its `INSTALL-ZZF.bat`, put your files in a folder called `player-files`, with the paths that `player-files.sha256` lists (`player-files\romfs\nativeNX\plugins\tonfa.nro`, and so on). Keep that folder: you need it again for every update.

The six Tonfas and four Magnet Spikes with looks of their own use the models of 403JT's [Magnet Spike + Tonfa](https://github.com/403JT/MHGURecomp-Magnet-Spike) v0.5.2, which need a small fix first. Install [Python](https://www.python.org/downloads/) 3.12 or later and extract 403JT's zip anywhere outside `mods\`. Then open the ZZF folder in Explorer, type `cmd` in its address bar, press Enter and run these two commands, with the path of the extracted `Magnet-Spike` folder in place of `<Magnet-Spike>` (if Windows does not find `python`, write `py` instead):

```bat
python fix_weapon_models.py "<Magnet-Spike>\romfs\nativeNX\arc\weapon\tf01" "player-files\romfs\nativeNX\arc\weapon\tf01"
python fix_weapon_models.py "<Magnet-Spike>\romfs\nativeNX\arc\weapon\w05" "player-files\romfs\nativeNX\arc\weapon\w05"
```

## 3. ZZF

Close the game. With your `player-files` folder next to `INSTALL-ZZF.bat` (section 2), double-click `INSTALL-ZZF.bat` and, when it asks, paste the MHGU Recomp folder (the one with `mhgurecomp.exe`). The installer:

- checks that no player file is missing, and names the ones that are not the version ZZF was tested with;
- puts ZZF and your player files into `mods\MHGU-ZZF`, one folder, and makes it the last line of `mods\load_order.txt`, the other mods keeping their order;
- takes 403JT's `Magnet-Spike` mod out, asking first: it adds the same weapons another way, so the two cannot run together. **Before you say yes**, with that mod still installed, equip a base-game weapon, clear the equipment sets that use its weapons, sell those weapons, save and back up your save;
- keeps what it replaces in `zzf-backups\<date-time>`, next to `mhgurecomp.exe`; you can delete it once the game works;
- stops, changing nothing, if the game is running, Definitive Edition is installed or a player file is missing, and puts everything back if a step fails halfway.

Start the game once, close it and open `log.txt`. Look for this line:

```text
[forge] [INFO] zzf: <version> on
```

If there is no `zzf:` line at all, ZZF did not load: check the folder name and its line in `load_order.txt`.

## Coming from Definitive Edition

1. Back up your save.
2. Unequip Definitive Edition's armour and weapons before you remove it: [its README](https://github.com/Scrimas/MHGU-Definitive-Edition#install) warns that the game crashes otherwise.
3. Remove the `MHGU Definitive Edition` folder and its line in `load_order.txt`, and the old `MHGU-DE-ZZF` folder if you had ZZF 0.1.0.
4. Install ZZF as above. Definitive Edition's monsters, items and gear are not part of ZZF.

## Update

1. Back up your save.
2. Read the release notes: they say which Recomp version and player files the update needs.
3. Extract the new zip into a new empty folder and run its `INSTALL-ZZF.bat` with your `player-files` folder next to it: it keeps the old `MHGU-ZZF` folder as a backup and puts the new one in its place. Never copy a new version over an old one.

## Something went wrong?

See [SUPPORT.md](SUPPORT.md). Include your `log.txt` when you report a problem.
