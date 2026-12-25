<div align="center">

# Install

**English** · [Español](INSTALL.es.md)

</div>

> [!NOTE]
> This guide is for ZZF from 0.5.0, which stands alone: it does **not** use Definitive Edition. Still on 0.1.0? It has [its own guide](https://github.com/swogvex/MHGU-ZZF/blob/v0.1.0/INSTALL.md).

```mermaid
flowchart LR
  A["Your MHGU 1.4.0"] --> B["1 · MHGU Recomp"] --> C["2 · Your player files"] --> D["3 · ZZF"]
  classDef next fill:#0b3a5c,stroke:#58a6ff,color:#fff
  class D next
```

## Before you start

- [ ] Windows 10 or 11, 64-bit, with a GPU that supports Vulkan 1.2.
- [ ] Your **own** copy of Monster Hunter Generations Ultimate with the **1.4.0** update.
- [ ] A backup of your save. Keep it outside the game folders.
- [ ] **No Definitive Edition.** They never run together: use one or the other.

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

ZZF's weapons, styles and monsters need files that belong to Capcom or to other authors, so **the ZZF zip does not include them**. They go in a folder called `player-files`.

<!-- OWNER: replace the words "coming soon" with the address of the page. The same line is in INSTALL.es.md. -->
**Player files page:** coming soon

1. Extract the whole ZZF zip into a new folder, not inside `mods\`.
2. Put the `player-files` folder next to `INSTALL-ZZF.bat`. Inside it there is only a `romfs` folder.

You need these files only once: updates reuse the ones already installed, and the release notes say when a version needs new ones.

<details>
<summary><b>Make them yourself instead</b></summary>

[`player-files.sha256`](installer/player-files.sha256) lists every file and its path. You need [Python](https://www.python.org/downloads/) 3.12 or later and this repository (*Code*, *Download ZIP*); run the commands in its `tools` folder.

- **Weapon types, Extreme styles and Voljang:** the plugins and files of [mhgu-mods](https://github.com/super-wzk/mhgu-mods), commit `bb7437a` (its `docs/build.md`, in Chinese, explains how to build them).
- **Voljang's texts and rewards:** `python prepare_voljang.py <original nativeNX folder> <player-files nativeNX folder>`.
- **Tonfa and Magnet Spike models:** 403JT's [Magnet Spike + Tonfa](https://github.com/403JT/MHGURecomp-Magnet-Spike) v0.5.2. Run `python fix_weapon_models.py <original folder> <player-files folder>` once for `arc\weapon\tf01` and once for `arc\weapon\w05`.
- **Voljang's gear:** your own models, turned into game archives with ZZF's [model converter](converter/README.md).
</details>

## 3. ZZF

Close the game. Double-click `INSTALL-ZZF.bat` and, when it asks, paste the MHGU Recomp folder (the one with `mhgurecomp.exe`). The installer:

- checks that no player file is missing, and names the ones that are not the version ZZF was tested with;
- puts ZZF and your player files into `mods\MHGU-ZZF`, one folder, and makes it the last line of `mods\load_order.txt`, the other mods keeping their order;
- takes 403JT's `Magnet-Spike` mod out, asking first: it adds the same weapons another way, so the two cannot run together. **Before you say yes**, with that mod still installed, equip a base-game weapon, clear the equipment sets that use its weapons, sell those weapons, save and back up your save;
- keeps what it replaces in `zzf-backups\<date-time>`, next to `mhgurecomp.exe`; you can delete it once the game works;
- stops, changing nothing, if the game is running, Definitive Edition is installed or a player file is missing, and puts everything back if a step fails halfway.

To play, open `mhgurecomp.exe`. To check that ZZF is on, close the game and open `log.txt`. Look for this line:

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

Close the game and double-click `UPDATE-ZZF.bat`, which the installer leaves next to `mhgurecomp.exe`. It downloads only ZZF's new version, checks it and installs it. Your save, the game and your player files stay as they are, and the old version is kept in `zzf-backups`.

Read the release notes first: they say if the version needs another Recomp or new player files. New player files go in a `player-files` folder next to `mhgurecomp.exe`. You can also update by hand: extract the new zip into a new folder and run its `INSTALL-ZZF.bat`.

## Use another save

MHGU keeps its save in `save_0`, by default in `%APPDATA%\MHGURecomp\save\save_0` (paste that path into Explorer's address bar). To use another one:

1. Close the game and copy the whole `save_0` folder somewhere safe.
2. Put the two files of the other save, `system` and `system_backup`, in `save_0`. Both must come from the same save, of MHGU 1.4.0 for Switch or Recomp.
3. If that save was played with ZZF, bring its `mhgu-sdk-<slot>.json` files too. If not, move the ones in `save_0` out: they belong to the save you replaced.

## Something went wrong?

See [SUPPORT.md](SUPPORT.md). Include your `log.txt` when you report a problem.
