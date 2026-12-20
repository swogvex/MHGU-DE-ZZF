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
| **B · Limpiar primero** | Quieres conservar tu progreso | Todo menos los objetos y el equipo de ZZF |
| **C · Herramienta de desinstalación** | Desde la versión que la incluya | Lo mismo que B, pero lo hace la herramienta, con una copia antes |

### A · Restaurar una copia

1. Cierra el juego.
2. Quita la carpeta `MHGU-ZZF` de `mods\` y su línea de `mods\load_order.txt`.
3. Vuelve a poner tus copias de `system` y `system_backup` en tu carpeta de partidas.

### B · Limpiar primero

Con ZZF **todavía instalado**:

1. Equípate un arma y una armadura del juego base.
2. Borra todos los sets de equipo que usen equipo de ZZF.
3. Vende todas las armas y armaduras de ZZF desde la Caja de equipo.
4. Guarda, cierra el juego y después quita la carpeta `MHGU-ZZF` y su línea en `load_order.txt`.

El archivo de guardado propio de ZZF se queda en la carpeta de partidas: consérvalo si piensas volver.

### C · Herramienta de desinstalación

ZZF tendrá una herramienta que hace la copia y quita el equipo de ZZF por ti. Mientras tanto, usa A o B.

## Carpetas que dejó el instalador

`INSTALL-ZZF.bat` guarda lo que sustituyó como `<nombre>.backup-<fecha-hora>` en `mods\`. Para volver a lo que tenías antes de una instalación, cierra el juego, borra las carpetas nuevas `Magnet-Spike` y `MHGU-ZZF`, quita `.backup-<fecha-hora>` del nombre de las carpetas antiguas y haz lo mismo con `load_order.txt.backup-<fecha-hora>`. Si no, puedes borrarlas.

## Quitar Magnet Spike o volver a Definitive Edition

ZZF necesita Magnet Spike + Tonfa: desinstala primero ZZF y después sigue [la guía de 403JT](https://github.com/403JT/MHGURecomp-Magnet-Spike/blob/main/INSTALL.md).

ZZF y Definitive Edition nunca funcionan juntos. Para volver a jugar con Definitive Edition, desinstala primero ZZF (forma A o B) y después instala [Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition#install).
