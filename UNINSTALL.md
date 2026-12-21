<div align="center">

# Uninstall safely

**English** · [Español](UNINSTALL.es.md)

</div>

> [!CAUTION]
> The game without ZZF cannot read ZZF gear. Removing the ZZF folder while you wear, store or keep ZZF gear in an equipment set **makes the game crash or the hunter fail to load**.

> [!NOTE]
> ZZF 0.1.0 adds no gear and changes nothing in your save. To remove it, close the game, delete the `MHGU-DE-ZZF` folder from `mods\` and remove its line from `mods\load_order.txt`. The ways below are for the versions that add gear.

## Pick one way

| Way | When | What you keep |
|---|---|---|
| **A · Restore a backup** | You have a backup from before ZZF | Everything up to the backup; progress after it is lost |
| **B · Clean up first** | You want to keep your progress | Everything except ZZF items and gear |
| **C · Uninstall tool** | From the version that ships it | Same as B, done for you, with a backup first |

### A · Restore a backup

1. Close the game.
2. Remove the `MHGU-ZZF` folder from `mods\` and its line from `mods\load_order.txt`.
3. Put your backed-up `system` and `system_backup` back in your save folder.

### B · Clean up first

With ZZF **still installed**:

1. Equip a weapon and armour from the base game.
2. Delete every equipment set that uses ZZF gear.
3. Sell all ZZF weapons and armour from the Equipment Box.
4. Save, close the game, then remove the `MHGU-ZZF` folder and its line in `load_order.txt`.

ZZF's own save file stays in the save folder: keep it if you plan to come back.

### C · Uninstall tool

ZZF will ship a tool that makes the backup and removes ZZF gear for you. Until then, use A or B.

## Folders the installer left

`INSTALL-ZZF.bat` keeps what it replaced as `<name>.backup-<date-time>` in `mods\`. To go back to what you had before an install, close the game, delete the new `Magnet-Spike` and `MHGU-ZZF` folders, remove `.backup-<date-time>` from the old folders' names, and do the same with `load_order.txt.backup-<date-time>`. Otherwise you can delete them.

## Removing Magnet Spike, or going back to Definitive Edition

ZZF needs Magnet Spike + Tonfa: uninstall ZZF first, then follow [403JT's guide](https://github.com/403JT/MHGURecomp-Magnet-Spike/blob/main/INSTALL.md).

ZZF and Definitive Edition never run together. To play Definitive Edition again, uninstall ZZF first (way A or B), then install [Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition#install).
