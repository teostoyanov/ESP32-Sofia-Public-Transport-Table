"""Pixel-art Sofia vehicles on the same 2x grid as the skyline, facing right.

Modelled on what runs in the city: the orange Yutong bus, the amber and blue
Skoda Solaris trolleybus and the silver and blue PESA Swing tram.
"""
from PIL import Image, ImageDraw

W, H = 72, 29  # wheels stand on the bottom row; poles and pantograph reach row 0
FRAMES = 5     # see frames()

DAY = dict(line="#33282E", pole="#33282E", tyre="#33282E", hub="#CFC4BA", spoke="#7B716D", glass="#45465A", gleam="#7C88A0",
           lamp="#FFF1C9", tail="#C8402F", sign="#F2AE35", inside="#FFE2A0", beam=None, white="#FFF8EC",
           orange="#EE7A35", orange_lo="#CB5A26", orange_hi="#F9A063",
           amber="#F2AE35", amber_lo="#D18E22", blue="#3FA3DC", blue_lo="#2B7FB5", blue_hi="#7CC6EE",
           silver="#D9DADB", silver_lo="#AEB2B8", silver_hi="#F3F1EC", bellows="#9C9189", bellows_lo="#7B716D")
NIGHT = dict(DAY, line="#17111C", pole="#8F858C", tyre="#17111C", hub="#8F858C", spoke="#574E52", glass="#F0C26E", gleam="#FFE6A8",
             inside="#FFE6A8", sign="#CF932C", beam=(255, 232, 160, 120), white="#D9CDBE",
             orange="#CF682F", orange_lo="#A54A22", orange_hi="#E08850", amber="#CF932C", amber_lo="#A8751F",
             blue="#3486B8", blue_lo="#256790", blue_hi="#62A8CF", silver="#A9A9B1", silver_lo="#81838E",
             silver_hi="#C4C2C6", bellows="#766C6C", bellows_lo="#574E52")


class Canvas:
    def __init__(self, colors):
        self.c = colors
        self.im = Image.new("RGBA", (W, H))
        self.d = ImageDraw.Draw(self.im)

    def box(self, x, y, w, h, col):
        if self.c[col]:
            self.d.rectangle((x, y, x + w - 1, y + h - 1), fill=self.c[col])

    def line(self, points, col):
        self.d.line(points, fill=self.c[col])

    def clear(self, *points):
        for p in points:
            self.im.putpixel(p, (0, 0, 0, 0))

    def wheel(self, x, turn):
        self.box(x + 1, 22, 4, 6 + 1, "tyre")
        self.box(x, 23, 6, 5, "tyre")
        self.box(x + 2, 24, 2, 3, "hub")
        self.box(x + 1, 25, 4, 1, "hub")
        for px, py in (((1, 24), (4, 26)) if turn else ((4, 24), (1, 26))):
            self.box(x + px, py, 1, 1, "spoke")

    def windows(self, spans, y, h):
        for x, w in spans:
            self.box(x, y, w, h, "glass")
            self.box(x + 1, y + 1, 1, 2, "gleam")
            self.box(x + 2, y, 1, 1, "gleam")

    def door(self, x, y, h, is_open):
        self.box(x, y, 6, h, "line")
        if is_open:
            self.box(x + 1, y + 1, 4, h - 1, "inside")
        else:
            self.box(x + 1, y + 1, 2, h - 2, "glass")
            self.box(x + 3 + 1, y + 1, 1, h - 2, "glass")
            self.box(x + 1, y + 2, 1, 3, "gleam")

    def front(self, x, y):
        """Headlight, and its beam at night."""
        self.box(x, y, 2, 1, "lamp")
        self.box(x + 2, y, 2, 1, "beam")
        self.box(x + 2, y + 1, 4, 1, "beam")


def bus(c, b, turn, is_open):
    c.box(12, 7 + b, 18, 2, "orange")            # roof pods
    c.box(12, 7 + b, 18, 1, "orange_hi")
    c.box(38, 8 + b, 12, 1, "orange_hi")
    c.box(5, 9 + b, 56, 17, "orange")
    c.box(6, 9 + b, 53, 1, "orange_hi")
    c.box(5, 24 + b, 56, 2, "orange_lo")
    c.box(6, 11 + b, 54, 8, "line")              # one dark band of glass
    c.windows(((7, 8), (16, 8), (32, 8), (41, 8)), 12 + b, 6)
    c.box(57, 12 + b, 4, 9, "glass")             # windscreen
    c.box(59, 13 + b, 1, 3, "gleam")
    c.box(56, 10 + b, 5, 2, "line")
    c.box(57, 10 + b, 3, 1, "sign")
    for x in (7, 10, 13, 33, 36, 39):            # white leaves
        c.box(x, 21 + b, 1, 1, "white")
        c.box(x + 1, 20 + b, 1, 1, "white")
    c.door(25, 12 + b, 13, is_open)
    c.door(50, 12 + b, 13, is_open)
    c.box(5, 21 + b, 1, 2, "tail")
    c.front(60, 22 + b)
    c.clear((5, 9 + b), (60, 9 + b))
    c.wheel(13, turn)
    c.wheel(42, turn)


def trolley(c, b, turn, is_open):
    c.line((31, 7 + b, 6, 0), "pole")            # poles, trailing behind
    c.line((34, 7 + b, 9, 0), "pole")
    c.box(29, 6 + b, 8, 2, "blue_lo")
    c.box(3, 8 + b, 60, 18, "amber")
    c.box(3, 8 + b, 60, 4, "blue")
    c.box(4, 8 + b, 57, 1, "blue_hi")
    c.box(3, 23 + b, 60, 3, "blue")
    c.box(3, 25 + b, 60, 1, "blue_lo")
    c.box(3, 22 + b, 60, 1, "amber_lo")
    c.windows(((5, 6), (18, 5), (30, 6), (37, 6), (44, 6)), 13 + b, 6)
    for x in range(24, 28):                      # bellows
        c.box(x, 9 + b, 1, 17, "bellows_lo" if x % 2 else "bellows")
    c.box(59, 12 + b, 4, 9, "glass")
    c.box(61, 13 + b, 1, 3, "gleam")
    c.box(58, 9 + b, 5, 3, "line")
    c.box(59, 10 + b, 3, 1, "sign")
    c.door(11, 12 + b, 13, is_open)
    c.door(52, 12 + b, 13, is_open)
    c.box(3, 20 + b, 1, 2, "tail")
    c.front(62, 22 + b)
    c.clear((3, 8 + b), (62, 8 + b))
    for x in (4, 17, 45):
        c.wheel(x, turn)


def tram(c, b, turn, is_open):
    c.line((31, 0, 41, 0), "pole")               # pantograph
    c.line((36, 1, 32, 4), "pole")
    c.line((32, 4, 36, 7 + b), "pole")
    c.box(33, 7 + b, 7, 1, "silver_lo")
    c.box(2, 8 + b, 62, 18, "silver")
    c.box(4, 8 + b, 56, 1, "silver_hi")
    c.box(2, 11 + b, 58, 8, "blue")
    c.box(2, 11 + b, 58, 1, "blue_hi")
    c.box(2, 20 + b, 62, 2, "amber")
    c.box(2, 24 + b, 62, 2, "silver_lo")
    c.windows(((4, 6), (11, 6), (33, 5), (50, 6)), 13 + b, 5)
    for x in (23, 44):                           # joints between the sections
        c.box(x, 9 + b, 2, 17, "bellows_lo")
        c.box(x, 9 + b, 1, 17, "bellows")
    c.door(17, 12 + b, 13, is_open)
    c.door(26, 12 + b, 13, is_open)
    c.door(38, 12 + b, 13, is_open)
    c.box(58, 10 + b, 6, 10, "line")             # raked black nose
    c.box(59, 12 + b, 4, 6, "glass")
    c.box(62, 15 + b, 2, 3, "glass")
    c.box(60, 13 + b, 1, 2, "gleam")
    c.box(58, 10 + b, 3, 1, "sign")
    c.box(64, 17 + b, 1, 8, "line")
    c.box(61, 20 + b, 4, 2, "amber")
    c.clear((2, 8 + b), (63, 8 + b), (62, 8 + b), (61, 8 + b), (63, 9 + b), (62, 9 + b), (63, 10 + b), (63, 11 + b))
    c.box(2, 20 + b, 1, 2, "tail")
    c.front(64, 22 + b)
    for x in (6, 12, 50, 56):                    # small wheels tucked under the skirt
        c.wheel(x, turn)
        c.box(x, 22, 6, 2 + b + 1, "silver_lo")


def frames(draw, night):
    """rest, rolling, rest swayed up, doors open, doors open swayed up"""
    for b, turn, is_open in ((0, 0, 0), (-1, 1, 0), (-1, 0, 0), (0, 0, 1), (-1, 0, 1)):
        c = Canvas(NIGHT if night else DAY)
        draw(c, b, turn, is_open)
        yield c.im.resize((W * 2, H * 2), Image.NEAREST)


KINDS = (bus, tram, trolley)  # VehicleKind order
