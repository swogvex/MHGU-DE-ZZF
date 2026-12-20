<div align="center">

# Compatibilidad

[English](COMPATIBILITY.md) · **Español**

</div>

ZZF añade al juego y nunca sustituye un archivo del juego base ni de Definitive Edition. Los choques vienen de dos mods que ocupan el mismo hueco libre: el mismo ID, fila de tabla, carpeta de escenario, fila de menú o bytes de código. Esta página dice qué necesita ZZF y qué deja libre.

## Versiones probadas

| Pieza | Versión | Estado |
|---|---|:-:|
| MHGU | 1.4.0, build `FB08F1D20FD1204FE7070672777F869B` | ![obligatorio](https://img.shields.io/badge/-required-c0392b?style=flat-square) |
| MHGU Recomp | 0.22.4 | ![probado](https://img.shields.io/badge/-test%20bench-f5b93a?style=flat-square) |
| MHGU Definitive Edition | 5.0.0, solo para ZZF 0.1.0. Desde la 0.4.0 ZZF no usa Definitive Edition y no es compatible con ella | ![obligatorio](https://img.shields.io/badge/-required-c0392b?style=flat-square) |
| Magnet Spike + Tonfa (403JT) | v0.5.2 | ![obligatorio](https://img.shields.io/badge/-required-c0392b?style=flat-square) |

**Actualizaciones de Definitive Edition.** ZZF sigue a Definitive Edition. Cuando sale una Definitive Edition nueva, ZZF se queda apagado (y lo dice en `log.txt`) hasta que se prueba y publica una actualización de ZZF para ella. ZZF reconoce cada versión probada por el código que parchea. Lo único que no se apaga es la imagen de la pantalla de título de ZZF: es un archivo normal, así que se sigue viendo. En `log.txt`, busca:

- `zzf: <versión> on, beside Definitive Edition <versión de DE>`: ZZF encontró la versión de Definitive Edition con la que se probó. Solo comprueba Definitive Edition, así que las versiones de Recomp y Magnet Spike dependen de ti: usa las de la tabla.
- `zzf: <versión> off: no tested Definitive Edition found`: falta Definitive Edition o es una versión con la que ZZF no se probó. ZZF no cambia nada hasta que instales las versiones correctas.

ZZF solo nota una actualización de Definitive Edition que cambie el código que Definitive Edition parchea en el juego. Una actualización que solo cambie sus otros archivos a ZZF le parece igual, así que usa siempre las versiones de la tabla.

**En línea.** Todos los jugadores de una sala necesitan las mismas versiones de Recomp, Definitive Edition, Magnet Spike y ZZF.

**Idioma.** Los textos de ZZF dentro del juego siguen el idioma del juego (sus líneas en `log.txt` siempre salen en inglés). Con Magnet Spike + Tonfa v0.5.2 y el juego en español, los textos de Magnet Spike en la tienda salen en español, y ZZF pone en español los nombres y descripciones de las Tonfa (algunos nombres de Frontier se quedan como están). ZZF también da a cada arma de Magnet Spike una descripción propia, en inglés o en español. ZZF reconoce la v0.5.2 palabra por palabra: con cualquier otra versión de Magnet Spike + Tonfa deja los textos de ese mod como están, en inglés, hasta que una actualización de ZZF se pruebe con ella.

## Huecos que ZZF deja libres

| Qué | Lo usa | ZZF |
|---|---|---|
| Carpetas de escenario `m28`–`m99` | Definitive Edition | No las usa; las carpetas de ZZF se eligen y publican antes del primer mapa |
| IDs de archivo `0x10700`–`0x13fff` (6.0.1; `0x1ffff` en 5.0.0) | Definitive Edition | No los usa; el rango de ZZF saldrá del espacio que deje libre Definitive Edition, lejos del de Magnet Spike |
| IDs de archivo `0x1f000`–`0x1f7ff` | Magnet Spike + Tonfa | No los usa |
| Tipos de equipo 12 y 25 | Magnet Spike y Tonfa | No los usa |
| Registros añadidos a las tablas de objetos, armaduras y armas | Definitive Edition | Se añaden **después** de los de Definitive Edition, solo para la versión probada |
| Filas del menú de la Caja de objetos | Definitive Edition y otros mods | Se comprueban antes de añadir una fila |
| Imagen de la pantalla de título `nativeNX/mhgu_de/title.tex` | Definitive Edition 6.0.0 y posteriores | ZZF trae su propia imagen en esta ruta, así que con ZZF cargado después de Definitive Edition la pantalla de «Pulsa A» muestra el título de ZZF. Al quitar ZZF vuelve la de Definitive Edition |

Los rangos exactos de IDs de ZZF se publican aquí con la primera versión que los use, y después nunca se mueven. Cada ID que usa ZZF se apunta antes en [`allocations.toml`](allocations.toml), que el CI comprueba contra el juego, Definitive Edition y Magnet Spike.

## Sin probar

Emuladores, una Switch real y mods distintos de los de arriba. Los informes son bienvenidos: [abre una incidencia](https://github.com/swogvex/MHGU-ZZF/issues/new?template=bug_report.yml) con tu lista completa de mods y tu `log.txt`.
