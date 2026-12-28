#!/usr/bin/env python3
"""Builds assets/weapons.png, the one texture of every weapon, from ambientCG materials (CC0, https://ambientcg.com).

    python3 scripts/armas.py CACHE_FOLDER

32 strips of 512 x 64 pixels in two columns, in the order of Skin (src/weapons.cpp). Along a strip is the length of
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
    mark = np.asarray(mark.resize((W, BODY), Image.LANCZOS), float) / 255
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
    mark = np.asarray(mark.resize((W, BODY), Image.LANCZOS), float) / 255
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
]


def main():
    global CACHE
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    CACHE = sys.argv[1]
    atlas = np.zeros((1024, 1024, 4))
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
