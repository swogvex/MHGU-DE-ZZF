"""Write the README diagrams in assets/readme/: roadmap, how it works and the two tracks.

Light and dark, English and Spanish. Run after changing the roadmap:
``python tools/readme_svgs.py``.
"""

from pathlib import Path
from typing import Any

OUT = Path(__file__).resolve().parent.parent / "assets" / "readme"

THEMES = {
    "light": {
        "text": "#1f2328",
        "s": "#59636e",
        "card": "#f6f8fa",
        "cardl": "#d1d9e0",
        "acc": "#ddf4ff",
        "accl": "#0969da",
        "dat": "#fff8c5",
        "datl": "#9a6700",
        "done": "#1a7f37",
    },
    "dark": {
        "text": "#e6edf3",
        "s": "#9198a1",
        "card": "#151b23",
        "cardl": "#3d444d",
        "acc": "#10243a",
        "accl": "#58a6ff",
        "dat": "#2e2510",
        "datl": "#e3b341",
        "done": "#3fb950",
    },
}

DONE, NOW, NEXT = "done", "now", "next"
# (label, English caption, Spanish caption, state):
# top row left to right, then bottom row right to left
ROADMAP = [
    ("Phase 0", "Test bench", "Banco de pruebas", DONE),
    ("0.0.x", "FPS baseline", "Medición de FPS", DONE),
    ("0.1.0", "Tonfa + Magnet Spike", "Tonfa + Magnet Spike", DONE),
    ("0.2.0", "Spanish", "Español", DONE),
    ("0.3.0", "Progression", "Progresión", DONE),
    ("0.4.0", "Stand-alone core", "Base propia", DONE),
    ("0.5.0", "Voljang + Accel Axe", "Voljang + Accel Axe", DONE),
    ("0.6.0", "Map + new quests", "Mapa + misiones", NOW),
    ("0.7.0", "Mezeporta", "Mezeporta", NEXT),
    ("0.8.0+", "Monster packs", "Paquetes de monstruos", NEXT),
    ("1.0.0", "Full loop", "Recorrido completo", NEXT),
]

LABEL_ES = {"Phase 0": "Fase 0"}

# Each box: (title, subtitle, style). Footer 1 may hold a <tspan>.
TEXT: dict[str, dict[str, Any]] = {
    "en": {
        "roadmap_alt": "Roadmap: Phase 0, 0.0.x FPS baseline, 0.1.0 Tonfa and Magnet Spike, 0.2.0 "
        "Spanish, 0.3.0 progression, 0.4.0 stand-alone core and 0.5.0 Voljang and Accel Axe done; "
        "0.6.0 map and new quests in progress; then 0.7.0 Mezeporta, 0.8.0 and later monster "
        "packs, 1.0.0 full loop",
        "legend": ("Done", "In progress", "Planned"),
        "how_alt": "How ZZF fits: your MHGU 1.4.0 runs on MHGU Recomp with mhgu-mods "
        "and ZZF; the installer checks the player files you add and puts everything in one mod; "
        "UPDATE-ZZF.bat brings later versions; what ZZF adds is saved in a file of its own",
        "lane1": "WHAT YOU RUN",
        "lane2": "THE FILES ZZF CANNOT INCLUDE",
        "top": [
            ("MHGU 1.4.0", "your own dump", "dat"),
            ("MHGU Recomp", "PC port by morerokk", "card"),
            ("mhgu-mods", "weapons and styles", "card"),
            ("ZZF", "content and installer", "acc"),
        ],
        "bottom": [
            ("Player files", "you add them", "dat"),
            ("INSTALL-ZZF.bat", "checks every file", "card"),
            ("mods\\MHGU-ZZF", "one mod, with backup", "card"),
            ("UPDATE-ZZF.bat", "later versions", "acc"),
        ],
        "local": "updates",
        "foot1": 'Saves: <tspan class="mono">system</tspan> stays vanilla · what ZZF adds has '
        "its own file. ZZF replaces Definitive Edition: use one or the other.",
        "foot2": "This repository holds code only: no game files, keys or saves.",
        "tracks_alt": "Two tracks: the base game goes Low, High and G Rank; Frontier Low opens "
        "after village 2-star, Frontier High with High Rank, Frontier G with G Rank 1-star, then "
        "Supremacy and Zenith",
        "base": "BASE GAME",
        "frontier": "FRONTIER",
        "ranks": ("Low Rank", "High Rank", "G Rank"),
        "ftiers": ("F-Low", "F-High · Exotic", "F-G · Supremacy · Zenith"),
        "gates": ("village 2★ done", "High Rank opens", "G★1 opens"),
    },
    "es": {
        "roadmap_alt": "Hoja de ruta: Fase 0, medición de FPS 0.0.x, 0.1.0 Tonfa y Magnet Spike, "
        "0.2.0 español, 0.3.0 progresión, 0.4.0 base propia y 0.5.0 Voljang y Accel Axe hechos; "
        "0.6.0 mapa y misiones nuevas en curso; después 0.7.0 Mezeporta, 0.8.0 y siguientes "
        "paquetes de monstruos, 1.0.0 recorrido completo",
        "legend": ("Hecho", "En curso", "Previsto"),
        "how_alt": "Cómo encaja ZZF: tu MHGU 1.4.0 funciona en MHGU Recomp con "
        "mhgu-mods y ZZF; el instalador comprueba los archivos del jugador que añades y lo pone "
        "todo en un solo mod; UPDATE-ZZF.bat trae las versiones siguientes; lo que añade ZZF se "
        "guarda en su propio archivo",
        "lane1": "LO QUE EJECUTAS",
        "lane2": "LOS ARCHIVOS QUE ZZF NO PUEDE INCLUIR",
        "top": [
            ("MHGU 1.4.0", "tu propio volcado", "dat"),
            ("MHGU Recomp", "port de PC de morerokk", "card"),
            ("mhgu-mods", "armas y estilos", "card"),
            ("ZZF", "contenido e instalador", "acc"),
        ],
        "bottom": [
            ("Archivos del jugador", "los añades tú", "dat"),
            ("INSTALL-ZZF.bat", "comprueba cada archivo", "card"),
            ("mods\\MHGU-ZZF", "un mod, con copia", "card"),
            ("UPDATE-ZZF.bat", "versiones siguientes", "acc"),
        ],
        "local": "actualiza",
        "foot1": 'Partidas: <tspan class="mono">system</tspan> queda intacto · lo que añade ZZF va '
        "en su propio archivo. ZZF sustituye a Definitive Edition: usa uno u otro.",
        "foot2": "Este repositorio solo tiene código: ni archivos del juego, ni claves, ni "
        "partidas.",
        "tracks_alt": "Dos recorridos: el juego base va por Rango Bajo, Alto y G; Frontier Bajo se "
        "abre tras el pueblo 2 estrellas, Frontier Alto con el Rango Alto, Frontier G con G1 "
        "estrella, luego Supremacía y Zenith",
        "base": "JUEGO BASE",
        "frontier": "FRONTIER",
        "ranks": ("Rango Bajo", "Rango Alto", "Rango G"),
        "ftiers": ("F-Bajo", "F-Alto · Exotic", "F-G · Supremacía · Zenith"),
        "gates": ("pueblo 2★ hecho", "se abre en Alto", "se abre en G★1"),
    },
}

FONT = "-apple-system,BlinkMacSystemFont,'Segoe UI','Noto Sans',Helvetica,Arial,sans-serif"
MONO = "ui-monospace,SFMono-Regular,'SF Mono',Menlo,Consolas,monospace"
MARKER = (
    '<marker id="{id}" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" '
    'orient="auto-start-reverse"><path d="M0 0L10 5L0 10z" fill="{fill}"/></marker>'
)


def head(size: tuple[int, int], alt: str, c: dict[str, str], extra: str = "") -> str:
    """Open an SVG of ``size`` with the shared styles, arrow markers and any ``extra`` CSS."""
    w, h = size
    css = [
        f"text{{font-family:{FONT};fill:{c['text']}}}",
        f".mono{{font-family:{MONO}}}",
        ".t{font-size:16px;font-weight:600}",
        f".s{{font-size:14px;fill:{c['s']}}}",
        f".lane{{font-size:12px;font-weight:600;letter-spacing:.08em;fill:{c['s']}}}",
        f".card{{fill:{c['card']};stroke:{c['cardl']};stroke-width:1}}",
        f".acc{{fill:{c['acc']};stroke:{c['accl']};stroke-width:1.5}}",
        f".dat{{fill:{c['dat']};stroke:{c['datl']};stroke-width:1}}",
        f".arrow{{stroke:{c['s']};stroke-width:1.5;fill:none}}",
        f".flow{{stroke:{c['accl']};stroke-width:1.5;fill:none;stroke-dasharray:4 4;"
        "animation:flow 1.2s linear infinite}",
        "@keyframes flow{to{stroke-dashoffset:-16}}",
        extra,
        "@media (prefers-reduced-motion:reduce){*{animation:none!important}"
        ".prog{stroke-dashoffset:0}}",
    ]
    markers = MARKER.format(id="a", fill=c["s"]) + MARKER.format(id="b", fill=c["accl"])
    return (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" '
        f'viewBox="0 0 {w} {h}" role="img" aria-label="{alt}">\n<style>\n'
        + "\n".join(x for x in css if x)
        + f"\n</style>\n<defs>{markers}</defs>\n"
    )


def box(x: int, y: int, size: tuple[int, int], item: tuple[str, str, str]) -> str:
    """A rounded box at (x, y) with a bold title and an optional grey subtitle."""
    (w, h), (title, sub, style) = size, item
    cx = x + w / 2
    rect = f'<rect class="{style}" x="{x}" y="{y}" width="{w}" height="{h}" rx="8"/>'
    if not sub:
        mid = y + h / 2 + 5
        return rect + f'<text class="t" x="{cx}" y="{mid}" text-anchor="middle">{title}</text>\n'
    return (
        rect
        + f'<text class="t" x="{cx}" y="{y + 29}" text-anchor="middle">{title}</text>'
        + f'<text class="s" x="{cx}" y="{y + 47}" text-anchor="middle">{sub}</text>\n'
    )


def node(x: int, y: int, state: str, c: dict[str, str]) -> str:
    """A roadmap dot: green with a tick (done), pulsing amber (in progress) or an empty ring."""
    if state == DONE:
        return (
            f'<circle cx="{x}" cy="{y}" r="9" fill="{c["done"]}"/><path d="M{x - 4} {y}l3 3 5-6" '
            'stroke="#fff" stroke-width="2" fill="none" stroke-linecap="round" '
            'stroke-linejoin="round"/>\n'
        )
    if state == NOW:
        return (
            f'<circle class="pulse" cx="{x}" cy="{y}" r="9"/>'
            f'<circle cx="{x}" cy="{y}" r="9" fill="{c["datl"]}"/>\n'
        )
    ring = f'fill="{c["card"]}" stroke="{c["s"]}" stroke-width="2"'
    return f'<circle cx="{x}" cy="{y}" r="8" {ring}/>\n'


def roadmap(lang: str, c: dict[str, str]) -> str:
    t = TEXT[lang]
    extra = (
        f".pulse{{fill:none;stroke:{c['datl']};stroke-width:2;transform-box:fill-box;"
        "transform-origin:center;animation:pulse 2s ease-out infinite}"
        "@keyframes pulse{from{transform:scale(1);opacity:.8}to{transform:scale(2.6);opacity:0}}"
        f".prog{{stroke:{c['done']};stroke-width:3;stroke-dasharray:800;stroke-dashoffset:800;"
        "animation:draw 1.2s .3s ease-out forwards}@keyframes draw{to{stroke-dashoffset:0}}"
    )
    xy = [(80 + 148 * i, 80) for i in range(6)] + [(820 - 185 * i, 220) for i in range(5)]
    last_done = max(i for i, step in enumerate(ROADMAP) if step[3] == DONE)
    turn = "" if xy[last_done][1] == xy[0][1] else "H820C960 80 960 220 820 220"
    out = [
        head((960, 310), t["roadmap_alt"], c, extra),
        f'<path d="M80 80H820C960 80 960 220 820 220H80" stroke="{c["cardl"]}" '
        'stroke-width="3" fill="none"/>\n',
        f'<path class="prog" pathLength="800" d="M80 80{turn}H{xy[last_done][0]}" fill="none"/>\n',
    ]
    for (label, en, es, state), (x, y) in zip(ROADMAP, xy, strict=True):
        out.append(node(x, y, state, c))
        out.append(
            f'<text class="t mono" x="{x}" y="{y - 22}" text-anchor="middle">'
            f"{LABEL_ES.get(label, label) if lang == 'es' else label}</text>"
            f'<text class="s" x="{x}" y="{y + 32}" text-anchor="middle">'
            f"{en if lang == 'en' else es}</text>\n"
        )
    done, now, planned = t["legend"]
    out.append(
        f'<circle cx="6" cy="296" r="5" fill="{c["done"]}"/>'
        f'<text class="s" x="16" y="300">{done}</text>'
        f'<circle cx="96" cy="296" r="5" fill="{c["datl"]}"/>'
        f'<text class="s" x="106" y="300">{now}</text>'
        f'<circle cx="206" cy="296" r="4.5" fill="none" stroke="{c["s"]}" stroke-width="1.5"/>'
        f'<text class="s" x="216" y="300">{planned}</text>\n</svg>\n'
    )
    return "".join(out)


def how(lang: str, c: dict[str, str]) -> str:
    t = TEXT[lang]
    out = [head((960, 292), t["how_alt"], c)]
    out.append(f'<text class="lane" x="0" y="16">{t["lane1"]}</text>\n')
    out += [box(250 * i, 28, (210, 64), item) for i, item in enumerate(t["top"])]
    out.append(f'<text class="lane" x="0" y="146">{t["lane2"]}</text>\n')
    out += [box(250 * i, 158, (210, 64), item) for i, item in enumerate(t["bottom"])]
    for x in (214, 464, 714):
        out.append(
            f'<path class="arrow" d="M{x} 60H{x + 32}" marker-end="url(#a)"/>\n'
            f'<path class="arrow" d="M{x} 190H{x + 32}" marker-end="url(#a)"/>\n'
        )
    out.append(
        f'<path class="flow" d="M855 156V96" marker-end="url(#b)"/>'
        f'<text class="s" x="864" y="131">{t["local"]}</text>\n'
        f'<text class="s" x="0" y="262">{t["foot1"]}</text>'
        f'<text class="s" x="0" y="284">{t["foot2"]}</text>\n</svg>\n'
    )
    return "".join(out)


def tracks(lang: str, c: dict[str, str]) -> str:
    t = TEXT[lang]
    out = [
        head((920, 212), t["tracks_alt"], c),
        f'<text class="lane" x="0" y="56">{t["base"]}</text>'
        f'<text class="lane" x="0" y="188">{t["frontier"]}</text>\n',
    ]
    out += [box(150 + 270 * i, 28, (230, 48), (r, "", "card")) for i, r in enumerate(t["ranks"])]
    out += [box(150 + 270 * i, 160, (230, 48), (r, "", "acc")) for i, r in enumerate(t["ftiers"])]
    for x in (384, 654):
        out.append(
            f'<path class="arrow" d="M{x} 52H{x + 32}" marker-end="url(#a)"/>\n'
            f'<path class="arrow" d="M{x} 184H{x + 32}" marker-end="url(#a)"/>\n'
        )
    for i, gate in enumerate(t["gates"]):
        x = 265 + 270 * i
        out.append(
            f'<path class="flow" d="M{x} 80V154" marker-end="url(#b)"/>'
            f'<text class="s" x="{x + 10}" y="126">{gate}</text>\n'
        )
    out.append("</svg>\n")
    return "".join(out)


def main() -> None:
    for lang in TEXT:
        suffix = "" if lang == "en" else ".es"
        for theme, c in THEMES.items():
            for name, make in (("roadmap", roadmap), ("how-it-works", how), ("two-tracks", tracks)):
                path = OUT / f"{name}-{theme}{suffix}.svg"
                path.write_text(make(lang, c), encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
