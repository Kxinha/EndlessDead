# Endless Dead, by Kxinha and AltS2
"""Second half of modelos/pessoas.py, which runs it: blender -b --factory-startup -P modelos/reduzir.py -- NAME

Turns the body, the clothes, the shoes and the hair into ONE closed skin, light enough for the game, and paints on it what
is seen from outside. There is no layer under another one, so nothing can come out through the clothes when the person moves.
"""
import bpy, openvdb, os, sys
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

NAME = sys.argv[sys.argv.index('--') + 1]
OUT = os.path.dirname(os.path.abspath(__file__)) + '/../build/pessoas/'
SIZE, FINE = 512, 2  # Side of the texture, and samples per pixel along each side.
TRIANGLES, VOXEL = 2500, .003
GAP = .012  # Narrower than twice this between two pieces is not a hole.
THIN = .005  # What is thinner than twice this and sticks out is cut.
S = .1  # Decimetres to metres.
PELVIS, SPINE, HEAD, HANDS, ARMS, FEET = 0, 1, 2, (13, 14), (6, 7, 11, 12), (5, 10, 15, 16)

Z = np.load(OUT + NAME + '.npz')
parts = [str(q) for q in Z['parts']]
joint = {str(k): v * S for k, v in zip(Z['jn'], Z['jv'])}
data = {p: dict(v=Z[p + '_v'] * S, f=Z[p + '_f'], uv=Z[p + '_uv'], w=Z[p + '_w']) for p in parts}
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.render.threads_mode, scene.render.threads = 'FIXED', 4


def picture(path):
    i = bpy.data.images.load(path, check_existing=True)
    a = np.empty(i.size[0] * i.size[1] * 4, np.float32)
    i.pixels.foreach_get(a)
    return a.reshape(i.size[1], i.size[0], 4)


def tree(v, f):
    return BVHTree.FromPolygons([Vector(x) for x in v], [tuple(int(i) for i in t) for t in f])


def normals(v, f):
    c = np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]])
    n = np.zeros_like(v)
    for i in range(3):
        np.add.at(n, f[:, i], c)
    return n / (np.linalg.norm(n, axis=1)[:, None] + 1e-12)


def welded(v, f):
    """The same surface with one vertex for each place."""
    _, first, same = np.unique(np.round(v, 5), axis=0, return_index=True, return_inverse=True)
    f = same.reshape(-1)[f]
    return v[first], f[(f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2])], first


def thing(name, v, f):
    me = bpy.data.meshes.new(name)
    me.from_pydata(v.tolist(), [], f.tolist())
    o = bpy.data.objects.new(name, me)
    scene.collection.objects.link(o)
    return o


def alone(o):
    bpy.ops.object.select_all(action='DESELECT')
    o.select_set(True)
    bpy.context.view_layer.objects.active = o


def change(o, kind, **options):
    alone(o)
    m = o.modifiers.new('m', kind)
    for k, x in options.items():
        setattr(m, k, x)
    bpy.ops.object.modifier_apply(modifier='m')


def arrays(o):
    me = o.data
    me.calc_loop_triangles()
    v = np.empty(len(me.vertices) * 3, np.float32)
    f = np.empty(len(me.loop_triangles) * 3, np.int32)
    me.vertices.foreach_get('co', v)
    me.loop_triangles.foreach_get('vertices', f)
    return v.reshape(-1, 3).astype(float), f.reshape(-1, 3)


def largest(v, f):
    """Only the outer skin: what closed inside it goes away."""
    label = np.arange(len(v))
    while True:
        low = label[f].min(1)
        new = label.copy()
        for i in range(3):
            np.minimum.at(new, f[:, i], low)
        new = new[new]
        if (new == label).all():
            break
        label = new
    best = np.bincount(label[f[:, 0]]).argmax()
    f = f[label[f[:, 0]] == best]
    used = np.unique(f)
    at = np.full(len(v), -1)
    at[used] = np.arange(len(used))
    return v[used], at[f]


def volume(v, f, band):
    return openvdb.FloatGrid.createLevelSetFromPolygons(
        v.astype(np.float32), triangles=f.astype(np.uint32), transform=openvdb.createLinearTransform(VOXEL), halfWidth=band)


def surface(grid, level=0.):
    v, t, q = grid.convertToPolygons(level, 0)
    f = np.concatenate([t.reshape(-1, 3), q[:, [0, 1, 2]], q[:, [0, 2, 3]]]).astype(np.int64)
    v = v.astype(float)
    if (v[f[:, 0]] * np.cross(v[f[:, 1]], v[f[:, 2]])).sum() < 0:
        f = f[:, ::-1]
    return largest(v, f)


def melted(v, f):
    """One closed skin around everything. The gaps under a hem, in a cuff or behind a lapel are filled, or they would be
    tunnels with cloth inside. Buttons and loops, too small for so few triangles, go away. The face and the space between the legs stay as they are."""
    band = GAP / VOXEL + 3
    grid = volume(v, f, band)
    filled = volume(*surface(grid, GAP), band)
    lo = np.floor(v.min(0) / VOXEL).astype(int) - 12
    size = np.ceil(v.max(0) / VOXEL).astype(int) + 12 - lo
    a, b = np.empty(size, np.float32), np.empty(size, np.float32)
    grid.copyToArray(a, ijk=tuple(int(x) for x in lo))
    filled.copyToArray(b, ijk=tuple(int(x) for x in lo))
    x, y, z = ((np.arange(n) + o) * VOXEL for n, o in zip(size, lo))
    face = np.clip((y[:, None] - joint['neck'][1] - .01) / .03, 0, 1) * np.clip((z[None] - joint['head'][2] + .02) / .03, 0, 1)
    legs = np.clip((.05 - abs(x[:, None])) / .02, 0, 1) * np.clip((joint['pelvis'][1] - .07 - y[None]) / .03, 0, 1)
    b += GAP + .04 * np.maximum(face[None], legs[..., None]).astype(np.float32)

    def dense(d):
        new = openvdb.FloatGrid(float(band * VOXEL))
        new.transform = openvdb.createLinearTransform(VOXEL)
        new.copyFromArray(d, ijk=tuple(int(x) for x in lo))
        return new

    d = np.minimum(a, b)
    volume(*surface(dense(d), -THIN), band).copyToArray(a, ijk=tuple(int(x) for x in lo))
    a -= THIN + .04 * np.clip((y[None, :, None] - joint['neck'][1] + .02) / .03, 0, 1).astype(np.float32)
    return surface(dense(np.maximum(d, a)))


def smooth(x, f, times, amount=.5):
    a = np.concatenate([f[:, 0], f[:, 1], f[:, 2]])
    b = np.concatenate([f[:, 1], f[:, 2], f[:, 0]])
    n = np.bincount(a, minlength=len(x))[:, None]
    for _ in range(times):
        x = x * (1 - amount) + amount * np.stack([np.bincount(a, x[b, k], len(x)) for k in range(x.shape[1])], 1) / n
    return x


def inside(v, t, p):
    """Weights of the corners of each triangle t at the points p."""
    a, b, c = v[t[:, 0]], v[t[:, 1]], v[t[:, 2]]
    u, w, q = b - a, c - a, p - a
    uu, uw, ww, qu, qw = ((x * y).sum(1) for x, y in ((u, u), (u, w), (w, w), (q, u), (q, w)))
    d = uu * ww - uw * uw + 1e-18
    s, r = (ww * qu - uw * qw) / d, (uu * qw - uw * qu) / d
    l = np.clip(np.stack([1 - s - r, s, r], 1), 0, 1) + 1e-9  # A triangle without area has any weights.
    return l / l.sum(1)[:, None]


def nearest(t, p):
    hit = [t.find_nearest(Vector(x)) for x in p]
    return np.array([h[2] for h in hit]), np.array([h[0] for h in hit])


# Eyebrows become paint on the skin.
body = data['body']
bodytree = tree(body['v'], body['f'])
skin = picture(OUT + NAME + '_body.png').copy()
brow, alpha, ink = data['brow'], picture(OUT + NAME + '_browalpha.png')[..., 0], picture(OUT + NAME + '_brow.png')[0, 0, :3]
H, W = skin.shape[:2]
mark = np.zeros((H, W))
for t, uv in zip(brow['f'], brow['uv']):
    P = brow['v'][t]
    m = max(3, int(np.linalg.norm(P - P.mean(0), axis=1).max() / .00022))
    for i in range(m + 1):
        for j in range(m + 1 - i):
            l = np.array([i, j, m - i - j]) / m
            u = l @ uv
            a = alpha[int(np.clip(u[1], 0, .999) * alpha.shape[0]), int(np.clip(u[0], 0, .999) * alpha.shape[1])]
            if a < .05:
                continue
            c, _, k, _ = bodytree.find_nearest(Vector(l @ P))
            z = inside(body['v'], body['f'][k:k + 1], np.array(c)[None])[0] @ body['uv'][k]
            x, y = int(z[0] * W), int(z[1] * H)
            w = mark[max(y - 1, 0):y + 1, max(x - 1, 0):x + 1]
            np.maximum(w, a, out=w)
skin[..., :3] = skin[..., :3] * (1 - .85 * mark[..., None]) + ink * .85 * mark[..., None]
whole = body['f']
body['f'] = whole[~Z['covered'][whole].all(1)]
body['uv'] = body['uv'][~Z['covered'][whole].all(1)]
image = {p: skin if p == 'body' else picture(OUT + f'{NAME}_{p}.png') for p in parts if p != 'brow'}

# 1. Everything becomes solid and melts into one volume. The skin that the clothes cover sinks first.
solid = []
v, f, first = welded(body['v'], whole)
hidden = Z['covered'][first]
v = v - normals(v, f) * (hidden * .012)[:, None]
solid.append(thing('body', v, f))
for p, thick in (('clothes', .022), ('shoes', .008), ('hat', .01)):
    if p in data:
        v, f, _ = welded(data[p]['v'], data[p]['f'])
        o = thing(p, v, f)
        change(o, 'SOLIDIFY', thickness=thick, offset=-1, use_even_offset=False)
        solid.append(o)
v, f, _ = welded(data['eyes']['v'], data['eyes']['f'])
solid.append(thing('eyes', v, f))
wig = None
if 'hair' in data:  # Loose strands first become a cap.
    v, f, _ = welded(data['hair']['v'], data['hair']['f'])
    o = thing('hair', v, f)
    change(o, 'SOLIDIFY', thickness=.008, offset=0)
    change(o, 'REMESH', mode='VOXEL', voxel_size=.005)
    change(o, 'SMOOTH', factor=.5, iterations=4)
    wig = arrays(o)
    solid.append(o)
bpy.ops.object.select_all(action='DESELECT')
for o in solid:
    o.select_set(True)
bpy.context.view_layer.objects.active = solid[0]
bpy.ops.object.join()
V, F = melted(*arrays(solid[0]))
bpy.data.objects.remove(solid[0])  # It would cast shadows on the light skin.
V = smooth(V, F, 3)
print('skin', len(V), 'tunnels', 1 - (len(V) - len(F) * 1.5 + len(F)) / 2, flush=True)

# 2. What each place follows: the bones of the nearest piece, without steps between pieces.
owner, sv, sf, sw, suv, o = [], [], [], [], [], 0
for k, p in enumerate(image):
    d = data[p]
    owner.append(np.full(len(d['f']), k)); sv.append(d['v']); sf.append(d['f'] + o); sw.append(d['w']); suv.append(d['uv'])
    o += len(d['v'])
owner, sv, sf, sw, suv = (np.concatenate(x) for x in (owner, sv, sf, sw, suv))
names = list(image)
near, at = nearest(tree(sv, sf), V)
B = (sw[sf[near]] * inside(sv, sf[near], at)[..., None]).sum(1)
if wig:
    inhair = owner[near] == names.index('hair')
    t = np.clip((V[:, 1] - joint['neck'][1] - .005) / .06, 0, 1)
    B[inhair] = 0
    B[inhair, HEAD], B[inhair, SPINE] = t[inhair], 1 - t[inhair]
B = smooth(B / B.sum(1)[:, None], F, 50)

# 3. Fewer triangles. The face and the hands are blown up while it is done, so they keep more of them.
grown = V + (B[:, HEAD] * 1.1)[:, None] * (V - joint['neck'])
for k, s in zip(HANDS, 'RL'):
    grown += (B[:, k] * 1.0)[:, None] * (V - joint['hand.' + s])
low = thing('low', grown, F)
change(low, 'DECIMATE', ratio=TRIANGLES / len(F))
p, f = arrays(low)
near, at = nearest(tree(grown, F), p)
l = inside(grown, F[near], at)[..., None]
P, PB = (V[F[near]] * l).sum(1), (B[F[near]] * l).sum(1)
low.data.vertices.foreach_set('co', P.astype(np.float32).ravel())
low.data.update()
low.data.polygons.foreach_set('use_smooth', np.ones(len(low.data.polygons), bool))
P, f = arrays(low)

# 4. The sheet: a front and a back for each part of the body.
fn = np.cross(P[f[:, 1]] - P[f[:, 0]], P[f[:, 2]] - P[f[:, 0]])
fn /= np.linalg.norm(fn, axis=1)[:, None] + 1e-12
group = np.zeros(17, int)
for g, bones in enumerate(((0, 1), (2,), (6,  7), (11, 12), (13,), (14,), (3, 4), (8, 9), (5, 15), (10, 16))):
    group[list(bones)] = g
sums = np.stack([PB[:, group == g].sum(1) for g in range(10)], 1)
part = sums[f].sum(1).argmax(1)
side = np.where(np.isin(part, (8, 9)), fn[:, 1] < -.3, fn[:, 2] < 0)
chart = part * 2 + side
edges = {}
for i, t in enumerate(f):
    for a, b in ((0, 1), (1, 2), (2, 0)):
        edges.setdefault((min(t[a], t[b]), max(t[a], t[b])), []).append(i)
beside = [[] for _ in f]
for q in edges.values():
    if len(q) == 2:
        beside[q[0]].append(q[1]); beside[q[1]].append(q[0])
for _ in range(12):  # Straight borders, no lonely triangles.
    for i, q in enumerate(beside):
        if len(q) == 3:
            c = [chart[j] for j in q]
            m = max(set(c), key=c.count)
            if c.count(m) >= 2:
                chart[i] = m
while True:  # A chart is one piece: the small ones join the neighbour with the longest border.
    piece, size = np.full(len(f), -1), []
    for i in range(len(f)):
        if piece[i] < 0:
            piece[i], stack, n = len(size), [i], 0
            while stack:
                j = stack.pop()
                n += 1
                for q in beside[j]:
                    if piece[q] < 0 and chart[q] == chart[j]:
                        piece[q] = piece[i]
                        stack.append(q)
            size.append(n)
    kind = np.zeros(len(size), int)
    kind[piece] = chart
    extra = [k for k in range(len(size)) if size[k] < max(size[q] for q in range(len(size)) if kind[q] == kind[k])]
    if not extra:
        break
    k = min(extra, key=lambda q: size[q])
    around = [int(chart[q]) for i in np.flatnonzero(piece == k) for q in beside[i] if piece[q] != k]
    if not around:
        break
    chart[piece == k] = max(set(around), key=around.count)
me = low.data
seam = np.array([len(q) != 2 or chart[q[0]] != chart[q[1]] for q in (edges[tuple(sorted(e.vertices))] for e in me.edges)])
me.edges.foreach_set('use_seam', seam)
me.uv_layers.new(name='UV')
alone(low)
loops = np.empty(len(f) * 3, np.int32)
me.loop_triangles.foreach_get('loops', loops)
uv = np.empty(len(me.loops) * 2, np.float32)
flat = np.zeros((len(f), 3, 2))
for k in np.unique(chart):  # Each chart alone, with the first way of opening it that does not fold.
    mine, best = chart == k, 2
    for way in ('MINIMUM_STRETCH', 'ANGLE_BASED', 'CONFORMAL'):
        me.polygons.foreach_set('select', mine)
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.uv.unwrap(method=way, margin=0)
        bpy.ops.object.mode_set(mode='OBJECT')
        me.uv_layers[0].data.foreach_get('uv', uv)
        q = uv.reshape(-1, 2)[loops].reshape(-1, 3, 2)[mine].astype(float)
        size = (q[:, 1, 0] - q[:, 0, 0]) * (q[:, 2, 1] - q[:, 0, 1]) - (q[:, 1, 1] - q[:, 0, 1]) * (q[:, 2, 0] - q[:, 0, 0])
        real = np.linalg.norm(np.cross(P[f[mine, 1]] - P[f[mine, 0]], P[f[mine, 2]] - P[f[mine, 0]]), axis=1)
        if not np.isfinite(size).all() or abs(size.sum()) < 1e-9:
            continue
        ratio = size * np.sign(size.sum()) / abs(size).sum() / (real / real.sum() + 1e-12)
        bad = real[(ratio < .15) | (ratio > 8)].sum() / real.sum()  # Folded, crushed or blown up.
        if bad < best:
            best, flat[mine] = bad, q / np.sqrt(abs(size).sum() / real.sum())
        if bad < .04:
            break
    print('chart', k, mine.sum(), 'bad %.3f' % best, way)
uv = uv.reshape(-1, 2)
uv[loops] = flat.reshape(-1, 2)
scale = np.ones(len(me.loops))
scale[loops] = np.repeat(np.select([chart == 2, chart == 3], [2.5, 1.3], 1), 3)
me.uv_layers[0].data.foreach_set('uv', (uv * scale[:, None]).astype(np.float32).ravel())
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.uv.select_all(action='SELECT')
bpy.ops.uv.pack_islands(margin=.006, rotate=True)
bpy.ops.object.mode_set(mode='OBJECT')
uv = np.empty(len(me.loops) * 2, np.float32)
me.uv_layers[0].data.foreach_get('uv', uv)
uv = uv.reshape(-1, 2)
UV = uv[loops].reshape(-1, 3, 2)

# 5. The paint: what a look from outside finds at each point.
N = normals(P, f)
G = SIZE * FINE
hitface, hitbar = np.full((G, G), -1), np.zeros((G, G, 3))
for i, t in enumerate(UV * G):
    x0, y0 = np.maximum(np.floor(t.min(0)).astype(int) - 1, 0)
    x1, y1 = np.minimum(np.ceil(t.max(0)).astype(int) + 1, G)
    X, Y = np.meshgrid(np.arange(x0, x1) + .5, np.arange(y0, y1) + .5)
    a, b, c = t
    d = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1])
    if abs(d) < 1e-9:
        continue
    l0 = ((b[1] - c[1]) * (X - c[0]) + (c[0] - b[0]) * (Y - c[1])) / d
    l1 = ((c[1] - a[1]) * (X - c[0]) + (a[0] - c[0]) * (Y - c[1])) / d
    l = np.stack([l0, l1, 1 - l0 - l1], -1)
    m = l.min(-1) >= -1e-4
    hitface[y0:y1, x0:x1][m] = i
    hitbar[y0:y1, x0:x1][m] = l[m]
ys, xs = np.nonzero(hitface >= 0)
t, l = f[hitface[ys, xs]], hitbar[ys, xs][..., None]
point, look = (P[t] * l).sum(1), (N[t] * l).sum(1)
look /= np.linalg.norm(look, axis=1)[:, None]
trees = {n: tree(data[n]['v'], data[n]['f']) for n in names}
wigtree = tree(*wig) if wig else None
near, at = nearest(tree(V, F), point)  # From the light skin back to the exact one.
l = inside(V, F[near], at)[..., None]
point, look = (V[F[near]] * l).sum(1), (normals(V, F)[F[near]] * l).sum(1)
look /= np.linalg.norm(look, axis=1)[:, None]
OUTSIDE = .012
waist = abs(joint['arm.L'][0]) + .06
face, place, which = np.zeros(len(point), int), np.zeros((len(point), 3)), np.full(len(point), -1)
for i, (p, n) in enumerate(zip(point, look)):
    p, n = Vector(p), Vector(n)
    best = None
    for k, name in enumerate(names):
        start, gone = p + n * OUTSIDE, 0
        for _ in range(4):  # The layer that is closest to the surface, not the first one on the way.
            c = (wigtree if name == 'hair' else trees[name]).ray_cast(start, -n, .03 - gone)
            if c[0] is None:
                break
            gone += c[3]
            far = abs(gone - OUTSIDE)
            if name == 'body' and p.y < joint['neck'][1] + .01:
                far += .008  # Skin just above the cloth is only the cloth fitting badly.
            if name == 'body' and abs(p.x) < waist and joint['pelvis'][1] - .03 < p.y < joint['pelvis'][1] + .17:
                far += .03  # No skin between the shirt and the trousers.
            if name == 'clothes' and p.y > joint['neck'][1] + .06:
                far += .03
            if name == 'hair':
                far -= .003
            if name == 'shoes' and p.y > joint['foot.L'][1] + .02:
                far += .006
            if best is None or far < best[0]:
                best = (far, k, c[2], c[0])
            gone += .0004
            start = p + n * (OUTSIDE - gone)
    if best and names[best[1]] == 'hair':
        c = trees['hair'].find_nearest(best[3])
        best = (0, best[1], c[2], c[0])
    if best is None:
        for k, name in enumerate(names):
            c = trees[name].find_nearest(p, .06)
            if c[0] is not None and (best is None or c[3] < best[0]):
                best = (c[3], k, c[2], c[0])
    if best:
        which[i], face[i], place[i] = best[1], best[2], best[3]
paint, done = np.zeros((G, G, 3)), np.zeros((G, G), bool)
for k, name in enumerate(names):
    m = which == k
    if not m.any():
        continue
    d, a = data[name], image[name]
    u = (d['uv'][face[m]] * inside(d['v'], d['f'][face[m]], place[m])[..., None]).sum(1) % 1
    x, y = u[:, 0] * a.shape[1] - .5, u[:, 1] * a.shape[0] - .5
    x0, y0 = np.floor(x).astype(int), np.floor(y).astype(int)
    fx, fy = (x - x0)[:, None], (y - y0)[:, None]
    g = lambda i, j: a[j % a.shape[0], i % a.shape[1], :3]
    paint[ys[m], xs[m]] = (g(x0, y0) * (1 - fx) + g(x0 + 1, y0) * fx) * (1 - fy) + (g(x0, y0 + 1) * (1 - fx) + g(x0 + 1, y0 + 1) * fx) * fy
    done[ys[m], xs[m]] = True
if os.path.exists(OUT + NAME + '_marks.json'):  # Blood, wounds and dirt, thrown from the front or from the back.
    import json
    worn = np.isin(which, [names.index(q) for q in ('clothes', 'shoes', 'hat') if q in names])
    grunge = [picture(os.environ['ZUMBI'] + f'/leak/Leaking{q}/Leaking{q}_1K-PNG_Opacity.png')[..., 0] for q in ('003', '001')]
    def over(g, sx, sy, shift):  # Around the body, repeated in a mirror so that there is no border.
        u = np.arctan2(point[:, 0], point[:, 2]) * .5 * sx + point[:, 0] * .8 + shift
        v = point[:, 1] * sy + shift
        u, v = abs((u % 2) - 1), abs((v % 2) - 1)
        return g[(v * (g.shape[0] - 1)).astype(int), (u * (g.shape[1] - 1)).astype(int)]
    seed = sum(map(ord, NAME)) * .37
    dirt = .55 * over(grunge[0], .5, .75, seed) + .45 * over(grunge[1], 1.1, 1.5, seed * 1.7)
    feet = np.clip(1 - point[:, 1] / .75, 0, 1)
    old = paint[ys, xs]
    grey = old.mean(1, keepdims=True)
    cloth = (grey + (old - grey) * .58) * .74 * np.array([1, .96, .86])
    k = np.clip(.12 + .75 * dirt + .45 * feet * (.4 + dirt), 0, .82)[:, None]
    cloth = cloth * (1 - k) + (cloth * .45 + np.array([.10, .078, .05]) * .55) * k
    paint[ys, xs] = np.where(worn[:, None], cloth, old)
    if 'hair' in names:
        h = which == names.index('hair')
        paint[ys[h], xs[h]] *= (.55 + .4 * (1 - dirt[h]))[:, None]
    for i, (cx, cy, w, h, to, cloth) in enumerate(json.load(open(OUT + NAME + '_marks.json'))):
        a = picture(OUT + f'{NAME}_mark{i}.png')
        u, v = (point[:, 0] - cx) / w + .5, (point[:, 1] - cy) / h + .5
        m = (u > 0) & (u < .999) & (v > 0) & (v < .999) & (look[:, 2] * to > .05) & done[ys, xs]
        if h > .45 or not cloth:
            m &= abs(point[:, 0]) < waist + .04  # Not on the arms.
        c = a[(v[m] * a.shape[0]).astype(int), (u[m] * a.shape[1]).astype(int)]
        k = c[:, 3:] * np.clip(look[m, 2] * to * 2.5, 0, 1)[:, None] * (.9 if cloth else 1)
        paint[ys[m], xs[m]] = paint[ys[m], xs[m]] * (1 - k) + c[:, :3] * k
cell = lambda a: a.reshape(SIZE, FINE, SIZE, FINE, -1).sum((1, 3))
n = cell(done.astype(float))
col = cell(paint * done[..., None]) / np.maximum(n, 1)
bad = n[..., 0] == 0
for _ in range(24):  # The empty space takes the colour of its neighbours.
    a, w = np.zeros_like(col), np.zeros(bad.shape)
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            g = np.roll(~bad, (dy, dx), (0, 1))
            a += np.roll(col, (dy, dx), (0, 1)) * g[..., None]
            w += g
    z = bad & (w > 0)
    col[z] = a[z] / w[z][:, None]
    bad &= ~z

# Soft contact shadows.
sheet = bpy.data.images.new('sheet', SIZE, SIZE)
m = bpy.data.materials.new('low')
m.use_nodes = True
node = m.node_tree.nodes.new('ShaderNodeTexImage')
node.image = sheet
m.node_tree.nodes.active = node
me.materials.clear()
me.materials.append(m)
alone(low)
scene.cycles.samples = 32
scene.world = bpy.data.worlds.new('w')
scene.world.light_settings.distance = .12
bpy.ops.object.bake(type='AO', use_clear=True, margin=6)
ao = np.empty(SIZE * SIZE * 4, np.float32)
sheet.pixels.foreach_get(ao)
np.save(OUT + NAME + '_tex.npy', col * (.55 + .45 * ao.reshape(SIZE, SIZE, 4)[..., :1]))

new, I = {}, []
for tri, corner in zip(f, UV):
    for i, u in zip(tri, corner):
        I.append(new.setdefault((int(i), round(float(u[0]), 5), round(float(u[1]), 5)), len(new)))
ks = list(new)
i = [k[0] for k in ks]
np.savez(OUT + NAME + '_low.npz', P=P[i], N=N[i], W=PB[i], UV=np.array([[k[1], 1 - k[2]] for k in ks]), I=np.array(I))
print('DONE', NAME, len(ks), 'vertices', len(I) // 3, 'triangles')
