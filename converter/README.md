# ZZF model converter

**English** · [Español](#conversor-de-modelos-de-zzf)

An optional tool for anyone who wants to add their own models to MHGU. It turns a 3D model (`.glb`) into an archive (`.arc`) the game can read: weapons, armour for both bodies, moving parts, glowing parts, sheaths and hanging capes. **ZZF does not need it to be installed or played.** It holds no game files: it reads the material templates and the hunter's skin from your own copy of MHGU.

1. Put your `.glb` files in a folder called `models`, next to `CONVERT-MODELS.bat`. They must be uncompressed and use PNG textures.
2. Describe each model in `models.json` (below). The file already describes Voljang's gear, as an example. Models that are not in the folder are skipped.
3. Double-click `CONVERT-MODELS.bat` and paste your MHGU Recomp folder. The archives appear in `converted`.
4. Copy them to `mods\MHGU-ZZF\romfs\nativeNX\arc\frontier`, and name the new archive in a gear table of `mods\MHGU-ZZF\romfs\nativeNX\table\equipment`. The tables follow the format of [mhgu-mods](https://github.com/super-wzk/mhgu-mods).
5. **Keep a copy of both outside `mods`:** installing or updating ZZF replaces the whole `MHGU-ZZF` folder (the old one goes to `zzf-backups`), so step 4 has to be done again.

Only use models you are allowed to use, and do not share files made from a game.

## models.json

Each entry is one archive, with one or more parts:

| Field | What it is |
|---|---|
| `archive` | Name of the `.arc` file |
| `name` | Name of the model inside the game. Armour: `armor\<piece>\<body>_<number>`, with the piece `head`, `body`, `arm`, `wst` or `leg` and the body `m` or `f` |
| `file` | The `.glb` file |
| `kind` | `weapon`, `switch-axe`, `heavy-bowgun`, `hunting-horn` or `armour` |
| `meshes` | Which meshes of the file to use, counting from 0. Without it, all |
| `scale` | Size, 1 by default |
| `glow` | Which of the meshes used shine and pulse, counting from 0 |
| `cape` | The bone a hanging cape is tied to |
| `raise` | Curves that lift the edge of a sheath, in centimetres along the blade |

The joints it knows are those of Monster Hunter Frontier's models.

## Build it

Rust's nightly toolchain: `cargo build --release` and `cargo test` in this folder.

---

# Conversor de modelos de ZZF

[English](#zzf-model-converter) · **Español**

Una herramienta opcional para quien quiera añadir sus propios modelos a MHGU. Convierte un modelo 3D (`.glb`) en un archivo (`.arc`) que el juego puede leer: armas, armaduras para los dos cuerpos, piezas que se mueven, partes que brillan, fundas y capas que cuelgan. **ZZF no lo necesita para instalarse ni para jugar.** No contiene archivos del juego: toma las plantillas de materiales y la piel del cazador de tu propia copia de MHGU.

1. Pon tus archivos `.glb` en una carpeta llamada `models`, junto a `CONVERT-MODELS.bat`. Tienen que estar sin comprimir y con las texturas en PNG.
2. Describe cada modelo en `models.json` (abajo). El archivo ya describe el equipo de Voljang, como ejemplo. Los modelos que no estén en la carpeta se saltan.
3. Haz doble clic en `CONVERT-MODELS.bat` y pega la carpeta de MHGU Recomp. Los archivos salen en `converted`.
4. Cópialos en `mods\MHGU-ZZF\romfs\nativeNX\arc\frontier` y nombra el archivo nuevo en una tabla de equipo de `mods\MHGU-ZZF\romfs\nativeNX\table\equipment`. Las tablas siguen el formato de [mhgu-mods](https://github.com/super-wzk/mhgu-mods).
5. **Guarda una copia de los dos fuera de `mods`:** instalar o actualizar ZZF cambia la carpeta `MHGU-ZZF` entera (la anterior va a `zzf-backups`), así que hay que repetir el paso 4.

Usa solo modelos que tengas permiso para usar y no compartas archivos sacados de un juego.

## models.json

Cada entrada es un archivo, con una o varias partes:

| Campo | Qué es |
|---|---|
| `archive` | Nombre del archivo `.arc` |
| `name` | Nombre del modelo dentro del juego. Armaduras: `armor\<pieza>\<cuerpo>_<número>`, con la pieza `head`, `body`, `arm`, `wst` o `leg` y el cuerpo `m` o `f` |
| `file` | El archivo `.glb` |
| `kind` | `weapon`, `switch-axe`, `heavy-bowgun`, `hunting-horn` o `armour` |
| `meshes` | Qué mallas del archivo se usan, contando desde 0. Si no está, todas |
| `scale` | Tamaño, 1 si no se dice nada |
| `glow` | Cuáles de las mallas usadas brillan y laten, contando desde 0 |
| `cape` | El hueso del que cuelga una capa |
| `raise` | Curvas que levantan el borde de una funda, en centímetros a lo largo de la hoja |

Conoce las articulaciones de los modelos de Monster Hunter Frontier.
