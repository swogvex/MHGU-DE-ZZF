# Third-party notices

ZZF is released under [GPL-3.0-or-later](LICENSE). It relies on, or learns from, the projects below. When ZZF includes something from one of them, the file keeps its original notice and this page says which files.

| Project | Licence | How ZZF uses it | Code included |
|---|---|---|:-:|
| [MHGU Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition) | GPL-3.0-or-later | Required base; its documentation guides ZZF's IDs and save layout. `plugin/src/de_versions.h` lists the code words each tested Definitive Edition release patches, so ZZF can tell which release it runs beside | Yes: `plugin/src/de_versions.h`; `tools/make_title.py` (texture encoder trimmed from its `tools/tex.py`) |
| [Magnet Spike + Tonfa](https://github.com/403JT/MHGURecomp-Magnet-Spike) | GPL-3.0 | Required for the Tonfa and Magnet Spike. `lang/es.toml` translates its Tonfa names and descriptions into Spanish, and its generic weapon description; `plugin/src/ms_text.c` shows them in a game running in Spanish, and ZZF's own description of each Magnet Spike weapon (`lang/en.toml`) in any language (with v0.5.2 only) | Translation of its text: `lang/es.toml`, `plugin/src/lang.h` |
| [MHGU Recomp](https://github.com/morerokk/MHGURecomp) | MIT | The PC port ZZF runs on | No |
| [Forge](https://github.com/Fexty12573/forge) | MIT | Plugin API: `plugin/src/forge_api.h` restates the few Forge 2.0.0 declarations ZZF uses | Declarations only |
| [MHGU Gathering Map](https://github.com/lick-mee/mhgu-gathering-map) | MIT | Reference for building a Forge plugin as an NRO; ZZF's start code, linker script and converter are its own | No |
| [ReFrontier](https://github.com/Houmgaor/ReFrontier) | MIT | Run by the player to read Frontier files | No |
| [MHFrontier Blender Add-on](https://github.com/Houmgaor/MHFrontier-Blender-Addon) | See its repository | Run by the player to read Frontier models and motions | No |
| [Monster Hunter Frontier Patterns](https://github.com/var-username/Monster-Hunter-Frontier-Patterns) | LGPL-3.0 | Reference for Frontier file layouts | No |
| [MHGU Modding wiki](https://github.com/RTHKKona/MHGU-Modding/wiki) | See the wiki | Reference for MHGU files and IDs | No |

The title art in `assets/branding/` is a fan design made for ZZF; the title screen background (`title-background.png`) was made with an image generator (ChatGPT). "Monster Hunter" and the game names are trademarks of Capcom. Game data and assets of any Capcom game are not covered by ZZF's licence and are never distributed here.
