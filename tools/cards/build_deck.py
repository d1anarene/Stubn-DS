#!/usr/bin/env python3
"""Builds a Kortnen card deck from text pixel art, including animated figures.

Source art lives in assets/cards/<deck>/ as plain text so it can be edited in
any editor and reviewed in diffs. One character is one pixel; `.` is
transparent. Header lines contain a space; pixel rows never do.

  palette.txt         `<char> RRGGBB` fixed colours, and per-suit colour slots
                      `@<suit> <char>=RRGGBB ...` (herz schelln laab oachl).
                      Figures use these chars as logical colours, so one
                      image is recoloured per suit (palette swapping).
  suit-<suit>.txt     11x11 suit symbols
  rank-<rank>.txt     bold 11 px index glyphs (w 7 8 9 10 u o k a)
  weli.txt, ornament.txt
  <figure>.txt        base figure (unter, ober, koenig); header
                        hold X Y        where the suit symbol is held
  <figure>-<suit>.txt optional per-suit detail; header
                        at X Y          position in the figure
                        layer NAME      moves with that animation layer
  anim-<figure>.txt   animation of the figure:
                        layer NAME X Y W H [base] [parent NAME]
                            `base`: re-draws that region of the base image
                            (a body part that moves); otherwise the layer
                            has its own W x H frames (e.g. eyes blinking)
                        attach symbol NAME   the held suit symbol follows NAME
                        clip LAYER NAME loop|once
                        frame MS [DX DY]     followed by H pixel rows for
                                             layers with own frames (none:
                                             draw nothing in this frame)
                        sequence idle|selected|played|winning LAYER=CLIP ...

Outputs:
  build_deck.py <deck-dir> <out.cpp>               C++ sprites (committed;
                                                   CI checks it is current)
  build_deck.py <deck-dir> --preview <out.png>     enlarged static sheet
  build_deck.py <deck-dir> --animations <out-dir>  animated GIF per sequence
                                                   and a sprite sheet of every
                                                   layer frame, for review

Only the text format is read today. `load_image` is the single place where
other formats (e.g. PNG sprite sheets with a palette) can be added later.
"""
import os
import struct
import sys
import zlib

SUITS = ["herz", "schelln", "laab", "oachl"]
FACES = ["unter", "ober", "koenig"]
RANKS = ["w", "7", "8", "9", "10", "u", "o", "k", "a"]
SEQUENCES = ["idle", "selected", "played", "winning"]
TICKS_PER_SECOND = 60


def fail(msg):
    sys.exit(f"build_deck: {msg}")


# --- Loading -----------------------------------------------------------------


def read_palette(path):
    fixed, suits, order = {}, {s: {} for s in SUITS}, []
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
                    if ch not in order:
                        order.append(ch)
            else:
                if len(parts) != 2 or len(parts[0]) != 1:
                    fail(f"{path}:{n}: expected '<char> RRGGBB'")
                fixed[parts[0]] = int(parts[1], 16)
                if parts[0] not in order:
                    order.append(parts[0])
    for s in SUITS:
        missing = set(suits["herz"]) ^ set(suits[s])
        if missing:
            fail(f"{path}: suit {s} differs in slots {sorted(missing)}")
    return fixed, suits, order


def parse_value(v):
    try:
        return int(v)
    except ValueError:
        return v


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


def resolve(rows, fixed, suit_colors, name):
    """Character rows -> (own palette, index rows) for a static sprite."""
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
                index[rgb] = len(palette)
            line.append(index[rgb])
        out.append(line)
    return palette, out


def strip_comment(line):
    return line.split("#", 1)[0].rstrip()


def read_anim(path, base_w, base_h):
    """Parses anim-<figure>.txt into layers, clips and sequences."""
    layers, clips, sequences, attach = [], {}, {}, {}
    names = {}
    current = None  # frame waiting for pixel rows
    lines = [strip_comment(l) for l in open(path, encoding="utf-8").read().splitlines()]
    for n, line in enumerate(lines, 1):
        if not line.strip():
            continue
        if " " not in line.strip():  # pixel row of the current frame
            if current is None:
                fail(f"{path}:{n}: pixel row outside a frame")
            current["rows"].append(line.strip())
            continue
        tok = line.split()
        where = f"{path}:{n}"
        if tok[0] == "layer":
            name, x, y, w, h = tok[1], *map(int, tok[2:6])
            opts = tok[6:]
            parent = -1
            if "parent" in opts:
                pname = opts[opts.index("parent") + 1]
                if pname not in names:
                    fail(f"{where}: parent {pname} must be declared first")
                parent = names[pname]
            if x < 0 or y < 0 or x + w > base_w or y + h > base_h:
                fail(f"{where}: layer {name} outside the figure")
            names[name] = len(layers)
            layers.append({"name": name, "x": x, "y": y, "w": w, "h": h, "base": "base" in opts, "parent": parent})
        elif tok[0] == "attach":
            if tok[2] not in names:
                fail(f"{where}: unknown layer {tok[2]}")
            attach[tok[1]] = names[tok[2]]
        elif tok[0] == "clip":
            layer, cname, mode = tok[1], tok[2], tok[3]
            if layer not in names:
                fail(f"{where}: unknown layer {layer}")
            if mode not in ("loop", "once"):
                fail(f"{where}: clip mode must be loop or once")
            clips[(layer, cname)] = {"layer": names[layer], "loop": mode == "loop", "frames": []}
            current_clip = clips[(layer, cname)]
            current = None
        elif tok[0] == "frame":
            ms = int(tok[1])
            dx, dy = (int(tok[2]), int(tok[3])) if len(tok) >= 4 else (0, 0)
            ticks = max(1, round(ms * TICKS_PER_SECOND / 1000))
            current = {"ticks": ticks, "dx": dx, "dy": dy, "rows": []}
            current_clip["frames"].append(current)
        elif tok[0] == "sequence":
            seq = tok[1]
            if seq not in SEQUENCES:
                fail(f"{where}: unknown sequence {seq}")
            chosen = {}
            for item in tok[2:]:
                layer, cname = item.split("=")
                if (layer, cname) not in clips:
                    fail(f"{where}: unknown clip {layer}={cname}")
                chosen[names[layer]] = (layer, cname)
            sequences[seq] = chosen
            current = None
        else:
            fail(f"{where}: unknown statement {tok[0]}")
    for (layer, cname), clip in clips.items():
        l = layers[clip["layer"]]
        for fr in clip["frames"]:
            if fr["rows"]:
                if l["base"]:
                    fail(f"{path}: clip {layer}={cname}: base layers take no pixel rows")
                if len(fr["rows"]) != l["h"] or any(len(r) != l["w"] for r in fr["rows"]):
                    fail(f"{path}: clip {layer}={cname}: frames must be {l['w']}x{l['h']}")
    if "idle" not in sequences:
        fail(f"{path}: an idle sequence is required")
    for seq in SEQUENCES:
        sequences.setdefault(seq, sequences["idle"])
    return {"layers": layers, "clips": clips, "sequences": sequences, "attach": attach}


def build(deck_dir):
    fixed, suit_pal, order = read_palette(os.path.join(deck_dir, "palette.txt"))
    path = lambda n: os.path.join(deck_dir, n + ".txt")
    deck = {"statics": {}, "figures": {}, "order": order, "fixed": fixed, "suit_pal": suit_pal}
    statics = deck["statics"]

    def add(name, rows, colors):
        statics[name] = resolve(rows, fixed, colors, name)

    suit_rows = {}
    for s in SUITS:
        _, rows = load_image(path("suit-" + s))
        if len(rows) != 11 or len(rows[0]) != 11:
            fail(f"suit-{s} must be 11x11")
        suit_rows[s] = rows
        add("suit_" + s, rows, suit_pal[s])
    for r in RANKS:
        _, rows = load_image(path("rank-" + r))
        if len(rows) != 11:
            fail(f"rank-{r} must be 11 rows tall")
        add("rank_" + r, rows, {})
    _, weli = load_image(path("weli"))
    add("weli", weli, suit_pal["schelln"])
    _, orn = load_image(path("ornament"))
    for s in SUITS:
        add("ornament_" + s, orn, suit_pal[s])

    logical = {ch: i + 1 for i, ch in enumerate(order)}
    for face in FACES:
        meta, base = load_image(path(face))
        h, w = len(base), len(base[0])
        index_rows = []
        for y, row in enumerate(base):
            for x, ch in enumerate(row):
                if ch != "." and ch not in logical:
                    fail(f"{face}: unknown colour '{ch}' at {x},{y}")
            index_rows.append([0 if ch == "." else logical[ch] for ch in row])
        anim_path = path("anim-" + face)
        anim = read_anim(anim_path, w, h) if os.path.exists(anim_path) else {
            "layers": [], "clips": {}, "sequences": {s: {} for s in SEQUENCES}, "attach": {}}
        layer_names = {l["name"]: i for i, l in enumerate(anim["layers"])}
        decor = {}
        for s in SUITS:
            if os.path.exists(path(f"{face}-{s}")):
                ometa, top = load_image(path(f"{face}-{s}"))
                ox, oy = ometa.get("at", [0, 0])
                lname = ometa.get("layer", [None])[0]
                if lname is not None and lname not in layer_names:
                    fail(f"{face}-{s}: unknown layer {lname}")
                statics[f"{face}_{s}_decor"] = resolve(top, fixed, suit_pal[s], f"{face}-{s}")
                decor[s] = {"x": ox, "y": oy, "layer": layer_names.get(lname, -1), "rows": top}
        hold = meta.get("hold")
        if hold is None:
            fail(f"{face}: hold X Y is required")
        deck["figures"][face] = {
            "w": w, "h": h, "rows": base, "index": index_rows, "anim": anim, "decor": decor,
            "hold": (hold[0], hold[1], anim["attach"].get("symbol", -1)), "suit_rows": suit_rows,
        }
    return deck


# --- C++ output ------------------------------------------------------------


def ds_color(rgb):
    r, g, b = rgb >> 16, (rgb >> 8) & 255, rgb & 255
    return 0x8000 | (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)


def c_bytes(rows):
    return ["    " + ",".join(str(v) for v in row) + "," for row in rows]


def write_cpp(deck, name, out):
    ident = name.replace("-", "_")
    L = [
        f"// Generated by tools/cards/build_deck.py from assets/cards/{name}/. Do not edit.",
        f"// Regenerate: python3 tools/cards/build_deck.py assets/cards/{name} packages/carddeck/src/{ident}_art.cpp",
        "",
        f'#include "{ident}_art.hpp"',
        "",
        f"namespace stubn::carddeck::{ident}_art {{",
        "",
        "namespace {",
    ]
    total = 0
    for sname, (pal, rows) in deck["statics"].items():
        L.append(f"constexpr gfx::Color k_{sname}_pal[] = {{0x0000,")
        L.append("    " + ", ".join(f"0x{ds_color(c):04X}" for c in pal) + "};")
        L.append(f"constexpr std::uint8_t k_{sname}_px[] = {{")
        L += c_bytes(rows)
        L.append("};")
        total += len(rows) * len(rows[0]) + 2 * (len(pal) + 1)

    # Figure palettes: one logical colour order, one palette per suit.
    order, fixed = deck["order"], deck["fixed"]
    for s in SUITS:
        cols = [deck["suit_pal"][s].get(ch, fixed.get(ch)) for ch in order]
        L.append(f"constexpr gfx::Color k_figure_pal_{s}[] = {{0x0000,")
        L.append("    " + ", ".join(f"0x{ds_color(c):04X}" for c in cols) + "};")
        total += 2 * (len(cols) + 1)
    logical = {ch: i + 1 for i, ch in enumerate(order)}

    for face, fig in deck["figures"].items():
        anim = fig["anim"]
        L.append(f"constexpr std::uint8_t k_{face}_base[] = {{")
        L += c_bytes(fig["index"])
        L.append("};")
        total += fig["w"] * fig["h"]
        clip_ids = {}
        for ci, ((lname, cname), clip) in enumerate(anim["clips"].items()):
            layer = anim["layers"][clip["layer"]]
            for fi, fr in enumerate(clip["frames"]):
                if fr["rows"]:
                    rows = [[0 if ch == "." else logical[ch] for ch in r] for r in fr["rows"]]
                    L.append(f"constexpr std::uint8_t k_{face}_c{ci}_f{fi}[] = {{")
                    L += c_bytes(rows)
                    L.append("};")
                    total += layer["w"] * layer["h"]
            frames = ", ".join(
                f"{{{f'k_{face}_c{ci}_f{fi}' if fr['rows'] else 'nullptr'}, {fr['ticks']}, {fr['dx']}, {fr['dy']}}}"
                for fi, fr in enumerate(clip["frames"]))
            L.append(f"constexpr gfx::AnimFrame k_{face}_c{ci}_frames[] = {{{frames}}};")
            L.append(f"constexpr gfx::AnimClip k_{face}_c{ci}{{k_{face}_c{ci}_frames, "
                     f"{len(clip['frames'])}, {'true' if clip['loop'] else 'false'}}};")
            clip_ids[(lname, cname)] = f"&k_{face}_c{ci}"
        n = len(anim["layers"])
        if n:
            layers = ", ".join(
                f"{{{l['x']}, {l['y']}, {l['w']}, {l['h']}, {l['parent']}, {'true' if l['base'] else 'false'}}}"
                for l in anim["layers"])
            L.append(f"constexpr gfx::AnimLayer k_{face}_layers[] = {{{layers}}};")
            table = []
            for seq in SEQUENCES:
                chosen = anim["sequences"][seq]
                table += [clip_ids[chosen[i]] if i in chosen else "nullptr" for i in range(n)]
            L.append(f"constexpr const gfx::AnimClip* k_{face}_clips[] = {{{', '.join(table)}}};")
        layers_ref = f"k_{face}_layers" if n else "nullptr"
        clips_ref = f"k_{face}_clips" if n else "nullptr"
        L.append(f"constexpr gfx::AnimFigure k_{face}{{{fig['w']}, {fig['h']}, k_{face}_base, {layers_ref}, {n}, "
                 f"{clips_ref}, {len(SEQUENCES)}}};")

    L.append("}  // namespace")
    L.append("")
    for sname, (_, rows) in deck["statics"].items():
        L.append(f"const gfx::Sprite {sname}{{{len(rows[0])}, {len(rows)}, k_{sname}_px, k_{sname}_pal}};")
    L.append("const gfx::Color* const figurePalette[4] = {" +
             ", ".join(f"k_figure_pal_{s}" for s in SUITS) + "};")
    L.append(f"const FigureArt figures[{len(FACES)}] = {{")
    for face in FACES:
        fig = deck["figures"][face]
        hx, hy, hl = fig["hold"]
        decor = []
        for s in SUITS:
            d = fig["decor"].get(s)
            decor.append(f"{{&{face}_{s}_decor, {d['layer']}, {d['x']}, {d['y']}}}" if d else "{nullptr, -1, 0, 0}")
        L.append(f"    {{&k_{face}, {hx}, {hy}, {hl}, {{{', '.join(decor)}}}}},")
    L.append("};")
    L += ["", f"// Total art data: about {total} bytes.", f"}}  // namespace stubn::carddeck::{ident}_art", ""]
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(L))


# --- Preview rendering (mirrors gfx::drawFigure) ----------------------------


def clip_frame(clip, tick):
    frames = clip["frames"]
    total = sum(f["ticks"] for f in frames)
    if len(frames) <= 1 or total == 0:
        return 0
    if clip["loop"]:
        tick %= total
    elif tick >= total:
        return len(frames) - 1
    for i, f in enumerate(frames):
        if tick < f["ticks"]:
            return i
        tick -= f["ticks"]
    return len(frames) - 1


def render_figure(deck, face, suit, seq, tick):
    """Returns rows of RGB (None = transparent) for one figure frame."""
    fig = deck["figures"][face]
    colors = dict(deck["fixed"], **deck["suit_pal"][suit])
    img = [[None] * fig["w"] for _ in range(fig["h"])]

    def put(rows, x0, y0, palette=colors):
        for y, row in enumerate(rows):
            for x, ch in enumerate(row):
                if ch != "." and 0 <= y0 + y < fig["h"] and 0 <= x0 + x < fig["w"]:
                    img[y0 + y][x0 + x] = palette[ch]

    put(fig["rows"], 0, 0)
    anim = fig["anim"]
    chosen = anim["sequences"][seq]
    offs = []
    for i, l in enumerate(anim["layers"]):
        ox, oy = offs[l["parent"]] if l["parent"] >= 0 else (0, 0)
        fr = None
        if i in chosen:
            clip = anim["clips"][chosen[i]]
            fr = clip["frames"][clip_frame(clip, tick)]
            ox, oy = ox + fr["dx"], oy + fr["dy"]
        offs.append((ox, oy))
        if l["base"]:
            if (ox, oy) != (0, 0):
                region = [r[l["x"]:l["x"] + l["w"]] for r in fig["rows"][l["y"]:l["y"] + l["h"]]]
                put(region, l["x"] + ox, l["y"] + oy)
        elif fr and fr["rows"]:
            put(fr["rows"], l["x"] + ox, l["y"] + oy)
    for s, d in fig["decor"].items():
        if s == suit:
            ox, oy = offs[d["layer"]] if d["layer"] >= 0 else (0, 0)
            put(d["rows"], d["x"] + ox, d["y"] + oy)
    hx, hy, hl = fig["hold"]
    ox, oy = offs[hl] if hl >= 0 else (0, 0)
    put(fig["suit_rows"][suit], hx + ox, hy + oy)
    return img


def sequence_length(deck, seq):
    """Ticks after which every looping clip of `seq` repeats (capped)."""
    from math import gcd
    length = 1
    for fig in deck["figures"].values():
        anim = fig["anim"]
        for key in anim["sequences"][seq].values():
            clip = anim["clips"][key]
            t = sum(f["ticks"] for f in clip["frames"])
            length = length * t // gcd(length, t)
    return min(length, 8 * TICKS_PER_SECOND)


# --- Image writers -------------------------------------------------------------


PAPER = 0xFFFDF6
FELT = 0x2E6B47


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


def figure_grid(deck, seq, tick):
    """All figures of all suits on white cards, as in the game."""
    cw, ch = 36, 44
    W, H = len(SUITS) * (cw + 4) + 4, len(FACES) * (ch + 4) + 4
    canvas = [[to_rgb(FELT)] * W for _ in range(H)]
    for fi, face in enumerate(FACES):
        for si, suit in enumerate(SUITS):
            bx, by = 4 + si * (cw + 4), 4 + fi * (ch + 4)
            for y in range(ch):
                for x in range(cw):
                    canvas[by + y][bx + x] = to_rgb(PAPER)
            img = render_figure(deck, face, suit, seq, tick)
            fig = deck["figures"][face]
            blit(canvas, img, bx + (cw - fig["w"]) // 2, by + ch - fig["h"] - 2)
    return canvas


def write_animations(deck, out_dir, z=4):
    os.makedirs(out_dir, exist_ok=True)
    for seq in SEQUENCES:
        length = sequence_length(deck, seq)
        if seq == "played":
            length = max(length, TICKS_PER_SECOND)  # show the one-shot, then rest
        frames, delays, last = [], [], None
        for tick in range(length):
            grid = figure_grid(deck, seq, tick)
            if grid == last:
                delays[-1] += 1
                continue
            frames.append(grid)
            delays.append(1)
            last = grid
        # GIF delays are in 1/100 s.
        cs = [max(2, round(d * 100 / TICKS_PER_SECOND)) for d in delays]
        path = os.path.join(out_dir, f"figures-{seq}.gif")
        write_gif(path, [zoom(f, z) for f in frames], cs)
        print("wrote", path)
    # Sprite sheet: every figure's base, then each layer frame.
    rows_out = []
    for face in FACES:
        fig, anim = deck["figures"][face], deck["figures"][face]["anim"]
        cells = [render_figure(deck, face, "herz", "idle", 0)]
        for (lname, cname), clip in anim["clips"].items():
            l = anim["layers"][clip["layer"]]
            for fr in clip["frames"]:
                if l["base"]:
                    region = [r[l["x"]:l["x"] + l["w"]] for r in fig["rows"][l["y"]:l["y"] + l["h"]]]
                else:
                    region = fr["rows"] or ["." * l["w"]] * l["h"]
                colors = dict(deck["fixed"], **deck["suit_pal"]["herz"])
                cells.append([[None if ch == "." else colors[ch] for ch in r] for r in region])
        rows_out.append(cells)
    cell_w = max(len(c[0]) for cells in rows_out for c in cells) + 3
    cell_h = max(len(c) for cells in rows_out for c in cells) + 3
    W = max(len(cells) for cells in rows_out) * cell_w + 3
    H = len(rows_out) * cell_h + 3
    sheet = [[to_rgb(0xD9CFBC)] * W for _ in range(H)]
    for ry, cells in enumerate(rows_out):
        for cx, img in enumerate(cells):
            bx, by = 3 + cx * cell_w, 3 + ry * cell_h
            for y in range(len(img)):
                for x in range(len(img[0])):
                    sheet[by + y][bx + x] = to_rgb(PAPER)
            blit(sheet, img, bx, by)
    path = os.path.join(out_dir, "figures-sheet.png")
    write_png(path, W * z, H * z, zoom(sheet, z))
    print("wrote", path)


def write_preview(deck, out, z=6):
    cells = [(pal, rows) for pal, rows in deck["statics"].values()]
    images = []
    for pal, rows in cells:
        images.append([[None if v == 0 else pal[v - 1] for v in row] for row in rows])
    for face in FACES:
        for s in SUITS:
            images.append(render_figure(deck, face, s, "idle", 0))
    cell_w = max(len(i[0]) for i in images) + 2
    cell_h = max(len(i) for i in images) + 2
    cols = 8
    rows_n = (len(images) + cols - 1) // cols
    canvas = [[to_rgb(PAPER)] * (cols * cell_w) for _ in range(rows_n * cell_h)]
    for i, img in enumerate(images):
        blit(canvas, img, (i % cols) * cell_w + 1, (i // cols) * cell_h + 1)
    write_png(out, cols * cell_w * z, rows_n * cell_h * z, zoom(canvas, z))


def main(argv):
    if len(argv) == 4 and argv[2] == "--preview":
        write_preview(build(argv[1]), argv[3])
    elif len(argv) == 4 and argv[2] == "--animations":
        write_animations(build(argv[1]), argv[3])
    elif len(argv) == 3:
        name = os.path.basename(os.path.normpath(argv[1]))
        write_cpp(build(argv[1]), name, argv[2])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv)
