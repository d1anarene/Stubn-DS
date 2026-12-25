"""Generate the Alpenglow Pico Launcher theme, icons and covers (Pillow >= 10.1)."""
import json
import random
import struct
import sys
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "icons"))
from make_icon import parse, write_bmp

OUT = Path("dist/_pico")
THEME = OUT / "themes/alpenglow"
INK = "#101830"
MINT = "#65ffdc"
WHITE = "#f8f8ff"
LILAC = "#c5caff"


def rgb(color):
    return dict(zip("rgb", bytes.fromhex(color[1:])))


def gradient(draw, start, end, a, b):
    for y in range(start, end + 1):
        t = (y - start) / (end - start)
        draw.line((0, y, 255, y), tuple(round(x + (z - x) * t)
                  for x, z in zip(rgb(a).values(), rgb(b).values())))


def landscape():
    rng = random.Random(1903)
    sky = Image.new("RGB", (256, 192))
    d = ImageDraw.Draw(sky)
    gradient(d, 0, 40, "#191743", "#7856c8")
    gradient(d, 40, 78, "#7856c8", "#ff8086")
    gradient(d, 78, 105, "#ff8086", "#ffcc83")
    for _ in range(84):
        d.point((rng.randrange(256), rng.randrange(54)), rng.choice([LILAC, "#9780dc"]))
    for x, y in [(21, 33), (78, 15), (127, 40), (223, 21)]:
        d.line((x-2, y, x+2, y), WHITE)
        d.line((x, y-2, x, y+2), WHITE)
    d.ellipse((154, 30, 204, 80), "#ffde90")
    for y in (57, 63, 68, 72):
        d.line((150, y, 208, y), sky.getpixel((0, y)))
    for x, y in [(4, 57), (110, 67), (189, 51), (139, 62)]:
        d.line((x, y, x+34, y), "#ffacac")
        d.line((x+12, y-2, x+26, y-2), "#ffacac")

    # Faceted ridges with a ribbon of sunset on the east faces.
    for x, y, w, dark, light in [
        (147, 70, 46, "#9254a7", "#ff9995"), (215, 62, 54, "#784aa1", "#ff9995"),
        (39, 49, 64, "#423886", "#c56099"), (99, 52, 60, "#443484", "#ec7798"),
        (77, 34, 64, "#292862", "#a8549a"), (249, 47, 63, "#343070", "#d26998")]:
        d.polygon([(x-w, 100), (x-14, y+14), (x-9, y+12), (x, y),
                   (x+16, y+21), (x+w, 100)], dark)
        d.polygon([(x, y), (x+16, y+21), (x+w, 100), (x+13, y+31),
                   (x+15, y+34), (x+6, y+19), (x+9, y+21)], light)
        d.polygon([(x-17, y+18), (x-9, y+12), (x, y), (x+9, y+12),
                   (x+2, y+7), (x+3, y+12), (x-2, y+7), (x-11, y+19),
                   (x-8, y+13)], "#ffd1c2")
    for side in (-1, 1):
        edge = 0 if side == 1 else 255
        for n in range(155):
            x = edge + side*n
            y = 69 + n//5 + rng.randrange(4)
            d.line((x, y, x, 101), "#262052")
    gradient(d, 101, 191, "#9a61bd", INK)
    for _ in range(170):
        x, y = rng.randrange(256), rng.randrange(101, 139)
        color = "#ffb292" if abs(x-177) < rng.randrange(26) else "#55429b"
        d.line((x, y, x+rng.randrange(1, 13), y), color)
    return sky


def pines(d, base, height, color):
    rng = random.Random(height)
    for x in range(-4, 264, 4):
        h = int(height * ((x-128)/128)**4) + rng.randrange(3, 13)
        for k in range(h):
            w = int((k + 2*(k % 6)) * 0.16)
            d.line((x-w, base-h+k, x+w, base-h+k), color)


def screens():
    top = landscape()
    d = ImageDraw.Draw(top)
    pines(d, 128, 69, INK)
    d.rectangle((0, 128, 255, 191), INK)
    d.rounded_rectangle((8, 118, 247, 185), 10, INK, "#596399")
    d.rounded_rectangle((16, 125, 57, 166), 8, "#253055")
    d.line((22, 118, 55, 118), MINT)
    bottom = Image.new("RGB", (256, 192))
    d = ImageDraw.Draw(bottom)
    gradient(d, 0, 128, INK, "#34275d")
    gradient(d, 128, 191, "#34275d", "#995297")
    for x in range(8, 256, 16):
        for y in range(32, 176, 16):
            d.point((x, y), "#534479")
    pines(d, 192, 49, "#241f4b")
    pines(d, 193, 26, INK)
    return top, bottom


def pixel(r, g, b):
    return 0x8000 | (r >> 3) | (g >> 3) << 5 | (b >> 3) << 10


def pixels(image):
    if hasattr(image, "get_flattened_data"):
        return image.get_flattened_data()
    return image.getdata()


def bitmap(name, image):
    data = [pixel(*p) for p in pixels(image)]
    (THEME / name).write_bytes(struct.pack("<49152H", *data))


def texture(name, indices, palette, count=32):
    colors = [pixel(*rgb(c).values()) & 0x7fff for c in palette]
    (THEME / (name+"Pltt.bin")).write_bytes(struct.pack(f"<{count}H", *colors,
                                                       *([0]*(count-len(colors)))))
    (THEME / (name+".bin")).write_bytes(indices)


def cell(grid, selected):
    # Pico transfers a full 64x64 for the grid, but samples only the first 48x48.
    width, height = (48, 48) if grid else (209, 49)
    image = Image.new("L", (64, 64) if grid else (256, 49))
    d = ImageDraw.Draw(image)
    colors = [INK, "#263254", "#50557c", MINT, "#18415a"]
    # A3I5: high three bits are opacity, low five are palette index.
    d.rounded_rectangle((2, 2, width-3, height-3), 9, 0xe4 if selected else 0xc1,
                        0xe3 if selected else 0xe2, 2 if selected else 1)
    if selected:
        d.line((width//2-5, height-4, width//2+5, height-4), 0xe3)
    name = "gridcell" if grid else "bannerListCell"
    texture(name + ("Selected" if selected else ""), image.tobytes(), colors)
    preview = Image.new("RGBA", image.size)
    preview.putdata([(*rgb(colors[v & 31]).values(), (v >> 5)*255//7) for v in pixels(image)])
    return preview.crop((0, 0, width, height))


def cover(path, background, icon, title):
    """Coverflow art: 128x96 at 8 bpp, of which Pico shows the left 106 columns."""
    image = Image.new("RGB", (128, 96), INK)
    image.paste(background.crop((75, 18, 181, 114)))
    d = ImageDraw.Draw(image)
    d.rectangle((0, 77, 105, 95), INK)
    d.line((0, 76, 105, 76), MINT)
    font = ImageFont.load_default(size=13)
    d.fontmode = "1"
    d.text((53, 86), title, WHITE, font, anchor="mm")
    big = icon.resize((64, 64), Image.Resampling.NEAREST)
    shadow = Image.new("RGBA", big.size, INK)
    shadow.putalpha(big.getchannel("A").point(lambda a: a // 2))
    image.paste(shadow, (23, 9), shadow)
    image.paste(big, (21, 6), big)
    # Color 0 stays unused, 2D hardware can treat it as transparent.
    image = image.quantize(255, dither=Image.Dither.NONE)
    palette = image.convert("RGB").getcolors(256)
    colors = [color for _, color in palette]
    index = {color: i + 1 for i, color in enumerate(colors)}
    data = bytes(index[p] for p in pixels(image.convert("RGB")))
    table = b"".join(bytes((b, g, r, 0)) for r, g, b in [(0, 0, 0)] + colors).ljust(1024, b"\0")
    # Pico expects the palette at 0x36, so a plain 40-byte info header. Rows are bottom-up.
    header = struct.pack("<2sIHHI", b"BM", 1078 + len(data), 0, 0, 1078)
    header += struct.pack("<IiiHHIIiiII", 40, 128, 96, 1, 8, 0, len(data), 2835, 2835, 256, 0)
    rows = b"".join(data[y*128:(y+1)*128] for y in reversed(range(96)))
    path.write_bytes(header + table + rows)


def metadata():
    def position(x, y):
        return {"position": {"x": x, "y": y}}

    def label(x, y, width, color):
        return dict(position(x, y), width=width, textColor=rgb(color), blendColor=rgb(INK))

    info = dict(type="custom", name="Alpenglow", author="Stubn DS", darkTheme=True,
                description="Sunset in the Dolomites. Mint highlights on midnight blue.",
                primaryColor=rgb(MINT), topCover=position(75, 18),
                topIcon=dict(position(21, 130), blendColor=rgb("#253055")),
                topFileNameText=label(19, 169, 218, LILAC),
                gridIcon=dict(blendColor=rgb("#263254")),
                bannerListIcon=dict(blendColor=rgb("#263254")))
    for i, color in enumerate([WHITE, LILAC, MINT]):
        info[f"topBannerTextLine{i}"] = label(67, 123+14*i, 172, color)
        info[f"bannerListTextLine{i}"] = dict(textColor=rgb(color))
    (THEME / "theme.json").write_text(json.dumps(info, indent=2)+"\n")


def main():
    THEME.mkdir(parents=True, exist_ok=True)
    icons = OUT / "icons/user"
    icons.mkdir(parents=True, exist_ok=True)
    covers = OUT / "covers/user"
    covers.mkdir(parents=True, exist_ok=True)
    scenery = landscape()
    metadata()
    top, bottom = screens()
    bitmap("topbg.bin", top)
    bitmap("bottombg.bin", bottom)
    # A5I3 toolbar fade.
    texture("scrim", bytes((31-y*31//41) << 3 for y in range(42) for _ in range(8)), [INK], 8)
    for selected in (True, False):
        cell(False, selected)
    tiles = [cell(True, selected) for selected in (False, True)]
    write_bmp(THEME / "icon.bmp", *parse("assets/icons/pico-icon.txt"))
    apps = {"kortnen": "Kortnen DS", "raafn": "Raafn DS", "code": "Stubn Code", "home": "Stubn Home"}
    for i, (app, title) in enumerate(apps.items()):
        path = icons / (app+".nds.bmp")
        path.write_bytes(Path(f"apps/{app}/icon.bmp").read_bytes())
        icon = Image.open(path)
        icon.info["transparency"] = 0
        icon = icon.convert("RGBA")
        cover(covers / (app+".nds.bmp"), scenery, icon, title)
        x = 8 + 48*i
        tile = tiles[i == 0]
        bottom.paste(tile, (x, 42), tile)
        bottom.paste(icon, (x+8, 50), icon)
        if i == 0:
            top.paste(icon, (21, 130), icon)
    # Sample labels only in the theme picker. The launcher supplies live text.
    d = ImageDraw.Draw(top)
    for x, y, text, color in [(67, 123, "Kortnen DS", WHITE), (67, 137, "Kortnspiel aus Südtirol", LILAC),
                              (67, 151, "Stubn DS", MINT), (19, 169, "kortnen.nds", LILAC)]:
        d.text((x, y), text, color, ImageFont.load_default(size=11))
    bitmap("preview.bin", top)
    sample = Image.new("RGB", (256, 392), "#050919")
    sample.paste(top)
    sample.paste(bottom, (0, 200))
    sample.resize((512, 784), Image.Resampling.NEAREST).save("dist/alpenglow.png")
    with ZipFile("dist/Alpenglow.zip", "w", ZIP_DEFLATED) as archive:
        paths = [folder / (app+".nds.bmp") for folder in (icons, covers) for app in apps]
        paths.extend(THEME / name for name in ("theme.json", "icon.bmp", "topbg.bin",
                                              "bottombg.bin", "preview.bin"))
        for name in ("gridcell", "gridcellSelected", "bannerListCell", "bannerListCellSelected", "scrim"):
            paths.extend([THEME / (name+".bin"), THEME / (name+"Pltt.bin")])
        for path in paths:
            archive.write(path, path.relative_to("dist"))


if __name__ == "__main__":
    main()
