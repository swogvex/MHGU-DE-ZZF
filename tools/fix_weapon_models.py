"""Make 403JT's Magnet Spike (arc/weapon/w05) and Tonfa (tf01) models stow as the new base expects.

usage: python fix_weapon_models.py <model folder> <output folder>

Their second joint rests turned 90 degrees and moved aside, which only the old mod undid.
The models are the player's own files: neither folder belongs in this repository.
"""

import struct
import sys
import zlib
from collections.abc import Callable
from pathlib import Path

MODEL = 0x58A15856  # GU's resource type of a .mod
VERSION = 0xD4  # of a GU .mod
ENTRY = 80
SIZE = 0x1FFFFFFF  # the bits of an entry's third word that hold its unpacked size
JOINT = 24
IDENTITY = struct.pack("<16f", *(float(i % 5 == 0) for i in range(16)))


def fix_model(data: bytes) -> bytes:
    """Put joint 1 at rest: no offset, no turn. Animated poses replace both and stay the same."""
    if data[:4] != b"MOD\0" or data[4] != VERSION:
        raise ValueError("not a GU model")
    (joints,) = struct.unpack_from("<H", data, 6)
    (table,) = struct.unpack_from("<I", data, 0x24)
    matrix = table + JOINT * joints + 64
    if joints <= 1 or matrix + 64 > len(data):
        raise ValueError("no joints")
    out = bytearray(data)
    out[table + JOINT + 12 : table + 2 * JOINT] = bytes(12)
    out[matrix : matrix + 64] = IDENTITY
    return bytes(out)


def stored(data: bytes) -> bytes:
    """A zlib stream without compression, so that every Python writes the same bytes."""
    out = bytearray(b"\x78\x01")
    for at in range(0, len(data), 0xFFFF):
        block = data[at : at + 0xFFFF]
        out += struct.pack("<BHH", at + 0xFFFF >= len(data), len(block), len(block) ^ 0xFFFF)
        out += block
    return bytes(out) + struct.pack(">I", zlib.adler32(data))


def model_only(_name: str, kind: int, data: bytes) -> bytes:
    return fix_model(data) if kind == MODEL else data


def fix_archive(data: bytes, change: Callable[[str, int, bytes], bytes] = model_only) -> bytes:
    """The archive after change(name, kind, contents); entries it leaves alone stay as they were."""
    magic, _version, count = struct.unpack_from("<4sHH", data)
    if magic != b"ARC\0":
        raise ValueError("not a GU archive")
    header = 8 if data[8] else 12
    table, body = bytearray(data[:header]), bytearray()
    start = min(struct.unpack_from("<I", data, header + ENTRY * i + 76)[0] for i in range(count))
    for i in range(count):
        entry = bytearray(data[header + ENTRY * i : header + ENTRY * (i + 1)])
        kind, size, unpacked, offset = struct.unpack_from("<4I", entry, 64)
        blob = data[offset : offset + size]
        if len(blob) != size:
            raise ValueError("archive cut short")
        if kind == MODEL or blob[:1] == b"\x78":  # a model that is not zlib is an error
            before = zlib.decompress(blob)
            after = change(entry[:64].split(b"\0")[0].decode("ascii"), kind, before)
            if after != before:
                blob = stored(after)
                struct.pack_into("<I", entry, 72, unpacked & ~SIZE | len(after))
        struct.pack_into("<I", entry, 68, len(blob))
        struct.pack_into("<I", entry, 76, start + len(body))
        table += entry
        body += blob
    return bytes(table) + data[len(table) : start] + bytes(body)


def main() -> int:
    try:
        source, target = map(Path, sys.argv[1:])
    except ValueError:
        print(__doc__)
        return 2
    if source.resolve() == target.resolve():
        print("the output folder must be another one")
        return 2
    target.mkdir(parents=True, exist_ok=True)
    files = sorted(source.glob("*.arc"))
    for file in files:
        (target / file.name).write_bytes(fix_archive(file.read_bytes()))
    print(f"{len(files)} models fixed")
    return 0 if files else 1


if __name__ == "__main__":
    raise SystemExit(main())
