"""The resource archive container (`rsc` segment): parse it, and pack entries back into one.

    u32 count, u32 count                     little-endian; count includes a final terminator
    { u32 offset, u32 size }[count]          offset from the archive start; size = data length
    zlib streams, each padded with zeros to 4 bytes; zeros after the last up to 32 bytes
Entry i inflates to its data padded with zeros to 8 bytes. The terminator has size 0 and the
offset of the end of the last stream. Resource ID = entry index. docs/rom_layout.md.
"""
from __future__ import annotations

import struct
import zlib


def parse(blob: bytes) -> list[bytes]:
    """The data of every entry (without the padding to 8)."""
    count, count2 = struct.unpack_from("<II", blob, 0)
    if count != count2:
        raise ValueError(f"archive header counts differ ({count} vs {count2})")
    ents = [struct.unpack_from("<II", blob, 8 + 8 * i) for i in range(count)]
    out = []
    for (off, size), (end, _) in zip(ents, ents[1:]):
        data = zlib.decompress(blob[off:end])
        if len(data) != (size + 7) & ~7 or any(data[size:]):
            raise ValueError(f"entry {len(out)}: inflates to 0x{len(data):X} bytes for size 0x{size:X}")
        out.append(data[:size])
    return out


def padded(data: bytes) -> bytes:
    """What an entry's stream holds: the data padded with zeros to 8 bytes."""
    return data + bytes(-len(data) % 8)


def pack(sizes: list[int], streams: list[bytes]) -> bytes:
    """The archive of entries with these data sizes and zlib streams (of `padded` data)."""
    count = len(streams) + 1
    off = 8 + 8 * count
    table, body = [], bytearray()
    for size, z in zip(sizes, streams):
        table.append((off + len(body), size))
        body += z + bytes(-len(z) % 4)
    table.append((off + len(body), 0))
    head = struct.pack("<II", count, count) + b"".join(struct.pack("<II", o, s) for o, s in table)
    blob = head + bytes(body)
    return blob + bytes(-len(blob) % 32)
