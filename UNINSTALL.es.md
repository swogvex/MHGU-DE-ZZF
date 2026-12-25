<div align="center">

# Desinstalar con seguridad

[English](UNINSTALL.md) · **Español**

</div>

> [!CAUTION]
> El juego sin ZZF no puede leer el equipo de ZZF. Quitar la carpeta de ZZF mientras llevas, guardas o tienes equipo de ZZF en un set de equipo **hace que el juego se cierre o que el cazador no cargue**.

> [!NOTE]
> ZZF 0.1.0 no añade equipo ni cambia nada de tu partida. Para quitarlo, cierra el juego, borra la carpeta `MHGU-DE-ZZF` de `mods\` y quita su línea de `mods\load_order.txt`. Las formas de abajo son para las versiones que añaden equipo.

## Elige una forma

| Forma | Cuándo | Qué conservas |
|---|---|---|
| **A · Restaurar una copia** | Tienes una copia de antes de ZZF | Todo hasta la copia; lo que hiciste después se pierde |
| **B · Limpiar primero** | Quieres conservar tu progreso | Lo que cabe en el juego base: ni el equipo de ZZF ni lo que pase de sus límites (paso 4) |
| **C · Herramienta de desinstalación** | Desde la versión que la incluya | Lo mismo que B, pero lo hace la herramienta, con una copia antes |

### A · Restaurar una copia

1. Cierra el juego.
2. Quita la carpeta `MHGU-ZZF` de `mods\` y su línea de `mods\load_order.txt`.
3. Vuelve a poner tus copias de `system` y `system_backup` en tu carpeta de partidas, y saca de ella todos los archivos `mhgu-sdk-*`.

### B · Limpiar primero

Con ZZF **todavía instalado**:

1. Equípate un arma y una armadura del juego base.
2. Borra todos los sets de equipo que usen equipo de ZZF, y deshaz el aspecto de ZZF que hayas puesto a otra pieza de armadura.
3. Vende todas las armas y armaduras de ZZF desde la Caja de equipo.
4. Vuelve a los límites del juego base: 99 de cada objeto por hueco, 2300 huecos de objetos, 2000 piezas de equipo y 40 sets de equipo. El juego sin ZZF no ve lo que pase de ahí.
5. Guarda, cierra el juego y después quita la carpeta `MHGU-ZZF` y su línea en `load_order.txt`.

Los archivos `mhgu-sdk-<hueco>.json` de la carpeta de partidas tienen lo que añade ZZF: consérvalos si piensas volver, y cópialos y restáuralos siempre junto a `system`. Las copias automáticas de Recomp no los incluyen.

### C · Herramienta de desinstalación

ZZF tendrá una herramienta que hace la copia y quita el equipo de ZZF por ti. Mientras tanto, usa A o B.

## Carpetas que dejó el instalador

`INSTALL-ZZF.bat` guarda lo que sustituyó en `zzf-backups\<fecha-hora>`, junto a `mhgurecomp.exe`. Para volver a lo que tenías antes de una instalación, cierra el juego, borra la carpeta nueva `MHGU-ZZF` de `mods\` y mueve a `mods\` lo que haya en esa carpeta de copias. Si no, puedes borrarla. Borra también `UPDATE-ZZF.bat`.

## Volver a Definitive Edition

ZZF y Definitive Edition nunca funcionan juntos. Para volver a jugar con Definitive Edition, desinstala primero ZZF (forma A o B) y después instala [Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition#install).
