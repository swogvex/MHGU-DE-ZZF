"""Turn the linked ARM32 plugin (an ELF shared object) into the NRO file Forge loads.

The linker script (``plugin/nro.ld``) lays the image out from address 0 as three page-aligned
segments: text, read-only data, then data with bss. This tool copies them into one flat image and
fills in the NRO header at offset 0x10 (the start code in ``plugin/src/start.S`` leaves 0x10..0x80
free for it and puts the MOD0 offset at offset 4). Layout of the header: switchbrew.org "NRO" page;
MHGU Recomp reads it in ``runtime/loader.c``.

Usage::

    python tools/elf2nro.py plugin.elf plugin.nro
"""

from __future__ import annotations

import struct
import sys
from dataclasses import dataclass
from pathlib import Path

PAGE = 0x1000
HEADER_AT = 0x10
HEADER_SIZE = 0x70
PT_LOAD = 1
SEGMENTS = 3  # text, read-only data, data
ELF_MAGIC = b"\x7fELF"
ELFCLASS32 = 1
ELFDATA2LSB = 1
EM_ARM = 40
ELF_HEADER_SIZE = 0x34
PHDR_SIZE = 0x20
SHDR_SIZE = 0x28
SYM_SIZE = 0x10
SHN_UNDEF = 0
# A plugin is small (Recomp warns over 5 MB); anything far bigger is not one of ours.
MAX_ELF_BYTES = 32 * 1024 * 1024


@dataclass(frozen=True)
class Section:
    addr: int
    offset: int
    size: int


@dataclass(frozen=True)
class Segment:
    vaddr: int
    offset: int
    filesz: int
    memsz: int


def align(value: int, to: int = PAGE) -> int:
    return (value + to - 1) & ~(to - 1)


def load_segments(elf: bytes) -> list[Segment]:
    """The PT_LOAD segments by address; anything but a 32-bit little-endian ARM ELF is refused."""
    if len(elf) < ELF_HEADER_SIZE or elf[:4] != ELF_MAGIC:
        raise ValueError("not an ELF file")
    if (
        elf[4] != ELFCLASS32
        or elf[5] != ELFDATA2LSB
        or struct.unpack_from("<H", elf, 0x12)[0] != EM_ARM
    ):
        raise ValueError("not a 32-bit little-endian ARM ELF")
    phoff = struct.unpack_from("<I", elf, 0x1C)[0]
    phentsize, phnum = struct.unpack_from("<HH", elf, 0x2A)
    if phentsize < PHDR_SIZE or phoff + phnum * phentsize > len(elf):
        raise ValueError("program headers run past the end of the file")
    segments = []
    for i in range(phnum):
        p_type, p_off, p_vaddr, _, p_filesz, p_memsz = struct.unpack_from(
            "<6I", elf, phoff + i * phentsize
        )
        if p_type != PT_LOAD:
            continue
        if p_off + p_filesz > len(elf) or p_filesz > p_memsz:
            raise ValueError("a segment runs past the end of the file")
        segments.append(Segment(p_vaddr, p_off, p_filesz, p_memsz))
    return sorted(segments, key=lambda s: s.vaddr)


def c_string(elf: bytes, at: int) -> str:
    """The NUL-terminated ASCII string at ``at``."""
    end = elf.find(b"\0", at)
    if at >= len(elf) or end < 0:
        raise ValueError("a name runs past the end of the file")
    return elf[at:end].decode("ascii")


def sections(elf: bytes) -> dict[str, Section]:
    """Section name -> where it is."""
    shoff = struct.unpack_from("<I", elf, 0x20)[0]
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", elf, 0x2E)
    if shentsize < SHDR_SIZE or shnum == 0 or shoff + shnum * shentsize > len(elf):
        raise ValueError("bad section headers")
    if shstrndx >= shnum:
        raise ValueError("bad section headers")
    names_at = struct.unpack_from("<I", elf, shoff + shstrndx * shentsize + 0x10)[0]
    out = {}
    for i in range(shnum):
        name, _, _, addr, offset, size = struct.unpack_from("<6I", elf, shoff + i * shentsize)
        out[c_string(elf, names_at + name)] = Section(addr, offset, size)
    return out


def imports(elf: bytes) -> list[str]:
    """The names of the undefined dynamic symbols: what the loader must bind to the host."""
    secs = sections(elf)
    dynsym, dynstr = secs.get(".dynsym"), secs.get(".dynstr")
    if dynsym is None or dynstr is None:
        return []
    if dynsym.offset + dynsym.size > len(elf) or dynstr.offset + dynstr.size > len(elf):
        raise ValueError("dynamic symbols run past the end of the file")
    names = []
    try:
        for at in range(dynsym.offset + SYM_SIZE, dynsym.offset + dynsym.size, SYM_SIZE):  # 0: null
            name, _, _, _, _, shndx = struct.unpack_from("<IIIBBH", elf, at)
            if shndx == SHN_UNDEF:
                names.append(c_string(elf, dynstr.offset + name))
    except (struct.error, UnicodeDecodeError) as e:
        raise ValueError(f"malformed dynamic symbols: {e}") from e
    return names


def build_nro(elf: bytes) -> bytes:
    """The NRO for a linked plugin. Anything that is not such a file raises ValueError."""
    try:
        return _build_nro(elf)
    except (struct.error, IndexError, UnicodeDecodeError) as e:
        raise ValueError(f"malformed ELF: {e}") from e


def _build_nro(elf: bytes) -> bytes:
    segments = load_segments(elf)
    if len(segments) != SEGMENTS:
        raise ValueError(
            f"expected {SEGMENTS} loadable segments (text, ro, data), found {len(segments)}"
        )
    text, ro, data = segments
    if text.vaddr != 0 or ro.vaddr % PAGE or data.vaddr % PAGE:
        raise ValueError("segments must start at 0 and on page boundaries")
    if align(text.filesz) > ro.vaddr or ro.vaddr + align(ro.filesz) > data.vaddr:
        raise ValueError("segments overlap")
    data_size = align(data.filesz)
    total = data.vaddr + data_size
    if total > MAX_ELF_BYTES:
        raise ValueError("the image is too big to be a plugin")
    bss_size = max(0, align(data.vaddr + data.memsz) - total)
    if total + bss_size > MAX_ELF_BYTES:
        raise ValueError("the image and its bss are too big to be a plugin")

    image = bytearray(total)
    for seg in segments:
        image[seg.vaddr : seg.vaddr + seg.filesz] = elf[seg.offset : seg.offset + seg.filesz]

    secs = sections(elf)
    none = Section(ro.vaddr, 0, 0)
    dynstr = secs.get(".dynstr", none)
    dynsym = secs.get(".dynsym", none)
    header = struct.pack("<4sIII", b"NRO0", 0, total, 0)
    header += struct.pack(
        "<6I", 0, ro.vaddr, ro.vaddr, data.vaddr - ro.vaddr, data.vaddr, data_size
    )
    header += struct.pack("<II", bss_size, 0)
    header += bytes(0x20)  # module id
    header += struct.pack("<II", 0, 0)  # dso handle offset, reserved
    header += struct.pack(
        "<6I", 0, 0, dynstr.addr - ro.vaddr, dynstr.size, dynsym.addr - ro.vaddr, dynsym.size
    )  # embedded (none), dynstr, dynsym: offsets from the start of ro
    assert len(header) == HEADER_SIZE
    if any(image[HEADER_AT : HEADER_AT + HEADER_SIZE]):
        raise ValueError("the start code does not leave 0x10..0x80 free for the header")
    image[HEADER_AT : HEADER_AT + HEADER_SIZE] = header

    mod0 = struct.unpack_from("<I", image, 4)[0]
    if image[mod0 : mod0 + 4] != b"MOD0":
        raise ValueError("no MOD0 where offset 4 says")
    return bytes(image)


def main(argv: list[str]) -> int:
    if len(argv) != 2:  # noqa: PLR2004 (two paths)
        print("usage: elf2nro.py PLUGIN.elf PLUGIN.nro")
        return 2
    src, dst = Path(argv[0]), Path(argv[1])
    if src.stat().st_size > MAX_ELF_BYTES:
        print(f"{src} is too big to be a plugin")
        return 1
    nro = build_nro(src.read_bytes())
    dst.write_bytes(nro)
    print(f"{dst}: {len(nro)} bytes")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
