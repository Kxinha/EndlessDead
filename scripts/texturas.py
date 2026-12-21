#!/usr/bin/env python3
"""Builds the textures in assets/ from ambientCG materials (CC0, https://ambientcg.com).

    python3 scripts/texturas.py CACHE_FOLDER

Downloads the 1K JPG packs it does not find in CACHE_FOLDER (one folder per material), then writes:
  assets/floor_*.png   photos of floors, seamless, 512 px per repeat (metres in src/decor.cpp)
  assets/detail_a.png  assets/detail_b.png   grey detail of walls and furniture, one material per channel

Needs Pillow. The game never runs this: it only reads the PNG files.
"""
import io
import os
import sys
import urllib.request
import zipfile

from PIL import Image, ImageFilter, ImageStat

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
# Floors: output name, ambientCG material, how many times the photo repeats inside the output (seamless).
FLOORS = [
    ("grass", "Grass004", 1), ("oak", "WoodFloor051", 1), ("tile", "Tiles133A", 1), ("slate", "Tiles074", 1),
    ("runner", "Carpet012", 1), ("rug", "Carpet016", 1), ("stone", "PavingStones130", 1),
    ("concrete", "Concrete034", 1), ("mat", "Fabric026", 1), ("parquet", "WoodFloor043", 1),
    ("walnut", "WoodFloor064", 1), ("rustic", "WoodFloor040", 1), ("white_tile", "Tiles107", 1),
    ("dark_tile", "Tiles138", 1), ("carpet", "Carpet004", 1), ("gravel", "Gravel022", 1),
]
# Detail channels (R, G, B, A), each 2 m per repeat: material, repeats of the photo in 2 m, strength.
DETAIL_A = [("Plaster001", 1, .025), ("Bricks059", 1, .30), ("Wood049", 2, .13), ("Fabric030", 4, .10)]
DETAIL_B = [("Metal032", 1, .05), ("Tiles107", 2, .22), ("Concrete031", 1, .09), ("Marble012", 2, .12)]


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


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    cache = sys.argv[1]
    assets = os.path.join(ROOT, "assets")
    for out, name, repeats in FLOORS:
        image = tiled(photo(cache, name), repeats, 512)
        image.save(os.path.join(assets, f"floor_{out}.png"), optimize=True)
        print("floor", out, image.size)
    detail(cache, DETAIL_A).save(os.path.join(assets, "detail_a.png"), optimize=True)
    detail(cache, DETAIL_B).save(os.path.join(assets, "detail_b.png"), optimize=True)


if __name__ == "__main__":
    main()
