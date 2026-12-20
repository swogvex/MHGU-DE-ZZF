<div align="center">

# Instalar

[English](INSTALL.md) · **Español**

</div>

> [!NOTE]
> Esta guía es para ZZF desde la 0.4.0, que va por su cuenta: **no** usa Definitive Edition. ¿Vas a instalar la 0.1.0 publicada, que funciona junto a Definitive Edition? Sigue [su propia guía](https://github.com/swogvex/MHGU-ZZF/blob/v0.1.0/INSTALL.md) (solo en inglés).

```mermaid
flowchart LR
  A["Tu MHGU 1.4.0"] --> B["1 · MHGU Recomp"] --> C["2 · Magnet Spike + Tonfa"] --> D["3 · ZZF"]
  classDef next fill:#2a1238,stroke:#c13cff,color:#fff
  class D next
```

## Antes de empezar

- [ ] Windows 10 u 11 de 64 bits, con una tarjeta gráfica compatible con Vulkan 1.2.
- [ ] Tu **propia** copia de Monster Hunter Generations Ultimate con la actualización **1.4.0**. Nunca descargues archivos del juego.
- [ ] Una copia de seguridad de tu partida, fuera de las carpetas del juego.
- [ ] **Sin Definitive Edition.** Desde la 0.4.0 nunca funcionan juntos: si Definitive Edition está en `mods\`, ZZF se queda apagado. Usa uno u otro.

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

MHGU no tiene opción de idioma dentro del juego: usa el idioma que le da Recomp. Para jugar en español, abre el juego con la variable `MHGU_LANG=es` (por ejemplo, un archivo `.bat` junto a `mhgurecomp.exe` con `set MHGU_LANG=es` y después `mhgurecomp.exe`). Con Magnet Spike + Tonfa v0.5.2, los textos de Magnet Spike en la tienda salen en español, y ZZF pone también en español los nombres y descripciones de las Tonfa, y una descripción propia para cada arma de Magnet Spike.
</details>

## 2. ZZF y Magnet Spike + Tonfa

Cierra el juego. Extrae el zip de ZZF entero en una carpeta nueva y vacía (no dentro de `mods\`), haz doble clic en `INSTALL-ZZF.bat` y, cuando lo pida, pega la carpeta de MHGU Recomp (la que tiene `mhgurecomp.exe`). Cuando diga que ha terminado, ya puedes borrar esa carpeta extraída. El instalador:

- descarga Magnet Spike + Tonfa, en la versión que indica [COMPATIBILITY.es.md](COMPATIBILITY.es.md), desde [la página de versiones de 403JT](https://github.com/403JT/MHGURecomp-Magnet-Spike/releases) y comprueba su huella SHA-256 antes de cambiar nada (se lo salta si esa versión ya está instalada);
- pone `Magnet-Spike` y `MHGU-ZZF` en `mods\` y las deja como las dos últimas líneas de `mods\load_order.txt`, con los demás mods en su orden;
- guarda lo que sustituye como `<nombre>.backup-<fecha-hora>` en `mods\` (las carpetas antiguas y una copia de `load_order.txt`); puedes borrarlas cuando el juego funcione;
- se para sin cambiar nada si el juego está abierto, si Definitive Edition está instalado o si la descarga no es la versión probada, y lo deja todo como estaba si un paso falla a medias.

Para hacerlo a mano: instala Magnet Spike + Tonfa con el [INSTALL.md de 403JT](https://github.com/403JT/MHGURecomp-Magnet-Spike/blob/main/INSTALL.md) en `mods\Magnet-Spike`, extrae la carpeta `MHGU-ZZF` del zip dentro de `mods\` y comprueba que `mods\load_order.txt` tiene, en este orden:

```text
Magnet-Spike
MHGU-ZZF
```

`MHGU-ZZF` tiene que ser la **última** línea: un mod cargado después de ZZF que enganche el mismo código del juego podría cerrar el juego; si va antes, ZZF lo ve y no toca ese código.

Abre el juego una vez, ciérralo y abre `log.txt`. Busca esta línea:

```text
[forge] [INFO] zzf: <versión> on, stand-alone (no Definitive Edition)
```

Si pone `off`, mira [COMPATIBILITY.es.md](COMPATIBILITY.es.md): ZZF encontró Definitive Edition u otro mod que sube el número de monstruos del juego, y no cambia nada. Si no hay ninguna línea `zzf:`, ZZF no se cargó: revisa el nombre de la carpeta y su línea en `load_order.txt`.

## Si vienes de Definitive Edition

1. Haz una copia de seguridad de tu partida.
2. Quítate la armadura y las armas de Definitive Edition antes de quitarla: [su README](https://github.com/Scrimas/MHGU-Definitive-Edition#install) avisa de que, si no, el juego se cierra.
3. Quita la carpeta `MHGU Definitive Edition` y su línea de `load_order.txt`, y la carpeta antigua `MHGU-DE-ZZF` si tenías ZZF 0.1.0.
4. Instala ZZF como arriba. Los monstruos, objetos y equipo de Definitive Edition no forman parte de ZZF.

## Actualizar

1. Haz una copia de seguridad de tu partida.
2. Lee las notas de la versión: dicen qué versiones de Recomp y de Magnet Spike + Tonfa necesita la actualización.
3. Extrae el zip nuevo en una carpeta nueva y vacía y abre su `INSTALL-ZZF.bat`: guarda la carpeta `MHGU-ZZF` antigua como copia y pone la nueva en su lugar. A mano: borra la carpeta `MHGU-ZZF` antigua y después extrae la nueva. Nunca copies una versión nueva encima de una antigua.

## ¿Algo ha ido mal?

Mira [SUPPORT.md](SUPPORT.md). Incluye tu `log.txt` cuando informes de un problema.
