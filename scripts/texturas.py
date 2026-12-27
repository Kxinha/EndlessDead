#!/usr/bin/env python3
"""Builds the textures in assets/ from ambientCG materials (CC0, https://ambientcg.com).

    python3 scripts/texturas.py CACHE_FOLDER

Downloads the 1K JPG packs it does not find in CACHE_FOLDER (one folder per material), then writes:
  assets/floor_*.png   photos of floors, seamless, 512 px per repeat (metres in src/bake.cpp)
  assets/detail_a.png  assets/detail_b.png   grey detail of walls and furniture, one material per channel

The boards and tiles of most floors are laid here, piece by piece, over the grain of those photos: each piece is cut
from another place, so nothing repeats inside a texture. The same goes for the wall tiles of detail_b.

Needs Pillow and numpy. The game never runs this: it only reads the PNG files.
"""
import io
import os
import sys
import urllib.request
import zipfile

import numpy as np
from PIL import Image, ImageFilter, ImageStat

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
# Floors that are a photo as it is: output name, ambientCG material, repeats inside the output (seamless).
FLOORS = [
    ("grass", "Grass004", 1), ("runner", "Carpet012", 1), ("rug", "Carpet016", 1), ("mat", "Fabric026", 1),
    ("carpet", "Carpet004", 1), ("gravel", "Gravel022", 1),
]
WORK = 1200  # Pixels of a laid floor before it is reduced to 512.
# Detail channels (R, G, B, A), each 2 m per repeat: material, repeats of the photo in 2 m, strength.
DETAIL_A = [("Plaster001", 1, .025), ("Bricks059", 1, .30), ("Wood049", 2, .13), ("Fabric030", 4, .10)]
DETAIL_B = [("Metal032", 1, .05), (None, 0, 0), ("Concrete031", 1, .09), ("Marble012", 2, .12)]


def photo(cache, name):
    folder = os.path.join(cache, name)
    for f in os.listdir(folder) if os.path.isdir(folder) else []:
        if f.endswith("_Color.jpg"):
            return Image.open(os.path.join(folder, f)).convert("RGB")
    os.makedirs(folder, exist_ok=True)
    url = f"https://ambientcg.com/get?file={name}_1K-JPG.zip"
    request = urllib.request.Request(url, headers={"User-Agent": "EndlessDead texture builder"})
    data = urllib.request.urlopen(request, timeout=120).read()
    with zipfile.ZipFile(io.BytesIO(data)) as pack:
        for member in pack.namelist():
            if member.endswith("_Color.jpg"):
                pack.extract(member, folder)
                return Image.open(os.path.join(folder, member)).convert("RGB")
    raise SystemExit(f"{name}: no colour map in {url}")


def tiled(image, repeats, size):
    """Seamless photo repeated repeats x repeats times, as a square of size pixels (or 2:1 when it is)."""
    w, h = image.size
    out = Image.new("RGB", (w * repeats, h * repeats))
    for j in range(repeats):
        for i in range(repeats):
            out.paste(image, (i * w, j * h))
    return out.resize((size, size * h // w), Image.LANCZOS)


def detail(cache, channels, size=512):
    bands = []
    for name, repeats, strength in channels:
        if not name:
            bands.append(wall_tiles(size))
            continue
        grey = tiled(photo(cache, name), repeats, size).convert("L")
        if grey.size[1] != size:  # 2:1 photos: twice vertically, still seamless.
            twice = Image.new("L", (size, size))
            twice.paste(grey, (0, 0))
            twice.paste(grey, (0, grey.size[1]))
            grey = twice
        # High pass: keep grain, joints and weave, drop the light of the photo.
        wide = grey.filter(ImageFilter.BoxBlur(size // 10))
        mean = ImageStat.Stat(grey).mean[0]
        values = [g - b for g, b in zip(grey.getdata(), wide.getdata())]
        spread = (sum(v * v for v in values) / len(values)) ** .5 or 1
        scale = strength * 128 / spread  # Stored around 128, the shader doubles it: 1 is no change.
        band = Image.new("L", (size, size))
        band.putdata([max(0, min(255, round(128 + v * scale))) for v in values])
        bands.append(band)
        print(f"  {name}: mean {mean:.0f}, spread {spread:.1f}")
    return Image.merge("RGBA", bands)


def rgb(hexa):
    return np.array([hexa >> 16, hexa >> 8 & 255, hexa & 255], float)


class Grain:
    """A photo around 1: only what differs from its mean colour. at() reads it anywhere, with wrapping."""

    def __init__(self, cache, name, metres, contrast, pixels):
        image = photo(cache, name)
        size = max(8, round(pixels * metres))
        image = image.resize((size, size * image.size[1] // image.size[0]), Image.LANCZOS)
        a = np.asarray(image, float) + 1
        self.a = np.clip(a / a.mean((0, 1)), .05, 4) ** contrast

    def at(self, x, y):
        return self.a[y.astype(int) % self.a.shape[0], x.astype(int) % self.a.shape[1]]


def noise(seed, count):
    return np.random.RandomState(seed).random_sample((count, 6))


def finish(color, edge, wide, joint, soft=.004, bevel=.10):
    """Joints between the pieces. edge: metres to the border of the piece."""
    color = color * (1 - bevel * np.clip(1 - edge / (wide * 3 + .004), 0, 1))[..., None]
    t = np.clip((wide / 2 + soft / 2 - edge) / soft, 0, 1)[..., None]
    out = color * (1 - t) + joint * t
    return Image.fromarray(np.clip(out, 0, 255).astype("uint8")).resize((512, 512), Image.LANCZOS)


def field(metres):
    at = (np.arange(WORK) + .5) * metres / WORK
    return np.meshgrid(at, at)


def wood(grain, board, along, across, tones, spread, seed):
    """Colour of the boards: each one its own cut of the photo and its own tone."""
    n = noise(seed, int(board.max()) + 1)[board]
    pixels = WORK / wood.metres
    flip = np.where(n[..., 3] < .5, 1, -1)
    g = grain.at(along * pixels * flip + n[..., 0] * 9999, across * pixels + n[..., 1] * 9999)
    mix = n[..., 4:5]
    tone = rgb(tones[0]) * (1 - mix) + rgb(tones[1]) * mix
    return g * tone * (1 + (n[..., 2:3] - .5) * spread)


def planks(cache, name, metres, width, lengths, tones, spread, contrast, joint, seed, scale=1.):
    x, y = field(metres)
    wood.metres = metres
    rows = round(metres / width)
    row = np.minimum((y / width).astype(int), rows - 1)
    rs = np.random.RandomState(seed)
    board, edge, start = np.zeros(x.shape, int), np.minimum(y - row * width, (row + 1) * width - y), np.zeros(x.shape)
    count = 0
    for r in range(rows):  # Lengths that add up to the whole width of the texture, from a random place.
        cuts = []
        while sum(cuts) < metres:
            cuts.append(rs.uniform(*lengths))
        cuts = np.array(cuts) * metres / sum(cuts)
        begin = np.concatenate([[0], np.cumsum(cuts)])
        here = row == r
        u = (x[here] + rs.uniform(0, metres)) % metres
        k = np.clip(np.searchsorted(begin, u, side="right") - 1, 0, len(cuts) - 1)
        board[here] = count + k
        start[here] = u - begin[k]
        edge[here] = np.minimum(edge[here], np.minimum(u - begin[k], begin[k + 1] - u))
        count += len(cuts)
    grain = Grain(cache, name, scale, contrast, WORK / metres)
    return finish(wood(grain, board, start, y - row * width, tones, spread, seed), edge, .003, rgb(joint))


def herringbone(cache, name, metres, width, ratio, tones, spread, contrast, joint, seed):
    x, y = field(metres)
    wood.metres = metres
    cells = round(metres / width)
    i, j = (x / width).astype(int), (y / width).astype(int)
    k = (i - j) % (2 * ratio)
    flat = k < ratio
    first_i, first_j = np.where(flat, i - k, i), np.where(flat, j, j - (2 * ratio - 1 - k))
    along = np.where(flat, x - first_i * width, y - first_j * width)
    across = np.where(flat, y - j * width, x - i * width)
    board = (first_i % cells) * cells + first_j % cells + np.where(flat, 0, cells * cells)
    edge = np.minimum(np.minimum(along, ratio * width - along), np.minimum(across, width - across))
    grain = Grain(cache, name, 1, contrast, WORK / metres)
    return finish(wood(grain, board, along, across, tones, spread, seed), edge, .003, rgb(joint))


def tiles(cache, metres, wide, deep, looks, joint, seed, bond=0., spread=.06, gap=.006, dots=None):
    """looks: one (photo, metres, contrast, colour), or two for a chequered floor. dots: small squares at the corners."""
    x, y = field(metres)
    rows, cols = round(metres / deep), round(metres / wide)
    j = np.minimum((y / deep).astype(int), rows - 1)
    u = (x + (j % 2) * bond * wide) % metres
    i = np.minimum((u / wide).astype(int), cols - 1)
    n = noise(seed, rows * cols)[j * cols + i]
    dx, dy = np.minimum(u - i * wide, (i + 1) * wide - u), np.minimum(y - j * deep, (j + 1) * deep - y)
    edge = np.minimum(dx, dy)
    pixels = WORK / metres
    color = np.zeros(x.shape + (3,))
    for k, (name, size, contrast, tone) in enumerate(looks):
        g = Grain(cache, name, size, contrast, pixels).at(x * pixels + n[..., 0] * 9999, y * pixels + n[..., 1] * 9999)
        color = np.where((((i + j) % len(looks)) == k)[..., None], g * rgb(tone), color)
    color *= 1 + (n[..., 2:3] - .5) * spread
    if dots:
        size, tone = dots
        corner = dx + dy - size
        color = np.where((corner < 0)[..., None], rgb(tone) * (1 + (n[..., 3:4] - .5) * .1), color)
        edge = np.where(corner < 0, -corner * .707, np.minimum(edge, corner * .707))
    return finish(color, edge, gap, rgb(joint), .003, .07)


def plain(cache, name, repeats, contrast, tone):
    a = np.asarray(tiled(photo(cache, name), repeats, 512), float) + 1
    a = np.clip(a / a.mean((0, 1)), .05, 4).mean(2, keepdims=True) ** contrast * rgb(tone)
    return Image.fromarray(np.clip(a, 0, 255).astype("uint8"))


def wall_tiles(size):
    """Glazed tiles of 20 cm in 2 m. Up to 128 the glaze, above it the grout (solid.glsl)."""
    w = 2000
    y, x = np.mgrid[0:w, 0:w] + .5  # Millimetres.
    i, j = (x // 200).astype(int), (y // 200).astype(int)
    n = noise(5, 100)[j * 10 + i]
    a, b = x - i * 200, y - j * 200  # From the left and from the top.
    # No tile sits quite flat: each one reflects the room its own way.
    glaze = 119 + (n[..., 0] - .5) * 4 + (n[..., 1] - .5) * 5 * (a / 100 - 1) + ((n[..., 2] - .5) * 4 - 1.5) * (b / 100 - 1)
    glaze += 7 * np.clip(1 - np.minimum(a, b) / 8, 0, 1) - 15 * np.clip(1 - np.minimum(200 - a, 200 - b) / 8, 0, 1)
    edge = np.minimum(np.minimum(a, 200 - a), np.minimum(b, 200 - b))
    value = np.where(edge < 2.5, 255, np.clip(glaze, 0, 126))
    return Image.fromarray(value.astype("uint8")).resize((size, size), Image.BOX)


def laid(cache):
    """The floors laid piece by piece: name, image. Metres across each one in src/bake.cpp."""
    yield "oak", planks(cache, "Wood049", 3, .125, (.7, 1.7), (0xb58d5f, 0xa37a4d), .22, .75, 0x4a3420, 11)
    yield "walnut", planks(cache, "Wood026", 3, .15, (.8, 1.9), (0x7a5437, 0x63422c), .26, .9, 0x2a1a10, 12)
    yield "rustic", planks(cache, "Wood060", 3, .2, (1., 2.2), (0x9a7a59, 0x82654a), .30, .8, 0x35271b, 13, 1.5)
    yield "parquet", herringbone(cache, "Wood049", 2, .1, 5, (0xa87a4c, 0x8c6039), .24, .7, 0x432c1a, 14)
    yield "tile", tiles(cache, 2, .2, .2, [("Marble020", 1, .25, 0xd3d2c4)], 0x99968a, 21, dots=(.04, 0x48605f))
    yield "slate", tiles(cache, 2.4, .3, .3, [("Marble016", .9, .30, 0x3c3d3f), ("Marble020", .9, .6, 0xd2c8b4)], 0x7f7a70, 22, gap=.004)
    yield "white_tile", tiles(cache, 2.4, .3, .3, [("Marble012", 1.4, .22, 0xdcd9d1)], 0xa09c93, 23)
    yield "dark_tile", tiles(cache, 2.4, .6, .3, [("Concrete042A", 1.2, .8, 0x55585a)], 0x33342f, 24, bond=.5, spread=.16)
    yield "stone", tiles(cache, 2.4, .4, .4, [("Concrete044D", 1.6, .55, 0xa29c90)], 0x635e54, 25, spread=.14, gap=.008)
    yield "concrete", plain(cache, "Concrete044D", 1, .42, 0xa4a39d)


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    cache = sys.argv[1]
    assets = os.path.join(ROOT, "assets")
    for out, name, repeats in FLOORS:
        image = tiled(photo(cache, name), repeats, 512)
        image.save(os.path.join(assets, f"floor_{out}.png"), optimize=True)
        print("floor", out, image.size)
    for out, image in laid(cache):
        image.save(os.path.join(assets, f"floor_{out}.png"), optimize=True)
        print("laid", out)
    detail(cache, DETAIL_A).save(os.path.join(assets, "detail_a.png"), optimize=True)
    detail(cache, DETAIL_B).save(os.path.join(assets, "detail_b.png"), optimize=True)


if __name__ == "__main__":
    main()
