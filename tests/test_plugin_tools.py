from __future__ import annotations

import struct
import zipfile
from pathlib import Path

import build_plugin
import build_sdk
import elf2nro
import pytest

PAGE = 0x1000

# ---------- elf2nro ----------


def fake_elf(segments: list[tuple[int, bytes, int]], mod0_at: int = 0x1000) -> bytes:
    """A minimal ARM32 ELF: the given (vaddr, bytes, memsz) PT_LOAD segments and a .dynstr."""
    ehsize, phentsize, shentsize = 0x34, 0x20, 0x28
    phoff = ehsize
    data_at = 0x100
    blobs = b""
    phdrs = b""
    for vaddr, blob, memsz in segments:
        phdrs += struct.pack(
            "<8I", 1, data_at + len(blobs), vaddr, vaddr, len(blob), memsz, 5, 0x1000
        )
        blobs += blob
    names = b"\0.shstrtab\0.dynstr\0"
    names_at = data_at + len(blobs)
    shoff = names_at + len(names)
    shdrs = bytes(shentsize)  # null section
    shdrs += struct.pack("<10I", 1, 3, 0, 0, names_at, len(names), 0, 0, 1, 0)
    shdrs += struct.pack("<10I", 11, 3, 0, mod0_at + 0x20, 0, 8, 0, 0, 1, 0)
    head = b"\x7fELF" + bytes([1, 1, 1]) + bytes(9)
    head += struct.pack(
        "<HHIIIIIHHHHHH", 3, 40, 1, 0, phoff, shoff, 0, ehsize, phentsize, len(segments),
        shentsize, 3, 1,
    )  # fmt: skip
    out = bytearray(head + phdrs)
    out += bytes(data_at - len(out))
    return bytes(out + blobs + names + shdrs)


def text_segment(mod0_at: int = 0x1000) -> bytes:
    return b"\xfe\xff\xff\xea" + struct.pack("<I", mod0_at) + bytes(0x78) + b"\x00" * 0x10


def ro_segment() -> bytes:
    return b"MOD0" + bytes(0x18) + bytes(0x10)


def test_nro_header_and_segments() -> None:
    elf = fake_elf(
        [(0, text_segment(), 0x90), (0x1000, ro_segment(), 0x2C), (0x2000, b"D" * 8, 0x40)]
    )
    nro = elf2nro.build_nro(elf)
    assert len(nro) == 3 * PAGE
    magic, _, size, _ = struct.unpack_from("<4sIII", nro, 0x10)
    assert (magic, size) == (b"NRO0", 0x3000)
    segs = struct.unpack_from("<6I", nro, 0x20)
    assert segs == (0, 0x1000, 0x1000, 0x1000, 0x2000, 0x1000)
    bss = struct.unpack_from("<I", nro, 0x38)[0]
    assert bss == 0
    dynstr = struct.unpack_from("<II", nro, 0x70)
    assert dynstr == (0x20, 8)
    assert nro[0x1000:0x1004] == b"MOD0"
    assert nro[0x2000:0x2008] == b"D" * 8


def test_bss_past_the_data_page_is_counted() -> None:
    elf = fake_elf(
        [(0, text_segment(), 0x90), (0x1000, ro_segment(), 0x2C), (0x2000, b"D" * 8, 0x1800)]
    )
    assert struct.unpack_from("<I", elf2nro.build_nro(elf), 0x38)[0] == PAGE


@pytest.mark.parametrize(
    ("elf", "message"),
    [
        (b"MZ" + bytes(0x40), "not an ELF"),
        (b"\x7fELF" + bytes([2, 1]) + bytes(0x40), "32-bit little-endian ARM"),
    ],
)
def test_not_an_arm_elf(elf: bytes, message: str) -> None:
    with pytest.raises(ValueError, match=message):
        elf2nro.build_nro(elf)


def test_wrong_segment_count_is_refused() -> None:
    elf = fake_elf([(0, text_segment(), 0x90), (0x1000, ro_segment(), 0x2C)])
    with pytest.raises(ValueError, match="expected 3 loadable segments"):
        elf2nro.build_nro(elf)


def test_start_code_must_leave_the_header_free() -> None:
    text = bytearray(text_segment())
    text[0x20] = 1
    elf = fake_elf([(0, bytes(text), 0x90), (0x1000, ro_segment(), 0x2C), (0x2000, b"D", 1)])
    with pytest.raises(ValueError, match=r"0x10\.\.0x80 free"):
        elf2nro.build_nro(elf)


def test_missing_mod0_is_refused() -> None:
    elf = fake_elf(
        [(0, text_segment(), 0x90), (0x1000, b"XXXX" + bytes(0x28), 0x2C), (0x2000, b"D", 1)]
    )
    with pytest.raises(ValueError, match="no MOD0"):
        elf2nro.build_nro(elf)


def test_imports_lists_undefined_dynamic_symbols() -> None:
    elf = fake_elf([(0, text_segment(), 0x90), (0x1000, ro_segment(), 0x2C), (0x2000, b"D", 1)])
    assert elf2nro.imports(elf) == []  # no .dynsym in this fake


def test_huge_image_is_refused() -> None:
    elf = fake_elf(
        [(0, text_segment(), 0x90), (0x1000, ro_segment(), 0x2C), (0x7000_0000, b"D", 1)]
    )
    with pytest.raises(ValueError, match="too big"):
        elf2nro.build_nro(elf)


def test_huge_bss_is_refused() -> None:
    elf = fake_elf(
        [(0, text_segment(), 0x90), (0x1000, ro_segment(), 0x2C), (0x2000, b"D", 0xFFFF_0000)]
    )
    with pytest.raises(ValueError, match="bss are too big"):
        elf2nro.build_nro(elf)


def test_truncated_headers_give_a_clear_error() -> None:
    elf = fake_elf([(0, text_segment(), 0x90), (0x1000, ro_segment(), 0x2C), (0x2000, b"D", 1)])
    with pytest.raises(ValueError):
        elf2nro.build_nro(elf[: len(elf) - 30])


def test_segment_past_the_file_is_refused() -> None:
    elf = bytearray(
        fake_elf([(0, text_segment(), 0x90), (0x1000, ro_segment(), 0x2C), (0x2000, b"D", 1)])
    )
    struct.pack_into("<I", elf, 0x34 + 0x10, 0x10_0000)  # first segment's file size
    with pytest.raises(ValueError, match="past the end"):
        elf2nro.build_nro(bytes(elf))


def test_release_zip_holds_the_plugin_and_title_in_the_install_folder(tmp_path: Path) -> None:
    nro = tmp_path / "zzf.nro"
    nro.write_bytes(b"NRO0 test bytes")
    title = tmp_path / "title.tex"
    title.write_bytes(b"TEX\0 test bytes")
    sdk = tmp_path / "sdk.nro"
    sdk.write_bytes(b"NRO0 test SDK")
    converter = tmp_path / "zzf-convert.exe"
    converter.write_bytes(b"MZ test bytes")
    built = {
        build_plugin.PLUGIN_PATH: nro,
        build_plugin.SDK_PATH: sdk,
        build_plugin.TITLE_PATH: title,
    }
    first = build_plugin.package(built, converter, tmp_path, "9.9.9")
    assert first.name == "MHGU-ZZF-9.9.9.zip"
    with zipfile.ZipFile(first) as z:
        assert z.namelist() == [
            "INSTALL-ZZF.bat",
            "INSTRUCCIONES.txt",
            "IMPORTANT.txt",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/plugins/zzf.nro",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/plugins/mhgu-sdk.nro",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/zzf/title.tex",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/equipment/armor/voljang_blademaster.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/equipment/armor/voljang_gunner.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/equipment/weapon/w04/voljang.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/equipment/weapon/w07/voljang.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/equipment/weapon/w08/voljang.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/equipment/weapon/w11/voljang.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/equipment/weapon/w12/voljang.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/equipment/weapon/w16/frontier_magnet_spike.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/equipment/weapon/w16/magnet_spike.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/equipment/weapon/w17/frontier_tonfa.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/equipment/weapon/w17/tonfa.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/equipment/weapon/w18/accel_axe.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/equipment/weapon/w18/voljang.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/equipment/weapon/w18/zinogre.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/item/voljang.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/monster_reward/howling_zinogre.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/monster_reward/voljang.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/quest/voljang.json",
            "zzf-files/MHGU-ZZF/romfs/nativeNX/table/style/text.json",
            "zzf-files/MHGU-ZZF/version.txt",
            "zzf-files/MHGU-ZZF/update-zzf.ps1",
            "zzf-files/install-zzf.ps1",
            "zzf-files/player-files.sha256",
            "zzf-files/UPDATE-ZZF.bat",
            "zzf-files/LICENSE",
            "zzf-files/THIRD_PARTY_NOTICES.md",
            "converter/zzf-convert.exe",
            "converter/CONVERT-MODELS.bat",
            "converter/models.json",
            "converter/README.md",
        ]
        assert z.read(z.namelist()[3]) == nro.read_bytes()
        assert z.read(z.namelist()[4]) == sdk.read_bytes()
        assert z.read(z.namelist()[5]) == title.read_bytes()
    again = first.read_bytes()
    build_plugin.package(built, converter, tmp_path, "9.9.9")
    assert first.read_bytes() == again


def test_sdk_with_the_builders_paths_is_refused() -> None:
    home = Path("C:/Users/someone")
    build_sdk.refuse_paths(b"cargo\\registry\\serde.rs", [home])
    with pytest.raises(ValueError, match="path"):
        build_sdk.refuse_paths(b"at " + str(home).encode() + b"/x.rs", [home])
