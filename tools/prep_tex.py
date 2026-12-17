# Copies ambientCG 1K textures into the project at 512 px (color + GL normal). CC0, ambientCG.com
import sys, os, glob
from PIL import Image
SRC = '/mnt/Samsung980Pro/ArchLinux/DESENVOLVIMENTO/Projetos/endless-dead-assets/tex'
DST = os.path.join(os.path.dirname(__file__), '..', 'assets', 'tex')
os.makedirs(DST, exist_ok=True)
for d in sorted(glob.glob(SRC + '/*/')):
    n = os.path.basename(d.rstrip('/'))
    for kind, suf in (('Color', 'c'), ('NormalGL', 'n')):
        f = glob.glob(d + f'*_{kind}.jpg')
        if not f: continue
        im = Image.open(f[0]).convert('RGB').resize((512, 512), Image.LANCZOS)
        im.save(f'{DST}/{n}_{suf}.jpg', quality=88)
print('ok', len(os.listdir(DST)))
