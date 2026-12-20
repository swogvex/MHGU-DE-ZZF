<div align="center">

# Instalar

[English](INSTALL.md) · **Español**

</div>

> [!NOTE]
> ZZF 0.1.0 todavía no añade contenido. Comprueba que funciona junto a una versión de Definitive Edition con la que se probó y escribe una línea en `log.txt`. Esta guía instala todo lo que ZZF necesita debajo, así que ya puedes jugar a Definitive Edition y a las armas de Frontier; las versiones siguientes añaden el contenido de Frontier encima.

```mermaid
flowchart LR
  A["Tu MHGU 1.4.0"] --> B["1 · MHGU Recomp"] --> C["2 · Definitive Edition"] --> D["3 · Magnet Spike + Tonfa"] --> E["4 · ZZF"]
  classDef next fill:#2a1238,stroke:#c13cff,color:#fff
  class E next
```

## Antes de empezar

- [ ] Windows 10 u 11 de 64 bits, con una tarjeta gráfica compatible con Vulkan 1.2.
- [ ] Tu **propia** copia de Monster Hunter Generations Ultimate con la actualización **1.4.0**. Nunca descargues archivos del juego.
- [ ] Una copia de seguridad de tu partida, fuera de las carpetas del juego.

## 1. MHGU Recomp

1. Descarga la última versión de [MHGU Recomp](https://github.com/morerokk/MHGURecomp/releases) y extráela en la carpeta que quieras.
2. Extrae `exefs` y `romfs` de **tu** juego con la actualización 1.4.0 aplicada (lo explica el README de Recomp; en Ryujinx: clic derecho en el juego, *Extract Data*).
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

## 2. Definitive Edition

Sigue la [guía de instalación de Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition#install). Con Recomp, su carpeta va en `mods\MHGU Definitive Edition`.

## 3. Magnet Spike + Tonfa

Sigue el [INSTALL.md de 403JT](https://github.com/403JT/MHGURecomp-Magnet-Spike/blob/main/INSTALL.md). Su carpeta va en `mods\Magnet-Spike`.

## 4. ZZF

Extrae la carpeta `MHGU-DE-ZZF` de la versión publicada dentro de `mods\` (la 0.1.0 usa ese nombre; las siguientes usan `MHGU-ZZF`). Tiene una carpeta `romfs` con los archivos de ZZF. Después comprueba que `mods\load_order.txt` tiene, en este orden:

```text
MHGU Definitive Edition
Magnet-Spike
MHGU-DE-ZZF
```

Abre el juego una vez, ciérralo y abre `log.txt`. Busca esta línea:

```text
[forge] [INFO] zzf: 0.1.0 on, beside Definitive Edition 5.0.0 (...)
```

Si pone `off`, mira [COMPATIBILITY.es.md](COMPATIBILITY.es.md): ZZF no encontró una versión de Definitive Edition con la que se probó, y no cambia nada. Si no hay ninguna línea `zzf:`, ZZF no se cargó: revisa el nombre de la carpeta y su línea en `load_order.txt`.

## Actualizar

1. Haz una copia de seguridad de tu partida.
2. Lee las notas de la versión: dicen qué versiones de Definitive Edition y Recomp necesita la actualización.
3. Borra la carpeta `MHGU-DE-ZZF` antigua y después extrae la nueva. Nunca copies una versión nueva encima de una antigua.

## ¿Algo ha ido mal?

Mira [SUPPORT.md](SUPPORT.md). Incluye tu `log.txt` cuando informes de un problema.
