<div align="center">

# Install

<img src="assets/readme/divider.svg" width="100%" alt="">

</div>

> [!NOTE]
> There is no ZZF build yet. This guide sets up everything ZZF will sit on, so you can play Definitive Edition and the Frontier weapons today and add ZZF when it comes out.

```mermaid
flowchart LR
  A["1 · Your MHGU 1.4.0"] --> B["2 · MHGU Recomp"] --> C["3 · Definitive Edition"] --> D["4 · Magnet Spike + Tonfa"] --> E["5 · ZZF"]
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

## 2. Definitive Edition

Follow [Definitive Edition's install guide](https://github.com/Scrimas/MHGU-Definitive-Edition#install). With Recomp, its folder goes in `mods\MHGU Definitive Edition`.

## 3. Magnet Spike + Tonfa

Follow [403JT's INSTALL.md](https://github.com/403JT/MHGURecomp-Magnet-Spike/blob/main/INSTALL.md). Its folder goes in `mods\Magnet-Spike`.

## 4. ZZF

*Available from version 0.1.0.* Extract the ZZF folder into `mods\` and make sure `mods\load_order.txt` lists, in this order:

```text
MHGU Definitive Edition
Magnet-Spike
ZZF
```

Start the game once, close it and open `log.txt`. Each mod writes a line when it is ready; the release notes list the exact lines.

## Update

1. Back up your save.
2. Read the release notes: they say which Definitive Edition and Recomp versions the update needs.
3. Delete the old `ZZF` folder, then extract the new one. Never copy a new version over an old one.

## Something went wrong?

See [SUPPORT.md](SUPPORT.md). Include your `log.txt` when you report a problem.
