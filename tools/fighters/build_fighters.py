#!/usr/bin/env python3
"""Builds the Raafn DS fighters from text pixel art.

Each fighter lives in assets/fighters/<id>/ (text format: see
tools/pixelart/pixelart.py; one character per pixel, `.` transparent):

  palette.txt   `<char> RRGGBB` colours, plus `@p2 <char>=RRGGBB ...`: the
                second costume (player 2 in a mirror match; palette swap)
  <part>.txt    body parts (head, torso, arm-guard, legs-kick, ...)
  fighter.txt   how parts make poses and poses make moves:
                  size W H              frame size
                  anchor X              x of the feet's centre (facing right)
                  pose NAME             then one line per part, back to front:
                    PART X Y [flip|rot90|rot270]  top-left of the part in the frame
                  move MOVE loop|once [active N reach R]
                    frame MS POSE [DX DY] DX/DY move the fighter in that frame
                Moves: idle, walk, back, punch, kick, hit, block, ko, jump, crouch,
                low-punch, low-kick, super, special and low-special. An attack's frame
                `active` (0-based) hits if the opponent is within `reach` px.

A fighter can build on another one (placeholder art for new legends):

  base ID                 first line: start from ID's parts, palette, poses
                          and moves; own part files and palette lines
                          replace or add to them, later statements win
  margin N                N more rows at the top of every frame (tall hats)
  scale N                 drawn at N/4 of the art size (default 6: 1.5 times)
  shift PART DX DY        move PART in every pose (e.g. a bigger head)
  attach PART TO DX DY back|front [flip]
                          draw PART with every TO (behind or in front of
                          it), offset from TO's position: tails, capes, weapons

Poses are composed at build time into full frames (identical poses are
stored once), so the runtime only copies indexed pixels, mirrored when the
fighter faces left.

  build_fighters.py <fighters-dir> <out.cpp>          C++ data (committed;
                                                      CI checks it is current)
  build_fighters.py <fighters-dir> --preview <dir>    GIF of every move and a
                                                      pose sheet per fighter
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "pixelart"))
from pixelart import blit, c_bytes, ds_color, load_image, to_rgb, write_gif, write_png, zoom  # noqa: E402

MOVES = ["idle", "walk", "back", "punch", "kick", "hit", "block", "ko", "jump", "crouch", "low-punch", "low-kick", "super", "special", "low-special"]
TICKS_PER_SECOND = 60


def fail(msg):
    sys.exit(f"build_fighters: {msg}")


def read_palette(path, colors=None, p2=None, order=None):
    colors, p2, order = dict(colors or {}), dict(p2 or {}), list(order or [])
    for n, line in enumerate(open(path, encoding="utf-8"), 1):
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        parts = line.split()
        if parts[0] == "@p2":
            for item in parts[1:]:
                ch, rgb = item.split("=")
                if ch not in colors:
                    fail(f"{path}:{n}: @p2 overrides unknown colour {ch}")
                p2[ch] = int(rgb, 16)
        elif len(parts) == 2 and len(parts[0]) == 1:
            if parts[0] not in colors:
                order.append(parts[0])
            colors[parts[0]] = int(parts[1], 16)
        else:
            fail(f"{path}:{n}: expected '<char> RRGGBB' or '@p2 c=RRGGBB ...'")
    return colors, p2, order


def transform(rows, op):
    """flip: mirror; rot90 / rot270: quarter turn clockwise / anticlockwise."""
    if op == "flip":
        return [r[::-1] for r in rows]
    if op == "rot90":
        return ["".join(rows[len(rows) - 1 - y][x] for y in range(len(rows))) for x in range(len(rows[0]))]
    if op == "rot270":
        return ["".join(rows[y][len(rows[0]) - 1 - x] for y in range(len(rows))) for x in range(len(rows[0]))]
    return rows


def read_statements(path):
    lines = []
    with open(path, encoding="utf-8") as source:
        for n, line in enumerate(source, 1):
            line = line.split("#", 1)[0].strip()
            if line:
                lines.append((f"{path}:{n}", line.split()))
    return lines


def read_definition(fdir, root):
    """Parts, palette and statements of a fighter, following `base` chains."""
    lines = read_statements(os.path.join(fdir, "fighter.txt"))
    base = None
    if lines and lines[0][1][0] == "base":
        base = read_definition(os.path.join(root, lines[0][1][1]), root)
        lines = lines[1:]
    parts = dict(base["parts"]) if base else {}
    for fn in sorted(os.listdir(fdir)):
        if fn.endswith(".txt") and fn not in ("palette.txt", "fighter.txt"):
            _, rows = load_image(os.path.join(fdir, fn))
            width = max(len(r) for r in rows)
            parts[fn[:-4]] = [r.ljust(width, ".") for r in rows]
    if base:
        colors, p2, order = read_palette(os.path.join(fdir, "palette.txt"), base["colors"], base["p2"],
                                         base["order"])
    else:
        colors, p2, order = read_palette(os.path.join(fdir, "palette.txt"))
    return {"parts": parts, "colors": colors, "p2": p2, "order": order,
            "lines": (base["lines"] if base else []) + lines}


def load_fighter(fdir, root=None):
    fid = os.path.basename(os.path.normpath(fdir))
    d = read_definition(fdir, root or os.path.dirname(os.path.normpath(fdir)))
    colors, p2, order, parts = d["colors"], d["p2"], d["order"], d["parts"]
    for name, rows in parts.items():
        for y, row in enumerate(rows):
            for x, ch in enumerate(row):
                if ch != "." and ch not in colors:
                    fail(f"{fid}/{name}: unknown colour '{ch}' at {x},{y}")

    size = anchor = None
    margin, scale = 0, 6
    pose_defs, moves, attach, shift = {}, {}, [], {}
    pose = move = None
    art_dir = os.path.join(fdir, "poses")
    move_file = os.path.join(art_dir, "moves.txt")
    local_moves = read_statements(move_file) if os.path.isfile(move_file) else []
    for where, tok in local_moves:
        if tok[0] not in ("move", "frame"):
            fail(f"{where}: expected move or frame in a sheet's move overrides")
    for where, tok in d["lines"] + local_moves:
        if tok[0] == "size":
            size = (int(tok[1]), int(tok[2]))
        elif tok[0] == "anchor":
            anchor = int(tok[1])
        elif tok[0] == "margin":
            margin = int(tok[1])  # extra rows on top (taller heads and hats)
        elif tok[0] == "scale":
            scale = int(tok[1])
            if not 1 <= scale <= 12:
                fail(f"{where}: scale must be 1 to 12 quarters")
        elif tok[0] == "attach":
            # attach PART TO DX DY back|front [flip]: drawn with every TO
            attach.append((tok[1], tok[2], int(tok[3]), int(tok[4]), tok[5], tok[6:]))
        elif tok[0] == "shift":
            shift[tok[1]] = (int(tok[2]), int(tok[3]))
        elif tok[0] == "pose":
            pose, move = [], None
            pose_defs[tok[1]] = pose
        elif tok[0] == "move":
            if tok[1] not in MOVES:
                fail(f"{where}: unknown move {tok[1]}")
            opts = tok[3:]
            active = int(opts[opts.index("active") + 1]) if "active" in opts else -1
            reach = int(opts[opts.index("reach") + 1]) if "reach" in opts else 0
            move, pose = {"loop": tok[2] == "loop", "active": active, "reach": reach, "frames": []}, None
            moves[tok[1]] = move
        elif tok[0] == "frame":
            if move is None:
                fail(f"{where}: frame outside a move")
            dx, dy = (int(tok[3]), int(tok[4])) if len(tok) >= 5 else (0, 0)
            ticks = max(1, round(int(tok[1]) * TICKS_PER_SECOND / 1000))
            move["frames"].append({"pose": tok[2], "ticks": ticks, "dx": dx, "dy": dy, "where": where})
        elif pose is not None:
            if tok[0] not in parts:
                fail(f"{where}: unknown part {tok[0]}")
            pose.append((where, tok[0], int(tok[1]), int(tok[2]), tok[3:]))
        else:
            fail(f"{where}: unknown statement {tok[0]}")
    if size is None or anchor is None:
        fail(f"{fid}: size and anchor are required")
    size = (size[0], size[1] + margin)

    poses = {}
    for name, placed in pose_defs.items():
        layers = []
        for where, part, x, y, ops in placed:
            sx, sy = shift.get(part, (0, 0))
            item = (where, part, x + sx, y + sy + margin, ops)
            layers += [(where, a[0], item[2] + a[2], item[3] + a[3], a[5])
                       for a in attach if a[1] == part and a[4] == "back"]
            layers.append(item)
            layers += [(where, a[0], item[2] + a[2], item[3] + a[3], a[5])
                       for a in attach if a[1] == part and a[4] == "front"]
        img = [["."] * size[0] for _ in range(size[1])]
        for where, part, x, y, ops in layers:
            if part not in parts:
                fail(f"{where}: unknown part {part}")
            rows = parts[part]
            for op in ops:
                rows = transform(rows, op)
            if x < 0 or y < 0 or x + len(rows[0]) > size[0] or y + len(rows) > size[1]:
                fail(f"{where}: {fid}: part {part} at {x},{y} leaves the {size[0]}x{size[1]} frame")
            for py, row in enumerate(rows):
                for px, ch in enumerate(row):
                    if ch != ".":
                        img[y + py][x + px] = ch
        poses[name] = ["".join(r) for r in img]

    # A finished sheet replaces this legend's art only. Descendants still
    # inherit the editable parts and pose definitions from read_definition.
    if os.path.isdir(art_dir):
        # A full sheet can have its own palette independent of inherited parts.
        sheet_palette = os.path.join(art_dir, "palette.txt")
        if os.path.isfile(sheet_palette):
            colors, p2, order = read_palette(sheet_palette)
            poses.clear()
        for filename in sorted(os.listdir(art_dir)):
            if filename in ("moves.txt", "palette.txt") or not filename.endswith(".txt"):
                continue
            imported = os.path.join(art_dir, filename)
            _, rows = load_image(imported)
            if len(rows) != size[1] or any(len(row) != size[0] for row in rows):
                fail(f"{imported}: expected a {size[0]}x{size[1]} pose")
            if {ch for row in rows for ch in row} - colors.keys() - {"."}:
                fail(f"{imported}: uses a colour outside the fighter's palette")
            poses[filename[:-4]] = rows
    for m in MOVES:
        if m not in moves or not moves[m]["frames"]:
            fail(f"{fid}: move {m} is missing")
        for fr in moves[m]["frames"]:
            if fr["pose"] not in poses:
                fail(f"{fr['where']}: unknown pose {fr['pose']}")
        a = moves[m]["active"]
        if a >= len(moves[m]["frames"]):
            fail(f"{fid}: move {m}: active frame {a} does not exist")
    return {"id": fid, "colors": colors, "p2": p2, "order": order, "size": size, "anchor": anchor,
            "scale": scale, "poses": poses, "moves": moves}


def load_all(root):
    dirs = sorted(d for d in os.listdir(root) if os.path.exists(os.path.join(root, d, "fighter.txt")))
    if not dirs:
        fail(f"{root}: no fighters")
    return [load_fighter(os.path.join(root, d)) for d in dirs]


# --- C++ output ------------------------------------------------------------


def write_cpp(fighters, out):
    L = [
        "// Generated by tools/fighters/build_fighters.py from assets/fighters/. Do not edit.",
        "// Regenerate: python3 tools/fighters/build_fighters.py assets/fighters apps/raafn/src/fighters_art.cpp",
        "",
        '#include "fighter_art.hpp"',
        "",
        "namespace raafn {",
        "",
        "namespace {",
    ]
    total = 0
    for f in fighters:
        fid = f["id"].replace("-", "_")
        logical = {ch: i + 1 for i, ch in enumerate(f["order"])}
        for pi, pal in enumerate((f["colors"], dict(f["colors"], **f["p2"]))):
            L.append(f"constexpr gfx::Color k_{fid}_pal{pi}[] = {{0x0000,")
            L.append("    " + ", ".join(f"0x{ds_color(pal[ch]):04X}" for ch in f["order"]) + "};")
        used, ids = [], {}
        for m in MOVES:
            for fr in f["moves"][m]["frames"]:
                img = tuple(f["poses"][fr["pose"]])
                if img not in ids:
                    ids[img] = len(used)
                    used.append(img)
        for i, img in enumerate(used):
            L.append(f"constexpr std::uint8_t k_{fid}_pose{i}[] = {{")
            L += c_bytes([[0 if ch == "." else logical[ch] for ch in row] for row in img])
            L.append("};")
            total += f["size"][0] * f["size"][1]
        for m in MOVES:
            mv = f["moves"][m]
            frames = ", ".join(
                f"{{k_{fid}_pose{ids[tuple(f['poses'][fr['pose']])]}, {fr['ticks']}, {fr['dx']}, {fr['dy']}}}"
                for fr in mv["frames"])
            L.append(f"constexpr gfx::AnimFrame k_{fid}_{m.replace('-', '_')}[] = {{{frames}}};")
        moves = ",\n        ".join(
            f"{{{{k_{fid}_{m.replace('-', '_')}, {len(f['moves'][m]['frames'])}, {'true' if f['moves'][m]['loop'] else 'false'}}}, "
            f"{f['moves'][m]['active']}, {f['moves'][m]['reach']}}}"
            for m in MOVES)
        w, h = f["size"]
        L.append(f'constexpr FighterArt k_{fid}{{"{f["id"]}", {w}, {h}, {f["anchor"]}, {f["scale"]}, '
                 f"{{k_{fid}_pal0, k_{fid}_pal1}},\n    {{{moves}}}}};")
        L.append(f"// {f['id']}: {len(used)} poses, about {len(used) * w * h} bytes.")
    L.append("}  // namespace")
    L.append("")
    for fighter in fighters:
        fid = fighter["id"].replace("-", "_")
        L.append(f"const FighterArt& {fid}Art = k_{fid};")
    L.append("const FighterArt* const kRoster[] = {" + ", ".join(f"&k_{f['id'].replace('-', '_')}" for f in fighters)
             + "};")
    L.append(f"const int kRosterSize = {len(fighters)};")
    L += ["", f"// Total pose data: about {total} bytes.", "}  // namespace raafn", ""]
    with open(out, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(L))


# --- Previews ----------------------------------------------------------------


SKY, FLOOR = 0xF2C9A0, 0x8C6A4A


def render_pose(f, pose, palette):
    return [[None if ch == "." else palette[ch] for ch in row] for row in f["poses"][pose]]


def write_previews(fighters, out_dir, z=4):
    os.makedirs(out_dir, exist_ok=True)
    for f in fighters:
        w, h = f["size"]
        pal = f["colors"]
        # Every move in turn (one-shots twice, loops for a second), on a strip
        # of floor, with the fighter's movement applied.
        W, H = w + 48, h + 8
        frames, delays, last = [], [], None
        for m in MOVES:
            mv = f["moves"][m]
            length = sum(fr["ticks"] for fr in mv["frames"])
            span = max(length, TICKS_PER_SECOND) if mv["loop"] else length + TICKS_PER_SECOND // 2
            for tick in range(span):
                t = tick % length if mv["loop"] else min(tick, length - 1)
                for fr in mv["frames"]:
                    if t < fr["ticks"]:
                        break
                    t -= fr["ticks"]
                canvas = [[to_rgb(SKY)] * W for _ in range(H)]
                for y in range(h + 2, H):
                    canvas[y] = [to_rgb(FLOOR)] * W
                blit(canvas, render_pose(f, fr["pose"], pal), 24 + fr["dx"], 2 + fr["dy"])
                if canvas == last:
                    delays[-1] += 1
                    continue
                frames.append(canvas)
                delays.append(1)
                last = canvas
        cs = [max(2, round(d * 100 / TICKS_PER_SECOND)) for d in delays]
        path = os.path.join(out_dir, f"{f['id']}-moves.gif")
        write_gif(path, [zoom(fr, z) for fr in frames], cs)
        print("wrote", path)
        # Pose sheet: every pose in both costumes.
        names = list(f["poses"])
        cw, ch = w + 4, h + 4
        sheet = [[to_rgb(0xD9CFBC)] * (len(names) * cw + 4) for _ in range(2 * ch + 4)]
        for row, palette in enumerate((pal, dict(pal, **f["p2"]))):
            for i, name in enumerate(names):
                bx, by = 4 + i * cw, 4 + row * ch
                for y in range(h):
                    for x in range(w):
                        sheet[by + y][bx + x] = to_rgb(0xFFFDF6)
                blit(sheet, render_pose(f, name, palette), bx, by)
        path = os.path.join(out_dir, f"{f['id']}-poses.png")
        write_png(path, len(sheet[0]) * z, len(sheet) * z, zoom(sheet, z))
        print("wrote", path)


def main(argv):
    if len(argv) == 4 and argv[2] == "--preview":
        write_previews(load_all(argv[1]), argv[3])
    elif len(argv) == 3:
        write_cpp(load_all(argv[1]), argv[2])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv)
