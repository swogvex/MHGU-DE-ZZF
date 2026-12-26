"""Write the README pictures in assets/readme/: how it works, the way up and the roadmap.

Light and dark, English and Spanish, each on its own background: GitHub can show the light picture
on a dark page (its theme and the system's need not match). Run after changing the roadmap:
``python tools/readme_svgs.py``. Every animation plays for under five seconds and ends on the
full picture; readers who ask for less motion get that picture at once.
"""

from pathlib import Path
from typing import Any

OUT = Path(__file__).resolve().parent.parent / "assets" / "readme"
WIDTH = 880
EDGE = 16  # room around the drawing, inside the background

THEMES = {
    "light": {
        "page": "#ffffff",
        "text": "#1f2328",
        "soft": "#59636e",
        "line": "#d1d9e0",
        "card": "#f6f8fa",
        "blue": "#0969da",
        "tint": "#ddf4ff",
        "green": "#1a7f37",
        "tick": "#ffffff",
    },
    "dark": {
        "page": "#0d1117",
        "text": "#e6edf3",
        "soft": "#9198a1",
        "line": "#3d444d",
        "card": "#151b23",
        "blue": "#58a6ff",
        "tint": "#10243a",
        "green": "#3fb950",
        "tick": "#0d1117",
    },
}

DONE, NOW, NEXT = "done", "now", "next"
# (version, state, English lines, Spanish lines)
ROADMAP = [
    (
        "0.1 - 0.4",
        DONE,
        ("Foundations", "own base, languages"),
        ("Cimientos", "base propia, idiomas"),
    ),
    (
        "0.5.0",
        DONE,
        ("Voljang", "3 weapon types, 6 styles"),
        ("Voljang", "3 tipos de arma, 6 estilos"),
    ),
    (
        "0.6.0",
        NOW,
        ("First maps", "new quests, Accel Axe"),
        ("Primeros mapas", "misiones y Accel Axe"),
    ),
    ("0.7.0", NEXT, ("Mezeporta", "base, Palico gear"), ("Mezeporta", "base y felynes")),
    ("0.8.0 +", NEXT, ("More monsters", "in packs"), ("Más monstruos", "por grupos")),
    ("1.0.0", NEXT, ("Full journey", "from Low to Zenith"), ("Viaje completo", "de Bajo a Zenith")),
]

TEXT: dict[str, dict[str, Any]] = {
    "en": {
        "roadmap_alt": "Roadmap. Done: 0.1 to 0.4 foundations, 0.5.0 Voljang with three weapon "
        "types and six styles. Next: 0.6.0 first maps, new quests and an Accel Axe. Planned: 0.7.0 "
        "Mezeporta and Palico gear, 0.8.0 and later more monsters, 1.0.0 the full journey",
        "how_alt": "How it works. 1, your files: MHGU 1.4.0, MHGU Recomp and the player files. 2, "
        "INSTALL-ZZF.bat checks them and builds one mod. 3, play. UPDATE-ZZF.bat brings each new "
        "version and never touches your save",
        "way_alt": "The way up. Frontier opens beside the base game: Frontier Low after Village "
        "2-star, planned; Frontier High with High Rank, Voljang at Hub 7-star; Frontier G with G "
        "Rank, Voljang at G4; Supremacy and Zenith after G4, planned",
        "steps": [
            ("Your files", "MHGU 1.4.0 and MHGU Recomp", "+ the player files"),
            ("INSTALL-ZZF.bat", "checks every file, keeps a backup", "and builds one mod"),
            ("Play", "your save, your language", "everything new, nothing replaced"),
        ],
        "loop": "UPDATE-ZZF.bat brings each new version · your save stays as it is",
        "base": "Base game",
        "frontier": "Frontier",
        "gates": ("Village 2★", "High Rank", "G Rank", "After G★4"),
        "tiers": (
            ("Frontier Low", "planned", False),
            ("Frontier High", "Voljang · Hub 7★", True),
            ("Frontier G", "Voljang · G★4", True),
            ("Supremacy · Zenith", "planned", False),
        ),
    },
    "es": {
        "roadmap_alt": "Hoja de ruta. Hecho: de la 0.1 a la 0.4 los cimientos, 0.5.0 Voljang con "
        "tres tipos de arma y seis estilos. Siguiente: 0.6.0 primeros mapas, misiones nuevas y "
        "una Accel Axe. Previsto: 0.7.0 Mezeporta y equipo de felyne, 0.8.0 y siguientes más "
        "monstruos, 1.0.0 el viaje completo",
        "how_alt": "Cómo funciona. 1, tus archivos: MHGU 1.4.0, MHGU Recomp y los archivos del "
        "jugador. 2, INSTALL-ZZF.bat los comprueba y crea un solo mod. 3, a jugar. UPDATE-ZZF.bat "
        "trae cada versión nueva y nunca toca la partida",
        "way_alt": "El camino. Frontier se abre junto al juego base: Frontier Bajo tras Aldea 2 "
        "estrellas, previsto; Frontier Alto con el rango alto, Voljang en Campamento 7 estrellas; "
        "Frontier G con el rango G, Voljang en G4; Supremacía y Zenith tras G4, previsto",
        "steps": [
            ("Tus archivos", "MHGU 1.4.0 y MHGU Recomp", "+ los archivos del jugador"),
            ("INSTALL-ZZF.bat", "comprueba todo, guarda copia", "y crea un solo mod"),
            ("A jugar", "tu partida, tu idioma", "todo nuevo, nada sustituido"),
        ],
        "loop": "UPDATE-ZZF.bat trae cada versión nueva · la partida se queda como está",
        "base": "Juego base",
        "frontier": "Frontier",
        "gates": ("Aldea 2★", "Rango alto", "Rango G", "Tras G★4"),
        "tiers": (
            ("Frontier Bajo", "previsto", False),
            ("Frontier Alto", "Voljang · Campamento 7★", True),
            ("Frontier G", "Voljang · Taberna G★4", True),
            ("Supremacía · Zenith", "previsto", False),
        ),
    },
}

FONT = "-apple-system,BlinkMacSystemFont,'Segoe UI','Noto Sans',Helvetica,Arial,sans-serif"


def svg(height: int, alt: str, c: dict[str, str], motion: str, body: list[str]) -> str:
    """An SVG with the shared styles. ``motion`` runs only when the reader allows it."""
    wide, tall = WIDTH + 2 * EDGE, height + 2 * EDGE
    css = (
        f"text{{font-family:{FONT};fill:{c['text']};text-anchor:middle}}"
        ".t{font-size:16px;font-weight:600}"
        f".s{{font-size:13px;fill:{c['soft']}}}"
        f".row{{font-size:13px;font-weight:600;fill:{c['soft']};text-anchor:start}}"
        f".card{{fill:{c['card']};stroke:{c['line']}}}"
        f".on{{fill:{c['tint']};stroke:{c['blue']}}}"
        f".off{{fill:none;stroke:{c['line']};stroke-dasharray:4 4}}"
        f".way{{fill:none;stroke:{c['line']};stroke-width:2;stroke-linecap:round}}"
        f".go{{fill:none;stroke:{c['blue']};stroke-width:2;stroke-linecap:round;"
        "stroke-linejoin:round}"
        "@media (prefers-reduced-motion:no-preference){"
        "@keyframes draw{from{stroke-dashoffset:1}}"
        "@keyframes rise{from{opacity:0;transform:translateY(6px)}}"
        f"{motion}}}"
    )
    return (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{wide}" height="{tall}" '
        f'viewBox="{-EDGE} {-EDGE} {wide} {tall}" role="img" aria-label="{alt}">\n'
        f"<style>{css}</style>\n"
        f'<rect x="{0.5 - EDGE}" y="{0.5 - EDGE}" width="{wide - 1}" height="{tall - 1}" rx="12" '
        f'fill="{c["page"]}" stroke="{c["line"]}"/>\n' + "\n".join(body) + "\n</svg>\n"
    )


def text(x: float, y: float, style: str, words: str) -> str:
    return f'<text class="{style}" x="{x:g}" y="{y:g}">{words}</text>'


def draw(kind: str, path: str) -> str:
    """A line that draws itself: one dash as long as the whole path."""
    return f'<path class="go {kind}" pathLength="1" stroke-dasharray="1 1" d="{path}"/>'


def delayed(prefix: str, count: int, name: str, start: float, step: float) -> str:
    return "".join(
        f".{prefix}{i}{{animation:{name} .5s {start + step * i:.2f}s ease-out backwards}}"
        for i in range(count)
    )


def how(lang: str, c: dict[str, str]) -> str:
    t, w, gap = TEXT[lang], 264, 44
    body = []
    for i, (title, one, two) in enumerate(t["steps"]):
        x = i * (w + gap)
        mid = x + w / 2
        style = "on" if i == 1 else "card"
        body.append(
            f'<g class="c{i}"><rect class="{style}" x="{x + 1}" y="15" width="{w - 2}" '
            f'height="96" rx="10"/><circle cx="{mid:g}" cy="15" r="13" fill="{c["blue"]}"/>'
            f'<text x="{mid:g}" y="20" style="fill:{c["tick"]};font-size:14px;font-weight:700">'
            f"{i + 1}</text>{text(mid, 53, 't', title)}{text(mid, 76, 's', one)}"
            f"{text(mid, 95, 's', two)}</g>"
        )
        if i:
            body.append(
                draw(f"a{i}", f"M{x - gap + 9} 63H{x - 9}M{x - 15} 57L{x - 9} 63L{x - 15} 69")
            )
    end = 2 * (w + gap) + w / 2
    start = w + gap + w / 2
    body.append(
        draw(
            "back",
            f"M{end:g} 117V126Q{end:g} 136 {end - 10:g} 136H{start + 10:g}"
            f"Q{start:g} 136 {start:g} 126V118M{start - 6:g} 124L{start:g} 118L{start + 6:g} 124",
        )
    )
    body.append(f'<g class="note">{text((start + end) / 2, 158, "s", t["loop"])}</g>')
    motion = (
        delayed("c", 3, "rise", 0.1, 0.6) + ".a1{animation:draw .5s .45s ease-out backwards}"
        ".a2{animation:draw .5s 1.05s ease-out backwards}"
        ".back{animation:draw 1s 1.9s ease-in-out backwards}"
        ".note{animation:rise .5s 2.6s ease-out backwards}"
    )
    return svg(168, t["how_alt"], c, motion, body)


def way(lang: str, c: dict[str, str]) -> str:
    t, left, w, gap = TEXT[lang], 92, 188, 12
    body = [text(0, 23, "row", t["base"]), text(0, 95, "row", t["frontier"])]
    mids = [left + i * (w + gap) + w / 2 for i in range(4)]
    body.append(f'<path class="way" d="M{left + 6} 40H{WIDTH - 6}"/>')
    for i, (gate, (tier, note, here)) in enumerate(zip(t["gates"], t["tiers"], strict=True)):
        x, mid = left + i * (w + gap), mids[i]
        fill = c["blue"] if here else c["card"]
        stroke = c["blue"] if here else c["soft"]
        body.append(
            f'{text(mid, 22, "t", gate)}<circle cx="{mid:g}" cy="40" r="6" fill="{fill}" '
            f'stroke="{stroke}" stroke-width="2"/>'
        )
        if here:
            body.append(draw(f"d{i}", f"M{mid:g} 48V66"))
        body.append(
            f'<g class="c{i}"><rect class="{"on" if here else "off"}" x="{x + 1}" y="68" '
            f'width="{w - 2}" height="52" rx="10"/>{text(mid, 90, "t", tier)}'
            f"{text(mid, 109, 's', note)}</g>"
        )
    motion = delayed("c", 4, "rise", 0.3, 0.3) + delayed("d", 4, "draw", 0.1, 0.3)
    return svg(122, t["way_alt"], c, motion, body)


def roadmap(lang: str, c: dict[str, str]) -> str:
    t, step = TEXT[lang], WIDTH / len(ROADMAP)
    xs = [step * (i + 0.5) for i in range(len(ROADMAP))]
    now = next(i for i, row in enumerate(ROADMAP) if row[1] == NOW)
    body = [
        f'<path class="way" d="M{xs[0]:g} 42H{xs[-1]:g}"/>',
        f'<path class="prog" pathLength="1" stroke-dasharray="1 1" stroke="{c["green"]}" '
        f'stroke-width="3" fill="none" d="M{xs[0]:g} 42H{xs[now - 1]:g}"/>',
        f'<circle class="ring" cx="{xs[now]:g}" cy="42" r="10" fill="none" '
        f'stroke="{c["blue"]}" stroke-width="2" opacity="0"/>',
    ]
    for i, (x, (version, state, en, es)) in enumerate(zip(xs, ROADMAP, strict=True)):
        one, two = en if lang == "en" else es
        if state == DONE:
            dot = (
                f'<circle cx="{x:g}" cy="42" r="10" fill="{c["green"]}"/><path '
                f'd="M{x - 4.5:g} 42.5l3 3 6-6.5" stroke="{c["tick"]}" stroke-width="2" '
                'fill="none" stroke-linecap="round" stroke-linejoin="round"/>'
            )
        elif state == NOW:
            dot = f'<circle cx="{x:g}" cy="42" r="10" fill="{c["blue"]}"/>'
        else:
            dot = (
                f'<circle cx="{x:g}" cy="42" r="8" fill="{c["card"]}" stroke="{c["soft"]}" '
                'stroke-width="2"/>'
            )
        body.append(
            f'<g class="c{i}">{dot}{text(x, 20, "t", version)}{text(x, 76, "t", one)}'
            f"{text(x, 95, 's', two)}</g>"
        )
    motion = (
        delayed("c", len(ROADMAP), "rise", 0.1, 0.2)
        + ".prog{animation:draw .9s .4s ease-out backwards}"
        "@keyframes ring{from{opacity:.9;transform:scale(1)}to{opacity:0;transform:scale(2)}}"
        ".ring{transform-box:fill-box;transform-origin:center;"
        "animation:ring 1.1s 1.4s ease-out 3}"
    )
    return svg(104, t["roadmap_alt"], c, motion, body)


PICTURES = {"how-it-works": how, "way-up": way, "roadmap": roadmap}


def main() -> None:
    for lang in TEXT:
        suffix = "" if lang == "en" else ".es"
        for theme, c in THEMES.items():
            for name, make in PICTURES.items():
                path = OUT / f"{name}-{theme}{suffix}.svg"
                path.write_text(make(lang, c), encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
