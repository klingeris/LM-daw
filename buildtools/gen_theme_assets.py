#!/usr/bin/env python3
"""Generate the diamond / gradient artwork used by LM-daw's default theme.

All output is written into data/themes/default and is plain PNG with alpha so
Qt's stylesheet engine can stretch it with `border-image` or tile it with
`background-image`.  Re-run after changing the palette in PALETTE below.
"""

from PIL import Image, ImageDraw, ImageFont
import os

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                   "data", "themes", "default")

# brown -> red, with near-black standing in for the darkest brown
PANEL_TOP = (84, 44, 28)
PANEL_MID = (52, 26, 17)
PANEL_BOT = (22, 11, 7)
EDGE = (9, 5, 3)
EDGE_LIGHT = (150, 81, 52)
RED = (178, 38, 25)
RED_LIGHT = (224, 74, 43)
CREAM = (244, 225, 208)


def vgradient(size, top, bottom):
    w, h = size
    img = Image.new("RGB", (1, h))
    px = img.load()
    for y in range(h):
        t = y / max(1, h - 1)
        # a touch of front-loaded light, like the QSS gradients
        k = 1 - (1 - t) ** 2
        px[0, y] = tuple(int(top[i] + (bottom[i] - top[i]) * k) for i in range(3))
    return img.resize((w, h))


def diamond(draw, cx, cy, rx, ry, fill=None, outline=None, width=1):
    pts = [(cx, cy - ry), (cx + rx, cy), (cx, cy + ry), (cx - rx, cy)]
    draw.polygon(pts, fill=fill)
    if outline:
        draw.line(pts + [pts[0]], fill=outline, width=width, joint="curve")


def plate(name, size, top, bot, cell=28, accent=True):
    w, h = size
    base = vgradient(size, top, bot).convert("RGBA")
    layer = Image.new("RGBA", size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    for j in range(-1, h // cell + 2):
        for i in range(-1, w // cell + 2):
            cx = i * cell + cell // 2
            cy = j * cell + cell // 2
            alt = (i + j) & 1
            fill = (int(PANEL_TOP[0] * 0.85), 42, 27, 20) if alt else (0, 0, 0, 0)
            diamond(d, cx, cy, cell // 2 - 1, cell // 2 - 1,
                    fill=fill, outline=(EDGE_LIGHT[0], EDGE_LIGHT[1], EDGE_LIGHT[2], 20))
            if accent and not alt:
                diamond(d, cx, cy, 3, 3, fill=(RED_LIGHT[0], RED_LIGHT[1], RED_LIGHT[2], 24))
    base.alpha_composite(layer)
    # thin top light, dark bottom - simple top-to-bottom gradient
    glass = Image.new("RGBA", size, (0, 0, 0, 0))
    gd = ImageDraw.Draw(glass)
    for y in range(h):
        t = y / max(1, h - 1)
        a = int(20 * (1 - t))
        gd.line([(0, y), (w, y)], fill=(255, 215, 180, a))
    base.alpha_composite(glass)
    base.save(os.path.join(OUT, name))


def subtle_plate(name, size=(192, 192), cell=48):
    """Large, very low-contrast lattice for expansive surfaces.

    The old small-cell plate tiled into an obvious repeating pattern; this one
    is meant to read as a faint texture rather than a wallpaper.
    """
    w, h = size
    img = Image.new("RGBA", size, (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    for j in range(-1, h // cell + 2):
        for i in range(-1, w // cell + 2):
            cx, cy = i * cell + cell // 2, j * cell + cell // 2
            diamond(d, cx, cy, cell // 2 - 2, cell // 2 - 2,
                    outline=(EDGE_LIGHT[0], EDGE_LIGHT[1], EDGE_LIGHT[2], 11))
            diamond(d, cx, cy, 3, 3,
                    fill=(RED_LIGHT[0], RED_LIGHT[1], RED_LIGHT[2], 12))
    img.save(os.path.join(OUT, name))


def button(name, top, bot, edge=EDGE, inner=EDGE_LIGHT, size=64, with_check=False):
    s = size
    img = vgradient((s, s), top, bot).convert("RGBA")
    mask = Image.new("L", (s, s), 0)
    md = ImageDraw.Draw(mask)
    diamond(md, s / 2, s / 2, s / 2 - 2, s / 2 - 2, fill=255)
    out = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    out.paste(img, (0, 0), mask)
    d = ImageDraw.Draw(out)
    diamond(d, s / 2, s / 2, s / 2 - 2, s / 2 - 2, outline=edge + (255,), width=2)
    diamond(d, s / 2, s / 2, s / 2 - 9, s / 2 - 9,
            outline=inner + (110,), width=1)
    if with_check:
        d.line([(s * .38, s * .51), (s * .47, s * .60), (s * .64, s * .40)],
               fill=CREAM + (235,), width=3, joint="curve")
    out.save(os.path.join(OUT, name))


def slider(name):
    w, h = 28, 12
    img = vgradient((w, h), PANEL_TOP, PANEL_BOT).convert("RGBA")
    mask = Image.new("L", (w, h), 0)
    d = ImageDraw.Draw(mask)
    pts = [(0, h // 2), (6, 1), (w - 6, 1), (w - 1, h // 2), (w - 6, h - 1), (6, h - 1)]
    d.polygon(pts, fill=255)
    out = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    out.paste(img, (0, 0), mask)
    dd = ImageDraw.Draw(out)
    dd.line(pts + [pts[0]], fill=EDGE + (255,), width=1)
    dd.line([(6, 3), (w - 6, 3)], fill=(RED_LIGHT[0], RED_LIGHT[1], RED_LIGHT[2], 150), width=1)
    out.save(os.path.join(OUT, name))


def handle(name, top, bot):
    w, h = 32, 32
    img = vgradient((w, h), top, bot).convert("RGBA")
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, w - 1, h - 1], outline=EDGE + (255,))
    d.line([(2, 2), (w - 3, 2)], fill=(EDGE_LIGHT[0], EDGE_LIGHT[1], EDGE_LIGHT[2], 150))
    for x in range(4, w, 8):
        diamond(d, x, h // 2, 3, 3, fill=(RED_LIGHT[0], RED_LIGHT[1], RED_LIGHT[2], 110))
    img.save(os.path.join(OUT, name))


def icon():
    s = 128
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    diamond(d, s / 2, s / 2, 60, 60, fill=(24, 12, 8, 255), outline=EDGE + (255,), width=4)
    diamond(d, s / 2, s / 2, 48, 48, fill=None, outline=RED_LIGHT + (255,), width=3)
    diamond(d, s / 2, s / 2, 30, 30, fill=RED + (255,), outline=(255, 196, 150, 255), width=2)
    diamond(d, s / 2, s / 2, 12, 12, fill=CREAM + (255,))
    img.save(os.path.join(OUT, "diamond_icon.png"))


def splash():
    w, h = 681, 573
    img = vgradient((w, h), (58, 30, 20), (12, 7, 4)).convert("RGBA")
    layer = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    cell = 34
    for j in range(-1, h // cell + 2):
        for i in range(-1, w // cell + 2):
            cx, cy = i * cell + cell // 2, j * cell + cell // 2
            diamond(d, cx, cy, cell // 2 - 2, cell // 2 - 2,
                    fill=None, outline=(EDGE_LIGHT[0], EDGE_LIGHT[1], EDGE_LIGHT[2], 26))
    img.alpha_composite(layer)
    d = ImageDraw.Draw(img)
    diamond(d, w / 2, 200, 74, 74, fill=(24, 12, 8, 255), outline=RED_LIGHT + (255,), width=4)
    diamond(d, w / 2, 200, 56, 56, fill=RED + (255,), outline=CREAM + (220,), width=2)
    diamond(d, w / 2, 200, 24, 24, fill=CREAM + (255,))
    try:
        font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 48)
        small = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 18)
    except Exception:
        font = small = ImageFont.load_default()
    d.text((w / 2, 320), "LM-daw", font=font, fill=CREAM + (255,), anchor="mm")
    d.text((w / 2, 360), "diamond edition", font=small, fill=(RED_LIGHT[0], RED_LIGHT[1], RED_LIGHT[2], 255), anchor="mm")
    img.convert("RGB").save(os.path.join(OUT, "splash_diamond.png"))


def main():
    os.makedirs(OUT, exist_ok=True)
    icon()
    splash()
    plate("diamond_plate.png", (112, 112), (46, 24, 15), (16, 8, 5))
    plate("diamond_plate_dark.png", (112, 112), (30, 15, 10), (9, 5, 3), accent=False)
    subtle_plate("diamond_plate_subtle.png")
    button("diamond_button.png", PANEL_TOP, (39, 20, 13))
    button("diamond_button_hover.png", (122, 62, 40), (63, 30, 19))
    button("diamond_button_pressed.png", (36, 17, 11), (86, 42, 27))
    button("diamond_button_checked.png", RED, (86, 18, 12), inner=RED_LIGHT)
    button("diamond_check.png", RED_LIGHT, RED, inner=CREAM, size=16, with_check=True)
    button("diamond_tab.png", (58, 30, 20), (28, 14, 9))
    button("diamond_tab_checked.png", RED, (74, 18, 12), inner=RED_LIGHT)
    slider("diamond_slider.png")
    handle("diamond_handle.png", (124, 67, 43), (63, 31, 20))
    handle("diamond_handle_hover.png", (168, 91, 57), (86, 42, 27))
    print("wrote diamond theme artwork to", OUT)


if __name__ == "__main__":
    main()
