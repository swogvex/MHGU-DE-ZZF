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
| **B · Clean up first** | You want to keep your progress | What fits in the base game: not ZZF gear, nor anything past its limits (step 4) |
| **C · Uninstall tool** | From the version that ships it | Same as B, done for you, with a backup first |

### A · Restore a backup

1. Close the game.
2. Remove the `MHGU-ZZF` folder from `mods\` and its line from `mods\load_order.txt`.
3. Put your backed-up `system` and `system_backup` back in your save folder, and move every `mhgu-sdk-*` file out of it.

### B · Clean up first

With ZZF **still installed**:

1. Equip a weapon and armour from the base game.
2. Delete every equipment set that uses ZZF gear, and undo any ZZF look you put on another piece of armour.
3. Sell all ZZF weapons and armour from the Equipment Box.
4. Go back within the base game's limits: 99 of each item per slot, 2300 item slots, 2000 pieces of equipment and 40 equipment sets. The game without ZZF does not see what is past them.
5. Save, close the game, then remove the `MHGU-ZZF` folder and its line in `load_order.txt`.

The files `mhgu-sdk-<slot>.json` in the save folder hold what ZZF adds: keep them if you plan to come back, and always back them up and restore them together with `system`. Recomp's own backups do not include them.

### C · Uninstall tool

ZZF will ship a tool that makes the backup and removes ZZF gear for you. Until then, use A or B.

## Folders the installer left

`INSTALL-ZZF.bat` keeps what it replaced in `zzf-backups\<date-time>`, next to `mhgurecomp.exe`. To go back to what you had before an install, close the game, delete the new `MHGU-ZZF` folder from `mods\` and move what is in that backup folder into `mods\`. Otherwise you can delete it. Delete `UPDATE-ZZF.bat` too.

## Going back to Definitive Edition

ZZF and Definitive Edition never run together. To play Definitive Edition again, uninstall ZZF first (way A or B), then install [Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition#install).
