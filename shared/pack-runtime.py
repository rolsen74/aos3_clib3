"""Flatten a linked runtime Hunk and collect its absolute relocations."""

from pathlib import Path
import struct
import sys

HUNK_CODE = 1001
HUNK_DATA = 1002
HUNK_BSS = 1003
HUNK_RELOC32 = 1004
HUNK_SYMBOL = 1008
HUNK_END = 1010
HUNK_HEADER = 1011
HUNK_DREL32 = 1015
HUNK_RELOC32SHORT = 1020


def pack_runtime(source):
    cursor = 0

    def read(format=">I"):
        nonlocal cursor
        value = struct.unpack_from(format, source, cursor)[0]
        cursor += struct.calcsize(format)
        return value

    if read() != HUNK_HEADER or read() != 0:
        raise ValueError("expected an executable Hunk without named segments")
    count, first, last = read(), read(), read()
    if count == 0 or first != 0 or last != count - 1:
        raise ValueError("unexpected Hunk segment table")
    offsets, sizes = [], []
    image_size = 0
    for _ in range(count):
        size = read()
        if size >> 30:
            raise ValueError("runtime segments must use public memory")
        offsets.append(image_size)
        sizes.append(size * 4)
        image_size += size * 4

    image = bytearray(image_size)
    fixups = set()
    entry = None
    for segment, (base, size) in enumerate(zip(offsets, sizes)):
        kind, length = read(), read() * 4
        if (
            kind not in (HUNK_CODE, HUNK_DATA, HUNK_BSS)
            or (segment == 0 and (kind != HUNK_CODE or length < 8))
            or length > size
        ):
            raise ValueError("unexpected runtime segment")
        if kind != HUNK_BSS:
            if cursor + length > len(source):
                raise ValueError("truncated runtime segment")
            image[base : base + length] = memoryview(source)[cursor : cursor + length]
            cursor += length

        while (kind := read()) != HUNK_END:
            if kind == HUNK_SYMBOL:
                while (words := read()):
                    name = source[cursor : cursor + words * 4].rstrip(b"\0")
                    cursor += words * 4
                    offset = read()
                    if name == b"_clib3_runtime_image":
                        if entry is not None or offset % 2 or offset + 8 > size:
                            raise ValueError("invalid runtime entry table")
                        entry = base + offset
                continue
            if kind not in (HUNK_RELOC32, HUNK_DREL32, HUNK_RELOC32SHORT):
                raise ValueError(f"unsupported runtime Hunk record {kind}")
            format = ">I" if kind == HUNK_RELOC32 else ">H"
            while (count := read(format)):
                target = read(format)
                if target >= len(offsets):
                    raise ValueError("invalid relocation target Hunk")
                for _ in range(count):
                    offset = read(format)
                    address = base + offset
                    if offset % 2 or offset + 4 > size or address in fixups:
                        raise ValueError("invalid or duplicate relocation offset")
                    addend = struct.unpack_from(">I", image, address)[0]
                    struct.pack_into(">I", image, address, (addend + offsets[target]) & 0xFFFFFFFF)
                    fixups.add(address)
            cursor = (cursor + 3) & ~3

    if cursor != len(source) or entry is None or not {entry, entry + 4}.issubset(fixups):
        raise ValueError("invalid runtime image or entry table")
    return struct.pack(f">{len(fixups) + 3}I", image_size, len(fixups), entry, *sorted(fixups)) + image


if __name__ == "__main__":
    source, output = map(Path, sys.argv[1:])
    try:
        image = pack_runtime(source.read_bytes())
    except (ValueError, struct.error) as error:
        sys.exit(f"{source}: {error}")
    output.write_bytes(image)
