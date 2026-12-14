#!/usr/bin/env python3
"""Convert a 4 x 5 fighter PNG into palette-indexed text poses (requires Pillow).

Usage: import_sheet.py <sheet.png> <layout.json> <fighter-dir>

The layout gives the destination size, foot anchor and scale shared by every
pose. Per-pose anchors and ground lines are source-cell coordinates. A crop
can trim a cell or recover a figure that crosses a grid line.
"""

import argparse
import json
from pathlib import Path
import re

from PIL import Image, ImageDraw

from build_fighters import read_palette, to_rgb


COLUMNS = 4
ROWS = 5
POSES = (
    "stand", "breathe", "stride", "pass",
    "coil", "strike", "recover", "chamber",
    "kick", "hit", "block", "crouch",
    "jab-low", "sweep", "jump", "fall",
    "ko",
)


def visible(r, g, b, a):
    # Allow slightly off-key magenta along hard sprite edges.
    magenta = r >= 140 and b >= 135 and min(r, b) - g >= 70
    return a >= 128 and not magenta


def ink_bounds(image):
    rgba = memoryview(image.tobytes())
    mask = bytes(255 if visible(*pixel) else 0
                 for pixel in zip(rgba[::4], rgba[1::4], rgba[2::4], rgba[3::4]))
    return Image.frombytes("L", image.size, mask).getbbox()


def color_index(pixel, palette):
    if not visible(*pixel):
        return "."
    r, g, b, _ = pixel
    return min(palette, key=lambda ch: 2 * (r - palette[ch][0]) ** 2
               + 4 * (g - palette[ch][1]) ** 2 + 3 * (b - palette[ch][2]) ** 2)


def cell_rect(size, i, rows=ROWS):
    width, height = size
    row, col = divmod(i, COLUMNS)
    return (width * col // COLUMNS, height * row // rows,
            width * (col + 1) // COLUMNS, height * (row + 1) // rows)


def convert_pose(sheet, rect, placement, size, anchor, scale, palette, fixed_palette):
    x, y, right, bottom = rect
    crop = placement.get("crop", [0, 0, right - x, bottom - y])
    left, top, right, bottom = crop
    if not (0 <= x + left < x + right <= sheet.width and
            0 <= y + top < y + bottom <= sheet.height):
        raise ValueError("crop leaves the sheet")
    cell = sheet.crop((x + left, y + top, x + right, y + bottom))
    bounds = ink_bounds(cell)
    if bounds is None:
        raise ValueError("empty pose")

    x0, y0, x1, y1 = bounds
    foot_x = placement.get("anchor", (x0 + x1) / 2 + left)
    ground = placement.get("ground", y1 + top)
    width, height = size
    dw, dh = round((x1 - x0) * scale), round((y1 - y0) * scale)
    dx = anchor + round((left + x0 - foot_x) * scale)
    # Round the bottom edge first so both feet stay on the same ground row.
    dy = height + round((top + y1 - ground) * scale) - dh
    if dw <= 0 or dh <= 0 or not (0 <= dx <= width - dw and 0 <= dy <= height - dh):
        raise ValueError(f"pose would clip ({dx}, {dy}, {dw}, {dh}) on {width}x{height}")

    grid = cell.crop(bounds).resize((dw, dh), Image.Resampling.NEAREST)
    pixels = grid.load()
    sprite = ["." * width] * height
    wardrobe = None
    if "costume" in placement:
        mask = Image.new("1", (width, height))
        ImageDraw.Draw(mask).polygon([tuple(pt) for pt in placement["costume"]], fill=1)
        wardrobe = mask.load()
    for row in range(dh):
        art = "".join(
            color_index(pixels[col, row],
                        palette if wardrobe is None or wardrobe[dx + col, dy + row] else fixed_palette)
            for col in range(dw)
        )
        sprite[dy + row] = "." * dx + art + "." * (width - dx - dw)
    return "\n".join(sprite) + "\n"


def import_sheet(path, layout, fighter):
    sheet_palette = fighter / "poses" / "palette.txt"
    palette = sheet_palette if sheet_palette.is_file() else fighter / "palette.txt"
    raw_colors, second_costume, _ = read_palette(palette)
    allowed = layout.get("colors", raw_colors.keys())
    colors = {ch: to_rgb(raw_colors[ch]) for ch in allowed if ch != "."}
    if not 1 <= len(colors) <= 32:
        raise ValueError("the fighter needs 1 to 32 opaque palette colours")
    fixed_colors = {ch: rgb for ch, rgb in colors.items() if ch not in second_costume}
    if not fixed_colors:
        raise ValueError("the palette needs at least one colour shared by both costumes")
    size, anchor, scale = layout["size"], layout["anchor"], layout["scale"]
    if len(size) != 2 or not all(0 < n < 256 for n in size) or not (0 <= anchor < size[0] and scale > 0):
        raise ValueError("invalid frame size, anchor or scale")
    placements = layout.get("poses", {})
    rows, names = layout.get("rows", ROWS), layout.get("frames", POSES)
    if rows < 1 or not 1 <= len(names) <= COLUMNS * rows or len(set(names)) != len(names) or any(
        not re.fullmatch(r"[a-z][a-z0-9-]*", name) or name in ("moves", "palette") for name in names
    ):
        raise ValueError("invalid frame list for the grid")
    if placements.keys() - set(names):
        raise ValueError("layout contains unknown poses")

    with Image.open(path, formats=["PNG"]) as source:
        sheet = source.convert("RGBA")
    for i in range(len(names), COLUMNS * rows):
        if ink_bounds(sheet.crop(cell_rect(sheet.size, i, rows))):
            raise ValueError(f"expected blank cell at row {i // COLUMNS + 1}, column {i % COLUMNS + 1}")

    frames = {}
    for i, name in enumerate(names):
        try:
            frames[name] = convert_pose(sheet, cell_rect(sheet.size, i, rows),
                                        placements.get(name, {}), size, anchor, scale,
                                        colors, fixed_colors)
        except ValueError as err:
            raise ValueError(f"{name}: {err}") from err
    if "breath_row" in layout:
        row = layout["breath_row"]
        if not 0 < row < size[1] or "stand" not in frames or "breathe" not in frames:
            raise ValueError("breath_row requires stand and breathe and must be within the frame")
        # Lower the standing frame by one pixel above the chest. The hips,
        # heels and costume stay registered while the shoulders settle.
        stand = frames["stand"].splitlines()
        frames["breathe"] = "\n".join(["." * size[0], *stand[:row], *stand[row + 1:]]) + "\n"
    directory = fighter / "poses"
    directory.mkdir(exist_ok=True)
    for name, frame in frames.items():
        (directory / f"{name}.txt").write_text(frame, encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sheet", type=Path)
    parser.add_argument("layout", type=Path)
    parser.add_argument("fighter", type=Path)
    args = parser.parse_args()
    try:
        import_sheet(args.sheet, json.loads(args.layout.read_text(encoding="utf-8")), args.fighter)
    except (OSError, KeyError, ValueError) as err:
        parser.error(str(err))


if __name__ == "__main__":
    main()
