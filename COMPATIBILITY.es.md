<div align="center">

# Compatibilidad

[English](COMPATIBILITY.md) · **Español**

</div>

ZZF añade al juego y nunca sustituye un archivo del juego base. Va por su cuenta: no usa Definitive Edition y no es compatible con ella. Los choques vienen de dos mods que ocupan el mismo hueco libre: el mismo ID, fila de tabla, carpeta de escenario, fila de menú o bytes de código. Esta página dice qué necesita ZZF y qué deja libre.

## Versiones probadas

| Pieza | Versión | Estado |
|---|---|:-:|
| MHGU | 1.4.0, build `FB08F1D20FD1204FE7070672777F869B` | ![obligatorio](https://img.shields.io/badge/-required-c0392b?style=flat-square) |
| MHGU Recomp | 0.22.4 | ![probado](https://img.shields.io/badge/-test%20bench-f5b93a?style=flat-square) |
| Archivos del jugador | los 170 archivos que ZZF no puede incluir ([INSTALL.es.md](INSTALL.es.md), apartado 2); SHA-256 en [`player-files.sha256`](installer/player-files.sha256) | ![obligatorio](https://img.shields.io/badge/-required-c0392b?style=flat-square) |
| SDK de MHGU | mhgu-mods `bb7437a` con los cambios de ZZF (`sdk/zzf.patch`), en el zip de ZZF | ![obligatorio](https://img.shields.io/badge/-required-c0392b?style=flat-square) |
| Magnet Spike + Tonfa (403JT) | ninguna | ![no compatible](https://img.shields.io/badge/-not%20compatible-555?style=flat-square) |
| MHGU Definitive Edition | ninguna | ![no compatible](https://img.shields.io/badge/-not%20compatible-555?style=flat-square) |

ZZF se queda en estas versiones a propósito: solo pasa a una nueva después de probarla. En `log.txt`, busca:

- `zzf: <versión> on`: ZZF está funcionando.
- `zzf: title: ZZF's picture ready`: la pantalla de Pulsa A mostrará el título de ZZF. Si una línea `zzf: title:` dice que sale el título del juego, otro mod (o un cambio de Recomp) se cruzó: ZZF sigue funcionando, con el título del juego. Infórmanos con tu `log.txt`.

**Nunca junto a ZZF:** Definitive Edition, el Magnet Spike + Tonfa de 403JT u otra copia de los plugins de mhgu-mods. Cambian el mismo código del juego. El instalador rechaza la primera y retira el segundo.

**En línea.** Todos los jugadores de una sala necesitan las mismas versiones de Recomp y ZZF y los mismos archivos del jugador.

**Vida de Voljang.** Está ajustada para el valor normal de MHGU Recomp, `HubHP = 1.5` (`[Village Quests]` en `mhgurecomp.ini`), que también afecta a Puños de fuego y El león que se tragó el sol. Las misiones nuevas de la 0.6.0 no dependen de él. Con otro valor, Voljang tendrá más o menos vida de la prevista; en una sala cuenta el valor del anfitrión.

**Idioma.** Los nombres, descripciones, listas de controles y avisos de caza de las armas y estilos de ZZF están en todos los idiomas que tiene MHGU, y siguen siempre el idioma de la partida ([INSTALL.es.md](INSTALL.es.md)). El francés, alemán, italiano y chino aún no los ha revisado nadie que los hable como lengua materna. Las líneas de ZZF en `log.txt` siempre salen en inglés.

## Qué añade ZZF, y sus números

| Qué | Números |
|---|---|
| Magnet Spike | tipo de arma 16, armas 4097 y 4098, y las propias de ZZF entre 50300 y 50399 |
| Tonfa | tipo de arma 17, armas 4353 y 4354, y las propias de ZZF entre 50000 y 50299 |
| Accel Axe | tipo de arma 18, armas 4609 a 4611 y 4865 a 4867 |
| Equipo de Voljang | armas 13530, 24735, 24741, 24750 y 24756, y la Accel Axe propia de ZZF, 50400; armaduras 11877 y 11878 |
| Equipo de Zinogre | Tonfa 50170 y la Accel Axe propia de ZZF, 50401 |
| Mapas | 71 (Ruinas del fuerte) y 72 (arena volcánica) |
| Misiones | 11000011 y 11000012, y las propias de ZZF, 11020011 a 11020013 |
| Estilos Extreme | estilos 10 a 15: gran espada, espadas dobles, espada larga, hacha espada, espada y escudo, lanza pistola |

Salvo las armas, los mapas y las misiones propios de ZZF y el equipo de Voljang, son los números de mhgu-mods, así que en ellos sus partidas y las de ZZF coinciden. mhgu-mods solo no conoce el equipo propio de ZZF: no juegues sin ZZF una partida que lo tenga. Las armas y los objetos se guardan en la carpeta de partidas en `mhgu-sdk-<hueco>.json`, junto a la partida del juego; las armaduras van en la propia partida del juego, así que sigue [UNINSTALL.es.md](UNINSTALL.es.md) antes de quitar ZZF.

## Sin probar

Emuladores, una Switch real y mods distintos de los de arriba. Los informes son bienvenidos: [abre una incidencia](https://github.com/swogvex/MHGU-ZZF/issues/new?template=bug_report.yml) con tu lista completa de mods y tu `log.txt`.
