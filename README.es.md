<p align="center"><img src="assets/branding/logo.png" width="560" alt="Monster Hunter Generations Ultimate ZZF Hunting Legacy"></p>
<p align="center"><b>Monster Hunter Frontier, dentro de Generations Ultimate</b></p>
<p align="center"><img src="https://img.shields.io/badge/status-pre--alpha-orange" alt="Estado: pre-alfa"> <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0--or--later-blue" alt="Licencia: GPL-3.0-or-later"></a> <img src="https://img.shields.io/badge/MHGU-1.4.0-c0392b" alt="MHGU 1.4.0"> <a href="https://github.com/Scrimas/MHGU-Definitive-Edition"><img src="https://img.shields.io/badge/requires-Definitive%20Edition%206.0.1-8e44ad" alt="Requiere Definitive Edition 6.0.1"></a> <img src="https://img.shields.io/badge/runs%20on-MHGU%20PC%20Recomp-555" alt="Funciona en MHGU PC Recomp"> <a href="https://github.com/swogvex/MHGU-DE-ZZF/actions/workflows/ci.yml?query=branch%3Amain"><img src="https://github.com/swogvex/MHGU-DE-ZZF/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI"></a></p>
<p align="center"><a href="README.md">English</a> · <b>Español</b></p>
<p align="center"><a href="#hoja-de-ruta">Hoja de ruta</a> · <a href="#cómo-funciona">Cómo funciona</a> · <a href="#monstruos">Monstruos</a> · <a href="#instalar">Instalar</a> · <a href="COMPATIBILITY.es.md">Compatibilidad</a> · <a href="#colaborar">Colaborar</a></p>

ZZF (Zenith Zone Frontier) es una expansión no oficial y gratuita para [MHGU Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition) que añade el contenido de Monster Hunter Frontier: sus tipos de arma, sus monstruos (completos, con sus movimientos, misiones, equipo y notas de cazador), sus mapas y Mezeporta. Añade, nunca sustituye: el juego base y Definitive Edition quedan intactos.

> [!NOTE]
> **La versión 0.1.0 todavía no añade contenido.** Comprueba que funciona junto a una Definitive Edition probada y lo dice en `log.txt`. El contenido de Frontier llega en versiones posteriores.

> [!IMPORTANT]
> ZZF lo hace una sola persona y el autor de Definitive Edition no le da soporte. Informa de los problemas de ZZF aquí, nunca a Definitive Edition.

## Hoja de ruta

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/roadmap-dark.svg">
  <img src="assets/readme/roadmap-light.svg" width="100%" alt="Hoja de ruta: Fase 0, la medición de FPS 0.0.x y la 0.1.0 Tonfa y Magnet Spike hechas; después 0.2.0 español, 0.3.0 progresión, 0.4.0 Accel Axe, un paso previo con las herramientas de Frontier, 0.5.0 primer monstruo, 0.6.0 primer mapa, 0.7.0 Mezeporta, 0.8.0 y siguientes paquetes de monstruos, 1.0.0 recorrido completo">
</picture>

Cada versión es pequeña y solo sale cuando supera la prueba en el juego a **30 y 60 FPS**, las comprobaciones automáticas y una revisión que intenta romperla.

## Cómo funciona

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/how-it-works-dark.svg">
  <img src="assets/readme/how-it-works-light.svg" width="100%" alt="ZZF se carga en tercer lugar, después de Definitive Edition y de Magnet Spike y Tonfa, sobre tu propio MHGU 1.4.0; los archivos de Frontier de tu PC se convierten en datos locales para ZZF; cada mod tiene su propio archivo de guardado">
</picture>

Frontier va como un segundo camino junto al juego base: se abre tras las misiones de aldea de 3★ y crece a medida que subes.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/two-tracks-dark.svg">
  <img src="assets/readme/two-tracks-light.svg" width="100%" alt="Juego base: rango bajo, alto y G. Frontier: primeras cacerías tras aldea 3 estrellas, monstruos de élite con rango alto, G y Zenith con rango G">
</picture>

## Monstruos

Todavía ninguno: el primer monstruo de Frontier llega en la 0.5.0. Cada uno aparecerá aquí cuando salga su versión.

<!-- Add one cell per released monster, five per row. Icons are fan art used with the artist's permission and
credited in THIRD_PARTY_NOTICES.md, never icons taken from a Capcom game:
<table>
<tr>
<td align="center"><img src="assets/monsters/Name.png" width="72" alt=""><br>Name</td>
</tr>
</table>
-->

## Instalar

1. Instala **MHGU Recomp** con tu propio volcado de MHGU 1.4.0.
2. Instala **[Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition#install)** y después **[Magnet Spike + Tonfa](https://github.com/403JT/MHGURecomp-Magnet-Spike/blob/main/INSTALL.md)** de 403JT.
3. Instala **ZZF** después de ellos.

Todos los pasos en [INSTALL.es.md](INSTALL.es.md).

> [!WARNING]
> - **Haz primero una copia de seguridad de tu partida.** Quita ZZF solo con [UNINSTALL.es.md](UNINSTALL.es.md): borrar la carpeta mientras llevas, guardas o tienes equipo de ZZF en un set de equipo hace que el juego se cierre o que el cazador no cargue.
> - **En línea:** todo el grupo necesita las mismas versiones de Recomp, Definitive Edition, Magnet Spike y ZZF.

## Colaborar

- **¿Has encontrado un fallo o tienes una idea?** Abre una [incidencia](../../issues/new/choose).
- **¿Quieres probar o programar?** Empieza por [CONTRIBUTING.md](CONTRIBUTING.md) y la [guía para probadores](docs/testing/TESTERS.md).
- **¿Un problema de seguridad?** Sigue [SECURITY.md](SECURITY.md), nunca una incidencia pública.

## Créditos

ZZF se apoya en [MHGU Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition) (Scrimas), [MHGU Recomp](https://github.com/morerokk/MHGURecomp) (morerokk), [Magnet Spike + Tonfa](https://github.com/403JT/MHGURecomp-Magnet-Spike) (403JT), [Forge](https://github.com/Fexty12573/forge) (Fexty), [ReFrontier](https://github.com/Houmgaor/ReFrontier) (Houmgaor, mhvuze), el [MHFrontier Blender Add-on](https://github.com/Houmgaor/MHFrontier-Blender-Addon) (Houmgaor) y la comunidad de la [wiki MHGU Modding](https://github.com/RTHKKona/MHGU-Modding/wiki). Detalles en [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Licencia

GNU General Public License v3.0 o posterior: ver [LICENSE](LICENSE). ZZF es un proyecto de fans sin ánimo de lucro, sin relación con Capcom, Nintendo ni los autores de Definitive Edition y MHGU Recomp. «Monster Hunter» es una marca de Capcom. El repositorio no contiene código, recursos, claves ni partidas del juego; los datos del juego son de sus dueños.
