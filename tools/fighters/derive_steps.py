#!/usr/bin/env python3
"""Derives the in-between steps of a legend from its finished poses.

  derive_steps.py <fighters-dir> [ID ...]

Reads assets/fighters/<id>/poses/ and writes, next to the poses they come from:

  run-land, run-push      `pass` with the planted leg reaching forward (just
                          landed) and trailing behind (pushing off)
  back-open, back-draw,   the guarded backstep, from `block`: weight on the
  back-reach              rear leg, leaning away, one foot off the ground

The results are ordinary text poses: retouch them by hand if needed (and then
do not run this again for that legend). The offsets below are art pixels.
They are chosen so that a planted foot moves back through the frame by what
the fighter travels meanwhile, see "Movement" in docs/games/raafn.md.
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "pixelart"))
from pixelart import load_image  # noqa: E402

HIP = 21          # rows from the hip to the soles
LEAN = 9          # how far the head leans back in the backstep
WEIGHT = 3        # ...and the hips
BACK_STEP = 6     # a planted foot between two backstep frames
BACK_LIFT = 4     # the foot that is off the ground
BACK_SHIFT = 9    # drawn this far to the right: room to lean (moves.txt: DX -9)
RUN_STEP = 8      # a planted foot between two running frames

# Column that separates the legs in `pass`: left of it is the trailing leg.
PASS_SPLIT = {"dolasilla": 14, "frischler": 14, "hexe": 16, "hofer": 13, "huisele": 20,
              "krampus": 14, "laurin": 13, "oetzi": 25, "salvan": 14, "yeti": 12}


def lowest(rows):
    return max(y for y, row in enumerate(rows) if row.strip("."))


def feet_split(rows):
    """Column halfway between the feet (or the middle of a single one)."""
    bottom = lowest(rows)
    ink = [x for x in range(len(rows[0])) if any(r[x] != "." for r in rows[bottom - 3:bottom + 1])]
    gap = max(zip(ink, ink[1:]), key=lambda pair: pair[1] - pair[0])
    return (gap[0] + gap[1] + 1) // 2 if gap[1] - gap[0] > 1 else (ink[0] + ink[-1] + 1) // 2


def bend(rows, split, left, right, lean=0, weight=0, front="right"):
    """Moves the feet by (dx, lift) either side of `split`; the hips follow by
    `weight` and the head by `lean` more, both backwards. Hips, knees and
    soles stay connected: the shift grows from the hip down to the foot."""
    width, bottom = len(rows[0]), lowest(rows)
    hip = bottom - HIP
    top = min(y for y, row in enumerate(rows) if row.strip("."))
    out = [["."] * width for _ in rows]

    def put(y, x, ch):
        if ch == ".":
            return
        if not 0 <= x < width:
            raise ValueError(f"pixel leaves the frame at {x},{y}")
        out[y][x] = ch

    for y in range(top, hip):
        dx = -weight - round(lean * (hip - y) / (hip - top))
        for x, ch in enumerate(rows[y]):
            put(y, x + dx, ch)
    legs = {"left": (range(0, split), left), "right": (range(split, width), right)}
    order = ("left", "right") if front == "right" else ("right", "left")
    for y in range(hip, bottom + 1):
        edges = {}
        for side in order:
            columns, (dx, lift) = legs[side]
            # A lifted leg is bent: shorter, but the foot keeps its shape.
            length = HIP - lift
            step = y - hip
            if step > length:
                continue
            knee = max(1, length - 6)
            source = y + lift if step >= knee else hip + step * (knee + lift) // knee
            t = step / length
            shift = round(dx * t - weight * (1 - t))
            for x in columns:
                put(y, x + shift, rows[source][x])
            joined = rows[source][split - 1] != "." and rows[source][split] != "."
            edges[side] = (split - 1 if side == "left" else split, shift, source, joined)
        if len(edges) == 2 and all(e[3] for e in edges.values()):
            (lx, ls, source, _), (rx, rs, _, _) = edges["left"], edges["right"]
            for x in range(lx + ls + 1, rx + rs):  # cloth stretches between the legs
                put(y, x, rows[source][lx])
    return ["".join(row) for row in out]


def derive(name, poses):
    def load(pose):
        _, rows = load_image(os.path.join(poses, pose + ".txt"))
        return rows

    result = {}
    guard = ["." * BACK_SHIFT + row[:-BACK_SHIFT] for row in load("block")]
    split = feet_split(guard)
    back = {"lean": LEAN, "weight": WEIGHT}
    if name == "tatzelwurm":  # no feet: the coils gather and stretch
        result["back-open"] = bend(guard, split, (0, 0), (0, 0), **back)
        result["back-draw"] = bend(guard, split, (4, 0), (0, 0), **back)
        result["back-reach"] = bend(guard, split, (-3, 0), (-4, 0), **back)
    else:
        result["back-open"] = bend(guard, split, (0, 0), (0, 0), **back)
        result["back-draw"] = bend(guard, split, (BACK_STEP, 0), (-3, BACK_LIFT), front="left", **back)
        result["back-reach"] = bend(guard, split, (-3, BACK_LIFT), (-BACK_STEP, 0), **back)
    if name == "oetzi":  # his own running poses: the planted leg is the left one
        for pose, out in (("run-pass", "run-land"), ("run-pass-alt", "run-land-alt")):
            rows = load(pose)
            result[out] = bend(rows, PASS_SPLIT[name], (10, 0), (-3, 0), front="left")
    else:
        rows = load("pass")
        split = PASS_SPLIT.get(name, 0)  # 0: one body, bent as a whole
        result["run-land"] = bend(rows, 0, (0, 0), (RUN_STEP, 0))
        result["run-push"] = bend(rows, split, (5, 0), (-RUN_STEP, 0))
    return result


def main(argv):
    if len(argv) < 2:
        sys.exit(__doc__)
    root = argv[1]
    for name in argv[2:] or sorted(os.listdir(root)):
        poses = os.path.join(root, name, "poses")
        for pose, rows in derive(name, poses).items():
            with open(os.path.join(poses, pose + ".txt"), "w", encoding="utf-8", newline="\n") as out:
                out.write("\n".join(rows) + "\n")


if __name__ == "__main__":
    main(sys.argv)
