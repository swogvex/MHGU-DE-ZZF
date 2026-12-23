<div align="center">

# Instalar

[English](INSTALL.md) · **Español**

</div>

> [!NOTE]
> Esta guía es para ZZF desde la 0.4.0, que va por su cuenta: **no** usa Definitive Edition. ¿Vas a instalar la 0.1.0 publicada, que funciona junto a Definitive Edition? Sigue [su propia guía](https://github.com/swogvex/MHGU-ZZF/blob/v0.1.0/INSTALL.md) (solo en inglés).

```mermaid
flowchart LR
  A["Tu MHGU 1.4.0"] --> B["1 · MHGU Recomp"] --> C["2 · Tus archivos"] --> D["3 · ZZF"]
  classDef next fill:#2a1238,stroke:#c13cff,color:#fff
  class D next
```

## Antes de empezar

- [ ] Windows 10 u 11 de 64 bits, con una tarjeta gráfica compatible con Vulkan 1.2.
- [ ] Tu **propia** copia de Monster Hunter Generations Ultimate con la actualización **1.4.0**. Nunca descargues archivos del juego.
- [ ] Una copia de seguridad de tu partida, fuera de las carpetas del juego.
- [ ] **Sin Definitive Edition.** Desde la 0.4.0 nunca funcionan juntos: usa uno u otro.

## 1. MHGU Recomp

1. Descarga la versión que indica [COMPATIBILITY.es.md](COMPATIBILITY.es.md) desde [MHGU Recomp](https://github.com/morerokk/MHGURecomp/releases) y extráela en la carpeta que quieras.
2. Extrae `exefs` y `romfs` de **tu** juego con la actualización 1.4.0 aplicada (el README de Recomp lo explica; en Ryujinx: clic derecho en el juego, *Extract Data*).
3. Ponlos en la carpeta `data` de Recomp: `data\exefs\main` y `data\romfs\nativeNX\…` (unos 35.500 archivos, 12,3 GB).
4. Abre `mhgurecomp.exe` una vez. Si llega a la pantalla de título, la base funciona.

<details>
<summary><b>Consejo: controla las actualizaciones</b></summary>

En `mhgurecomp.ini`, `Updates = Off` detiene las actualizaciones automáticas. [COMPATIBILITY.es.md](COMPATIBILITY.es.md) dice con qué versión de Recomp se probó ZZF.
</details>

<details>
<summary><b>Jugar en español</b></summary>

MHGU no tiene opción de idioma dentro del juego: una partida nueva toma el idioma que Recomp da al juego, y lo conserva. Para jugar en español, abre el juego con la variable `MHGU_LANG=es` (por ejemplo, un archivo `.bat` junto a `mhgurecomp.exe` con `set MHGU_LANG=es` y después `mhgurecomp.exe`). Los textos de ZZF siguen siempre el idioma de la partida, en todos los que tiene MHGU (inglés, francés, español, alemán, italiano, chino tradicional y simplificado). MHGU no tiene japonés ni coreano y en su lugar muestra inglés; ZZF también.
</details>

## 2. Tus archivos del jugador

Las armas y los estilos nuevos necesitan archivos hechos a partir de Monster Hunter Frontier y Monster Hunter Explore (el Accel Axe). Son de Capcom, así que **ZZF nunca los reparte**: salvo los modelos de armas del final de este apartado, los haces tú en tu PC con tus propias copias y las herramientas de [mhgu-mods](https://github.com/super-wzk/mhgu-mods) (las tablas de armas de ZZF siguen su commit `bb7437a`; lo explica su `docs/build.md`, en chino).

Primero extrae el zip de ZZF entero en una carpeta nueva (no dentro de `mods\`). Junto a su `INSTALL-ZZF.bat`, pon tus archivos en una carpeta llamada `player-files`, con las rutas que indica `player-files.sha256` (`player-files\romfs\nativeNX\plugins\tonfa.nro`, etc.). Guarda esa carpeta: la necesitas otra vez en cada actualización.

Las seis Tonfas y las cuatro Magnet Spikes con aspecto propio usan los modelos del [Magnet Spike + Tonfa](https://github.com/403JT/MHGURecomp-Magnet-Spike) v0.5.2 de 403JT, que antes necesitan un pequeño arreglo. Instala [Python](https://www.python.org/downloads/) 3.12 o posterior y extrae el zip de 403JT en cualquier sitio fuera de `mods\`. Después abre la carpeta de ZZF en el Explorador, escribe `cmd` en su barra de direcciones, pulsa Intro y ejecuta estos dos comandos, con la ruta de la carpeta `Magnet-Spike` extraída en lugar de `<Magnet-Spike>` (si Windows no encuentra `python`, escribe `py`):

```bat
python fix_weapon_models.py "<Magnet-Spike>\romfs\nativeNX\arc\weapon\tf01" "player-files\romfs\nativeNX\arc\weapon\tf01"
python fix_weapon_models.py "<Magnet-Spike>\romfs\nativeNX\arc\weapon\w05" "player-files\romfs\nativeNX\arc\weapon\w05"
```

## 3. ZZF

Cierra el juego. Con tu carpeta `player-files` junto a `INSTALL-ZZF.bat` (apartado 2), haz doble clic en `INSTALL-ZZF.bat` y, cuando lo pida, pega la carpeta de MHGU Recomp (la que tiene `mhgurecomp.exe`). El instalador:

- comprueba que no falta ningún archivo del jugador, y nombra los que no son de la versión probada con ZZF;
- pone ZZF y tus archivos en `mods\MHGU-ZZF`, una sola carpeta, y la deja como última línea de `mods\load_order.txt`, con los demás mods en su orden;
- retira el mod `Magnet-Spike` de 403JT, preguntando antes: añade las mismas armas de otra manera, así que no pueden funcionar juntos. **Antes de decir que sí**, con ese mod todavía puesto, equípate un arma del juego base, borra los sets que usen sus armas, vende esas armas, guarda y copia tu partida;
- guarda lo que sustituye en `zzf-backups\<fecha-hora>`, junto a `mhgurecomp.exe`; puedes borrarlo cuando el juego funcione;
- se para sin cambiar nada si el juego está abierto, si Definitive Edition está instalado o si falta un archivo del jugador, y lo deja todo como estaba si un paso falla a medias.

Abre el juego una vez, ciérralo y abre `log.txt`. Busca esta línea:

```text
[forge] [INFO] zzf: <versión> on
```

Si no hay ninguna línea `zzf:`, ZZF no se cargó: revisa el nombre de la carpeta y su línea en `load_order.txt`.

## Si vienes de Definitive Edition

1. Haz una copia de seguridad de tu partida.
2. Quítate la armadura y las armas de Definitive Edition antes de quitarla: [su README](https://github.com/Scrimas/MHGU-Definitive-Edition#install) avisa de que, si no, el juego se cierra.
3. Quita la carpeta `MHGU Definitive Edition` y su línea de `load_order.txt`, y la carpeta antigua `MHGU-DE-ZZF` si tenías ZZF 0.1.0.
4. Instala ZZF como arriba. Los monstruos, objetos y equipo de Definitive Edition no forman parte de ZZF.

## Actualizar

1. Haz una copia de seguridad de tu partida.
2. Lee las notas de la versión: dicen qué versión de Recomp y qué archivos del jugador necesita la actualización.
3. Extrae el zip nuevo en una carpeta nueva y vacía y abre su `INSTALL-ZZF.bat` con tu carpeta `player-files` al lado: guarda la carpeta `MHGU-ZZF` antigua como copia y pone la nueva en su lugar. Nunca copies una versión nueva encima de una antigua.

## ¿Algo ha ido mal?

Mira [SUPPORT.md](SUPPORT.md). Incluye tu `log.txt` cuando informes de un problema.
