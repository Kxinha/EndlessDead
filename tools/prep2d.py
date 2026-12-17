# Builds the 2D sprite set from Kenney "Top-down Shooter" (CC0): characters, furniture made of
# several tiles, props and weapons -> assets/tds/
import os, shutil
from PIL import Image
SRC = '/mnt/Samsung980Pro/ArchLinux/DESENVOLVIMENTO/Projetos/endless-dead-assets/x/tds/PNG'
OUT = os.path.join(os.path.dirname(__file__), '..', 'assets', 'tds')
T = SRC + '/Tiles/tile_%d.png'
os.makedirs(OUT + '/chars', exist_ok=True)
os.makedirs(OUT + '/obj', exist_ok=True)
CH = {'Man Blue': 'manBlue', 'Man Brown': 'manBrown', 'Man Old': 'manOld', 'Woman Green': 'womanGreen',
      'Hitman 1': 'hitman1', 'Soldier 1': 'soldier1', 'Survivor 1': 'survivor1', 'Zombie 1': 'zoimbie1', 'Robot 1': 'robot1'}
for d, p in CH.items():
    for pose in ('stand', 'hold', 'gun', 'machine', 'silencer', 'reload'):
        f = f'{SRC}/{d}/{p}_{pose}.png'
        if os.path.exists(f):
            shutil.copy(f, f'{OUT}/chars/{p.replace("zoimbie", "zombie")}_{pose}.png')
for w in ('weapon_gun', 'weapon_machine', 'weapon_silencer'):
    shutil.copy(f'{SRC}/{w}.png', f'{OUT}/obj/{w}.png')
# name -> rows of tile ids (0 = empty)
OBJ = {
    'sofa_green': [[447, 448, 449]], 'sofa_orange': [[474, 475, 476]], 'sofa_dark': [[501, 502, 503]],
    'chair_green': [[450]], 'chair_blue': [[451]], 'chair_orange': [[477]], 'chair_orange2': [[478]],
    'chair_wood': [[528]], 'chair_wood2': [[529]], 'chair_dark': [[504]],
    'table': [[453, 454]], 'table_small': [[456]], 'table_round': [[506]], 'table_long': [[507, 508, 509]],
    'stool': [[479]], 'bed': [[430, 431]], 'bed_small': [[538]], 'tv': [[480, 481]],
    'counter': [[321, 322]], 'sink': [[323]], 'stove': [[324]], 'kitchen': [[296, 297]],
    'pool_green': [[373, 374, 375]], 'crate': [[129]], 'crate_small': [[130]], 'crate_big': [[156]],
    'barrel_rack': [[187]], 'tree': [[183]], 'tree2': [[184]], 'bush': [[209]], 'bush_orange': [[185]],
    'rock': [[237]], 'rock2': [[238]], 'plant': [[134]], 'rug': [[511]], 'trash': [[536]], 'bowl': [[534]],
    'knife': [[241]], 'plank': [[265]], 'debris': [[293]], 'aquarium': [[160]],
}
for name, rows in OBJ.items():
    h = len(rows); w = max(len(r) for r in rows)
    im = Image.new('RGBA', (w * 64, h * 64))
    for y, r in enumerate(rows):
        for x, t in enumerate(r):
            if t:
                im.paste(Image.open(T % t).convert('RGBA'), (x * 64, y * 64))
    bb = im.getbbox()
    im.crop(bb).save(f'{OUT}/obj/{name}.png')
print('ok', len(OBJ))
