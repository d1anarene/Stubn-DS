#!/usr/bin/env python3
"""Builds a Kortnen card deck from text pixel art.

Source art lives in assets/cards/<deck>/ as plain text so it can be edited in
any editor and reviewed in diffs:

  palette.txt   `<char> RRGGBB` fixed colours, and per-suit colour slots as
                `@<suit> <char>=RRGGBB ...` (suits: herz schelln laab oachl).
                `.` is always transparent.
  *.txt         sprites: optional `key value` header lines, then
                the pixel rows. Header keys:
                  hold X Y      where a face card holds its suit symbol
                  at X Y        (overlays) where the overlay is placed
                Header lines contain a space; pixel rows never do.
  <rank>.txt              base figure for unter/ober/koenig (suit colours)
  <rank>-<suit>.txt       optional overlay giving each figure its own look
  weli.txt, suit-<suit>.txt (11x11), ornament.txt
  rank-<rank>.txt         bold 9 px index glyphs (w 7 8 9 10 u o k a)

The script composes the final images (figure + overlay + held suit symbol),
gives every image its own palette and writes one C++ source file with
palette-indexed sprites (index 0 transparent). The generated file is
committed; CI regenerates it and fails if it differs.

Usage:
  build_deck.py <deck-dir> <out.cpp>            generate the C++ source
  build_deck.py <deck-dir> --preview <out.png>  enlarged authoring sheet
"""
import os
import struct
import sys
import zlib

SUITS = ["herz", "schelln", "laab", "oachl"]
FACES = ["unter", "ober", "koenig"]
RANKS = ["w", "7", "8", "9", "10", "u", "o", "k", "a"]


def fail(msg):
    sys.exit(f"build_deck: {msg}")


def read_palette(path):
    fixed, suits = {}, {s: {} for s in SUITS}
    with open(path, encoding="utf-8") as f:
        for n, line in enumerate(f, 1):
            line = line.split("#", 1)[0].strip()
            if not line:
                continue
            parts = line.split()
            if parts[0].startswith("@"):
                suit = parts[0][1:]
                if suit not in suits:
                    fail(f"{path}:{n}: unknown suit {suit}")
                for item in parts[1:]:
                    ch, rgb = item.split("=")
                    suits[suit][ch] = int(rgb, 16)
            else:
                if len(parts) != 2 or len(parts[0]) != 1:
                    fail(f"{path}:{n}: expected '<char> RRGGBB'")
                fixed[parts[0]] = int(parts[1], 16)
    return fixed, suits


def read_sprite(path):
    with open(path, encoding="utf-8") as f:
        text = f.read()
    meta, rows = {}, []
    for line in text.splitlines():
        line = line.rstrip()
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        if " " in line.strip():  # header line: `key value ...`
            key, *vals = line.split()
            meta[key] = [int(v) for v in vals]
        else:
            rows.append(line)
    if not rows:
        fail(f"{path}: no pixel rows")
    width = max(len(r) for r in rows)
    rows = [r.ljust(width, ".") for r in rows]
    return meta, rows


def overlay(base, top, ox, oy):
    rows = [list(r) for r in base]
    for y, row in enumerate(top):
        for x, ch in enumerate(row):
            if ch != "." and 0 <= oy + y < len(rows) and 0 <= ox + x < len(rows[0]):
                rows[oy + y][ox + x] = ch
    return ["".join(r) for r in rows]


def resolve(rows, fixed, suit_colors, name):
    """Turns character rows into (palette list, index rows)."""
    palette, index, out = [], {}, []
    for y, row in enumerate(rows):
        line = []
        for x, ch in enumerate(row):
            if ch == ".":
                line.append(0)
                continue
            rgb = suit_colors.get(ch, fixed.get(ch))
            if rgb is None:
                fail(f"{name}: unknown colour '{ch}' at {x},{y}")
            if rgb not in index:
                palette.append(rgb)
                index[rgb] = len(palette)  # 0 is transparent
            line.append(index[rgb])
        out.append(line)
    if len(palette) > 255:
        fail(f"{name}: too many colours")
    return palette, out


def build(deck_dir):
    fixed, suit_pal = read_palette(os.path.join(deck_dir, "palette.txt"))
    path = lambda n: os.path.join(deck_dir, n + ".txt")
    images = {}  # name -> (palette, rows)

    def add(name, rows, colors):
        images[name] = resolve(rows, fixed, colors, name)

    suit_rows = {}
    for s in SUITS:
        _, rows = read_sprite(path("suit-" + s))
        if len(rows) != 11 or len(rows[0]) != 11:
            fail(f"suit-{s} must be 11x11")
        suit_rows[s] = rows
        add("suit_" + s, rows, suit_pal[s])

    for r in RANKS:
        _, rows = read_sprite(path("rank-" + r))
        if len(rows) != 9:
            fail(f"rank-{r} must be 9 rows tall")
        add("rank_" + r, rows, {})

    for face in FACES:
        meta, base = read_sprite(path(face))
        hx, hy = meta.get("hold", [None, None])
        for s in SUITS:
            rows = base
            if os.path.exists(path(f"{face}-{s}")):
                ometa, top = read_sprite(path(f"{face}-{s}"))
                ox, oy = ometa.get("at", [0, 0])
                rows = overlay(rows, top, ox, oy)
            if hx is not None:
                rows = overlay(rows, suit_rows[s], hx, hy)
            add(f"{face}_{s}", rows, suit_pal[s])

    _, weli = read_sprite(path("weli"))
    add("weli", weli, suit_pal["schelln"])
    _, orn = read_sprite(path("ornament"))
    for s in SUITS:
        add("ornament_" + s, orn, suit_pal[s])
    return images


def ds_color(rgb):
    r, g, b = rgb >> 16, (rgb >> 8) & 255, rgb & 255
    return 0x8000 | (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)


def write_cpp(images, deck, out):
    ident = deck.replace("-", "_")
    lines = [
        f"// Generated by tools/cards/build_deck.py from assets/cards/{deck}/. Do not edit.",
        "// Regenerate: python3 tools/cards/build_deck.py "
        f"assets/cards/{deck} packages/carddeck/src/{ident}_art.cpp",
        "",
        f'#include "{ident}_art.hpp"',
        "",
        f"namespace stubn::carddeck::{ident}_art {{",
        "",
        "namespace {",
    ]
    for name, (pal, rows) in images.items():
        lines.append(f"constexpr gfx::Color k_{name}_pal[] = {{0x0000,")
        lines.append("    " + ", ".join(f"0x{ds_color(c):04X}" for c in pal) + "};")
        lines.append(f"constexpr std::uint8_t k_{name}_px[] = {{")
        for row in rows:
            lines.append("    " + ",".join(str(v) for v in row) + ",")
        lines.append("};")
    lines.append("}  // namespace")
    lines.append("")
    for name, (_, rows) in images.items():
        lines.append(
            f"const gfx::Sprite {name}{{{len(rows[0])}, {len(rows)}, k_{name}_px, k_{name}_pal}};")
    lines += ["", f"}}  // namespace stubn::carddeck::{ident}_art", ""]
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))


def write_png(path, width, height, pixels):
    raw = b"".join(b"\0" + bytes(c for px in row for c in px) for row in pixels)

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(raw, 9)))
        f.write(chunk(b"IEND", b""))


def write_preview(images, out, zoom=6):
    names = list(images)
    cell_w = max(len(images[n][1][0]) for n in names) + 2
    cell_h = max(len(images[n][1]) for n in names) + 2
    cols = 8
    rows_n = (len(names) + cols - 1) // cols
    W, H = cols * cell_w, rows_n * cell_h
    canvas = [[(0xF4, 0xEA, 0xD2)] * W for _ in range(H)]
    for i, n in enumerate(names):
        pal, rows = images[n]
        bx, by = (i % cols) * cell_w + 1, (i // cols) * cell_h + 1
        for y, row in enumerate(rows):
            for x, v in enumerate(row):
                if v:
                    c = pal[v - 1]
                    canvas[by + y][bx + x] = (c >> 16, (c >> 8) & 255, c & 255)
    big = []
    for row in canvas:
        line = [px for px in row for _ in range(zoom)]
        big += [line] * zoom
    write_png(out, W * zoom, H * zoom, big)


def main(argv):
    if len(argv) == 4 and argv[2] == "--preview":
        write_preview(build(argv[1]), argv[3])
    elif len(argv) == 3:
        deck = os.path.basename(os.path.normpath(argv[1]))
        write_cpp(build(argv[1]), deck, argv[2])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv)
