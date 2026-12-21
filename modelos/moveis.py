"""Bake the furniture atlas from the repository root with Blender 4.3 in background mode.
Coordinates are in centimetres, x right, y towards camera, h above floor.
Only the finished atlas and its plain text index ship with the game.
"""

import math
import random
import re
from pathlib import Path
import bpy
import bmesh
from mathutils import Vector, Euler, Matrix

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 16
scene.cycles.max_bounces = 3
scene.cycles.use_denoising = True
scene.render.film_transparent = True
scene.view_settings.view_transform = "Standard"
scene.render.image_settings.color_mode = "RGBA"
scene.world = bpy.data.worlds.new("Sky")
scene.world.color = (0.62, 0.66, 0.73)
scene.render.resolution_percentage = 100
root = Path("assets")
source = Path("src/build.h").read_text()
tilt = float(re.search(r"groundTilt = ([.0-9]+)", source)[1])
back = math.sqrt(1 - tilt**2)
catalog = {
    name: (int(w), int(d), int(h))
    for name, w, d, h in re.findall(r'\{"(\w+)", (\d+), (\d+), riseCm\((\d+)\)', source)
}
ceiling, door = map(int, re.search(r"ceilingCm = (\d+), doorCm = (\d+)", source).groups())
catalog.update(porta=(80, 18, door), janela=(180, 18, ceiling), subir=(135, 355, ceiling))
materials = {}
wood, light, dark, black = "905534", "be8753", "553327", "231d20"
iron, silver, gold, porcelain, paper = "384246", "a6b2b2", "d1994c", "f6f1e4", "e2cfac"
teal, sage, red, amber, ink, moss = "245657", "689381", "a13b28", "dd8b31", "2f465f", "47663b"
colors = [red, paper, ink, amber, teal, moss, "83434a", "76868b"]
rng = random.Random(22)


def material(c):
    if c in materials:
        return materials[c]
    m = bpy.data.materials.new(c)
    m.use_nodes = True
    tree = m.node_tree
    bs = tree.nodes.get("Principled BSDF")
    rgb = [pow(v / 255, 2.2) for v in bytes.fromhex(c)]
    bs.inputs["Base Color"].default_value = (*rgb, 1)
    bs.inputs["Roughness"].default_value = 0.64
    if c in [silver, gold, iron]:
        bs.inputs["Metallic"].default_value = 0.57
        bs.inputs["Roughness"].default_value = 0.32
    if c in [wood, light, dark]:
        tex = tree.nodes.new("ShaderNodeTexNoise")
        tex.inputs["Scale"].default_value = 4
        coords = tree.nodes.new("ShaderNodeTexCoord")
        scale = tree.nodes.new("ShaderNodeVectorMath")
        scale.operation = "MULTIPLY"
        scale.inputs[1].default_value = (1, 6, 9)
        tree.links.new(coords.outputs["Generated"], scale.inputs[0])
        tree.links.new(scale.outputs[0], tex.inputs[0])
        mix = tree.nodes.new("ShaderNodeMixRGB")
        mix.inputs[1].default_value = (*[v * 0.40 for v in rgb], 1)
        mix.inputs[2].default_value = (*[v * 1.58 for v in rgb], 1)
        tree.links.new(tex.outputs[0], mix.inputs[0])
        tree.links.new(mix.outputs[0], bs.inputs["Base Color"])
    materials[c] = m
    return m


def part(c, x, y, h, w, d, t, bevel=0, rot=(0, 0, 0), shape="box", tip=1):
    bm = bmesh.new()
    if shape == "box":
        bmesh.ops.create_cube(bm, size=1)
    elif shape == "oval":
        bmesh.ops.create_uvsphere(bm, u_segments=16, v_segments=10, radius=0.5)
    else:
        bmesh.ops.create_cone(bm, cap_ends=True, segments=24, radius1=0.5, radius2=tip * 0.5, depth=1)
    bmesh.ops.scale(bm, vec=(w, d, t), verts=bm.verts[:])
    if bevel:
        bmesh.ops.bevel(
            bm, geom=bm.edges[:], offset=min(bevel, min(w, d, t) * 0.48), segments=3, affect="EDGES"
        )
    for f in bm.faces:
        f.smooth = shape == "oval" or (shape == "round" and abs(f.normal.z) < 0.01)
    mesh = bpy.data.meshes.new(c)
    bm.to_mesh(mesh)
    bm.free()
    mesh.materials.append(material(c))
    ob = bpy.data.objects.new(c, mesh)
    scene.collection.objects.link(ob)
    ob.location = (x - W / 2, D / 2 - y, h + t / 2)
    ob.rotation_euler = Euler(tuple(math.radians(v) for v in rot))
    group.append(ob)
    return ob


def box(c, x, y, h, w, d, t, b=1, a=0):
    return part(c, x, y, h, w, d, t, b, (0, 0, a))


def cyl(c, x, y, h, w, t, tip=1):
    return part(c, x, y, h, w, w, t, shape="round", tip=tip)


def oval(c, x, y, h, w, d, t, rot=(0, 0, 0)):
    return part(c, x, y, h, w, d, t, rot=rot, shape="oval")


def rod(c, p, q, w):
    v = Vector((q[0] - p[0], p[1] - q[1], q[2] - p[2]))
    x, y, h = (Vector(p) + Vector(q)) * 0.5
    ob = cyl(c, x, y, h - v.length / 2, w, v.length)
    ob.rotation_euler = v.to_track_quat("Z", "Y").to_euler()


def plant(x, y, h, s, flower=False):
    cyl("b45934", x, y, h, 18 * s, 21 * s, 1.38)
    cyl(dark, x, y, h + 21 * s, 23 * s, 1 * s)
    for i in range(17):
        a = i * 2.4
        l = rng.uniform(9, 19) * s
        z = h + s * rng.uniform(28, 65)
        u, v = x + l * math.cos(a), y + l * math.sin(a)
        rod(moss, (x, y, h + 20 * s), (u, v, z), 0.8 * s)
        oval(
            ["406735", "71944d", "254935"][i % 3],
            u,
            v,
            z - 8 * s,
            10 * s,
            4 * s,
            22 * s,
            (0, 44, -math.degrees(a)),
        )
        if flower and i % 2:
            for j in range(5):
                oval(
                    [amber, "e7dfbd", "cc5c48"][i % 3],
                    u + 3 * s * math.sin(j * 1.26),
                    v + 3 * s * math.cos(j * 1.26),
                    z + 7 * s,
                    6 * s,
                    6 * s,
                    6 * s,
                )


def legs(w, d, h, c=dark):
    for x in [7, w - 7]:
        for y in [7, d - 7]:
            box(c, x, y, 0, 6, 6, h)


def cupboard(x, y, h, w, d, t, c, n=2, rows=1):
    box(dark, x, y, h, w, d - 5, t)
    for i in range(n):
        for j in range(rows):
            a = x - w / 2 + (i + 0.5) * w / n
            z = h + j * t / rows
            box(c, a, y + d / 2 - 2, z + 1, w / n - 1.5, 4, t / rows - 2, 1)
            box(gold, a, y + d / 2 + 1, z + t / rows * 0.71, 12, 2.6, 2)
    box(light, x, y, h + t, w + 1, d, 3)


def lamp(x, y, h, top, w):
    cyl(iron, x, y, h, w * 0.66, 4)
    cyl(gold, x, y, h + 4, 3, top - h - 18)
    cyl("efc887", x, y, top - 29, w, 28, 0.67)
    cyl(gold, x, y, top - 1, w * 0.67, 1)


def books(x, y, z, count):
    for i in range(count):
        h = rng.uniform(20, 30)
        c = rng.choice(colors)
        box(c, x + i * 5, y, z, 4.7, 18, h, 0.4)
        for k in [4, h - 4]:
            box(gold, x + i * 5, y + 9, z + k, 4, 0.6, 0.8, 0.1)


def bottle(x, y, h, c):
    cyl(c, x, y, h, 8, 19)
    cyl(c, x, y, h + 19, 8, 5, 0.39)
    cyl(gold, x, y, h + 24, 3, 4)
    cyl(paper, x, y, h + 6, 8.3, 9)


def frame(x, y, h, w, t):
    box(dark, x, y, h, w, 3, t)
    box(paper, x, y + 2, h + 2, w - 4, 1, t - 4)
    box("7891a2", x, y + 3, h + 4, w - 8, 0.5, t - 8)
    oval("f1bd75", x + w * 0.17, y + 3.5, h + t * 0.58, w * 0.18, 1, w * 0.18)
    oval(teal, x, y + 4, h + 4, w - 8, 1, t * 0.41)


def living(k):
    if k in ("sofa", "poltrona"):
        n = 3 if k == "sofa" else 1
        c, c2 = (teal, "397477") if n == 3 else ("ac582c", "c4783c")
        legs(W, D, 17)
        box(c, W / 2, D / 2, 10, W - 5, D - 4, 25, 7)
        for x in (9, W - 9):
            box(c, x, D / 2, 18, 17, D - 2, 49, 7)
        for i in range(n):
            w = (W - 33) / n
            x = 16.5 + w * (i + 0.5)
            box(c2, x, D * 0.62, 32, w - 1, D * 0.71, 15, 6)
            part(c2, x, 18, 32, w - 1, 27, 50, 10, (-9, 0, 0))
            for a in (-0.22, 0.22):
                oval(c, x + w * a, 32, 57, 3, 2, 3)
        for x, c, a in [(38, amber, -18), (W - 37, "d2b489", 14)] if n == 3 else [(45, teal, 10)]:
            part(c, x, 43, 45, 39, 17, 33, 8, (-9, a, 0))
            part(paper, x, 52, 57, 11, 2, 11, 1, (0, 45, 0))
        if n == 3:
            box("b54e34", W - 66, 70, 47, 45, 42, 4, 2)
            box("b54e34", W - 66, D - 2, 14, 45, 3, 36)
            for dx in range(-19, 20, 7):
                box(paper, W - 66 + dx, D - 1, 11, 1, 2, 9)
    elif k in ("mesa", "jantar", "centro", "escrivaninha", "lateral"):
        z = {"centro": 42, "lateral": 56}.get(k, 75)
        legs(W, D, z - 3)
        box(dark, W / 2, D / 2, z - 10, W - 10, D - 10, 7)
        box(light, W / 2, D / 2, z - 5, W, D, 5, 2)
        if k == "centro":
            box(wood, 65, 31, 13, 120, 52, 3)
            for i, c in enumerate([ink, paper, red]):
                box(c, 30, 28, z + 3 * i, 26, 34, 3, 0.7, i * 7 - 6)
            cyl(porcelain, 91, 36, z, 12, 12)
            cyl(dark, 91, 36, z + 12, 10, 0.5)
            box(iron, 70, 25, z, 6, 19, 3, 1, 22)
            for j in range(4):
                box(silver, 68 + j, 30 - 3 * j, z + 3, 3, 1, 0.4)
        if k == "lateral":
            box(ink, 22, 29, z, 26, 31, 4, 1, 13)
            cyl(iron, 37, 16, z, 16, 9)
            cyl(sage, 37, 16, z + 9, 14, 10)
            cyl(cream, 37, 16, z + 19, 14, 1)
        if k == "jantar":
            box("b85f40", 82, 46, 75, 37, 92, 1)
            for x, y in [(38, 20), (126, 20), (38, 72), (126, 72), (18, 46), (146, 46)]:
                cyl(dark, x, y, 75, 29, 1)
                cyl(porcelain, x, y, 76, 23, 3, 1.18)
                cyl("b3c7ba", x, y, 79, 19, 1)
                box(silver, x + 15, y, 76, 2, 18, 1)
            plant(82, 46, 76, 0.46, True)
        if k == "escrivaninha":
            box(iron, 70, 22, 75, 38, 22, 2)
            box(iron, 70, 18, 77, 5, 5, 18)
            box(black, 70, 18, 87, 70, 5, 41, 2)
            box("234455", 70, 21, 90, 66, 1, 36)
            for i in range(7):
                box(sage, 57, 22, 97 + i * 3, rng.uniform(7, 27), 0.4, 1)
            box(black, 70, 47, 75, 47, 16, 2)
            for i in range(13):
                for j in range(4):
                    box(iron, 49 + i * 3.4, 42 + j * 3.4, 77, 3, 3, 0.5, 0.2)
            oval(iron, 108, 47, 75, 7, 11, 4)
            lamp(19, 22, 75, 128, 28)
            books(120, 19, 75, 5)
    elif k in ("cadeira", "banqueta"):
        z = 46 if k == "cadeira" else 64
        legs(W, D, z)
        box(wood, W / 2, D / 2, z - 8, W, D, 6, 2)
        box("c28544", W / 2, D / 2, z - 4, W - 2, D - 2, 5, 2)
        if k == "cadeira":
            for x in [4, 14, 24, 34, 44]:
                box(wood, x, 4, 44, 4, 5, 44)
            box(light, 24, 4, 79, 48, 6, 12, 2)
        else:
            box(gold, W / 2, D - 8, 22, W - 7, 4, 3)
    elif k in ("estante", "armario", "roupeiro", "comoda", "aparador", "tv", "vitrola"):
        if k == "estante":
            box(dark, W / 2, 3, 0, W, 5, H)
            for x in [3, W - 3]:
                box(wood, x, D / 2, 0, 6, D, H)
            cupboard(W / 2, 18, 3, W - 9, 35, 42, wood)
            for i in range(5):
                z = 48 + 37 * i
                box(light, W / 2, D / 2, z, W, D, 4)
                books(11 if i % 2 else 47, 21, z + 4, 14)
                if i % 2:
                    frame(95, 19, z + 4, 24, 29)
                else:
                    cyl(sage, 25, 19, z + 4, 18, 21, 0.65)
            return True
        if k in ("armario", "roupeiro"):
            box(dark, W / 2, D / 2, 0, W, D - 6, H)
            for i in range(3):
                x = (i + 0.5) * W / 3
                box(wood, x, D - 4, 7, W / 3 - 1, 4, H - 11)
                box(dark, x, D - 2, 20, W / 3 - 8, 2, H - 34)
                box("96b1b5" if i == 1 else light, x, D - 1, 23, W / 3 - 12, 1, H - 40)
                box(gold, x + W / 6 - 6, D - 1, 80, 2, 2, 34)
            return True
        t = {"tv": 53, "vitrola": 76, "comoda": 83, "aparador": 81}[k]
        legs(W, D, 14)
        cupboard(W / 2, D / 2 - 1, 10, W - 2, D - 2, t - 13, wood, 3, 3 if k == "comoda" else 1)
        if k == "tv":
            box(black, 82, 20, t, 56, 27, 4)
            box(iron, 82, 18, t, 10, 10, 22)
            box(black, 82, 20, 67, 149, 6, 88, 2)
            box("172836", 82, 23, 70, 144, 1, 82)
            for i in range(3):
                part("203443", 47 + 10 * i, 24, 79, 7, 1, 68, 0.1, (0, 26, 0))
            box(iron, 82, 40, 54, 82, 9, 8)
            box(red, 118, 45, 56, 1, 1, 1)
        elif k == "vitrola":
            for x in [18, 124]:
                box(dark, x, 19, t, 30, 35, 54)
                for z, r in [(92, 22), (116, 13)]:
                    oval(black, x, 37, z - r / 2, r, 3, r)
                    oval(iron, x, 39, z - r / 4, r / 2, 3, r / 2)
            box(silver, 71, 25, t, 58, 40, 9)
            cyl(black, 67, 25, t + 9, 36, 2)
            cyl(red, 67, 25, t + 11, 12, 1)
            rod(gold, (94, 10, 89), (81, 33, 90), 2)
        else:
            frame(W * 0.48, 7, t, 39, 37)
            if k == "aparador":
                lamp(24, 20, t, 156, 31)
            else:
                bottle(15, 21, t, teal)
            plant(W - 21, 22, t, 0.51, True)
    elif k == "luminaria":
        lamp(22, 22, 0, H, 44)
    elif k == "planta":
        plant(29, 29, 0, 1.22)
    elif k == "criado":
        cupboard(26, 23, 3, 50, 43, 50, wood, 1, 2)
        lamp(25, 19, 56, H, 34)
    elif k == "cama":
        box(dark, W / 2, 102, 5, W, 204, 26, 4)
        box(wood, W / 2, 5, 0, W, 10, 105, 4)
        for i in range(6):
            box("c7a581", 15 + i * 29, 12, 43, 28, 7, 57, 3)
        box(porcelain, W / 2, 107, 28, W - 3, 193, 25, 10)
        for i in [45, 130]:
            part(cream, i, 43, 52, 72, 48, 19, 9, (-12, 0, 3))
            part(sage, i, 63, 54, 59, 35, 13, 6, (-14, 0, -4))
        box("3b6b78", 87, 139, 45, 174, 129, 22, 10)
        for i in range(16):
            box("457683", 12 + i * 10, 126, 66.7, 8, 51, 1.4, 0.5)
        box("8dafb1", 87, 87, 63, 172, 23, 7, 3)
        box("be5c37", 87, 172, 65, 172, 41, 6, 3)
        for i in range(6):
            box(paper, 87, 155 + i * 6, 70.6, 170, 1.3, 1, 0.3)
    else:
        return False
    return True


cream = "eed9b4"


def service(k):
    if k in ("balcao", "preparo", "pia", "ilha", "lavatorio"):
        z = 88
        cupboard(W / 2, D / 2 - 1, 6, W - 2, D - 2, z - 10, teal, 3 if k == "ilha" else 2)
        box("e6dac5", W / 2, D / 2, z - 2, W, D, 5, 2)
        if k in ("pia", "lavatorio"):
            box(silver, W / 2, D / 2, 91, W * 0.66, 45, 1)
            box("56747c", W / 2, D / 2, 92, W * 0.58, 37, 1)
            cyl(silver, W / 2, D / 2, 93, 7, 1)
            rod(silver, (W / 2, 9, 92), (W / 2, 9, 125), 4)
            rod(silver, (W / 2, 9, 124), (W / 2, 31, 124), 4)
            rod(silver, (W / 2, 31, 124), (W / 2, 31, 117), 4)
            bottle(10, 17, 91, sage)
            if k == "lavatorio":
                box(wood, W / 2, 4, 105, 78, 7, 95, 3)
                box("96b7bf", W / 2, 8, 110, 70, 2, 85)
                part("b6d1d1", 37, 10, 116, 9, 0.6, 67, 0.1, (0, 28, 0))
                for i in range(3):
                    box([paper, sage, cream][i], 66, 39, 92 + 4 * i, 25, 26, 4, 2)
        elif k == "preparo":
            bottle(12, 16, 91, moss)
            bottle(23, 14, 91, amber)
            box(light, 31, 43, 91, 42, 28, 3, 1, -7)
            for i in range(3):
                cyl([teal, porcelain, teal][i], 73, 43, 91 + 4 * i, 19, 8, 1.5)
            cyl(cream, 82, 13, 91, 16, 17)
            for i in range(4):
                x = 73 + i * 6
                h = 119 + i % 2 * 4
                rod(dark, (82, 13, 97), (x, 13, h), 2)
                oval([light, silver][i % 2], x, 13, h - 2, 5, 3, 8)
        elif k == "ilha":
            box(light, 52, 38, 91, 59, 37, 3, 1, 5)
            for i in range(5):
                oval(red, 37 + i * 5, 40 + 6 * math.sin(i), 94, 10, 10, 10)
            box(silver, 72, 43, 95, 5, 22, 1, 0, 12)
            box(black, 69, 27, 95, 4, 12, 3, 1, 12)
            cyl(teal, 128, 40, 91, 34, 15, 1.44)
            for i in range(11):
                oval(
                    [amber, red, moss][i % 3],
                    128 + 14 * math.sin(2 * i),
                    40 + 13 * math.cos(2 * i),
                    101 + i % 2 * 4,
                    11,
                    12,
                    11,
                )
            bottle(97, 25, 91, moss)
        else:
            for i in range(4):
                cyl([red, cream, teal, iron][i], 16 + 16 * i, 16, 91, 14, 21 - i * 2)
                cyl(wood, 16 + 16 * i, 16, 112 - i * 2, 15, 3)
            box(iron, 33, 41, 91, 38, 31, 5)
            box(red, 33, 41, 96, 31, 29, 18, 4)
            for x in [26, 38]:
                box(black, x, 41, 114, 5, 19, 1)
            plant(78, 42, 91, 0.64)
    elif k == "fogao":
        box(silver, 40, 33, 2, 79, 64, 87, 3)
        box(black, 40, 66, 14, 69, 3, 48, 3)
        box(iron, 40, 68, 19, 61, 1, 37)
        box(silver, 40, 67, 58, 64, 2, 4)
        for i in range(5):
            oval(black, 12 + 14 * i, 67, 72, 8, 3, 8)
        for x in [21, 59]:
            for y in [17, 49]:
                cyl(black, x, y, 89, 27, 2)
                cyl(iron, x, y, 91, 18, 2)
        cyl(red, 21, 46, 93, 27, 19)
        cyl(silver, 21, 46, 112, 28, 3)
        cyl(iron, 21, 46, 115, 7, 5)
        box(silver, 40, 3, 88, 79, 4, 81)
        for i in range(4):
            box(iron, 40, 6, 98 + i * 14, 77, 1, 1)
        box(iron, 40, 19, 156, 79, 38, 9)
        box(silver, 40, 11, 165, 45, 21, 13)
    elif k in ("geladeira", "lavadora"):
        box(silver, W / 2, D / 2, 2, W, D - 6, H - 4 if k == "geladeira" else 85, 4)
        if k == "geladeira":
            for z, t in [(5, 116), (123, 61)]:
                box("d3ded8", 42, 70, z, 83, 7, t, 3)
                box(iron, 9, 74, z + 13, 4, 3, t - 21)
            for x, z, c in [(53, 143, paper), (28, 85, "87adaf"), (57, 58, "cca972")]:
                part(c, x, 74, z, 21, 1, 27, 0.2, (0, x % 13 - 6, 0))
                oval(red, x, 75, z + 21, 5, 2, 5)
                for i in range(3):
                    box(ink, x, 75, z + 6 + i * 4, 13, 1, 0.7, 0.1)
        else:
            for y, w, c in [(65, 55, iron), (67, 48, silver), (69, 41, "294452")]:
                oval(c, 37, y, 40 - w / 2, w, 2, w)
            box(black, 22, 67, 73, 30, 4, 9)
            oval(iron, 60, 68, 71, 14, 4, 14)
            for j in range(3):
                box([sage, paper, teal][j], 25, 38, 87 + j * 8, 43, 35, 8, 4)
            bottle(61, 18, 87, "458cab")
    elif k == "banheira":
        box("a9bfc2", 91, 42, 0, 181, 84, 56, 7)
        box(porcelain, 91, 42, 48, 182, 85, 12, 6)
        box("94b2b0", 91, 42, 60, 158, 62, 1, 1)
        oval(silver, 29, 42, 61, 8, 8, 2)
        rod(silver, (7, 42, 60), (7, 42, 85), 5)
        rod(silver, (7, 42, 85), (25, 42, 85), 5)
        for x, c in [(143, red), (155, teal), (169, paper)]:
            bottle(x, 7, 60, c)
        box(sage, 118, 78, 61, 43, 14, 3)
        box(sage, 118, 84, 21, 43, 2, 42)
    elif k == "vaso":
        oval(porcelain, 27, 34, 0, 30, 45, 43)
        box(porcelain, 27, 11, 31, 48, 20, 49, 4)
        cyl(silver, 27, 11, 80, 6, 1)
        oval(porcelain, 27, 43, 18, 46, 59, 29)
        oval(cream, 27, 43, 40, 47, 58, 9)
        oval("8da9ab", 27, 43, 43, 30, 40, 7)
    elif k in ("cesto", "lixeira"):
        cyl(light if k == "cesto" else iron, W / 2, D / 2, 0, W * 0.8, H - 9, 1.18)
        cyl(dark, W / 2, D / 2, H - 10, W * 0.96, 5)
        if k == "cesto":
            for j in range(13):
                cyl(wood, 25, 25, j * 5 + 2, 41 + j * 0.57, 2)
            for i in range(5):
                oval(colors[i], 13 + i * 6, 24, 58, 19, 26, 14)
        else:
            cyl(silver, 19, 19, H - 5, W, 4)
    elif k == "radiador":
        for i in range(14):
            box("bdc4b9", 6 + i * 7.3, 12, 7, 5, 21, 70, 2)
        box(silver, 54, 12, 11, 106, 8, 7)
    elif k == "cabideiro":
        cyl(dark, 31, 26, 0, 43, 6)
        cyl(wood, 31, 26, 6, 6, 177)
        for i in range(5):
            a = 1.26 * i
            x, y = 31 + 19 * math.sin(a), 26 + 15 * math.cos(a)
            rod(wood, (31, 26, 143), (x, y, 172), 4)
            oval(gold, x, y, 171, 7, 7, 7)
            if i % 2:
                part(ink if i == 1 else red, x, y, 59, 24, 16, 107, 6, (3, i * 4 - 6, 0))
                box(dark, x, y + 8, 68, 2, 2, 89)
    elif k == "floreira":
        box(wood, 52, 21, 0, 104, 42, 33)
        for i in range(4):
            plant(16 + i * 24, 21, 20, 0.72, True)
    else:
        return False
    return True


def workshop(k):
    if k == "bancada":
        cupboard(107, 32, 4, 211, 63, 83, "3f5853", 4, 3)
        box(light, 107, 34, 87, 214, 68, 5)
        box(wood, 107, 3, 92, 213, 6, 93)
        for i in range(14):
            x = 10 + i * 15
            box(iron, x, 8, 120 + i % 3 * 6, 4, 4, 45)
            box(red if i % 3 else amber, x, 11, 118 + i % 3 * 6, 7, 6, 20)
            if i % 2:
                box(silver, x, 12, 159 + i % 3 * 6, 19, 6, 8)
            else:
                oval(silver, x, 12, 159 + i % 3 * 6, 12, 5, 14)
        box(iron, 37, 42, 92, 31, 36, 24)
        box(silver, 37, 33, 116, 38, 22, 8)
        for i in range(5):
            bottle(127 + i * 15, 22, 92, colors[i])
        box(red, 171, 50, 92, 52, 29, 16)
    elif k == "ferramentas":
        cupboard(44, 24, 7, 86, 47, 86, red, 1, 6)
        box(black, 44, 24, 96, 87, 47, 4)
        box(silver, 44, 24, 100, 48, 25, 14)
    elif k == "prateleira":
        for x in [3, 162]:
            for y in [3, 51]:
                box(iron, x, y, 0, 5, 5, 194)
        for i in range(4):
            z = i * 47 + 4
            box(iron, 82, 27, z, 164, 53, 5)
            for j in range(3):
                if (i + j) % 4:
                    x = 31 + j * 51
                    box([light, teal, wood, ink][(i + j) % 4], x, 27, z + 5, 46, 42, 34)
                    box(paper, x, 48, z + 18, 18, 1, 9)
                    box(black, x, 48, z + 30, 14, 1, 4)
                    box(dark, x, 27, z + 38, 5, 41, 2)
                else:
                    for m in range(4):
                        bottle(14 + j * 51 + m * 11, 35, z + 5, colors[m])
    elif k == "caixa":
        box(wood, 40, 35, 0, 79, 69, 64)
        for i in range(5):
            box(light, 40, 8 + i * 13, 64, 78, 12, 3)
            box(light, 40, 69, i * 12 + 3, 78, 2, 11)
        for x in [7, 73]:
            box(iron, x, 35, 67, 6, 70, 1)
            box(iron, x, 69, 1, 6, 2, 66)
        box(paper, 38, 70, 29, 23, 1, 16)
        for i in range(8):
            box(black, 30 + i * 2, 71, 32, 1, 1, 8)
    elif k == "caldeira":
        cyl("788b8f", 48, 41, 5, 74, 188)
        for z in [10, 32, 165, 186]:
            cyl(iron, 48, 41, z, 77, 6)
        for x in (26, 70):
            cyl("b47349", x, 41, 193, 6, 30)
            rod("b47349", (x, 41, 222), (x, 7, 222), 6)
        oval(black, 48, 79, 118, 30, 6, 30)
        oval(paper, 48, 82, 121, 24, 5, 24)
        rod(red, (48, 85, 133), (55, 85, 140), 2)
        box(iron, 48, 80, 59, 37, 10, 26)
        for x, c in [(38, red), (56, sage)]:
            oval(c, x, 85, 67, 9, 2, 9)
    elif k == "subir":
        for i in range(15):
            y = D - (i + 0.5) * D / 15
            z = i * H / 15
            box(wood, W / 2, y, z, W, D / 15 - 0.15, H / 15 - 4)
            box(light, W / 2, y, z + H / 15 - 4, W, D / 15, 4)
            box(gold, W / 2, y + D / 30 - 1, z + H / 15 - 2, W, 2, 2)
        for x in [4, W - 4]:
            rod(dark, (x, 2, H), (x, D, 12), 7)
            for i in range(4):
                cyl(dark, x, D - 6 - i * 78, 12 + i * 57, 5, 69)
            rod(light, (x, 111, H - 4), (x, D - 5, 81), 6)
    elif k == "porta":
        box("723d28", 40, 9, 0, 80, 12, 210, 1)
        for x in [22, 58]:
            for h, t in [(11, 76), (102, 95)]:
                box(light, x, 15, h, 29, 2, t)
                box(dark, x, 16, h + 2, 26, 1, t - 4)
                box(wood, x, 17, h + 5, 22, 1, t - 10)
        box(gold, 70, 17, 88, 5, 2, 18)
        box(gold, 65, 18, 100, 14, 2, 3)
    elif k == "janela":
        for h, t in [(0, 88), (215, 45)]:
            box("8f9f8c", 90, 8, h, 180, 15, t)
        for x in [3, 62, 118, 177]:
            box(paper, x, 10, 88, 5, 13, 129)
        for h in [85, 161, 213]:
            box(paper, 90, 10, h, 180, 15, 5)
        box(dark, 90, 10, 224, 180, 6, 5)
        for side in [1, -1]:
            for j in range(7):
                x = 90 + side * (84 - j * 5)
                for z in [82, 148]:
                    part(
                        "9b503b" if j % 2 else "bc684b",
                        x,
                        14,
                        z,
                        6,
                        5,
                        75,
                        2,
                        (0, side * (j + 1) * (1 if z == 148 else -1), 0),
                    )
            box(gold, 90 + side * 72, 16, 145, 25, 3, 5)
    else:
        raise ValueError(k)


def model(k, turn=0):
    global W, D, H, group
    W, D, H = catalog[k]
    group = []
    if not living(k) and not service(k):
        workshop(k)
    w, d = (D, W) if turn % 2 else (W, D)
    pieces.append((k, turn, w, d, H, group))


pieces = []
for name in catalog:
    if name not in ["descer", "cerca_viva", "canteiro"]:
        for turn in {"cadeira": range(4), "poltrona": [0, 3], "sofa": [2]}.get(name, [0]):
            model(name, turn)

# All sprites share one orthographic exposure. Pack rows in projected coordinates.
size = 2048
density = 1.6


def pack():
    x = y = 4
    bottom = 4
    coords = []
    for k, turn, w, d, h, objects in pieces:
        width = round(w * density)
        height = round((d * tilt + h * back) * density)
        if x + width + 4 > size:
            x = 4
            y = bottom + 8
        coords.append((x, y, width, height))
        bottom = max(bottom, y + height)
        x += width + 8
    return coords, bottom


pieces.sort(key=lambda p: -(p[3] * tilt + p[4] * back))
while pack()[1] > size - 4:
    density -= 0.02
index = []
for piece, rect in zip(pieces, pack()[0]):
    k, turn, w, d, h, objects = piece
    x, y, width, height = rect
    origin = Vector(((x + width / 2 - size / 2) / density, 0, 0))
    origin += Vector((0, tilt, back)) * ((size / 2 - y - height / 2) / density - h * back / 2)
    rotation = Matrix.Rotation(-turn * math.pi / 2, 3, "Z")
    for ob in objects:
        ob.location = (origin + rotation @ ob.location) * 0.01
        ob.scale = (0.01,) * 3
        ob.rotation_euler = (rotation @ ob.rotation_euler.to_matrix()).to_euler()
    index.append(f"{k} {turn} {x} {y} {width} {height}")

camera = bpy.data.cameras.new("Orthographic")
camera.type = "ORTHO"
camera.ortho_scale = size / density * 0.01
scene.camera = bpy.data.objects.new("Camera", camera)
scene.collection.objects.link(scene.camera)
scene.camera.location = (0, -back * 35, tilt * 35)
scene.camera.rotation_euler = (math.acos(tilt), 0, 0)
sun = bpy.data.lights.new("Light", "SUN")
sun.energy = 2.15
sun.angle = 0.26
light_object = bpy.data.objects.new("Sun", sun)
scene.collection.objects.link(light_object)
light_object.rotation_euler = Vector((-0.51, -0.36, 0.78)).to_track_quat("Z", "Y").to_euler()
scene.render.resolution_x = scene.render.resolution_y = size
scene.render.filepath = str((root / "moveis.png").resolve())
bpy.ops.render.render(write_still=True)
(root / "moveis.txt").write_text("\n".join(index) + "\n")
