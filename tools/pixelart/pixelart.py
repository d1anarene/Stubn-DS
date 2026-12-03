"""Shared helpers for the text pixel-art tools (cards, fighters).

Text images: one character per pixel, `.` transparent; header lines contain a
space, pixel rows never do. Also: DS colour conversion, C array formatting,
and dependency-free PNG and animated GIF writers for previews.

`load_image` is the single place where other formats (e.g. PNG sprite sheets
with a palette) can be added later.
"""
import struct
import sys
import zlib


def fail(msg):
    sys.exit(f"pixelart: {msg}")


def load_image(path):
    """Returns (header dict, pixel rows). Text pixel art only, for now."""
    if not path.endswith(".txt"):
        fail(f"{path}: unsupported image format (only text pixel art)")
    meta, rows = {}, []
    with open(path, encoding="utf-8") as f:
        for line in f.read().splitlines():
            line = line.rstrip()
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            if " " in line.strip():
                key, *vals = line.split()
                meta[key] = [parse_value(v) for v in vals]
            else:
                rows.append(line)
    if not rows:
        fail(f"{path}: no pixel rows")
    width = max(len(r) for r in rows)
    return meta, [r.ljust(width, ".") for r in rows]


def parse_value(v):
    try:
        return int(v)
    except ValueError:
        return v


def ds_color(rgb):
    r, g, b = rgb >> 16, (rgb >> 8) & 255, rgb & 255
    return 0x8000 | (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)


def c_bytes(rows):
    return ["    " + ",".join(str(v) for v in row) + "," for row in rows]


def to_rgb(c):
    return (c >> 16, (c >> 8) & 255, c & 255)


def write_png(path, width, height, pixels):
    raw = b"".join(b"\0" + bytes(c for px in row for c in px) for row in pixels)

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(raw, 9)))
        f.write(chunk(b"IEND", b""))


def lzw(indices, min_size=8):
    """GIF LZW compression of a list of palette indices."""
    clear, end = 1 << min_size, (1 << min_size) + 1
    out, bits, nbits = bytearray(), 0, 0
    size = min_size + 1

    def emit(code):
        nonlocal bits, nbits
        bits |= code << nbits
        nbits += size
        while nbits >= 8:
            out.append(bits & 255)
            bits >>= 8
            nbits -= 8

    table = {(i,): i for i in range(clear)}
    nxt = end + 1
    emit(clear)
    w = ()
    for k in indices:
        wk = w + (k,)
        if wk in table:
            w = wk
            continue
        emit(table[w])
        if nxt < 4096:
            table[wk] = nxt
            nxt += 1
            if nxt > (1 << size) and size < 12:
                size += 1
        else:
            emit(clear)
            table = {(i,): i for i in range(clear)}
            nxt, size = end + 1, min_size + 1
        w = (k,)
    if w:
        emit(table[w])
    emit(end)
    if nbits:
        out.append(bits & 255)
    return bytes(out)


def write_gif(path, frames, delays_cs):
    """`frames`: list of equal-size RGB pixel rows; loops forever."""
    colors = {}
    for fr in frames:
        for row in fr:
            for px in row:
                colors.setdefault(px, len(colors))
    if len(colors) > 256:
        fail(f"{path}: more than 256 colours")
    h, w = len(frames[0]), len(frames[0][0])
    pal = list(colors) + [(0, 0, 0)] * (256 - len(colors))
    data = bytearray(b"GIF89a" + struct.pack("<HHBBB", w, h, 0xF7, 0, 0))
    data += b"".join(bytes(c) for c in pal)
    data += b"\x21\xFF\x0BNETSCAPE2.0\x03\x01\x00\x00\x00"
    prev = None
    for fr, delay in zip(frames, delays_cs):
        # Only the rectangle that changed since the previous frame is stored;
        # the rest of the picture stays (disposal "do not dispose").
        x0, y0, x1, y1 = 0, 0, w, h
        if prev is not None:
            ys = [y for y in range(h) if fr[y] != prev[y]]
            if ys:
                xs = [x for x in range(w) if any(fr[y][x] != prev[y][x] for y in ys)]
                x0, y0, x1, y1 = min(xs), min(ys), max(xs) + 1, max(ys) + 1
            else:
                x0, y0, x1, y1 = 0, 0, 1, 1
        prev = fr
        data += b"\x21\xF9\x04\x04" + struct.pack("<H", delay) + b"\x00\x00"
        data += b"\x2C" + struct.pack("<HHHHB", x0, y0, x1 - x0, y1 - y0, 0)
        data += b"\x08"
        packed = lzw([colors[fr[y][x]] for y in range(y0, y1) for x in range(x0, x1)])
        for i in range(0, len(packed), 255):
            chunk = packed[i:i + 255]
            data += bytes([len(chunk)]) + chunk
        data += b"\x00"
    data += b"\x3B"
    with open(path, "wb") as f:
        f.write(data)


def blit(canvas, img, bx, by):
    for y, row in enumerate(img):
        for x, c in enumerate(row):
            if c is not None:
                canvas[by + y][bx + x] = to_rgb(c)


def zoom(canvas, z):
    out = []
    for row in canvas:
        line = [px for px in row for _ in range(z)]
        out += [line] * z
    return out
