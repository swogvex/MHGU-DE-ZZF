"""tools/fix_weapon_models.py, on a made-up two-joint model."""

import struct
import zlib

import pytest
from fix_weapon_models import (
    ALPHA,
    CUTOUT,
    ENTRY,
    IDENTITY,
    JOINT,
    MATERIALS,
    MODEL,
    ROW,
    SOLID,
    cut_out,
    fix_archive,
    fix_model,
    stored,
    weapon,
)

TABLE = 0x84


def model() -> bytes:
    data = bytearray(TABLE + 2 * JOINT + 4 * 64)
    struct.pack_into("<4sHH", data, 0, b"MOD\0", 0xD4, 2)
    struct.pack_into("<I", data, 0x24, TABLE)
    struct.pack_into("<4B5f", data, TABLE + JOINT, 1, 0, 1, 0, 0, 5, 30, 0, 72)
    data[TABLE + 2 * JOINT :] = b"\x11" * 256
    return bytes(data)


def archive(*blobs: tuple[int, bytes]) -> bytes:
    head, body, start = struct.pack("<4sHH", b"ARC\0", 7, len(blobs)), b"", 1024
    for i, (kind, raw) in enumerate(blobs):
        packed = zlib.compress(raw)
        name = f"weapon\\{i}".encode().ljust(64, b"\0")
        head += name + struct.pack("<4I", kind, len(packed), len(raw), start + len(body))
        body += packed
    return head.ljust(start, b"\0") + body


def test_only_the_second_joint_changes() -> None:
    before, after = model(), fix_model(model())
    joint = TABLE + JOINT
    assert struct.unpack_from("<4B5f", after, joint) == (1, 0, 1, 0, 0, 5, 0, 0, 0)
    matrix = TABLE + 2 * JOINT + 64
    assert after[matrix : matrix + 64] == IDENTITY
    assert after[: joint + 12] == before[: joint + 12]
    assert after[joint + JOINT : matrix] == before[joint + JOINT : matrix]
    assert after[matrix + 64 :] == before[matrix + 64 :]


def test_the_other_files_of_the_archive_stay() -> None:
    fixed = fix_archive(archive((1, b"texture" * 50), (MODEL, model()), (2, b"material")))
    out = []
    for i in range(3):
        _, size, full, offset = struct.unpack_from("<4I", fixed, 8 + ENTRY * i + 64)
        out.append(zlib.decompress(fixed[offset : offset + size]))
        assert len(out[-1]) == full
    assert out == [b"texture" * 50, fix_model(model()), b"material"]


@pytest.mark.parametrize("size", [1, 0xFFFF, 0x10000, 200_000])
def test_stored_stream_is_valid_zlib(size: int) -> None:
    data = bytes(i % 251 for i in range(size))
    assert zlib.decompress(stored(data)) == data


@pytest.mark.parametrize("data", [b"", b"MOD\0", b"RIFF" + bytes(200)])
def test_other_files_are_refused(data: bytes) -> None:
    with pytest.raises((ValueError, struct.error, IndexError)):
        fix_model(data)


def materials(drawn: int = SOLID) -> bytes:
    """One material with GU's two choices for a solid surface and one that is not about it."""
    choices = [(0, solid, name) for name, (solid, _) in ALPHA.items()] + [(0, 5, 6)]
    row = bytearray(ROW)
    struct.pack_into("<I", row, 24, 0x2000_0000 | len(choices))
    struct.pack_into("<I", row, 28, drawn)
    struct.pack_into("<I", row, 52, 28 + ROW)
    head = struct.pack("<7I", 0, 0x22, 1, 0, 0, 0, 28)
    return head + bytes(row) + b"".join(struct.pack("<3I", *choice) for choice in choices)


def test_only_the_furry_tonfa_is_cut_out() -> None:
    fixed = weapon("weapon\\tf01\\tf170\\tf_r170", MATERIALS, materials())
    assert struct.unpack_from("<I", fixed, 28 + 28) == (CUTOUT,)
    values = [struct.unpack_from("<3I", fixed, 28 + ROW + 12 * i) for i in range(3)]
    assert values == [(0, cut, name) for name, (_, cut) in ALPHA.items()] + [(0, 5, 6)]
    assert weapon("weapon\\tf01\\tf088\\tf_r088", MATERIALS, materials()) == materials()
    with pytest.raises(ValueError, match="materials"):
        cut_out(materials(CUTOUT))
