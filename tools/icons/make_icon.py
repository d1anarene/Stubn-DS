#!/usr/bin/env python3
"""Convert 32x32 pixel art to a transparent PNG (BlocksDS) or BMP (Pico Launcher).

Usage: python3 tools/icons/make_icon.py <art.txt> <out.png|out.bmp>

Palette index 0 is transparent. BlocksDS needs explicit alpha in its input.
Art file format: a "palette" section of `<char> RRGGBB` lines, a blank
line, then 32 lines of 32 characters using those palette characters.
"""
import struct
import sys
import zlib


def parse(path):
    with open(path, encoding="utf-8") as f:
        text = f.read()
    head, art = text.split("\n\n", 1)
    palette = []
    for line in head.strip().splitlines():
        if line.startswith("#"):
            continue
        ch, rgb = line.split()
        palette.append((ch, int(rgb, 16)))
    rows = [r for r in art.splitlines() if r.strip() and not r.startswith("#")]
    if len(palette) > 16:
        sys.exit("at most 16 colors")
    if len(rows) != 32 or any(len(r) != 32 for r in rows):
        sys.exit(f"art must be 32x32, got {len(rows)} rows: {[len(r) for r in rows]}")
    index = {ch: i for i, (ch, _) in enumerate(palette)}
    return palette, [[index[c] for c in r] for r in rows]


def write_bmp(path, palette, pixels):
    pal = b"".join(struct.pack("<BBBB", rgb & 0xFF, (rgb >> 8) & 0xFF, rgb >> 16, 0) for _, rgb in palette)
    pal += b"\0" * (64 - len(pal))
    data = bytearray()
    for row in reversed(pixels):  # BMP rows are stored bottom-up
        for x in range(0, 32, 2):
            data.append((row[x] << 4) | row[x + 1])
    offset = 14 + 40 + 64
    header = struct.pack("<2sIHHI", b"BM", offset + len(data), 0, 0, offset)
    info = struct.pack("<IiiHHIIiiII", 40, 32, 32, 1, 4, 0, len(data), 2835, 2835, 16, 16)
    with open(path, "wb") as f:
        f.write(header + info + pal + data)


def write_png(path, palette, pixels):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))

    with open(path, "wb") as f:
        f.write(bytes.fromhex("89504e470d0a1a0a"))
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", 32, 32, 8, 3, 0, 0, 0)))
        f.write(chunk(b"PLTE", b"".join(rgb.to_bytes(3, "big") for _, rgb in palette)))
        f.write(chunk(b"tRNS", bytes([0])))
        rows = b"".join(bytes([0]) + bytes(row) for row in pixels)
        f.write(chunk(b"IDAT", zlib.compress(rows)))
        f.write(chunk(b"IEND", b""))


if __name__ == "__main__":
    pal, px = parse(sys.argv[1])
    writer = write_png if sys.argv[2].endswith(".png") else write_bmp
    writer(sys.argv[2], pal, px)
