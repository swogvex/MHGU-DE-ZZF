<p align="center"><img src="assets/branding/logo.png" width="560" alt="Monster Hunter Generations Ultimate ZZF Hunting Legacy"></p>
<p align="center"><b>Monster Hunter Frontier, dentro de Generations Ultimate</b></p>
<p align="center"><img src="https://img.shields.io/badge/status-pre--alpha-orange" alt="Estado: pre-alfa"> <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0--or--later-blue" alt="Licencia: GPL-3.0-or-later"></a> <img src="https://img.shields.io/badge/MHGU-1.4.0-c0392b" alt="MHGU 1.4.0"> <img src="https://img.shields.io/badge/runs%20on-MHGU%20PC%20Recomp-555" alt="Funciona en MHGU PC Recomp"> <a href="https://github.com/swogvex/MHGU-ZZF/actions/workflows/ci.yml?query=branch%3Amain"><img src="https://github.com/swogvex/MHGU-ZZF/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI"></a> <a href="https://discord.gg/Gqjgq5bZWg"><img src="https://img.shields.io/badge/Discord-entrar-5865F2" alt="Entra en el servidor de Discord"></a></p>
<p align="center"><a href="README.md">English</a> · <b>Español</b></p>
<p align="center"><a href="#cómo-funciona">Cómo funciona</a> · <a href="#monstruos">Monstruos</a> · <a href="#nuevas-formas-de-cazar">Armas y estilos</a> · <a href="#instalar">Instalar</a> · <a href="#hoja-de-ruta">Hoja de ruta</a> · <a href="#colaborar">Colaborar</a></p>

MHGU ZZF (Zenith Zone Frontier) es una expansión no oficial y gratuita para Monster Hunter Generations Ultimate en [MHGU Recomp](https://github.com/morerokk/MHGURecomp) que añade el contenido de Monster Hunter Frontier: sus tipos de arma (Magnet Spike y Tonfa incluidas), sus monstruos (completos, con sus movimientos, efectos, música, misiones, equipo y Notas de cazador), sus mapas y Mezeporta. Añade, nunca sustituye: el juego base queda intacto.

> [!IMPORTANT]
> ZZF lo hace una sola persona. Los problemas de ZZF se comunican aquí, nunca a Definitive Edition, MHGU Recomp ni 403JT.

## Cómo funciona

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/how-it-works-dark.es.svg">
  <img src="assets/readme/how-it-works-light.es.svg" width="100%" alt="Cómo funciona. 1, tus archivos: MHGU 1.4.0, MHGU Recomp y los archivos del jugador. 2, INSTALL-ZZF.bat los comprueba y crea un solo mod. 3, a jugar. UPDATE-ZZF.bat trae cada versión nueva y nunca toca la partida">
</picture>

ZZF es un solo mod que funciona por sí mismo sobre MHGU Recomp. El zip contiene el trabajo propio de ZZF; los archivos que son de Capcom o de otros autores los pone cada jugador, y el instalador los comprueba uno a uno.

<details>
<summary><b>¿Qué ha cambiado desde la 0.1.0?</b></summary>

La 0.1.0 fue un primer paso dentro de otro mod. Ahora ZZF es un mod propio:

| | 0.1.0 | Desde la 0.5.0 |
|---|---|---|
| **Necesita** | Definitive Edition y el Magnet Spike + Tonfa de 403JT | Ninguno de los dos: ZZF funciona sin ellos, nunca a su lado |
| **Construido sobre** | Definitive Edition | [mhgu-mods](https://github.com/super-wzk/mhgu-mods), con cambios propios de ZZF |
| **Añade** | Nada todavía, solo una línea en `log.txt` | Un monstruo, tres tipos de arma, seis estilos, equipo y misiones |
| **Se instala** | A mano, tercero en el orden de carga | Con `INSTALL-ZZF.bat`, todo en una carpeta |
| **Se actualiza** | A mano | Con `UPDATE-ZZF.bat` |

Para pasar de la 0.1.0: [Si vienes de Definitive Edition](INSTALL.es.md#si-vienes-de-definitive-edition).
</details>

## Monstruos

<table>
<tr>
<td align="center" valign="top" width="110"><a href="MONSTERS.es.md#voljang"><img src="assets/monsters/voljang.png" width="72" alt=""><br>Voljang</a></td>
<td align="center" valign="top" width="110"><a href="MONSTERS.es.md#howling-zinogre"><img src="assets/monsters/howling_zinogre.png" width="72" alt=""><br>Howling Zinogre</a></td>
</tr>
</table>

Cada monstruo llega completo, con sus misiones, materiales, equipo y Notas de cazador. Los detalles están en **[MONSTERS.es.md](MONSTERS.es.md)**.

Frontier se abre junto al juego base y crece con él:

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/way-up-dark.es.svg">
  <img src="assets/readme/way-up-light.es.svg" width="100%" alt="El camino. Frontier se abre junto al juego base: Frontier Bajo tras Aldea 2 estrellas, previsto; Frontier Alto con el rango alto, Voljang en Campamento 7 estrellas; Frontier G con el rango G, Voljang en G4; Supremacía y Zenith tras G4, previsto">
</picture>

## Nuevas formas de cazar

- **Tres tipos de arma:** Magnet Spike, Tonfa y Accel Axe, cada uno con armas para forjar y mejorar hasta el rango G.
- **Seis estilos Extreme:** gran espada, espadas dobles, espada larga, hacha espada, espada y escudo y lanza pistola.
- **Todos los idiomas de MHGU**, siempre el que tenga puesto el juego.

## Instalar

1. Instala **MHGU Recomp** con tu propia copia de MHGU 1.4.0.
2. Consigue los **archivos del jugador** (más abajo).
3. Extrae el zip de ZZF, abre **`INSTALL-ZZF.bat`** y a jugar.

**El DLC gratuito se añade solo:** MHGU Recomp pone en la partida las 125 misiones de evento, los 40 desafíos y los lotes de objetos. No hay que descargar ni añadir nada.

Todos los pasos están en **[INSTALL.es.md](INSTALL.es.md)**, y las versiones probadas en [COMPATIBILITY.es.md](COMPATIBILITY.es.md).

### Archivos del jugador: dos opciones

Las versiones de ZZF no llevan archivos de Capcom, así que los archivos del jugador van aparte:

| | Para quién | Cómo |
|---|---|---|
| **1 · Hacerlos** | Para quien no le importe usar unas cuantas herramientas | [Hacer los archivos uno mismo](INSTALL.es.md#hacer-los-archivos-del-jugador-uno-mismo), paso a paso |
| **2 · La página de archivos** | Para quien le dé pereza, o no los encuentre o no pueda hacerlos | Una página web para encontrarlos: [ZZF Hunting Legacy](https://zzf-hunting-legacy.vercel.app/). La contraseña está en [Discord](https://discord.gg/Gqjgq5bZWg) |

En los dos casos, el juego tiene que ser una copia propia.

> [!WARNING]
> - **Haz primero una copia de tu partida.** Quita ZZF solo con [UNINSTALL.es.md](UNINSTALL.es.md): borrar la carpeta mientras llevas, guardas o tienes equipo de ZZF en un set de equipo hace que el juego se cierre o que el cazador no cargue.
> - **En línea:** todo el grupo necesita las mismas versiones de Recomp y ZZF, y los mismos archivos del jugador.

## Hoja de ruta

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/roadmap-dark.es.svg">
  <img src="assets/readme/roadmap-light.es.svg" width="100%" alt="Hoja de ruta. Hecho: de la 0.1 a la 0.4 los cimientos, 0.5.0 Voljang con tres tipos de arma y seis estilos. Siguiente: 0.6.0 primeros mapas, misiones y armas nuevas. Previsto: 0.7.0 Mezeporta y equipo de felyne, 0.8.0 y siguientes más monstruos, 1.0.0 el viaje completo">
</picture>

Una versión solo sale después de la prueba en el juego a **30 y 60 FPS**, las comprobaciones automáticas y una revisión que intenta romperla. Lo que trajo cada una está en el [CHANGELOG](CHANGELOG.md) (en inglés).

## Colaborar

- **¿Un fallo o una idea?** Abre una [incidencia](../../issues/new/choose), o mira antes [SUPPORT.md](SUPPORT.md).
- **¿Probar o programar?** Empieza por [CONTRIBUTING.md](CONTRIBUTING.md) y la [guía para probadores](docs/testing/TESTERS.md).
- **¿Modelos propios?** El zip trae un [conversor de modelos](converter/README.md#conversor-de-modelos-de-zzf) opcional para armas y armaduras `.glb`.
- **¿Hablar o buscar grupo?** Entra en el [servidor de Discord](https://discord.gg/Gqjgq5bZWg).
- **¿Un problema de seguridad?** Sigue [SECURITY.md](SECURITY.md), nunca una incidencia pública.

## Créditos

ZZF se apoya en [MHGU Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition) (Scrimas; la pantalla de título de ZZF viene de su código GPL), [MHGU Recomp](https://github.com/morerokk/MHGURecomp) (morerokk), [mhgu-mods](https://github.com/super-wzk/mhgu-mods) (super-wzk y colaboradores: la base sobre la que se construye ZZF), [Magnet Spike + Tonfa](https://github.com/403JT/MHGURecomp-Magnet-Spike) (403JT), [Forge](https://github.com/Fexty12573/forge) (Fexty), [ReFrontier](https://github.com/Houmgaor/ReFrontier) (Houmgaor, mhvuze), el [MHFrontier Blender Add-on](https://github.com/Houmgaor/MHFrontier-Blender-Addon) (Houmgaor) y la comunidad de la [wiki MHGU Modding](https://github.com/RTHKKona/MHGU-Modding/wiki). Detalles en [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Licencia

GNU General Public License v3.0 o posterior: ver [LICENSE](LICENSE). ZZF es un proyecto de fans sin ánimo de lucro, sin relación con Capcom, Nintendo ni los autores de Definitive Edition, MHGU Recomp y Magnet Spike + Tonfa. «Monster Hunter» es una marca de Capcom. El repositorio no contiene código, recursos, claves ni partidas del juego; los datos del juego son de sus dueños.
