#!/usr/bin/env python3
"""Re-compresses PNGs written by the preview tools (which store raw deflate
blocks to stay dependency-free) so they are small enough to commit to docs/.

Usage: python3 tools/png_compress.py <in.png> <out.png>
"""
import struct
import sys
import zlib


def chunks(data):
    pos = 8
    while pos < len(data):
        (length,) = struct.unpack(">I", data[pos:pos + 4])
        kind = data[pos + 4:pos + 8]
        yield kind, data[pos + 8:pos + 8 + length]
        pos += 12 + length


def chunk(kind, payload):
    return struct.pack(">I", len(payload)) + kind + payload + struct.pack(">I", zlib.crc32(kind + payload))


def main(src, dst):
    data = open(src, "rb").read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        sys.exit("not a PNG")
    out = [data[:8]]
    idat = b""
    for kind, payload in chunks(data):
        if kind == b"IDAT":
            idat += payload
        elif kind == b"IEND":
            out.append(chunk(b"IDAT", zlib.compress(zlib.decompress(idat), 9)))
            out.append(chunk(b"IEND", b""))
        else:
            out.append(chunk(kind, payload))
    open(dst, "wb").write(b"".join(out))


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
