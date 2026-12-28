#!/usr/bin/env python3
"""Builds assets/weapons.png, the one texture of every weapon, from ambientCG materials (CC0, https://ambientcg.com).

    python3 scripts/armas.py CACHE_FOLDER

48 strips of 512 x 64 pixels in three columns, in the order of Skin (src/weapons.cpp). Along a strip is the length of
the piece, from the hands to the head; across it, once around (it repeats, so there is no seam) or, for blades, from
one side to the other. Four pixels above and below repeat the strip, so the small sizes do not mix the neighbours.
Alpha is the shine: 0 is bark, 1 is chrome.

Needs Pillow and numpy. The game never runs this: it only reads the PNG.
"""
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from texturas import photo, rgb  # noqa: E402

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
W, H, EDGE = 512, 64, 4
BODY = H - 2 * EDGE
U, V = np.meshgrid((np.arange(W) + .5) / W, (np.arange(BODY) + .5) / BODY)
CACHE = ""


def ramp(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def grain(name, long, wide, contrast=1., at=(0, 0), turn=False):
    """A photo around 1. long, wide: how much of it (of its side) the strip shows along and across."""
    image = photo(CACHE, name)
    if turn:
        image = image.transpose(Image.ROTATE_90)
    image = image.resize((max(8, round(W / long)), max(8, round(BODY / wide))), Image.LANCZOS)
    a = np.asarray(image, float) + 1
    a = np.clip(a / a.mean((0, 1)), .05, 4) ** contrast
    x, y = (np.arange(W) + int(at[0] * 997)) % a.shape[1], np.arange(BODY + 14) + int(at[1] * 991)
    a = a[y % a.shape[0]][:, x]
    # The end fades into what comes before the start, so the strip closes around the piece.
    t = ramp(0, 14, np.arange(14.))[:, None, None]
    a[:14] = a[:14] * t + a[BODY:] * (1 - t)
    return a[:BODY]


def blotches(seed, cells=(24, 5), sharp=1.):
    """Soft noise from 0 to 1 that repeats across."""
    r = np.random.RandomState(seed)
    out, weight = np.zeros((BODY, W)), 0
    for k in range(5):
        n = r.random_sample((cells[1] << k, cells[0] << k))
        n = np.concatenate([n, n, n])
        big = Image.fromarray((n * 255).astype("uint8")).resize((W, BODY * 3), Image.BICUBIC)
        out += np.asarray(big, float)[BODY:2 * BODY] / 255 * .72 ** k
        weight += .72 ** k
    return np.clip((out / weight - .5) * sharp + .5, 0, 1)


def mix(a, b, t):
    return a * (1 - t[..., None]) + b * t[..., None]


def scratches(seed, count, length, strength, along=.5):
    """Thin bright lines, wrapped across."""
    r = np.random.RandomState(seed)
    image = Image.new("L", (W * 2, BODY * 6))
    d = ImageDraw.Draw(image)
    for _ in range(count):
        x, y, a = r.randint(0, W * 2), r.randint(0, BODY * 2), r.normal(0, along)
        n = r.uniform(.3, 1) * length * 2
        for k in range(3):
            d.line([x, y + k * BODY * 2, x + n * np.cos(a), y + k * BODY * 2 + n * np.sin(a)], fill=r.randint(90, 255))
    return np.asarray(image.resize((W, BODY * 3), Image.LANCZOS), float)[BODY:2 * BODY] / 255 * strength


def shine(value):
    return np.broadcast_to(np.asarray(value, float), (BODY, W))


def handle(name, tone, dirty, seed, long=.9, wide=.10, contrast=.8, grip=(.02, .45), gloss=.16):
    """A turned wooden handle, darker and smoother where hands have held it."""
    c = grain(name, long, wide, contrast, (seed * .37, seed * .61)) * rgb(tone)
    n = blotches(seed, (14, 3))
    held = ramp(grip[0] - .04, grip[0] + .04, U) * (1 - ramp(grip[1] - .12, grip[1] + .06, U))
    dirt = np.clip(held * .75 + (n - .5) * .9, 0, 1) * dirty
    c = mix(c, rgb(0x2b1d12) * grain(name, long, wide, .5), dirt * .62)
    c = mix(c, rgb(0x241a12), ramp(.62, .8, blotches(seed + 1, (40, 6), 1.6)) * .35 * dirty)
    c *= 1 - .25 * scratches(seed + 2, 40, 14, 1.)[..., None]
    return c, shine(gloss + .16 * held)


def bat_wood():
    c = grain("Wood049", .62, .16, 1.25, (.3, .1)) * rgb(0xc99a5e)
    c = mix(c, rgb(0x3a2414) * grain("Wood049", .62, .16, .7, (.3, .1)), .50 * (1 - ramp(.05, .36, U)) * (.55 + .6 * blotches(4, (20, 4))))
    # The burnt mark on the barrel, one on each side.
    mark = Image.new("L", (W * 4, BODY * 4))
    d = ImageDraw.Draw(mark)
    font = ImageFont.truetype(os.path.join(ROOT, "assets", "title.ttf"), 62)
    for side in (.25, .75):
        x, y = W * 4 * .70, BODY * 4 * side
        d.ellipse([x - 205, y - 44, x + 205, y + 44], outline=255, width=7)
        d.text((x, y), "ENDLESS", fill=255, font=font, anchor="mm")
        for k in (-1, 1):
            d.line([x + k * 230, y, x + k * 330, y], fill=255, width=7)
    mark = np.flipud(np.asarray(mark.resize((W, BODY), Image.LANCZOS), float)) / 255
    c = mix(c, rgb(0x2a160b), mark * .85)
    # Dents and old stains where it hits.
    hit = ramp(.72, .86, U) * (1 - ramp(.95, 1, U))
    c = mix(c, rgb(0x4a2c1a), hit * ramp(.56, .72, blotches(9, (30, 6), 1.7)) * .65)
    c *= 1 - .4 * (hit * scratches(3, 260, 12, 1., 1.5))[..., None]
    for ring in (.335, .35):  # Turned lines above the handle.
        c = mix(c, rgb(0x3a2212), .7 * np.exp(-((U - ring) / .0022) ** 2))
    return c, shine(.34 - .2 * hit)


def bat_alu():
    c = grain("Metal009", .5, .5, 2.2, turn=True) * rgb(0xb9bec4)
    paint = ramp(.40, .402, U) * (1 - ramp(.60, .602, U))
    c = mix(c, rgb(0x15233f) * grain("Metal009", 1, .5, .6), paint)
    for at, wide in ((.385, .006), (.615, .006), (.63, .003)):
        c = mix(c, rgb(0xb3261e), 1. * (np.abs(U - at) < wide))
    mark = Image.new("L", (W * 4, BODY * 4))
    d = ImageDraw.Draw(mark)
    font = ImageFont.truetype(os.path.join(ROOT, "assets", "title.ttf"), 84)
    for side in (.25, .75):
        d.text((W * 4 * .5, BODY * 4 * side), "DEADBALL", fill=255, font=font, anchor="mm")
    mark = np.flipud(np.asarray(mark.resize((W, BODY), Image.LANCZOS), float)) / 255
    c = mix(c, rgb(0xe6e8ea), mark * .92)
    worn = ramp(.60, .74, blotches(21, (34, 7), 1.9)) * paint
    c = mix(c, rgb(0xa4a9ae), worn)
    scuff = ramp(.64, .8, U) * scratches(22, 380, 26, 1., 1.3)
    c *= 1 - .45 * scuff[..., None]
    c = mix(c, rgb(0x5b5e62), ramp(.6, .8, blotches(23, (26, 5), 1.7)) * .35 * ramp(.5, .8, U))
    return c, .85 - .3 * paint * (1 - worn) - .25 * scuff


def grip_tape():
    """Tape wound around the handle."""
    turn = (U * 13 + V) % 1
    c = grain("Rubber004", .5, .3, 1.1) * rgb(0x26272b)
    c = c * (1 + .55 * np.exp(-((turn - .1) / .05) ** 2) - .6 * np.exp(-((turn - .02) / .035) ** 2))[..., None]
    c = mix(c, rgb(0x55504a), .35 * ramp(.5, .8, blotches(31, (20, 4), 1.4)))
    return c, shine(.14)


def fibreglass():
    c = grain("PaintedMetal002", .8, .2, .0) * rgb(0xc9971c)
    c = c * (.94 + .14 * blotches(41, (12, 3)))[..., None]
    c = mix(c, rgb(0x3d3322), ramp(.55, .8, blotches(42, (26, 5), 1.6)) * .55)
    c *= 1 - .35 * scratches(43, 240, 22, 1., .8)[..., None]
    c = mix(c, rgb(0x1c1c1e), ramp(.86, .87, U) * .92)  # Rubber collar under the head.
    return c, shine(.3)


def metal(name, long, wide, contrast, tone, at=(0, 0)):
    return grain(name, long, wide, contrast, at) * rgb(tone)


def edged(c, gloss, start, tone=0xc6cace, seed=50):
    """A ground edge at the end of the strip: brighter, with the lines of the stone across it."""
    r = np.random.RandomState(seed)
    lines = r.normal(1, .07, W)[None, :, None]
    t = ramp(start - .012, start + .012, U + (blotches(seed, (10, 6)) - .5) * .03)
    nick = 1 - .35 * scratches(seed + 1, 60, 10, 1., 1.5)[..., None] * (U > start)[..., None]
    c = mix(c, rgb(tone) * lines * nick, t)
    c = mix(c, rgb(0x6a4a34), .35 * t * ramp(.62, .8, blotches(seed + 2, (30, 8), 1.8)))
    return c, gloss * (1 - t) + .8 * t


def axe_steel():
    c = metal("Metal038", .6, .5, 1.3, 0x5a5d60)
    c = mix(c, metal("Rust004", .5, .4, .8, 0x5d3320), ramp(.52, .72, blotches(51, (14, 6), 1.8)) * .75)
    c *= 1 - .3 * scratches(52, 160, 24, 1., 1.)[..., None]
    c = mix(c, rgb(0xa2a6a9), .5 * ramp(.62, .8, U))
    return edged(c, shine(.42), .86, seed=53)


def chipped(photo_name, tone, seed, amount=1., long=.45, wide=.3):
    """Red or blue paint of a photo with its scratches down to the metal, in any colour."""
    raw = np.asarray(photo(CACHE, photo_name).resize((round(W / long), round(BODY / wide)), Image.LANCZOS), float) / 255
    raw = np.tile(raw, (3, 3, 1))[seed * 7 % BODY:][:BODY, seed * 53 % W:][:, :W]
    bare = np.clip(1.6 * (1 - (raw.max(2) - raw.min(2))) - .25, 0, 1) * amount
    t = ramp(0, 8, np.arange(8.))[:, None]
    bare[:8] = bare[:8] * t + bare[-8:][::-1] * (1 - t)
    c = rgb(tone) * (.86 + .28 * blotches(seed, (16, 5)))[..., None]
    c = mix(c, rgb(0x2c1c14), ramp(.55, .82, blotches(seed + 1, (22, 6), 1.6)) * .55)
    c = mix(c, metal("Metal021", .6, .5, .8, 0x73777a), bare)
    return c, .34 + .3 * bare


def axe_red():
    c, gloss = chipped("PaintedMetal004", 0x9c1a15, 5, .9)
    c = mix(c, rgb(0x9da1a4), ramp(.74, .80, U + (blotches(61, (12, 6)) - .5) * .08) * .9)
    c = mix(c, rgb(0x9da1a4), (1 - ramp(.06, .13, U + (blotches(62, (12, 6)) - .5) * .06)) * .9)  # The spike.
    return edged(c, gloss, .90, seed=63)


def crowbar():
    c, gloss = chipped("PaintedMetal004", 0x8f1712, 9, .8, .4, .4)
    ends = 1 - ramp(.03, .10, U + (blotches(71, (14, 4)) - .5) * .05) * (1 - ramp(.87, .95, U + (blotches(72, (14, 4)) - .5) * .05))
    c = mix(c, metal("Metal021", .5, .5, 1., 0x83878a), ends * .95)
    held = np.exp(-((U - .3) / .1) ** 2) * ramp(.45, .7, blotches(73, (24, 5), 1.6))
    c = mix(c, rgb(0x5d6063), held * .8)
    return c, gloss + .2 * ends


def halligan():
    c = metal("Metal021", .7, .6, .8, 0x8c9195)
    c = mix(c, rgb(0x62666a), ramp(.5, .75, blotches(81, (20, 5), 1.5)) * .6)
    c *= 1 - .32 * scratches(82, 220, 22, 1., 1.2)[..., None]
    turns = 1. * ((U * 60 + V) % 1 < .5) * ramp(.16, .165, U) * (1 - ramp(.45, .455, U))  # Knurled where it is held.
    return c * (1 - .22 * turns)[..., None], shine(.62)


def shovel_steel():
    """Blade: worn bright towards the tip, earth and rust towards the socket."""
    c = metal("Metal021", .5, .4, 1.1, 0x6f7478, (.2, .3))
    c = mix(c, metal("Rust007", .5, .4, 1., 0x6e432a), ramp(.45, .7, blotches(91, (12, 5), 1.7) + .25 * (.5 - U)) * .85)
    c = mix(c, rgb(0xa9adaf), ramp(.55, .9, U + (blotches(92, (14, 6)) - .5) * .25) * .7)
    c = mix(c, rgb(0x3b2c20), ramp(.55, .7, blotches(93, (18, 7), 1.8) + .12 * (1 - U)) * .7)
    c *= 1 - .35 * (scratches(94, 420, 30, 1., .22) * ramp(.3, .6, U))[..., None]
    return c, .3 + .35 * ramp(.5, .9, U)


def shovel_black():
    c = rgb(0x24272a) * (.85 + .4 * blotches(101, (18, 6)))[..., None]
    worn = ramp(.42, .72, U + (blotches(102, (14, 7), 1.6) - .5) * .5)
    c = mix(c, metal("Metal021", .5, .4, 1.1, 0x8b9093), worn * .92)
    c = mix(c, rgb(0x5a3a26), ramp(.6, .74, blotches(103, (22, 7), 1.9)) * .6)
    c *= 1 - .35 * (scratches(104, 420, 30, 1., .22) * ramp(.3, .6, U))[..., None]
    return c, .22 + .4 * worn


def sledge_head():
    """Along the head: both faces are hammered bright."""
    c = metal("Metal046B", .5, .5, .9, 0x3a3d41)
    away = np.minimum(U, 1 - U)
    c = mix(c, metal("Rust004", .5, .4, .8, 0x4d2c1d), ramp(.55, .75, blotches(111, (12, 6), 1.8)) * .6)
    face = 1 - ramp(.03, .15, away + (blotches(112, (16, 8)) - .5) * .06)
    c = mix(c, rgb(0x9a9ea2), face * .9)
    c *= 1 - .3 * scratches(113, 200, 14, 1., 1.5)[..., None]
    return c, .35 + .35 * face


def pick_head():
    c = metal("Metal021", .7, .5, 1.1, 0x4c5054, (.5, .2))
    c = mix(c, metal("Rust004", .7, .5, .9, 0x5e3421), ramp(.45, .68, blotches(121, (18, 5), 1.8)) * .8)
    away = np.minimum(U, 1 - U)
    tip = 1 - ramp(.05, .17, away + (blotches(122, (20, 6)) - .5) * .05)
    c = mix(c, rgb(0xa6aaad), tip * .85)
    return c, .3 + .4 * tip


def iron_bar():
    c = metal("Rust007", .7, .35, 1.5, 0x6d3d22)
    c = mix(c, metal("Metal046B", .5, .5, .8, 0x413c39), ramp(.40, .66, blotches(131, (26, 5), 1.8)) * .85)
    c = mix(c, rgb(0x8d8b86), .5 * scratches(132, 160, 16, 1., 1.))
    return c, shine(.24)


def forged():
    c = metal("Metal038", .6, .5, 1.2, 0x4a4e52)
    c = mix(c, metal("Rust004", .5, .4, .8, 0x55301f), ramp(.58, .76, blotches(141, (18, 5), 1.8)) * .6)
    return c, shine(.4)


def chrome():
    c = metal("Metal009", .8, .5, .8, 0xc3c8cd)
    for k in range(9):  # Steps of a golf shaft.
        c = mix(c, rgb(0x6d7276), .6 * np.exp(-((U - .30 - k * .072) / .0025) ** 2))
    return c, shine(.95)


def golf_head():
    """From the heel to the toe, on the face: grooves along it."""
    c = metal("Metal009", .5, .5, 1.6, 0xb2b7bc)
    inside = ramp(.22, .25, U) * (1 - ramp(.82, .85, U)) * ramp(.12, .16, V) * (1 - ramp(.72, .76, V))
    c = mix(c, rgb(0x5f6468), .75 * inside * (np.abs((V * 14) % 1 - .5) < .17))
    c *= 1 - .3 * scratches(151, 160, 14, 1., 1.5)[..., None]
    return c, shine(.8)


def timber():
    """Rough sawn pine, with knots."""
    c = grain("Wood049", .8, .5, 1.5, (.1, .7)) * rgb(0xc2965f)
    r = np.random.RandomState(161)
    for x, y in ((.17, .3), (.44, .8), (.63, .2), (.88, .62)):
        dy = np.minimum(np.abs(V - y), 1 - np.abs(V - y)) * .30
        d = np.hypot((U - x) * .9 * .75, dy) + (blotches(162, (30, 6)) - .5) * .008
        c = mix(c, rgb(0x5b3417), .85 * (1 - ramp(.008, .013, d)))
        c = mix(c, rgb(0x8a5a30), .4 * np.exp(-((d - .02) / .006) ** 2) + .25 * np.exp(-((d - .034) / .005) ** 2))
    saw = 1 + .05 * np.sin((U * 300 + V * 6) + 2 * r.random_sample())
    c = mix(c * saw[..., None], rgb(0x6c5a46), ramp(.5, .8, blotches(163, (18, 5), 1.5)) * .45)
    return c, shine(.05)


def end_grain():
    d = np.hypot((U - .5) * 8 + .9, (V - .5) + .75)
    c = rgb(0xb58a56) * (.86 + .2 * np.sin(d * 75) + .12 * blotches(171, (60, 8)))[..., None]
    return mix(c, rgb(0x5f452b), ramp(.5, .8, blotches(172, (30, 5), 1.6)) * .4), shine(.04)


def bark():
    c = grain("Bark014", .55, .30, .95, (.2, .4), turn=True) * rgb(0x6a5c4c)
    c = mix(c, rgb(0x5d6440) * grain("Bark012", .5, .3, .8, turn=True), ramp(.55, .75, blotches(181, (14, 4), 1.7)) * .55)
    return c * 1.05, shine(.0)


def broken():
    c = grain("Wood049", .3, .5, 1.6) * rgb(0xcaa772)
    c = mix(c, rgb(0x7a5a38), ramp(.5, .75, blotches(191, (50, 9), 1.8)) * .6)
    return c, shine(.03)


def painted_text(words, height, at=.5, sides=(.25, .75), stretch=1.):
    """0 to 1 where the letters are. Height in pixels of the strip. Upside down in it, so they read right on the piece."""
    k = 4
    mark = Image.new("L", (round(W * k / stretch), BODY * k))
    d = ImageDraw.Draw(mark)
    font = ImageFont.truetype(os.path.join(ROOT, "assets", "title.ttf"), round(height * k))
    for side in sides:
        d.text((mark.width * at, BODY * k * (1 - side)), words, fill=255, font=font, anchor="mm")
    return np.flipud(np.asarray(mark.resize((W, BODY), Image.LANCZOS), float)) / 255


def band(center, half, soft=.002, x=None):
    """1 within half of a place along the strip (or of any other coordinate)."""
    d = np.abs((U if x is None else x) - center)
    return 1 - ramp(half - soft, half + soft, d)


def katana_blade():
    """Across: from the back, over the ridge, to the edge with its temper line."""
    c = metal("Metal009", 1.6, .5, .7, 0x9aa1a8)
    wave = .735 + .035 * np.sin(U * 75 + 2.2 * np.sin(U * 21)) + (blotches(201, (40, 3)) - .5) * .10
    c = mix(c, rgb(0x5f666e) * grain("Metal009", 1.6, .5, .4), 1 - ramp(.355, .375, V))      # Burnished above the ridge.
    c = mix(c, rgb(0xeef1f2) * (.95 + .08 * blotches(202, (50, 8)))[..., None], ramp(wave - .035, wave + .02, V))
    c = mix(c, rgb(0xf6f8f8), .9 * np.exp(-((V - .372) / .016) ** 2) + .7 * ramp(.955, .985, V))
    c = mix(c, rgb(0x6d747b), .8 * np.exp(-((V - wave + .055) / .03) ** 2) * .5)
    c = mix(c, rgb(0xf4f6f6), .8 * np.exp(-((U - .944) / .0016) ** 2) * ramp(.36, .38, V))   # The line of the point.
    c *= 1 - .18 * scratches(203, 46, 60, 1., .06)[..., None]
    return c, .72 + .2 * (1 - ramp(.355, .375, V)) - .25 * ramp(wave, wave + .05, V)


def katana_wrap():
    """Dark cord crossed over white ray skin: a row of diamonds on each side."""
    a, b = (U * 10) % 1 - .5, (V * 2) % 1 - .5
    away = np.abs(a) * 1.7 + np.abs(b) * 2.6
    cord = rgb(0x1d2230) * (.8 + .45 * blotches(211, (60, 10)))[..., None]
    way = np.where(a * b > 0, U * 10 + V * 3.1, U * 10 - V * 3.1)
    cord *= (1 + .30 * np.sin(way * 2 * np.pi * 7))[..., None]                                # Its threads.
    cord *= (.55 + .85 * ramp(.62, 1., away) * (1 - .45 * ramp(1.35, 1.9, away)))[..., None]  # Rolled over the hole.
    r = np.random.RandomState(212)
    skin = rgb(0xd9d2bd) * (.72 + .5 * r.random_sample((BODY, W)))[..., None] * (.62 + .5 * ramp(.55, .1, away))[..., None]
    c = mix(skin, cord, ramp(.50, .62, away))
    c = mix(c, rgb(0x4b3c2c), .28 * ramp(.5, .8, blotches(213, (16, 4), 1.5)))
    return c, .05 + .22 * (1 - ramp(.5, .62, away))


def sword_blade():
    """Across: edge, fuller and the other edge."""
    c = metal("Metal009", 1.4, .5, 1., 0xaab0b6)
    x = np.abs(V - .5) * 2
    deep = (1 - ramp(.20, .27, x)) * (1 - ramp(.66, .72, U + .05 * x))
    c = mix(c, rgb(0x5a6068) * grain("Metal009", 1.4, .5, .5), deep * .85)
    c = mix(c, rgb(0xeef1f3), .85 * np.exp(-((x - .27) / .035) ** 2) * (1 - ramp(.68, .72, U)) + .8 * np.exp(-(x / .05) ** 2) * ramp(.70, .76, U))
    c = mix(c, rgb(0xd6dadd), ramp(.80, .86, x) * .9)
    c = mix(c, metal("Rust004", .5, .4, .6, 0x5d3c2a), .5 * ramp(.62, .78, blotches(221, (26, 6), 1.8)) * (.35 + .65 * deep))
    c *= 1 - .30 * scratches(222, 130, 26, 1., .5)[..., None]
    c *= 1 - .45 * (scratches(223, 90, 6, 1., 1.5) * ramp(.86, .95, x))[..., None]
    return c, .80 - .22 * deep


def sword_grip():
    """Leather over cord, with its seam."""
    c = grain("Leather037", .5, .4, 1.1) * rgb(0x4a2718)
    turn = (U * 24 + V) % 1
    c *= (.74 + .42 * np.sin(turn * np.pi) ** .8)[..., None]
    c = mix(c, rgb(0x8a5a38), .38 * ramp(.5, .78, blotches(231, (20, 5), 1.6)) * np.sin(turn * np.pi))
    c = mix(c, rgb(0x1c0e08), .8 * np.exp(-((V - .5) / .02) ** 2))
    c = mix(c, rgb(0x20120b), band(.5, .018) * .8)
    return c, shine(.16)


def hockey():
    """The shaft: box section, wide faces at .1 and .6 across."""
    c = rgb(0x1a1c20) * (.85 + .3 * ((np.floor(U * 170) + np.floor(V * 40)) % 2))[..., None]
    slant = U + .035 * np.abs(((V * 2) % 1) - .19)
    for a, b, tone in ((.30, .325, 0xe9ebea), (.332, .47, 0xb31d1a), (.477, .487, 0xe9ebea), (.80, .86, 0xb31d1a), (.866, .876, 0xe9ebea)):
        c = mix(c, rgb(tone) * (.92 + .12 * blotches(241, (30, 5)))[..., None], ramp(a - .001, a + .001, slant) * (1 - ramp(b - .001, b + .001, slant)))
    c = mix(c, rgb(0xeceeed), painted_text("DEADBALL", 11, .40, (.096, .596), 1.5) * .95)
    c = mix(c, rgb(0xd9dbda), painted_text("ENDLESS PRO", 11, .64, (.096, .596), 1.5) * .95)
    worn = ramp(.64, .76, blotches(242, (34, 7), 1.8))
    c = mix(c, rgb(0x3a3c40), worn * .8)
    c *= 1 - .3 * scratches(243, 170, 24, 1., .5)[..., None]
    c = mix(c, rgb(0x8c8f92), .35 * scratches(244, 70, 20, 1., .4))
    return c, .5 - .3 * worn


def paddle_wood():
    """Laminated strips of three woods along the paddle, under old varnish."""
    c = grain("Wood049", 1.1, .9, 1.1, (.2, .3)) * rgb(0xc89558)
    for a, b, tone in ((.14, .20, 0x5b3118), (.31, .43, 0xa76534), (.43, .455, 0x4a2612), (.545, .57, 0x4a2612), (.57, .69, 0xa76534), (.80, .86, 0x5b3118)):
        c = mix(c, grain("Wood026", 1., .6, 1., (a, b)) * rgb(tone), ramp(a - .006, a + .006, V) * (1 - ramp(b - .006, b + .006, V)))
    c = mix(c, rgb(0x4a3524), .55 * ramp(.94, 1., U + (blotches(251, (20, 8)) - .5) * .06))    # The tip, always wet.
    c = mix(c, rgb(0x5a452f), .40 * ramp(.56, .8, blotches(252, (18, 5), 1.6)))
    c *= 1 - .28 * scratches(253, 150, 24, 1., .7)[..., None]
    return c, .42 - .22 * ramp(.6, .8, blotches(254, (16, 5), 1.7))


def paddle_blade():
    """Moulded plastic, from the throat to the tip."""
    c = rgb(0xcf4a17) * (.90 + .18 * blotches(261, (10, 4)))[..., None]
    x = np.abs(V - .5)
    c = mix(c, rgb(0xf08347), .75 * np.exp(-((x - .055) / .018) ** 2) * (1 - ramp(.62, .8, U)))
    c = mix(c, rgb(0x7c2708), .60 * np.exp(-((x - .095) / .022) ** 2) * (1 - ramp(.62, .8, U)))
    mark = painted_text("ENDLESS", 11, .66, (.27, .73), 3.4)
    c = mix(c, rgb(0xf3ede6), mark * .9)
    scuff = scratches(262, 260, 20, 1., .9) * (.3 + .7 * ramp(.5, .95, U))
    c = mix(c, rgb(0xf0c3a4), .5 * scuff)
    c = mix(c, rgb(0x4b3325), .45 * ramp(.55, .8, blotches(263, (18, 6), 1.7)) * (.4 + .6 * ramp(.6, 1., U)))
    c = mix(c, rgb(0xe8b99b), .6 * ramp(.965, .99, U))
    return c, .38 - .2 * scuff


def carbon():
    """Woven fibre under clear resin."""
    x, y = np.floor(U * 256), np.floor(V * 28)
    c = rgb(0x2b2e33) * (.72 + .5 * (((x + y) % 4) < 2))[..., None]
    c = mix(c, rgb(0x54585e), .35 * blotches(271, (14, 4)))
    for at in (.18, .82):
        c = mix(c, rgb(0xcfd2d3), band(at, .006) * .9)
    c = mix(c, rgb(0x6a5f52), .3 * ramp(.55, .8, blotches(272, (20, 5), 1.6)))
    c *= 1 - .3 * scratches(273, 120, 22, 1., .7)[..., None]
    return c, shine(.45)


def crutch_tube():
    """Anodised tube. The first half has the holes that set its height."""
    c = metal("Metal009", .8, .5, .9, 0xb4b9be)
    for k in range(13):
        for side in (.25, .75):
            d = np.hypot((U - .16 - k * .025) * W / 2.4, (V - side) * BODY / 3.4)
            c = mix(c, rgb(0x23262a), 1 - ramp(.75, 1.15, d))
            c = mix(c, rgb(0xe6e9ea), .6 * np.exp(-((d - 1.45) / .25) ** 2))
    c = mix(c, rgb(0x6f7376), .5 * ramp(.56, .8, blotches(281, (24, 5), 1.7)))
    c *= 1 - .3 * scratches(282, 170, 20, 1., .8)[..., None]
    return c, shine(.75)


def foam():
    c = grain("Rubber004", .6, .4, 1.) * rgb(0x8f8a80)
    c = mix(c, rgb(0x4e4438), .55 * ramp(.48, .78, blotches(291, (18, 5), 1.6)))
    c = mix(c, rgb(0x2c2822), .8 * ramp(.70, .78, blotches(292, (40, 9), 1.9)))
    return c, shine(.06)


def cane_wood():
    c, gloss = handle("Wood026", 0x74381a, .5, 30, 1., .2, 1.15, (.02, .25), .42)
    knots = sum(np.exp(-((U - at) / .006) ** 2) for at in (.31, .47, .60, .71))               # Rings of the shoots.
    c = mix(c, rgb(0x2a1208), np.clip(knots, 0, 1) * .55)
    return c * 1.05, gloss


def straw():
    """Stalks along the strip, held by three rows of red stitches."""
    r = np.random.RandomState(301)
    c = np.zeros((BODY, W, 3)) + rgb(0x7a5a26)
    for k in range(420):                                                                       # One over the other.
        y, x, n = r.random_sample() * BODY, r.randint(-120, W), r.randint(90, 330)
        lean = r.normal(0, .012)
        rows = y + lean * (np.arange(W) - x)
        tone = np.array(rgb([0xd9b65e, 0xc79c44, 0xe6cb82, 0xb08636, 0xcfae66][r.randint(5)])) * r.uniform(.8, 1.1)
        for xx in range(max(0, x), min(W, x + n)):
            c[int(rows[xx]) % BODY, xx] = tone * (1 - .25 * (r.random_sample() < .08))
    c *= (.86 + .22 * blotches(302, (30, 9)))[..., None]
    for at in (.34, .44, .54):
        c *= 1 - .4 * band(at + .008, .006, .004)[..., None]
        c = mix(c, rgb(0xa8231d) * (.75 + .5 * ((V * 26) % 1))[..., None], band(at, .0045))
    c = mix(c, rgb(0x5d4a2c), .55 * ramp(.75, 1., U + (blotches(303, (20, 8)) - .5) * .2))
    return c, shine(.06)


def yarn():
    """Cotton strings side by side, each one twisted."""
    s = (V * 9) % 1
    c = rgb(0xcfc7b4) * (.42 + .68 * np.sin(s * np.pi) ** .7)[..., None]
    c *= (1 + .20 * np.sin((U * 70 + s * 1.1) * 2 * np.pi))[..., None]
    own = np.random.RandomState(311).uniform(.86, 1.08, 9)[np.clip((V * 9).astype(int), 0, 8)]
    c *= own[..., None]
    c = mix(c, rgb(0x6b6050) * (.6 + .5 * np.sin(s * np.pi))[..., None], .75 * ramp(.35, 1., U + (blotches(312, (16, 9)) - .5) * .6))
    return c, shine(.0)


def mop_handle():
    c, gloss = chipped("PaintedMetal004", 0x2c5f94, 13, .55, .5, .5)
    for at in (.955, .97):
        c = mix(c, rgb(0xdfe3e4), band(at, .004))
    held = np.clip(1.2 * band(.23, .16, .10) * ramp(.42, .72, blotches(321, (26, 5), 1.6)), 0, 1)
    c = mix(c, rgb(0x8b9196), held * .75)
    return c, gloss


def wrench_red():
    """Across the wide side of the handle: two flanges and the hollow between them, with raised letters."""
    c, gloss = chipped("PaintedMetal004", 0xa81812, 17, .75, .5, .45)
    x = np.abs(V - .5) * 2
    hollow = (1 - ramp(.60, .68, x)) * ramp(.03, .045, U) * (1 - ramp(.95, .965, U))
    c *= (1 - .34 * hollow)[..., None]
    c *= (1 - .45 * np.exp(-((V - .195) / .022) ** 2) * hollow)[..., None]                     # The flange shades it.
    c = mix(c, rgb(0xd9574c), .55 * np.exp(-((V - .825) / .018) ** 2) * ramp(.03, .05, U) * (1 - ramp(.94, .96, U)))
    for words, at in (("HEAVY DUTY", .40), ("ENDLESS", .80)):
        mark = painted_text(words, 24, at, (.5,), 1.5)
        c *= (1 - .55 * np.clip(np.roll(mark, (-2, 1), (0, 1)) - mark, 0, 1))[..., None]
        c = mix(c, rgb(0xc8463c), mark * .8)
    edge = ramp(.90, 1., x) * ramp(.40, .62, blotches(331, (30, 6), 1.6))
    c = mix(c, rgb(0x8d9194), edge * .85)
    grease = ramp(.55, .8, blotches(332, (18, 5), 1.7))
    c = mix(c, rgb(0x1d1512), grease * (.25 + .45 * ramp(.7, 1., U)))
    return c, gloss - .12 * hollow


def wrench_jaw():
    """Forged and oiled, cut with teeth across it."""
    c = metal("Metal021", .6, .5, 1., 0x777c80)
    tooth = (U * 26) % 1
    c *= (.42 + .85 * tooth)[..., None]
    c = mix(c, rgb(0x2a211a), .6 * ramp(.5, .78, blotches(341, (20, 5), 1.7)))
    c = mix(c, rgb(0xc3c7ca), .5 * ramp(.85, .95, tooth))
    return c, .35 + .3 * tooth


def brass():
    c = metal("Metal009", .5, .5, .8, 0xb38a45)
    c = mix(c, rgb(0x5a3f1c), .6 * ramp(.5, .78, blotches(351, (20, 6), 1.7)))
    c *= 1 - .28 * scratches(352, 120, 16, 1., 1.3)[..., None]
    return c, shine(.7)


def hunting_blade():
    """Across: from the back, over the ridge where the grind starts, to the edge. Satin."""
    c = metal("Metal009", 1.1, .5, .8, 0xaeb4b9)
    ground = ramp(.36, .39, V) * ramp(.055, .075, U)
    c = mix(c, rgb(0xc9ced2) * grain("Metal009", .9, .4, .5, (.3, .2)), ground)
    c *= (1 + .035 * ground * np.sin(U * 900 + 5 * blotches(361, (60, 4))))[..., None]                  # The lines of the belt.
    c = mix(c, rgb(0x5c6268), .75 * np.exp(-((V - .375) / .018) ** 2) * ramp(.05, .07, U))
    c = mix(c, rgb(0xf4f6f7), ramp(.90, .93, V) * ramp(.05, .06, U) * .9)
    c = mix(c, rgb(0x7d7468), .22 * ramp(.55, .95, blotches(362, (24, 6), 1.3)))
    c *= 1 - .26 * scratches(363, 120, 26, 1., .35)[..., None]
    return c, .72 + .12 * ramp(.90, .93, V)


def leather_rings():
    """Discs of leather pressed on the tang, polished by the hand, with a few dark ones."""
    n = 26
    c = grain("Leather037", .4, .4, .9) * rgb(0x7a4322)
    ring = np.floor(U * n).astype(int)
    r = np.random.RandomState(371)
    c *= r.uniform(.72, 1.18, n + 1)[ring][..., None]
    ends = (ring <= 1) | (ring >= n - 2)
    c = mix(c, rgb(0x1f1a17), .85 * ends)
    c = mix(c, rgb(0xa8843f), .85 * ((ring == 2) | (ring == n - 3)))
    c *= (.50 + .55 * np.sin(((U * n) % 1) * np.pi) ** .45)[..., None]
    c = mix(c, rgb(0x2a150a), .40 * ramp(.4, 1., blotches(372, (18, 5), 1.2)))
    return c, .30 + .10 * blotches(373, (12, 4))


def machete_blade():
    """Stamped sheet, black from the mill, rusted where the paint went, with the edge ground bright by hand."""
    c = metal("Metal038", .7, .5, 1.2, 0x474a4d)
    worn = ramp(.46, .90, blotches(381, (16, 5), 1.7) + .12 * (V - .5))
    c = mix(c, metal("Metal021", .7, .5, .9, 0x84888b), worn * .75)
    c = mix(c, metal("Rust004", .5, .4, .8, 0x6a3a22), ramp(.56, .86, blotches(382, (22, 6), 1.6)) * .50)
    c *= 1 - .34 * scratches(383, 170, 34, 1., .9)[..., None]
    c = mix(c, rgb(0xb2b6b8), .55 * scratches(384, 60, 26, 1., .25)[..., None][..., 0])
    line = .845 + .03 * (blotches(385, (26, 3)) - .5)
    t = ramp(line - .015, line + .02, V) * ramp(.055, .075, U)
    lines = np.random.RandomState(386).normal(1, .06, W)[None, :, None]
    c = mix(c, rgb(0xc4c8ca) * lines, t)
    c = mix(c, rgb(0x6f5a48), .35 * t * ramp(.6, .8, blotches(387, (40, 6), 1.8)))
    c = mix(c, rgb(0xeef0f1), .7 * ramp(.965, .985, V) * ramp(.055, .075, U))
    return c, .36 + .16 * worn * (1 - t) + .34 * t


def machete_grip():
    """Two slabs of hardwood over the tang, which shows as a line of steel along the back and the front."""
    c, gloss = handle("Wood026", 0x9a6236, .9, 391, .6, .25, 1.2, (.1, .85), .14)
    seam = np.minimum(np.abs(V - .333), np.abs(V - .833))
    c = mix(c, rgb(0x1a110b), ramp(.036, .024, seam) * .85)
    c = mix(c, rgb(0x6a6c6e), ramp(.022, .014, seam))
    return c, gloss


# In the order of Skin, src/weapons.cpp. Woods first, then plastics, then metals: neighbours look alike.
STRIPS = [
    bat_wood,
    lambda: handle("Wood049", 0xb98148, .8, 11, contrast=1.1),            # Lumberjack axe.
    lambda: handle("Wood060", 0x7d5b3c, 1., 12, contrast=1., gloss=.08),   # Pickaxe.
    lambda: handle("Wood049", 0xb08a5a, .9, 13, 1.2, contrast=1.2),        # Pointed shovel.
    lambda: handle("Wood051", 0x8c7c68, .8, 14, 1.1, contrast=1.1, gloss=.06),  # Square shovel.
    lambda: handle("Wood026", 0xa5682f, .9, 15, contrast=1.2),             # Sledgehammer.
    timber, end_grain, bark, broken, fibreglass, grip_tape,
    bat_alu, chrome, golf_head, axe_steel, axe_red, crowbar, halligan, shovel_steel, shovel_black, sledge_head, pick_head,
    iron_bar, forged,
    katana_blade, katana_wrap, sword_blade, sword_grip, brass, hockey, paddle_wood, paddle_blade, carbon, crutch_tube, foam,
    cane_wood, straw, yarn, mop_handle, wrench_red, wrench_jaw,
    hunting_blade, leather_rings, machete_blade, machete_grip,
]


def main():
    global CACHE
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    CACHE = sys.argv[1]
    atlas = np.zeros((1024, 1536, 4))
    atlas[..., :3] = 90
    for i, make in enumerate(STRIPS):
        color, gloss = make()
        cell = np.dstack([np.clip(color, 0, 255), np.clip(shine(gloss) * 255, 0, 255)])
        cell = np.concatenate([cell[-EDGE:], cell, cell[:EDGE]])
        x, y = i // 16 * W, i % 16 * H
        atlas[y:y + H, x:x + W] = cell
    Image.fromarray(np.round(atlas).astype("uint8")).save(os.path.join(ROOT, "assets", "weapons.png"), optimize=True)
    print(len(STRIPS), "strips")


if __name__ == "__main__":
    main()
