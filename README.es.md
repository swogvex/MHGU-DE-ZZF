<p align="center"><img src="assets/branding/logo.png" width="560" alt="Monster Hunter Generations Ultimate ZZF Hunting Legacy"></p>
<p align="center"><b>Monster Hunter Frontier, dentro de Generations Ultimate</b></p>
<p align="center"><img src="https://img.shields.io/badge/status-pre--alpha-orange" alt="Estado: pre-alfa"> <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0--or--later-blue" alt="Licencia: GPL-3.0-or-later"></a> <img src="https://img.shields.io/badge/MHGU-1.4.0-c0392b" alt="MHGU 1.4.0"> <img src="https://img.shields.io/badge/runs%20on-MHGU%20PC%20Recomp-555" alt="Funciona en MHGU PC Recomp"> <a href="https://github.com/swogvex/MHGU-ZZF/actions/workflows/ci.yml?query=branch%3Amain"><img src="https://github.com/swogvex/MHGU-ZZF/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI"></a> <a href="https://discord.gg/Gqjgq5bZWg"><img src="https://img.shields.io/badge/Discord-entrar-5865F2" alt="Entra en el servidor de Discord"></a></p>
<p align="center"><a href="README.md">English</a> · <b>Español</b></p>
<p align="center"><a href="#hoja-de-ruta">Hoja de ruta</a> · <a href="#cómo-funciona">Cómo funciona</a> · <a href="#monstruos">Monstruos</a> · <a href="#instalar">Instalar</a> · <a href="COMPATIBILITY.es.md">Compatibilidad</a> · <a href="#colaborar">Colaborar</a></p>

MHGU ZZF (Zenith Zone Frontier) es una expansión no oficial y gratuita para Monster Hunter Generations Ultimate en [MHGU Recomp](https://github.com/morerokk/MHGURecomp) que añade el contenido de Monster Hunter Frontier: sus tipos de arma (Magnet Spike y Tonfa incluidas), sus monstruos (completos, con sus movimientos, efectos, música, misiones, equipo y notas de cazador), sus mapas y Mezeporta. Añade, nunca sustituye: el juego base queda intacto.

> [!IMPORTANT]
> ZZF lo hace una sola persona. Informa de los problemas de ZZF aquí, nunca a Definitive Edition, MHGU Recomp ni 403JT.

## Hoja de ruta

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/roadmap-dark.es.svg">
  <img src="assets/readme/roadmap-light.es.svg" width="100%" alt="Hoja de ruta: Fase 0, medición de FPS 0.0.x, 0.1.0 Tonfa y Magnet Spike, 0.2.0 español, 0.3.0 progresión, 0.4.0 base propia y 0.5.0 Voljang y Accel Axe hechos; 0.6.0 mapa y misiones nuevas en curso; después 0.7.0 Mezeporta, 0.8.0 y siguientes paquetes de monstruos, 1.0.0 recorrido completo">
</picture>

Cada versión solo sale cuando supera la prueba en el juego a **30 y 60 FPS**, las comprobaciones automáticas y una revisión que intenta romperla. La 0.5.0 trae con ella de la 0.2.0 a la 0.4.0.

## Cómo funciona

ZZF va por su cuenta sobre [mhgu-mods](https://github.com/super-wzk/mhgu-mods): no necesita Definitive Edition ni funciona a su lado.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/how-it-works-dark.es.svg">
  <img src="assets/readme/how-it-works-light.es.svg" width="100%" alt="Tu MHGU 1.4.0 funciona en MHGU Recomp con mhgu-mods y ZZF; el instalador comprueba los archivos del jugador que añades y lo pone todo en un solo mod; UPDATE-ZZF.bat trae las versiones siguientes; lo que añade ZZF se guarda en su propio archivo">
</picture>

Frontier va como un segundo camino junto al juego base: se abre tras las misiones de aldea de 2★ y crece a medida que subes, hasta Supremacía y Zenith después de G★4.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/readme/two-tracks-dark.es.svg">
  <img src="assets/readme/two-tracks-light.es.svg" width="100%" alt="Dos recorridos: el juego base va por Rango Bajo, Alto y G; Frontier Bajo se abre tras el pueblo 2 estrellas, Frontier Alto con el Rango Alto, Frontier G con G1 estrella, luego Supremacía y Zenith">
</picture>

## Monstruos

| Monstruo | Desde | Misiones | Equipo |
|---|:-:|---|---|
| **Voljang** | 0.5.0 | «Puños de fuego» (Gremio 7★), «El león que se tragó el sol» (Gremio G★4) | Seis armas y dos armaduras, para los dos cuerpos |

Cada monstruo llega completo: misiones, materiales, recompensas, Notas del cazador, equipo y textos en todos los idiomas de MHGU.

## Nuevas formas de cazar

- **Tres tipos de arma:** Magnet Spike, Tonfa y Accel Axe, cada uno con sus armas para forjar y mejorar hasta Rango G.
- **Seis estilos Extreme:** gran espada, espadas dobles, espada larga, hacha espada, espada y escudo y lanza pistola.

## Instalar

1. Instala **MHGU Recomp** con tu propia copia de MHGU 1.4.0.
2. Consigue los **archivos del jugador**, los que ZZF no puede incluir.
3. Extrae el zip de ZZF, abre **`INSTALL-ZZF.bat`** y juega.

Todos los pasos en [INSTALL.es.md](INSTALL.es.md). Para las versiones siguientes, abre `UPDATE-ZZF.bat`: tu partida se queda como está.

> [!WARNING]
> - **Haz primero una copia de seguridad de tu partida.** Quita ZZF solo con [UNINSTALL.es.md](UNINSTALL.es.md): borrar la carpeta mientras llevas, guardas o tienes equipo de ZZF en un set de equipo hace que el juego se cierre o que el cazador no cargue.
> - **En línea:** todo el grupo necesita las mismas versiones de Recomp y ZZF.

## Añade tus propios modelos

El zip trae también un [conversor de modelos](converter/README.md#conversor-de-modelos-de-zzf) opcional: quien quiera añadir modelos puede convertir armas y armaduras `.glb` en archivos que lee el juego. No hace falta para jugar.

## Colaborar

- **¿Has encontrado un fallo o tienes una idea?** Abre una [incidencia](../../issues/new/choose).
- **¿Quieres probar o programar?** Empieza por [CONTRIBUTING.md](CONTRIBUTING.md) y la [guía para probadores](docs/testing/TESTERS.md).
- **¿Quieres hablar o buscar grupo?** Entra en el [servidor de Discord](https://discord.gg/Gqjgq5bZWg).
- **¿Un problema de seguridad?** Sigue [SECURITY.md](SECURITY.md), nunca una incidencia pública.

## Créditos

ZZF se apoya en [MHGU Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition) (Scrimas; la pantalla de título de ZZF viene de su código GPL), [MHGU Recomp](https://github.com/morerokk/MHGURecomp) (morerokk), [mhgu-mods](https://github.com/super-wzk/mhgu-mods) (super-wzk y colaboradores: la base sobre la que se construye ZZF), [Magnet Spike + Tonfa](https://github.com/403JT/MHGURecomp-Magnet-Spike) (403JT), [Forge](https://github.com/Fexty12573/forge) (Fexty), [ReFrontier](https://github.com/Houmgaor/ReFrontier) (Houmgaor, mhvuze), el [MHFrontier Blender Add-on](https://github.com/Houmgaor/MHFrontier-Blender-Addon) (Houmgaor) y la comunidad de la [wiki MHGU Modding](https://github.com/RTHKKona/MHGU-Modding/wiki). Detalles en [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Licencia

GNU General Public License v3.0 o posterior: ver [LICENSE](LICENSE). ZZF es un proyecto de fans sin ánimo de lucro, sin relación con Capcom, Nintendo ni los autores de Definitive Edition, MHGU Recomp y Magnet Spike + Tonfa. «Monster Hunter» es una marca de Capcom. El repositorio no contiene código, recursos, claves ni partidas del juego; los datos del juego son de sus dueños.
