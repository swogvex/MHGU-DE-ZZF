<div align="center">

# Compatibilidad

[English](COMPATIBILITY.md) · **Español**

</div>

ZZF añade al juego y nunca sustituye un archivo del juego base. Va por su cuenta (desde la 0.4.0): no usa Definitive Edition y no es compatible con ella. Los choques vienen de dos mods que ocupan el mismo hueco libre: el mismo ID, fila de tabla, carpeta de escenario, fila de menú o bytes de código. Esta página dice qué necesita ZZF y qué deja libre.

## Versiones probadas

| Pieza | Versión | Estado |
|---|---|:-:|
| MHGU | 1.4.0, build `FB08F1D20FD1204FE7070672777F869B` | ![obligatorio](https://img.shields.io/badge/-required-c0392b?style=flat-square) |
| MHGU Recomp | 0.22.4 | ![probado](https://img.shields.io/badge/-test%20bench-f5b93a?style=flat-square) |
| Magnet Spike + Tonfa (403JT) | v0.5.2 | ![obligatorio](https://img.shields.io/badge/-required-c0392b?style=flat-square) |
| MHGU Definitive Edition | ninguna | ![no compatible](https://img.shields.io/badge/-not%20compatible-555?style=flat-square) |

ZZF se queda en estas versiones a propósito: no tiene que seguir cada versión de Recomp ni de Magnet Spike + Tonfa, y solo pasa a una nueva después de probarla. En `log.txt`, busca:

- `zzf: <versión> on, stand-alone (no Definitive Edition)`: ZZF está funcionando.
- `zzf: <versión> off: Definitive Edition or another monster mod is installed`: ZZF encontró Definitive Edition (5.0.0 o posterior) u otro mod que sube el número de monstruos del juego (comprueba ese número al arrancar; un mod que solo cambia monstruos no se nota). Los dos usarían los mismos huecos de monstruo nuevos, así que ZZF no cambia nada. Quita Definitive Edition ([INSTALL.es.md](INSTALL.es.md), *Si vienes de Definitive Edition*).
- `zzf: title: ZZF's picture ready`: la pantalla de Pulsa A mostrará el título de ZZF. Si una línea `zzf: title:` dice que sale el título del juego, otro mod (o un cambio de Recomp) se cruzó: ZZF sigue funcionando, con el título del juego. Infórmanos con tu `log.txt`.
- `zzf: <versión> off: the game's monster lookup ... is not what ZZF expects`: otro mod cambió el código que ZZF comprueba. Prueba sin otros mods e informa del problema.

**En línea.** Todos los jugadores de una sala necesitan las mismas versiones de Recomp, Magnet Spike + Tonfa y ZZF, y nadie puede usar Definitive Edition.

**Idioma.** Los textos de ZZF dentro del juego siguen el idioma del juego (sus líneas en `log.txt` siempre salen en inglés). Con Magnet Spike + Tonfa v0.5.2 y el juego en español, los textos de Magnet Spike en la tienda salen en español, y ZZF pone en español los nombres y descripciones de las Tonfa (algunos nombres de Frontier se quedan como están). ZZF también da a cada arma de Magnet Spike una descripción propia, en inglés o en español. ZZF reconoce la v0.5.2 palabra por palabra: con cualquier otra versión de Magnet Spike + Tonfa deja los textos de ese mod como están, en inglés, hasta que una actualización de ZZF se pruebe con ella.

## Huecos que ZZF deja libres

| Qué | Lo usa | ZZF |
|---|---|---|
| IDs de archivo `0x1f000`–`0x1f7ff` | Magnet Spike + Tonfa | No los usa |
| Tipos de equipo 12 y 25 | Magnet Spike y Tonfa | No los usa |
| Filas del menú de la Caja de objetos | Otros mods | Se comprueban antes de añadir una fila |

Los rangos exactos de IDs de ZZF se publican aquí con la primera versión que los use, y después nunca se mueven. Cada ID que usa ZZF se apunta antes en [`allocations.toml`](allocations.toml), que el CI comprueba contra el juego y Magnet Spike.

## Sin probar

Emuladores, una Switch real y mods distintos de los de arriba. Los informes son bienvenidos: [abre una incidencia](https://github.com/swogvex/MHGU-ZZF/issues/new?template=bug_report.yml) con tu lista completa de mods y tu `log.txt`.
