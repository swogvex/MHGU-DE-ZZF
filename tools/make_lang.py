"""Turn ZZF's text tables, ``lang/es.toml`` and ``lang/en.toml``, into ``plugin/src/lang.h``.

- ``lang/en.toml``: ZZF's own English text (``text``).
- ``lang/es.toml``: Spanish (``es``), each entry with ``en``, the first 8 hex digits of the SHA-1 of
  the English it translates (lines joined by CR LF): ZZF's own English from ``en.toml``, or Magnet
  Spike + Tonfa's English (its source, not in this repo) for the Tonfa and for its generic weapon
  description. A changed English string shows a stale translation.

Keys: ``tonfa.NNN.name`` / ``tonfa.NNN.description`` (Tonfa families 1..204);
``magnet_spike.NNN.description`` (Magnet Spike weapons by their Great Sword ID, 1..136; English and
Spanish); ``magnet_spike.description`` (Spanish for Magnet Spike's own generic description, shown
for a weapon with none of its own).

The header holds every string once, in one UTF-8 block, and per family or weapon the offset of its
text in it (``NONE``: none, keep Magnet Spike's). Lines in the tables end with ``\\n``; the game
uses CR LF, so the header has CR LF. Commit the header with the tables: CI runs ``--check``.

Usage::

    python tools/make_lang.py [--check] [--english PATH/TO/magnet-spike/porting/module]

``--english`` reads Magnet Spike + Tonfa's English (``tf_catalog_strings.inc``, ``smithy.c``) and
reports every translation of it whose ``en`` hash no longer matches.
"""

from __future__ import annotations

import argparse
import hashlib
import re
import sys
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ES_TABLE = ROOT / "lang" / "es.toml"
EN_TABLE = ROOT / "lang" / "en.toml"
HEADER = ROOT / "plugin" / "src" / "lang.h"
FAMILIES = 205  # Magnet Spike v0.5.2's Tonfa catalogue: 0 (unused) .. 204
WEAPONS = 137  # Magnet Spike v0.5.2's weapons: Great Sword IDs 1..136; 0 = the generic description
NONE = 0xFFFF
KEY = re.compile(r"tonfa\.(\d{3})\.(name|description)|magnet_spike(?:\.(\d{3}))?\.description")
HASH = re.compile(r"[0-9a-f]{8}")
MAX_TEXT = 1024
# The smithy's description box shows about 40 characters of a Spanish line
# (bench, 2026-12-17): keep a margin.
MAX_LINE = 38
FIRST_PRINTABLE = 0x20
PER_ROW = 10
ESCAPES = {"r": "\r", "n": "\n", "t": "\t"}  # C escapes in Magnet Spike's strings

Key = tuple[str, int, str]  # (group, index, field)
Table = dict[Key, tuple[str, str]]  # key -> (en hash, "" in en.toml; text with CR LF line ends)


def parse_key(key: str) -> Key:
    m = KEY.fullmatch(key)
    if m and m[1] and 1 <= int(m[1]) < FAMILIES:
        return ("tonfa", int(m[1]), m[2])
    if m and not m[1] and (m[3] is None or 1 <= int(m[3]) < WEAPONS):
        return ("magnet_spike", int(m[3] or 0), "description")
    raise ValueError(f"unknown key {key!r}")


def key_name(k: Key) -> str:
    group, index, field = k
    if group == "magnet_spike" and index == 0:
        return f"{group}.{field}"
    return f"{group}.{index:03}.{field}"


def text_value(table: Path, key: str, value: object) -> str:
    if not isinstance(value, str) or not value.strip() or len(value) > MAX_TEXT:
        raise ValueError(f"{table}: {key} must be text of 1..{MAX_TEXT} characters")
    if any(ord(c) < FIRST_PRINTABLE and c != "\n" for c in value):
        raise ValueError(f"{table}: {key} has a control character")
    if key.endswith(".description") and max(map(len, value.split("\n"))) > MAX_LINE:
        raise ValueError(f"{table}: {key} has a line over {MAX_LINE} characters")
    return value.replace("\n", "\r\n")


def load(table: Path, lang: str) -> Table:
    """One table (lang "es" or "en"). Refuses anything unexpected."""
    data = tomllib.loads(table.read_text(encoding="utf-8"))
    if data.get("format") != 1 or set(data) != {"format", "text"}:
        raise ValueError(f"{table}: expected format = 1 and [text.*] entries only")
    fields = {"en", "es"} if lang == "es" else {"text"}
    out = {}
    for key, entry in data["text"].items():
        try:
            k = parse_key(key)
        except ValueError as e:
            raise ValueError(f"{table}: {e}") from None
        if lang == "en" and (k[0] != "magnet_spike" or k[1] == 0):
            raise ValueError(f"{table}: {key}: English is ZZF's own Magnet Spike text only")
        if not isinstance(entry, dict) or set(entry) != fields:
            raise ValueError(f"{table}: {key} needs exactly {' and '.join(sorted(fields))}")
        digest = ""
        if lang == "es":
            digest = entry["en"]
            if not isinstance(digest, str) or not HASH.fullmatch(digest):
                raise ValueError(f"{table}: {key} en must be 8 lowercase hex digits")
        out[k] = (digest, text_value(table, key, entry["es" if lang == "es" else "text"]))
    return out


def sha8(text: str) -> str:
    return hashlib.sha1(text.encode("utf-8")).hexdigest()[:8]


def own_english_problems(es: Table, en: Table) -> list[str]:
    """ZZF's own English and its Spanish come in pairs, the Spanish of the current English."""
    out = [f"{key_name(k)}: no Spanish" for k in sorted(en) if k not in es]
    for k, (digest, _) in sorted(es.items()):
        if k[0] == "magnet_spike" and k[1] > 0:
            if k not in en:
                out.append(f"{key_name(k)}: no English in {EN_TABLE.name}")
            elif sha8(en[k][1]) != digest:
                out.append(f"stale: {key_name(k)}")
    return out


def c_string(text: str) -> str:
    body = text.replace("\\", "\\\\").replace('"', '\\"').replace("\r", "\\r").replace("\n", "\\n")
    return f'"{body}\\0"'


ARRAYS = {  # (lang, group, field) -> C name, length
    ("es", "tonfa", "name"): ("LANG_ES_TONFA_NAME", FAMILIES),
    ("es", "tonfa", "description"): ("LANG_ES_TONFA_DESCRIPTION", FAMILIES),
    ("es", "magnet_spike", "description"): ("LANG_ES_MS_DESCRIPTION", WEAPONS),
    ("en", "magnet_spike", "description"): ("LANG_EN_MS_DESCRIPTION", WEAPONS),
}


def header(es: Table, en: Table) -> str:
    offsets = {k: [NONE] * n for k, (_, n) in ARRAYS.items()}
    blob, pieces = 0, []
    for lang, entries in (("es", es), ("en", en)):
        for (group, index, field), (_, text) in sorted(entries.items()):
            offsets[(lang, group, field)][index] = blob
            pieces.append(c_string(text))
            blob += len(text.encode("utf-8")) + 1
    if blob >= NONE:
        raise ValueError(f"the text is {blob} bytes: offsets are 16-bit")

    def table(name: str, values: list[int]) -> str:
        rows = [
            ", ".join(f"0x{v:04x}" for v in values[i : i + PER_ROW])
            for i in range(0, len(values), PER_ROW)
        ]
        head = f"static const uint16_t {name}[{len(values)}] = {{\n    "
        return head + ",\n    ".join(rows) + ",\n};\n"

    return (
        "// Generated by tools/make_lang.py from lang/es.toml and lang/en.toml. Do not edit.\n"
        "// ZZF's own text (GPL-3.0-or-later), for Magnet Spike + Tonfa v0.5.2 by 403JT.\n"
        "#pragma once\n\n#include <stdint.h>\n\n"
        f"#define LANG_NONE 0x{NONE:04X}U\n"
        f"#define LANG_TONFA_FAMILIES {FAMILIES}U\n#define LANG_MS_WEAPONS {WEAPONS}U\n\n"
        "// One block, longer than C99's 4095-character literal minimum: Clang takes it.\n"
        '#pragma clang diagnostic push\n#pragma clang diagnostic ignored "-Woverlength-strings"\n'
        "static const char LANG_TEXT[] =\n    " + "\n    ".join(pieces) + ";\n"
        "#pragma clang diagnostic pop\n\n"
        + "\n".join(table(ARRAYS[k][0], v) for k, v in offsets.items())
    )


def c_literals(code: str) -> str:
    """Adjacent C string literals, joined and unescaped as the compiler does."""
    joined = "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', code))
    return re.sub(r"\\(.)", lambda e: ESCAPES.get(e[1], e[1]), joined)


def english(module: Path) -> dict[Key, str]:
    """Magnet Spike + Tonfa's English: Tonfa strings and the generic weapon description."""
    text = (module / "tf_catalog_strings.inc").read_text(encoding="utf-8")
    out = {}
    for field, array in (("name", "tf_catalog_names"), ("description", "tf_catalog_descriptions")):
        m = re.search(array + r"\s*\[[^\]]*\]\s*=\s*\{(.*?)\};", text, re.S)
        if not m:
            raise ValueError(f"{module}: no {array}")
        items = re.findall(r'((?:"(?:[^"\\]|\\.)*"\s*)+)(?:,|$)', m[1])
        if len(items) != FAMILIES:
            raise ValueError(f"{module}: {array} has {len(items)} strings, not {FAMILIES}")
        for family, item in enumerate(items):
            out[("tonfa", family, field)] = c_literals(item)
    smithy = (module / "smithy.c").read_text(encoding="utf-8")
    m = re.search(r'w_desc\(void\)\s*\{\s*return\s*((?:"(?:[^"\\]|\\.)*"\s*)+);', smithy)
    if not m:
        raise ValueError(f"{module}: no w_desc in smithy.c")
    out[("magnet_spike", 0, "description")] = c_literals(m[1])
    return out


def stale(es: Table, module: Path) -> list[str]:
    """Translations of Magnet Spike + Tonfa's English that no longer match it."""
    en = english(module)
    return [
        f"stale: {key_name(k)}"
        for k, (digest, _) in sorted(es.items())
        if k in en and sha8(en[k]) != digest
    ]


def main(argv: list[str]) -> int:
    p = argparse.ArgumentParser(description=(__doc__ or "").splitlines()[0])
    p.add_argument("--check", action="store_true", help="fail if the header is not up to date")
    p.add_argument(
        "--english", type=Path, help="Magnet Spike's porting/module folder, to find stale text"
    )
    args = p.parse_args(argv)
    es, en = load(ES_TABLE, "es"), load(EN_TABLE, "en")
    problems = own_english_problems(es, en) + (stale(es, args.english) if args.english else [])
    if problems:
        print("\n".join(problems))
        return 1
    if args.english:
        print("Every translation matches its English.")
    text = header(es, en)
    if args.check:
        if not HEADER.is_file() or HEADER.read_text(encoding="utf-8") != text:
            print(f"{HEADER} is out of date: run python tools/make_lang.py")
            return 1
        print(f"{HEADER} is up to date.")
        return 0
    HEADER.write_text(text, encoding="utf-8", newline="\n")
    print(f"{HEADER}: {len(es) + len(en)} strings")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
