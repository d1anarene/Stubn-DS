#!/usr/bin/env python3
"""Converts 32x32 ASCII pixel art into a 16-color BMP for the DS banner icon.

The DS menu shows a 32x32, 16-color icon. ndstool reads it from the BMP that
this script writes. Palette index 0 is transparent on the DS menu.

Usage: python3 tools/icons/make_icon.py <art.txt> <out.bmp>

Art file format: a "palette" section of `<char> RRGGBB` lines, a blank
line, then 32 lines of 32 characters using those palette characters.
"""
import struct
import sys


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


if __name__ == "__main__":
    pal, px = parse(sys.argv[1])
    write_bmp(sys.argv[2], pal, px)
