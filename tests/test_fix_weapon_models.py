"""tools/fix_weapon_models.py, on a made-up two-joint model."""

import struct
import zlib

import pytest
from fix_weapon_models import ENTRY, IDENTITY, JOINT, MODEL, fix_archive, fix_model, stored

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
