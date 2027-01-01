"""Pixel-art Sofia, drawn small and scaled up: the home screen background, plus
a silhouette, a little street and the cathedral for the other screens.

On the home screen the clock, greeting and tiles sit on top, so the detail lives in the top 52 rows
and the cathedral stands in the gap between the clock and the date.
"""
import random

from PIL import Image, ImageChops, ImageDraw

W, H, GROUND = 160, 120, 53
DAY = dict(sky=["#FBEFDD", "#FBEAD3", "#FBE4C8", "#FADDBD"], far="#EBD3C3", near="#E3C6B4", snow="#FFF8EE",
           back="#E2BFA3", front="#D6AD90", window="#F3DCC0", lit="#F3DCC0", stone="#F3DDBF", shade="#DDBB98",
           gold="#E5AE45", gleam="#F8D684", copper="#9DB8A0", tree="#B5BF97", ground="#CFA88B", mast="#C98F78")
NIGHT = dict(sky=["#181320", "#1C1626", "#211A2D", "#271F35"], far="#2C2439", near="#32293F", snow="#4A4059",
             back="#3A2F47", front="#44374F", window="#352B41", lit="#D9A55A", stone="#5D4C62", shade="#4B3D54",
             gold="#C08E3E", gleam="#E8BE6C", copper="#4E6660", tree="#33403C", ground="#1A1521", mast="#8C5060")


# Opacity per colour: a single-tone version the firmware tints for day or night.
SHADOW = dict(sky=[0, 0, 0, 0], far=70, near=110, snow=45, back=175, front=200, window=130, lit=130, stone=235,
              shade=190, gold=255, gleam=255, copper=255, tree=215, ground=0, mast=170)
SHADOW = {k: [(v,) * 3 for v in x] if k == "sky" else (x,) * 3 for k, x in SHADOW.items()}


def cathedral(box, night):
    """Alexander Nevsky Cathedral, 37 wide, standing on GROUND at x=66."""
    def dome(cx, base, r, col):
        for dy in range(r + 1):
            half = round((r * r - dy * dy) ** .5)
            box(cx - half, base - dy, 2 * half + 1, 1, col)
        box(cx - r // 2, base - r // 2 - 1, 1, max(1, r // 2), "gleam" if col == "gold" else "snow")
        box(cx, base - r - 3, 1, 3, "gold")
        if r > 3:
            box(cx - 1, base - r - 2, 3, 1, "gold")

    box(66, 43, 37, 10, "stone")
    box(66, 43, 37, 1, "shade")
    box(70, 38, 29, 5, "stone")
    dome(71, 42, 3, "copper")
    dome(98, 42, 3, "copper")
    box(77, 32, 15, 7, "stone")
    dome(84, 31, 7, "gold")
    box(77, 32, 15, 1, "shade")
    for x in range(78, 92, 3):
        box(x, 34, 1, 3, "lit" if night else "shade")
    dome(76, 38, 4, "copper")
    dome(92, 38, 4, "copper")
    box(66, 34, 5, 10, "stone")  # bell tower
    box(68, 37, 1, 3, "lit" if night else "shade")
    dome(68, 33, 3, "gold")
    for x in (73, 79, 89, 95):
        box(x, 46, 2, 4, "lit" if night else "shade")
    box(82, 46, 5, 7, "shade")
    box(83, 48, 3, 5, "lit" if night else "front")

def skyline(night=False, palette=None):
    c = palette or (NIGHT if night else DAY)
    rnd = random.Random(7)  # same city every time
    im = Image.new("RGB", (W, H), c["sky"][0])
    d = ImageDraw.Draw(im)

    def box(x, y, w, h, col):
        d.rectangle((x, y, x + w - 1, y + h - 1), fill=c.get(col, col))

    for i, col in enumerate(c["sky"]):
        box(0, i * 10, W, H, col)
    if night:
        for _ in range(34):
            d.point((rnd.randrange(W), rnd.randrange(24)), fill=rnd.choice(["#6F6380", "#A898B5", "#E9DCC4"]))
    elif not palette:
        for x, y, w in ((12, 7, 16), (76, 5, 13), (118, 10, 18)):
            box(x, y, w, 2, "#FFF9F0")
            box(x + 3, y - 2, w - 8, 2, "#FFF9F0")

    # Vitosha, broad and flat-topped, with snow on Cherni Vrah
    def ridge(points, col, snow_above=0):
        for (x0, y0), (x1, y1) in zip(points, points[1:]):
            for x in range(x0, x1):
                y = round(y0 + (y1 - y0) * (x - x0) / (x1 - x0)) + rnd.choice((0, 0, 0, 1))
                box(x, y, 1, GROUND - y, col)
                if y < snow_above:
                    box(x, y, 1, min(3, snow_above - y) + rnd.choice((0, 0, 1)), "snow")

    ridge([(0, 37), (22, 31), (48, 24), (66, 20), (92, 19), (108, 23), (134, 31), (160, 36)], "far", 24)
    ridge([(0, 43), (30, 38), (60, 36), (96, 33), (126, 35), (160, 41)], "near")
    box(108, 25, 1, 11, "mast")  # Kopitoto TV tower
    box(107, 29, 3, 2, "mast")

    def block(x, top, w, col, lit):
        box(x, top, w, GROUND - top, col)
        for wy in range(top + 2, GROUND - 1, 3):
            for wx in range(x + 1, x + w - 1, 3):
                box(wx, wy, 1, 1, "lit" if rnd.random() < lit else "window")

    for x, top, w in ((0, 42, 9), (10, 39, 7), (18, 43, 11), (30, 40, 8), (39, 43, 10), (50, 41, 9), (60, 44, 8),
                      (100, 43, 9), (110, 41, 7), (140, 41, 8), (149, 43, 11)):
        block(x, top, w, "back", .3)
    for x, top, w in ((4, 46, 10), (24, 46, 9), (45, 47, 8), (105, 47, 8), (152, 47, 8)):
        block(x, top, w, "front", .35)

    # The Largo, with its spire
    box(119, 45, 22, 8, "stone")
    box(125, 41, 10, 5, "stone")
    box(128, 39, 4, 2, "shade")
    box(129, 36, 2, 3, "gold")
    for x in range(121, 140, 3):
        box(x, 47, 1, 5, "lit" if night else "shade")

    cathedral(box, night)

    for x in (1, 18, 35, 56, 61, 104, 115, 143, 149):  # trees
        box(x, 49, 4, 3, "tree")
        box(x + 1, 48, 2, 5, "tree")
    box(0, GROUND, W, H - GROUND, "ground")
    for _ in range(120):  # the yellow cobbles
        box(rnd.randrange(W), rnd.randrange(GROUND + 1, H), 2, 1, "#231C2C" if night else "back")
    return im.resize((W * 2, H * 2), Image.NEAREST)


def shadow():
    """City and Vitosha as pure opacity, 304x68, rounded to sit at the foot of a card."""
    alpha = skyline(palette=SHADOW).convert("L").crop((8, 38, 312, 106))
    corners = Image.new("L", alpha.size, 0)
    ImageDraw.Draw(corners).rounded_rectangle((0, -40, 303, 67), 16, fill=255)
    im = Image.new("RGBA", alpha.size)
    im.putalpha(ImageChops.multiply(alpha, corners))
    return im


def canvas(w, h, c):
    im = Image.new("RGBA", (w, h))
    d = ImageDraw.Draw(im)
    return im, lambda x, y, w, h, col: d.rectangle((x, y, x + w - 1, y + h - 1), fill=c.get(col, col))


def big_cathedral():
    im, box = canvas(W, GROUND, DAY)
    cathedral(box, False)
    im = im.crop(im.getbbox())
    return im.resize((im.width * 4, im.height * 4), Image.NEAREST)


def street(night):
    """A strip of houses, trees and a tram, 320x30, for the foot of a screen."""
    im, box = canvas(W, 15, NIGHT if night else DAY)
    rnd = random.Random(4)
    x = 0
    while x < W:
        w, top = rnd.randrange(7, 12), rnd.randrange(3, 8)
        box(x, top, w, 13 - top, rnd.choice(("back", "front")))
        for wy in range(top + 2, 11, 3):
            for wx in range(x + 1, x + w - 1, 3):
                box(wx, wy, 1, 1, "lit" if rnd.random() < .35 else "window")
        x += w
    for x in range(3, W, 17):
        box(x, 9, 4, 3, "tree")
        box(x + 1, 8, 2, 5, "tree")
    # a small church in the middle
    box(72, 7, 17, 6, "stone")
    box(77, 4, 7, 3, "stone")
    box(78, 2, 5, 2, "gold")
    box(79, 1, 3, 1, "gold")
    box(80, 0, 1, 1, "gold")
    for cx in (73, 86):
        box(cx, 5, 2, 2, "copper")
    box(80, 9, 2, 4, "lit" if night else "shade")
    # tram
    box(112, 6, 20, 1, "#B9AD9C" if night else "#FFF6E6")  # a classic cream and orange Tatra
    box(111, 7, 22, 3, "#B9AD9C" if night else "#FFF6E6")
    box(111, 10, 22, 2, "#CF682F" if night else "#EE7A35")
    for wx in range(113, 131, 4):
        box(wx, 8, 3, 2, "lit" if night else "#45465A")
    box(121, 4, 1, 2, "mast")
    box(114, 12, 3, 1, "#43302A")
    box(127, 12, 3, 1, "#43302A")
    # bus
    box(28, 7, 17, 5, "#CF682F" if night else "#EE7A35")
    for wx in range(29, 44, 4):
        box(wx, 8, 3, 2, "lit" if night else "#45465A")
    for wx in (30, 40):
        box(wx, 11, 2, 2, "#43302A")
    box(0, 13, W, 2, "ground")
    return im.resize((W * 2, 30), Image.NEAREST)
