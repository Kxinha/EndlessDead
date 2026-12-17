# Tinted zombie variants made from the Kenney CC0 skins (same UV layout).
from PIL import Image, ImageEnhance, ImageOps
import os
D = os.path.join(os.path.dirname(__file__), '..', 'assets', 'skins')
def load(n): return Image.open(f'{D}/{n}.png').convert('RGBA').resize((512, 512), Image.BILINEAR)
def tint(im, rgb, amt):
    col = Image.new('RGBA', im.size, rgb + (255,))
    return Image.blend(im, Image.composite(col, im, im), amt)
# screamer: pale skin, red stained
s = tint(load('zombie-feminine'), (170, 60, 60), 0.35)
s = ImageEnhance.Contrast(s).enhance(1.25)
s.save(f'{D}/zombie-screamer.png')
# burnt: charred dark
b = ImageEnhance.Brightness(load('zombie-masculine')).enhance(0.45)
b = tint(b, (60, 30, 15), 0.3)
b.save(f'{D}/zombie-burnt.png')
# crawler: rotten green
c = tint(load('zombieC'), (80, 110, 50), 0.3)
c.save(f'{D}/zombie-crawler.png')
print('ok')
