<div align="center">

# Install

**English** · [Español](INSTALL.es.md)

</div>

> [!NOTE]
> ZZF 0.1.0 adds no content yet. It checks that it runs beside a Definitive Edition version it was tested with and writes one line to `log.txt`. This guide sets up everything ZZF sits on, so you can play Definitive Edition and the Frontier weapons today; later versions add the Frontier content on top.

```mermaid
flowchart LR
  A["Your MHGU 1.4.0"] --> B["1 · MHGU Recomp"] --> C["2 · Definitive Edition"] --> D["3 · Magnet Spike + Tonfa"] --> E["4 · ZZF"]
  classDef next fill:#2a1238,stroke:#c13cff,color:#fff
  class E next
```

## Before you start

- [ ] Windows 10 or 11, 64-bit, with a GPU that supports Vulkan 1.2.
- [ ] Your **own** copy of Monster Hunter Generations Ultimate with the **1.4.0** update. Never download game files.
- [ ] A backup of your save. Keep it outside the game folders.

## 1. MHGU Recomp

1. Download the latest release from [MHGU Recomp](https://github.com/morerokk/MHGURecomp/releases) and extract it to a folder of your choice.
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

## 2. Definitive Edition

Follow [Definitive Edition's install guide](https://github.com/Scrimas/MHGU-Definitive-Edition#install). With Recomp, its folder goes in `mods\MHGU Definitive Edition`.

## 3. Magnet Spike + Tonfa

Follow [403JT's INSTALL.md](https://github.com/403JT/MHGURecomp-Magnet-Spike/blob/main/INSTALL.md). Its folder goes in `mods\Magnet-Spike`.

## 4. ZZF

Extract the `MHGU-DE-ZZF` folder from the release into `mods\` (0.1.0 uses this name; later releases use `MHGU-ZZF`). It holds a `romfs` folder with ZZF's files. Then make sure `mods\load_order.txt` lists, in this order:

```text
MHGU Definitive Edition
Magnet-Spike
MHGU-DE-ZZF
```

Start the game once, close it and open `log.txt`. Look for this line:

```text
[forge] [INFO] zzf: 0.1.0 on, beside Definitive Edition 5.0.0 (...)
```

If it says `off` instead, see [COMPATIBILITY.md](COMPATIBILITY.md): ZZF found no Definitive Edition version it was tested with, and it changes nothing. If there is no `zzf:` line at all, ZZF did not load: check the folder name and its line in `load_order.txt`.

## Update

1. Back up your save.
2. Read the release notes: they say which Definitive Edition and Recomp versions the update needs.
3. Delete the old `MHGU-DE-ZZF` folder, then extract the new one. Never copy a new version over an old one.

## Something went wrong?

See [SUPPORT.md](SUPPORT.md). Include your `log.txt` when you report a problem.
