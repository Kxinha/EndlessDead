#!/usr/bin/env python3
"""Builds assets/goods.png, the one texture of clothes, bags, food, medicine and tools, from ambientCG materials (CC0,
https://ambientcg.com) and drawings made here.

    python3 scripts/objetos.py CACHE_FOLDER

80 strips of 512 x 64 pixels in four columns, in the order of Skin (src/goods.cpp). What a strip shows depends on the
shape that wears it (src/goods.cpp): seen from above on a slab, unrolled around a drum, or along a tube as in armas.py.
Drawings are made in centimetres of the real thing and then squeezed into the strip. Alpha is the shine.

Needs Pillow and numpy. The game never runs this: it only reads the PNG.
"""
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import armas  # noqa: E402
from armas import BODY, EDGE, ROOT, U, V, W, blotches, mix, ramp, scratches, shine  # noqa: E402
from texturas import photo, rgb  # noqa: E402

COLUMNS, ROWS = 4, 20
WIDE = W * 2


def weave(name, w, h, tone, covers=20., contrast=1., seed=0):
    """A photo around the tone, laid at its real size: covers is how many centimetres of cloth it shows."""
    tall = max(BODY * 2, min(2048, round(WIDE * h / w)))
    side = max(8, round(WIDE * covers / w))
    a = np.asarray(photo(armas.CACHE, name).resize((side, side), Image.LANCZOS), float) + 1
    a = np.clip(a / a.mean((0, 1)), .1, 3) ** contrast
    y, x = (np.arange(tall) + seed * 97) % side, (np.arange(WIDE) + seed * 61) % side
    return a[y][:, x] * rgb(tone)


class Art:
    """A drawing in centimetres, with y down."""

    def __init__(self, w, h, base, gloss=.05):
        self.w, self.h = w, h
        tall = max(BODY * 2, min(2048, round(WIDE * h / w)))
        if not isinstance(base, np.ndarray):
            base = np.broadcast_to(rgb(base), (tall, WIDE, 3))
        self.a = Image.fromarray(np.clip(base, 0, 255).astype("uint8"))
        self.g = Image.new("L", self.a.size, round(gloss * 255))
        self.sx, self.sy = self.a.width / w, self.a.height / h

    def at(self, points):
        return [(x * self.sx, y * self.sy) for x, y in points]

    def poly(self, points, tone, alpha=1., gloss=None):
        mask = Image.new("L", self.a.size)
        ImageDraw.Draw(mask).polygon(self.at(points), fill=round(alpha * 255))
        self.stamp(mask, tone, gloss)

    def stamp(self, mask, tone, gloss=None):
        self.a.paste(tuple(int(c) for c in rgb(tone)), (0, 0), mask)
        if gloss is not None:
            self.g.paste(round(gloss * 255), (0, 0), mask)

    def rect(self, x, y, w, h, tone, alpha=1., gloss=None):
        self.poly([(x, y), (x + w, y), (x + w, y + h), (x, y + h)], tone, alpha, gloss)

    def oval(self, x, y, rx, ry, tone, alpha=1., gloss=None):
        t = np.linspace(0, 2 * np.pi, 48)
        self.poly(list(zip(x + rx * np.cos(t), y + ry * np.sin(t))), tone, alpha, gloss)

    def line(self, points, wide, tone, alpha=1., gloss=None):
        for (x0, y0), (x1, y1) in zip(points, points[1:]):
            n = max(np.hypot(x1 - x0, y1 - y0), 1e-6)
            a, b = -(y1 - y0) / n * wide / 2, (x1 - x0) / n * wide / 2
            self.poly([(x0 + a, y0 + b), (x1 + a, y1 + b), (x1 - a, y1 - b), (x0 - a, y0 - b)], tone, alpha, gloss)

    def stitch(self, points, tone, wide=.12, dash=.45):
        for (x0, y0), (x1, y1) in zip(points, points[1:]):
            n = max(1, int(np.hypot(x1 - x0, y1 - y0) / dash / 1.6))
            for k in range(n):
                a, b = k / n, (k + .62) / n
                self.line([(x0 + (x1 - x0) * a, y0 + (y1 - y0) * a), (x0 + (x1 - x0) * b, y0 + (y1 - y0) * b)], wide, tone)

    def text(self, x, y, words, height, tone, face="title"):
        """Height of the letters in centimetres, centred on the point."""
        font = ImageFont.truetype(os.path.join(ROOT, "assets", face + ".ttf"), 200)
        box = font.getbbox(words)
        mark = Image.new("L", (box[2] - box[0] + 4, box[3] - box[1] + 4))
        ImageDraw.Draw(mark).text((2 - box[0], 2 - box[1]), words, fill=255, font=font)
        size = max(1, round(mark.width / mark.height * height * self.sx)), max(1, round(height * self.sy))
        mask = Image.new("L", self.a.size)
        mask.paste(mark.resize(size, Image.LANCZOS), (round(x * self.sx - size[0] / 2), round(y * self.sy - size[1] / 2)))
        self.stamp(mask, tone)

    def shade(self, x, y, w, h, dark, soft=1.):
        """A soft dark band: a fold. Negative is a light one."""
        px = (np.arange(self.a.width) + .5) / self.sx
        py = (np.arange(self.a.height) + .5) / self.sy
        a = ramp(x - soft, x + soft, px) * (1 - ramp(x + w - soft, x + w + soft, px))
        b = ramp(y - soft, y + soft, py) * (1 - ramp(y + h - soft, y + h + soft, py))
        c = np.asarray(self.a, float) * (1 - dark * b[:, None, None] * a[None, :, None])
        self.a = Image.fromarray(np.clip(c, 0, 255).astype("uint8"))

    def done(self, dirt=.25, seed=1, tone=0x2a241c):
        c = np.asarray(self.a.resize((W, BODY), Image.LANCZOS), float)
        g = np.asarray(self.g.resize((W, BODY), Image.LANCZOS), float) / 255
        spots = ramp(.60, .84, blotches(seed, (22, 5), 1.7)) * dirt
        return mix(c, rgb(tone), spots), g * (1 - .6 * spots), False


def cloth(name, tone, covers=.5, contrast=1., seed=1, dirt=.3, gloss=.03):
    """A plain strip that closes around: tubes, straps and the sides of things."""
    c = armas.grain(name, covers, covers / 4, contrast, (seed * .31, seed * .17)) * rgb(tone)
    n = blotches(seed, (18, 4))
    c *= (.88 + .24 * n)[..., None]
    return mix(c, rgb(0x211b15), ramp(.62, .85, blotches(seed + 50, (26, 5), 1.7)) * dirt), shine(gloss), True


def plastic(tone, seed=1, gloss=.45, wear=.35, scuff=0xb8b8b4):
    c = np.ones((BODY, W, 3)) * rgb(tone) * (.94 + .12 * blotches(seed, (10, 3)))[..., None]
    marks = scratches(seed + 7, 130, 16, 1., 1.4) * wear
    return mix(c, rgb(scuff), np.clip(marks, 0, 1) * .6), gloss * (1 - .5 * marks), True


def metal(tone, seed=1, gloss=.8, rust=.2, name="Metal009"):
    c = armas.grain(name, .5, .3, 1.4, (seed * .3, .1)) * rgb(tone)
    spots = ramp(.62, .8, blotches(seed + 3, (24, 5), 1.8)) * rust
    c = mix(c, rgb(0x6a3d22), spots)
    c *= 1 + .22 * scratches(seed, 120, 20, 1., .8)[..., None]
    return c, gloss * (1 - .8 * spots), True


def tshirt():
    a = Art(30, 24, weave("Fabric030", 30, 24, 0xc9cac4, 12, .6))
    for x in (4.5, 25.5):
        a.shade(x - .3, 0, .6, 24, .16, .5)
    a.shade(0, 15.5, 30, 1, .12, .8)
    a.oval(15, 1.0, 5.6, 4.4, 0xaeb0aa)
    a.oval(15, .6, 4.5, 3.6, 0x5c5d5a)  # The inside of the neck.
    a.rect(13.8, .8, 2.4, 1.3, 0xe8e6de)
    a.stitch([(1, 22.6), (29, 22.6)], 0x9d9e98)
    return a.done(.10, 3)


def jacket():
    a = Art(50, 36, weave("Leather037", 50, 36, 0x6b442a, 22, 1.1), .30)
    for x, s in ((11, 1), (39, -1)):  # The sleeves, folded in.
        a.shade(x - .6, 5, 1.2, 31, .45, .7)
        a.shade(x + s * 2.4 - .5, 5, 1, 31, -.16, 1.2)
        a.rect(x - s * 5.5 - 3.5, 31, 7, 3.4, 0x4c2f1d, .8)
    a.poly([(17, 0), (33, 0), (31, 7), (25, 10), (19, 7)], 0x3c2618)
    a.poly([(16, 0), (20, 0), (24.6, 10), (19, 9.5)], 0x7a5033)
    a.poly([(34, 0), (30, 0), (25.4, 10), (31, 9.5)], 0x7a5033)
    a.rect(24.2, 9, 1.6, 27, 0x3a2517)
    a.rect(24.7, 9, .6, 27, 0xc9a23e, gloss=.8)
    a.rect(24.3, 11, 1.4, 2.4, 0xd8c070, gloss=.8)
    for x in (15, 29.5):
        a.line([(x, 25), (x + 5.5, 23.4)], .9, 0x2b1a10)
        a.stitch([(x, 26), (x + 5.5, 24.4)], 0xb08a58)
    a.stitch([(1, 34.4), (49, 34.4)], 0xb08a58)
    return a.done(.35, 5)


def denim(w, h, seed=0, tone=0x3f5c8c):
    c = weave("Fabric036", w, h, tone, 9, .8, seed)
    y, x = np.mgrid[0:c.shape[0], 0:c.shape[1]]
    return c * (1 + .10 * np.sin((x + y * 1.6) * .55))[..., None]


def jeans():
    a = Art(40, 26, denim(40, 26))
    for x in (8, 20, 32):  # Worn where they bend.
        a.shade(x, 5, 3, 21, -.22, 2.4)
    a.shade(0, 13, 40, .8, .35, .5)
    a.rect(0, 0, 40, 3.6, 0x35507c)
    a.stitch([(0, 3.4), (40, 3.4)], 0xc08a46)
    a.stitch([(0, .5), (40, .5)], 0xc08a46)
    for x in (3, 12, 27, 36):
        a.rect(x, 0, 1.3, 4.4, 0x2f4870)
    a.rect(28, .7, 8, 2.8, 0x8a5a33)  # The leather label.
    a.text(32, 2.1, "ENDLESS", 1.2, 0x3a2414)
    a.poly([(3, 6), (15, 6), (15, 13), (9, 15), (3, 13)], 0x466496, .8)
    a.stitch([(3, 6), (15, 6), (15, 13), (9, 15), (3, 13), (3, 6)], 0xc08a46)
    a.stitch([(3, 9), (9, 10.5), (15, 9)], 0xc08a46)
    a.shade(20.2, 3.6, .8, 23, .3, .4)
    return a.done(.25, 7)


def cap():
    a = Art(58, 12, weave("Fabric030", 58, 12, 0x9c2e27, 9, .8))
    for k in range(6):
        x = 58 / 6 * k
        a.shade(x - .3, 0, .6, 12, .4, .3)
        a.stitch([(x + .9, 0), (x + .9, 12)], 0xc45c50)
        a.oval(x + 58 / 12, 4.4, .5, .4, 0x4a1310)
    a.oval(29, 6.6, 3.8, 3, 0xe6e2d6)  # The badge in front.
    a.text(29, 6.6, "ED", 3, 0x9c2e27)
    return a.done(.3, 9)


def vest():
    a = Art(40, 46, weave("Fabric036", 40, 46, 0x4b5b36, 10, .9))
    a.rect(6, 1, 28, 9, 0x3e4c2c)
    a.rect(10, 3, 20, 5, 0x2a3320)
    a.text(20, 5.5, "SURVIVOR", 2.6, 0xc4c2a6)
    for k in range(9):  # Webbing, sewn every four centimetres.
        y = 12 + k * 3.7
        a.rect(3, y, 34, 2.3, 0x5b6c42)
        a.shade(3, y + 2.2, 34, .5, .5, .25)
        for x in range(4, 38, 4):
            a.rect(x, y, .35, 2.3, 0x343f25)
    return a.done(.35, 11)


def helmet():
    c, _, _ = plastic(0x5d6b42, 12, .1, .5, 0x8d9478)
    chips = ramp(.68, .76, blotches(14, (30, 7), 1.9))
    return mix(c, rgb(0x34382c), chips * .8), shine(.16), True


def balaclava():
    a = Art(22, 26, weave("Fabric045", 22, 26, 0x32363c, 5, 1.2))
    for k in range(22):
        a.shade(k + .4, 0, .3, 26, .22, .2)
    a.rect(0, 23, 22, 3, 0x25282d)
    a.oval(11, 9.6, 8, 3, 0x1b1d20)
    a.oval(11, 9.8, 7, 2.2, 0x0b0b0c)  # Empty: the lining.
    return a.done(.2, 15)


def scarf():
    a = Art(25, 18, weave("Fabric045", 25, 18, 0xa3342c, 6, 1.1))
    for x in (3, 10.5, 18):
        a.rect(x, 0, 2.6, 18, 0x57201d, .7)
        a.rect(x + 3.6, 0, .5, 18, 0xe4ddcd, .85)
    for y in (2.4, 8.6, 14.8):
        a.rect(0, y, 25, 1.8, 0x57201d, .55)
        a.rect(0, y + 2.7, 25, .4, 0xe4ddcd, .75)
    return a.done(.2, 17)


def shemagh():
    a = Art(30, 24, weave("Fabric036", 30, 24, 0xc8b78f, 8, .9))
    for i in range(30):
        for j in range(24):
            if (i + j) % 2 == 0 and 2 < i < 27 and 2 < j < 21:
                a.poly([(i + .5, j), (i + 1, j + .5), (i + .5, j + 1), (i, j + .5)], 0x2c2a26, .9)
    for k in (.8, 1.7):
        for y in (k, 24 - k):
            a.rect(0, y - .2, 30, .4, 0x2c2a26)
        for x in (k, 30 - k):
            a.rect(x - .2, 0, .4, 24, 0x2c2a26)
    a.shade(0, 12, 30, .8, .3, .7)
    return a.done(.2, 19)


def pad_shell():
    c, g, _ = plastic(0x2c2f33, 21, .35, .8, 0x8f9394)
    return c, g, True


def paper():
    a = Art(24, 22, 0xd8d2c2, .35)  # A magazine cover, rolled.
    a.rect(0, 0, 24, 22, 0x1f5d7a)
    a.rect(0, 0, 24, 5.4, 0xd9b23a)
    a.text(12, 2.8, "SURVIVAL", 3.4, 0x201c18)
    a.oval(12, 13.5, 6, 5, 0xc9653a)
    a.poly([(3, 22), (9, 12), (13, 17), (16, 13.5), (22, 22)], 0x22301f)
    for y in (8, 9.6, 11.2):
        a.rect(1.5, y, 6, .7, 0xefe9da)
    return a.done(.25, 23)


def belt():
    c = armas.grain("Leather037", .5, .2, 1.1) * rgb(0x7a5230)
    for v in (.12, .38, .62, .88):
        dots = (np.abs(V - v) < .022) & ((U * 60) % 1 < .6)
        c = mix(c, rgb(0xd8b676), dots * .9)
    holes = (((U * 24) % 1 - .5) / 24 * W / 3) ** 2 + ((V - .5) * BODY / 3.2) ** 2 < 1
    c = mix(c, rgb(0x1c120b), holes * 1.)
    return c, shine(.3), True


def pack(tone, dark, stripe=None, name="Fabric036"):
    """The cloth of a bag, unrolled around it: front in the middle."""
    a = Art(100, 44, weave(name, 100, 44, tone, 14, .9))
    for k in range(4):
        a.shade(25 * k + 12, 0, .8, 44, .35, .5)
        a.stitch([(25 * k + 13.6, 0), (25 * k + 13.6, 44)], dark, .25, .8)
    if stripe:
        a.rect(0, 13, 100, 1.4, stripe, .9)
    a.shade(0, 34, 100, 10, .25, 5)
    return a.done(.35, 27)


def water():
    a = Art(27, 28, 0x9cc7dc, .85)
    for y in (3.2, 4.4, 20.5, 22.2, 23.9, 25.6):
        a.shade(0, y, 27, .4, .28, .25)
    a.shade(0, 0, 27, 6.6, -.12, .3)  # Above the water.
    a.rect(0, 9, 27, 9.6, 0xf0f2f0, gloss=.4)
    a.rect(0, 9, 27, 1, 0x1f5f9e, gloss=.4)
    a.rect(0, 17.6, 27, 1, 0x1f5f9e, gloss=.4)
    for x in (13.5, .2, 26.8):
        a.text(x, 12.6, "AQUA", 3.2, 0x1f5f9e)
        a.text(x, 15.9, "1 LITRE", 1.1, 0x4f7f9e)
        a.poly([(x - 6.5, 16), (x - 5, 11), (x - 3.9, 14), (x - 3.4, 13), (x - 2.6, 16)], 0x6fa6c9)
    return a.done(.08, 29)


def beans():
    a = Art(23, 11, 0xa8adb2, .9)
    a.rect(0, .9, 23, 9.2, 0xb1301f, gloss=.35)
    a.rect(0, .9, 23, .8, 0xe0b440, gloss=.35)
    a.rect(0, 9.3, 23, .8, 0xe0b440, gloss=.35)
    for x in (11.5, 0, 23):
        a.text(x, 3.6, "BEANS", 2.5, 0xf5ead2)
        for dx, dy in ((-2.6, 6.6), (-.9, 7.5), (.9, 6.5), (2.5, 7.4), (0, 8.3)):
            a.oval(x + dx, dy, 1.0, .65, 0x6d3a1c)
            a.oval(x + dx - .2, dy - .2, .5, .2, 0xa8683c)
    return a.done(.15, 31)


def lid():
    a = Art(10, 10, 0xb4b9be, .9)
    for r, t in ((4.9, 0x7f858b), (4.5, 0xc6cbd0), (3.6, 0x8c9298), (3.4, 0xb9bec3), (2.4, 0x969ca2), (2.25, 0xc0c5ca)):
        a.oval(5, 5, r, r, t, gloss=.9)
    a.oval(5, 3.4, .9, .7, 0x868c92)
    return a.done(.1, 32)


def bar():
    a = Art(12, 4, 0xe0a92c, .65)
    for x in (0, 10.9):  # The crimped ends.
        a.rect(x, 0, 1.1, 4, 0xcfd2d2, gloss=.9)
        for k in range(5):
            a.rect(x + .1 + k * .2, 0, .08, 4, 0x8e9294)
    a.poly([(1.1, 4), (1.1, 2.6), (10.9, 1.9), (10.9, 4)], 0x5b321a)
    a.text(5.4, 1.35, "CRUNCH", 1.4, 0x6a1f12)
    a.oval(9.2, 2.3, 1.1, .9, 0x9a6230)
    a.text(4.6, 3.2, "CEREAL BAR", .7, 0xf3e3bb)
    return a.done(.05, 33)


def rice():
    a = Art(38, 26, weave("Fabric030", 38, 26, 0xdcd8c8, 10, .8), .12)
    a.rect(5, 6, 28, 15.5, 0x2c4d86, gloss=.2)
    a.rect(5.8, 6.9, 26.4, 13.7, 0xe9e5d6, gloss=.2)
    a.text(19, 11.6, "RICE", 6, 0x2c4d86)
    a.text(19, 17.8, "LONG GRAIN   5 KG", 2, 0xa3342c)
    for x in (1, 37):
        a.stitch([(x, 0), (x, 26)], 0xa3342c, .5, 1)
    return a.done(.22, 35)


def gauze(tone=0xe6e4da):
    c = np.ones((BODY, W, 3)) * rgb(tone)
    mesh = .5 * (np.sin(U * W * .9) > .55) + .5 * (np.sin(V * BODY * 1.3) > .5)
    c *= (1 - .13 * mesh)[..., None]
    return mix(c, rgb(0x8a7a62), ramp(.7, .9, blotches(37, (16, 4), 1.6)) * .22), shine(.02), True


def cross(a, x, y, s, tone):
    a.rect(x - s / 2, y - s / 6, s, s / 3, tone)
    a.rect(x - s / 6, y - s / 2, s / 3, s, tone)


def packet():
    a = Art(10, 9, 0xeceee9, .35)
    a.rect(0, 0, 10, 2.2, 0x2f7f8e)
    a.text(5, 1.15, "STERILE GAUZE", .95, 0xf5f7f4)
    cross(a, 2.6, 5.4, 2.6, 0xb93328)
    for y in (4, 5.2, 6.4):
        a.rect(5, y, 4, .5, 0x9fa9aa)
    a.rect(0, 8.2, 10, .8, 0xc3c9c8)
    return a.done(.08, 38)


def spiral(tone, dark):
    a = Art(10, 10, tone)
    t = np.linspace(0, 9 * 2 * np.pi, 400)
    r = .6 + 4.4 * t / t[-1]
    a.line(list(zip(5 + r * np.cos(t), 5 + r * np.sin(t))), .2, dark)
    a.oval(5, 5, .7, .7, dark)
    return a.done(.1, 39)


def bottle(tone, label, words, sign, h, around, gloss=.7):
    """A medicine bottle with its label, unrolled."""
    a = Art(around, h, tone, gloss)
    a.shade(0, h * .92, around, h * .1, .35, .3)
    a.rect(0, h * .30, around, h * .50, 0xeeeee8, gloss=.25)
    a.rect(0, h * .30, around, h * .07, label, gloss=.25)
    for x in (around / 2, 0, around):
        a.text(x, h * .46, words, h * (.095 if len(words) < 9 else .07), 0x26282a)
        sign(a, x, h * .65, h * .2, label)
    return a.done(.1, 41)


def beat(a, x, y, s, tone):
    a.line([(x - s * 1.4, y), (x - s * .5, y), (x - s * .1, y - s * .6), (x + s * .3, y + s * .6), (x + s * .6, y), (x + s * 1.4, y)], s * .2, 0xc2352b)


def moon(a, x, y, s, tone):
    a.oval(x, y, s * .6, s * .6, tone)
    a.oval(x + s * .28, y - s * .2, s * .5, s * .5, 0xeeeee8)


def leaf(a, x, y, s, tone):
    a.poly([(x - s, y + s * .5), (x - s * .3, y - s * .5), (x + s, y - s * .6), (x + s * .4, y + s * .4)], tone)
    a.line([(x - s, y + s * .5), (x + s * .7, y - s * .4)], s * .1, 0xeeeee8)


def sun(a, x, y, s, tone):
    a.oval(x, y, s * .45, s * .45, tone)
    for k in range(8):
        c, d = np.cos(k * np.pi / 4), np.sin(k * np.pi / 4)
        a.line([(x + c * s * .55, y + d * s * .55), (x + c * s * .85, y + d * s * .85)], s * .14, tone)


def carton(tone, words, small, pills):
    a = Art(11, 6, 0xf0f0ea, .3)
    a.rect(0, 0, 11, 2.1, tone)
    a.text(5.5, 1.1, words, 1.1, 0xf7f7f2)
    a.text(3.2, 3.3, small, .6, 0x50555a)
    a.rect(.6, 4.1, 4.6, .3, 0xb3b7b8)
    a.rect(.6, 4.8, 3.6, .3, 0xb3b7b8)
    for x in (7, 9.2):
        a.oval(x, 4.1, .85, .85, tone)
        a.oval(x, 4.1, .6, .6, pills)
        a.line([(x - .5, 4.1), (x + .5, 4.1)], .1, tone)
    a.rect(0, 5.6, 11, .4, tone)
    return a.done(.08, 43)


def blister(left, right):
    a = Art(10, 5, 0xc3c8cc, .95)
    for y in np.arange(.2, 5, .35):
        a.rect(0, y, 10, .06, 0xa1a7ac)
    for i in range(5):
        for j in range(2):
            x, y = 1.2 + i * 1.9, 1.35 + j * 2.3
            if (i, j) == (4, 1):  # One was taken.
                a.oval(x, y, .6, .85, 0x5d6266)
                continue
            a.oval(x, y, .72, .98, 0x8b9196)
            a.oval(x, y, .55, .8, left)
            a.poly([(x - .55, y), (x + .55, y), (x + .42, y + .55), (x, y + .8), (x - .42, y + .55)], right)
            a.oval(x - .18, y - .3, .12, .22, 0xffffff, .8)
    return a.done(.04, 45)


def foil(tone, seed):
    r = blotches(seed, (20, 4), 1.)
    dx = np.gradient(r, axis=1) * 7 + np.gradient(r, axis=0) * 2  # Crinkles: a face of each turns to the light.
    c = rgb(tone) * (1 + np.clip(dx, -.32, .32))[..., None]
    return c, np.clip(.9 - np.abs(dx) * .3, .4, 1), True


def towel():
    a = Art(30, 20, weave("Fabric045", 30, 20, 0x5f9cbb, 7, .8))
    for y in (14.2, 16.8):
        a.rect(0, y, 30, 1.2, 0xe4e6e2, .92)
    a.shade(0, 13.4, 30, .5, .2, .3)
    a.shade(14.6, 0, .8, 20, .3, .6)
    return a.done(.15, 47)


def saw_blade():
    a = Art(37, 12, np.clip(weave("Metal009", 37, 12, 0xb2b8bd, 14, 1.6), 0, 255), .8)
    a.text(22, 4.2, "ENDLESS  TOOLS", 1.6, 0x35507c)
    a.line([(12, 6.6), (32, 5.6)], .12, 0x35507c)
    a.shade(0, 9.4, 37, 2.6, -.25, .5)
    c, g, wrap = a.done(.5, 49, 0x6a3d22)
    return c, g, wrap


def rubber_grip(tone=0x25272a):
    c = armas.grain("Rubber004", .4, .3, .9) * rgb(tone)
    knurl = (np.sin(U * 330) * np.sin(V * 2 * np.pi * 16) > .1) * ramp(.05, .07, U) * (1 - ramp(.93, .95, U))
    return c * (1 - .38 * knurl)[..., None], shine(.22), True


def gun_metal():
    c = armas.grain("Metal009", .6, .4, 1.2, turn=True) * rgb(0x33373c)
    worn = np.clip(scratches(53, 160, 22, 1., .5) + ramp(.72, .85, blotches(54, (26, 5), 1.9)) * .5, 0, 1)
    return mix(c, rgb(0x858b90), worn * .5), .62 - .2 * worn, True


def shell():
    a = Art(7, 7, 0xb12a22, .45)
    for k in range(18):
        a.shade(k * .39, 0, .12, 5.2, .25, .06)
    a.rect(0, 0, 7, .5, 0x8c1f1a)
    a.rect(0, 5.1, 7, 1.9, 0xc79a3c, gloss=.95)
    a.shade(0, 5.2, 7, .15, .4, .08)
    a.shade(0, 6.5, 7, .15, .5, .08)
    return a.done(.08, 55)


def tape_side():
    c = np.ones((BODY, W, 3)) * rgb(0x9da3a8)
    c *= (1 + .07 * np.sin(U * 900) + .05 * (blotches(57, (30, 4)) - .5))[..., None]
    return c, shine(.55), True


def rolls(tone, dark):
    """The flat side of a roll, seen as a disc: the turns of the tape."""
    a = Art(11, 11, tone, .3)
    for r in np.arange(5.4, 3.3, -.16):
        a.oval(5.5, 5.5, r, r, dark if int(r / .16) % 2 else tone)
    a.oval(5.5, 5.5, 3.5, 3.5, 0x9a7146)
    return a.done(.1, 58)


def battery():
    a = Art(4.4, 5, 0x1f2124, .6)
    a.rect(0, 0, 4.4, 1.5, 0xc98a35, gloss=.85)
    a.rect(0, 1.5, 4.4, .1, 0xe8e6de)
    for x in (2.2, 0, 4.4):
        a.text(x, 3, "VOLT", .8, 0xe8e6de)
        a.text(x, .75, "+", .7, 0x1f2124)
        a.text(x, 4.2, "AA 1.5V", .4, 0xc98a35)
    return a.done(.08, 60)


def rope():
    turn = np.sin((U * 70 + V * 3) * 2 * np.pi)  # Three strands, twisted.
    c = armas.grain("Fabric045", .5, .3, .9) * rgb(0xb08c58)
    fibres = np.sin((U * 70 * 5 + V * 15) * 2 * np.pi)
    c *= (.80 + .24 * turn + .06 * fibres)[..., None]
    return mix(c, rgb(0x4a3620), ramp(.65, .85, blotches(62, (24, 4), 1.7)) * .35), shine(.03), True


def gas_can():
    a = Art(86, 28, 0xb3261c, .5)
    for x in (21.5, 64.5, 0, 86):  # The cross pressed in each wide side.
        a.line([(x - 9, 4), (x + 9, 25)], 2.2, 0x7e1811)
        a.line([(x + 9, 4), (x - 9, 25)], 2.2, 0x7e1811)
        a.line([(x - 9.6, 4.6), (x + 8.4, 25.6)], .6, 0xd65348)
        a.line([(x + 8.4, 4.6), (x - 9.6, 25.6)], .6, 0xd65348)
    for x in (43,):
        a.rect(x - 5.5, 8, 11, 12, 0xe2b63a)
        a.poly([(x, 9), (x + 4.6, 17), (x - 4.6, 17)], 0x201c18)
        a.text(x, 18.6, "FLAMMABLE", 1.3, 0x201c18)
    c, g, _ = a.done(.25, 64, 0x54301e)
    chips = ramp(.74, .8, blotches(65, (40, 8), 1.9))
    return mix(c, rgb(0x54504c), chips * .8), g, True


def kitchen_blade():
    c = armas.grain("Metal009", 1., .5, 1.3) * rgb(0xc3c9ce)
    edge = ramp(.10, .16, V) * 1.
    c *= (.92 + .1 * edge)[..., None]
    c = mix(c, rgb(0xf0f2f4), (V < .10) * .8)
    return mix(c, rgb(0x6a3d22), ramp(.72, .86, blotches(67, (24, 5), 1.8)) * .3), shine(.9), True


# In the order of Skin, src/goods.cpp.
STRIPS = [
    # Seen from above, on slabs.
    tshirt, jacket, jeans, vest, balaclava, scarf, shemagh, lid, bar, rice,
    packet, lambda: spiral(0xe9e7dd, 0xb9b5a6), lambda: spiral(0xcfb184, 0x957548), lambda: carton(0xb93328, "PAINKILLER", "20 TABLETS", 0xf4f4f0),
    lambda: carton(0x4f6338, "ANTI-NAUSEA", "10 TABLETS", 0xdfe6cf), lambda: carton(0x2f6f9e, "ANTIBIOTIC", "14 CAPSULES", 0xf4f4f0),
    lambda: blister(0xb93328, 0xf1f1ec), lambda: blister(0xf1f1ec, 0xe3e3dc), towel, saw_blade,
    # Around drums.
    lambda: rolls(0x9da3a8, 0x858b90), cap, paper, lambda: pack(0x5c6e42, 0x39452a), lambda: pack(0xa3342c, 0x5e1c18, 0xe4e2da), water, beans,
    lambda: bottle(0x5a3216, 0xb93328, "ANTISEPTIC", cross, 15, 20), lambda: bottle(0xc96f22, 0xc2352b, "BETA BLOCKER", beat, 11, 15),
    lambda: bottle(0x3b568c, 0x3b568c, "SLEEP", moon, 11, 15), lambda: bottle(0x5c6e42, 0x5c6e42, "SEDATIVE", leaf, 10, 15),
    lambda: bottle(0xd2a22e, 0xd2a22e, "MOOD", sun, 11, 15), shell, battery, gas_can,
    # Plain ones, closed around: tubes, straps, sides.
    lambda: cloth("Fabric030", 0xc4c5bf, .8, .6, 71, .1), lambda: cloth("Leather037", 0x6b442a, .8, 1.1, 72, .3, .3), lambda: cloth("Fabric036", 0x3f5c8c, .8, .9, 73),
    lambda: cloth("Fabric030", 0x9c2e27, .8, .8, 74), lambda: cloth("Fabric036", 0x4b5b36, .8, .9, 75), lambda: cloth("Fabric036", 0x35402a, .8, .9, 76),
    lambda: cloth("Fabric045", 0x32363c, .5, 1.1, 77), lambda: cloth("Fabric036", 0x1f2124, .6, .9, 78), lambda: cloth("Rubber004", 0x222325, .6, .9, 79, .35, .12),
    helmet, pad_shell, belt, gauze, lambda: gauze(0xcfb184), lambda: foil(0xc4c8cc, 81), lambda: foil(0xcaa040, 82),
    lambda: cloth("Fabric045", 0xd8642a, .5, .6, 83, .2, .1), lambda: cloth("Fabric045", 0x5f9cbb, .7, .8, 84), rope, tape_side, rubber_grip,
    lambda: plastic(0x1f2123, 85, .4), lambda: plastic(0xe9e9e4, 86, .4, .2, 0x9a9a94), lambda: plastic(0x2b5f9e, 87, .5, .2),
    lambda: plastic(0xb12a22, 88, .55, .25), lambda: plastic(0xdcae34, 89, .45, .25), lambda: plastic(0x9fb8c2, 90, .98, .15, 0xe8f0f2),
    lambda: plastic(0x9a7146, 91, .05, .3, 0xc2a078), lambda: metal(0xb6bcc2, 92), lambda: metal(0xc79a3c, 93, .85, .1), gun_metal,
    lambda: armas.handle("Wood026", 0x7a4423, .5, 94, contrast=1.2, gloss=.35) + (True,), lambda: armas.handle("Wood049", 0xb98148, .8, 95, contrast=1.1) + (True,),
    lambda: armas.timber()[:2] + (True,), lambda: armas.end_grain()[:2] + (True,), kitchen_blade,
    lambda: plastic(0x9a845a, 96, .25, .7, 0xd0bf98), lambda: plastic(0x565c63, 97, .35, .8, 0xaab0b4),
]


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    armas.CACHE = sys.argv[1]
    atlas = np.zeros((ROWS * 64, COLUMNS * W, 4))
    atlas[..., :3] = 90
    for i, make in enumerate(STRIPS):
        color, gloss, wraps = make()
        cell = np.dstack([np.clip(color, 0, 255), np.clip(shine(gloss) * 255, 0, 255)])
        cell = np.concatenate([cell[-EDGE:], cell, cell[:EDGE]] if wraps else [cell[:1]] * EDGE + [cell] + [cell[-1:]] * EDGE)
        x, y = i // ROWS * W, i % ROWS * 64
        atlas[y:y + 64, x:x + W] = cell
    Image.fromarray(np.round(atlas).astype("uint8")).save(os.path.join(ROOT, "assets", "goods.png"), optimize=True)
    print(len(STRIPS), "strips")


if __name__ == "__main__":
    main()
