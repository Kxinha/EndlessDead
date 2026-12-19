"""Makes the sample models in Blender, from the body that is built into the game:

    blender -b --factory-startup -P modelos/gerar.py -- build-64/corpo.txt

The first file comes from "build-64/export_body > build-64/corpo.txt". Writes modelos/base.glb,
assets/mulher.glb and assets/animacoes.glb. The game never runs this.
Places below use the axes of the game: x to the left of the character, y up, z to the front.
"""
import os
import sys
from math import acos, atan2, cos, exp, pi, radians, sin, sqrt

import bpy
from mathutils import Matrix, Quaternion, Vector

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BONES = ["pelvis", "spine", "head", "thigh.R", "shin.R", "foot.R", "arm.R", "forearm.R", "thigh.L",
         "shin.L", "foot.L", "arm.L", "forearm.L", "hand.R", "hand.L", "toe.R", "toe.L"]
PARENT = {"spine": "pelvis", "head": "spine", "thigh": "pelvis", "shin": "thigh", "foot": "shin",
          "toe": "foot", "arm": "spine", "forearm": "arm", "hand": "forearm"}
PARTS = ["pele", "camisa", "calca", "botas", "cabelo"]
GRAY = [(182,) * 3, (150,) * 3, (111,) * 3, (65,) * 3, (60,) * 3]
# Start and end of each bone. Paired ones are for the left side.
JOINTS = {"pelvis": ((0, .937, 0), (0, 1.10, 0)), "spine": ((0, 1.10, 0), (0, 1.437, 0)),
          "head": ((0, 1.55, 0), (0, 1.796, 0)), "thigh": ((.098, .937, 0), (.098, .502, .014)),
          "shin": ((.098, .502, .014), (.098, .084, 0)), "foot": ((.098, .084, 0), (.098, .010, .115)),
          "toe": ((.098, .010, .115), (.098, .010, .19)), "arm": ((.185, 1.434, 0), (.277, 1.131, 0)),
          "forearm": ((.277, 1.131, 0), (.336, .852, .039)), "hand": ((.336, .852, .039), (.344, .675, .06))}


def to_blender(v):
    return Vector((v[0], -v[2], v[1]))


def smooth(t):
    t = min(1, max(0, t))
    return t * t * (3 - 2 * t)


def bump(x, centre, width):
    return exp(-((x - centre) / width) ** 2)


def female(v, bone):
    """Moves a point of the built-in body to another build: same topology, other proportions."""
    x, y, z = v
    side = 1 if x > 0 else -1
    if bone in ("arm", "forearm", "hand"):
        # Slimmer arms, closer to the narrower shoulders.
        t = min(1, max(0, (1.434 - y) / .582))
        ax, az = .185 + .151 * t, .039 * smooth((t - .5) * 2)
        x, z = side * (ax + (abs(x) - ax) * .80 - .026 + .004 * t), az + (z - az) * .80
    elif bone in ("thigh", "shin"):
        slim = .86 + .12 * smooth((y - .60) / .25)
        x, z = side * (.098 + (abs(x) - .098) * slim), z * slim
        x += side * .006 * smooth((y - .5) / .4)
    elif bone in ("foot", "toe"):
        x, z = side * (.098 + (abs(x) - .098) * .86), z * .90
    elif bone == "head":
        x, z = x * .93, .01 + (z - .01) * .95
    else:
        x *= 1 + .10 * bump(y, .93, .09) - .17 * bump(y, 1.15, .10) - .13 * smooth((y - 1.28) / .10)
        z *= 1 - .12 * bump(y, 1.15, .12)
        if z > .04:  # Chest.
            z += .040 * bump(y, 1.335, .065) * bump(abs(x), .085, .075)
        if y > 1.49:
            x, z = x * .86, z * .90
    # Legs a little longer for the same height.
    y += .020 * smooth(y / .9) - .020 * smooth((y - .95) / .5)
    return x, y, z


def read_body(path):
    points, faces = [], []
    for line in open(path):
        key, *n = line.split()
        if key == "v":
            points.append((tuple(map(float, n[:3])), int(n[3]), int(n[4]), float(n[5]), int(n[6])))
        else:
            faces.append(tuple(map(int, n)))
    return points, faces


def clear():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.render.fps = 30


def armature(shape):
    data = bpy.data.armatures.new("esqueleto")
    rig = bpy.data.objects.new("esqueleto", data)
    bpy.context.scene.collection.objects.link(rig)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.object.mode_set(mode="EDIT")
    for name in sorted(BONES, key=lambda b: ["pelvis", "spine", "head", "thigh", "shin", "foot", "toe", "arm",
                                             "forearm", "hand"].index(b.split(".")[0])):
        word, _, side = name.partition(".")
        sign = -1 if side == "R" else 1
        bone = data.edit_bones.new(name)
        ends = []
        for p in JOINTS[word]:
            # The middle of the body follows the torso, whatever the bone.
            p = shape(p, word) if shape else p
            ends.append(to_blender((p[0] * sign if side else 0, p[1], p[2])))
        bone.head, bone.tail = ends
        if word in PARENT:
            bone.parent = data.edit_bones[PARENT[word] + ("." + side if PARENT[word] + "." + side in data.edit_bones else "")]
    bpy.ops.object.mode_set(mode="OBJECT")
    return rig


def hair(points, faces):
    """A cap over the skull and a tail at the back, fixed to the head."""
    def ring(y, width, front, back, z):
        first = len(points)
        for k in range(10):
            a = 2 * pi * k / 10
            depth = front if sin(a) > 0 else back
            points.append(((width * cos(a), y, z + depth * sin(a)), 2, 2, 0, 4))
        return first

    def join(a, b):
        for k in range(10):
            n = (k + 1) % 10
            faces.extend([(a + k, b + k, b + n), (a + k, b + n, a + n)])

    def close(a, top):
        for k in range(1, 9):
            faces.append((a, a + k + 1, a + k) if top else (a, a + k, a + k + 1))

    # Open over the face: the front of the lower rings stays inside the head.
    rings = [ring(1.575, .070, -.01, .088, .0), ring(1.64, .100, .0, .118, .012), ring(1.715, .104, .060, .120, .012),
             ring(1.765, .090, .100, .104, .010), ring(1.800, .055, .064, .066, .004), ring(1.812, .020, .024, .024, .0)]
    for a, b in zip(rings, rings[1:]):
        join(a, b)
    close(rings[0], False)
    close(rings[-1], True)
    tail = [ring(1.49, .012, .012, .012, -.150), ring(1.53, .030, .026, .026, -.150), ring(1.62, .036, .030, .030, -.145),
            ring(1.69, .022, .022, .022, -.120)]
    for a, b in zip(tail, tail[1:]):
        join(a, b)
    close(tail[0], False)
    close(tail[-1], True)


def paint(size=256):
    """One image for the whole character: front on the left half, back on the right half."""
    image = bpy.data.images.new("mulher", size, size * 2)
    pixels = []
    skin, shirt, pants, boots, dark = (.84, .62, .50), (.42, .16, .17), (.17, .21, .30), (.12, .09, .08), (.16, .09, .06)
    for row in range(size * 2):
        y = row / (size * 2) * 1.85
        for column in range(size):
            front = column < size // 2
            x = ((column % (size // 2)) + .5) / (size / 2) * .9 - .45
            if y > 1.50:
                c = skin
                eye = front and abs(y - 1.682) < .009 and abs(abs(x) - .036) < .015
                mouth = front and abs(y - 1.607) < .005 and abs(x) < .022
                brow = front and abs(y - 1.704) < .004 and abs(abs(x) - .037) < .020
                c = (.10, .08, .09) if eye else (.62, .27, .26) if mouth else dark if brow else c
            elif y > 1.035:
                c = shirt
                if front and y > 1.40 and abs(x) < (y - 1.40) * .75:
                    c = skin
                if abs(abs(x) - .12) < .004 and abs(x) < .2:
                    c = tuple(v * .75 for v in c)
            elif y > .12:
                c = pants if y < 1.0 else (.10, .07, .05)
                if y > 1.0 and front and abs(x) < .022:
                    c = (.70, .62, .42)
                if y < .60 and y > .44 and front and abs(y - .52) > .07:
                    c = tuple(v * .8 for v in c)
            else:
                c = boots if y > .02 else (.05, .05, .05)
            pixels.extend((*c, 1))
    image.pixels = pixels
    image.pack()
    return image


def body(points, faces, rig, name, image, shape):
    if shape:
        moved = []
        for p, a, b, blend, tint in points:
            # Where two bones meet, the point is the average of both shapes.
            one, two = shape(p, BONES[a].split(".")[0]), shape(p, BONES[b].split(".")[0])
            moved.append((tuple(u + (v - u) * blend for u, v in zip(one, two)), a, b, blend, tint))
        points = moved
    if image:
        hair(points, faces)
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([to_blender(p[0]) for p in points], [], faces)
    for i, part in enumerate(PARTS[:5 if image else 4]):
        material = bpy.data.materials.new(part)
        material.use_nodes = True
        shader = material.node_tree.nodes["Principled BSDF"]
        if image:
            texture = material.node_tree.nodes.new("ShaderNodeTexImage")
            texture.image = image
            material.node_tree.links.new(texture.outputs["Color"], shader.inputs["Base Color"])
        else:
            linear = [((c / 255 + .055) / 1.055) ** 2.4 for c in GRAY[i]]
            shader.inputs["Base Color"].default_value = (*linear, 1)
        mesh.materials.append(material)
    for face in mesh.polygons:
        face.use_smooth = True
        face.material_index = max(points[v][4] for v in face.vertices) if image else points[face.vertices[0]][4]
    if image:
        # Flat colours come from fixed places, details from a projection of the front and the back.
        spots = {0: (.0, 1.56), 1: (.06, 1.25), 2: (.06, .75), 3: (.0, .07), 4: (.037, 1.704)}
        layer = mesh.uv_layers.new(name="UV")
        for face in mesh.polygons:
            front = face.normal.y < .15
            for loop in face.loop_indices:
                p = points[mesh.loops[loop].vertex_index][0]
                part = face.material_index
                x, y = p[0], p[1]
                if part == 4 or (part == 0 and y < 1.45) or (part in (1, 3) and abs(x) > .2):
                    x, y = spots[part]
                elif part == 0:
                    y = max(y, 1.505)
                elif part == 1:
                    y = min(max(y, 1.037), 1.495)
                elif part == 2:
                    y = min(max(y, .125), 1.03)
                else:
                    y = min(y, .118)
                u = ((x + .45) / .9) * .5 + (0 if front or part == 4 else .5)
                layer.data[loop].uv = (u, y / 1.85)
    thing = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(thing)
    thing.parent = rig
    thing.modifiers.new("esqueleto", "ARMATURE").object = rig
    groups = [thing.vertex_groups.new(name=b) for b in BONES]
    for i, (p, a, b, blend, tint) in enumerate(points):
        groups[a].add([i], 1 - blend if a != b else 1, "REPLACE")
        if a != b and blend > 0:
            groups[b].add([i], blend, "REPLACE")
    return thing


def export(path, animations=False):
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.export_scene.gltf(filepath=os.path.join(ROOT, path), export_format="GLB", export_yup=True,
                              export_animations=animations, export_tangents=False, export_all_influences=False)


class Poser:
    """Writes keys from rotations in the axes of the game: pitch > 0 leans to the front."""

    def __init__(self, rig, name):
        self.rig = rig
        rig.animation_data_create()
        self.action = bpy.data.actions.new(name)
        rig.animation_data.action = self.action
        for b in rig.pose.bones:
            b.rotation_mode = "QUATERNION"

    def key(self, frame, turns, hip=(0, 0, 0)):
        done = {}
        for bone in self.rig.pose.bones:  # Parents come first.
            above = done[bone.parent.name] if bone.parent else Quaternion()
            turn = turns.get(bone.name, above)  # Without its own turn, follows the parent.
            done[bone.name] = turn
            rest = bone.bone.matrix_local.to_quaternion()
            bone.rotation_quaternion = rest.inverted() @ (above.inverted() @ turn) @ rest
            bone.keyframe_insert("rotation_quaternion", frame=frame)
            if not bone.parent:
                bone.location = rest.inverted() @ to_blender(hip)
                bone.keyframe_insert("location", frame=frame)


def turn(pitch=0, roll=0, yaw=0):
    """Degrees. Pitch tips the top to the front, roll tips it to the left, yaw looks to the left."""
    x = Quaternion((1, 0, 0), radians(pitch))
    y = Quaternion((0, 1, 0), radians(roll))
    z = Quaternion((0, 0, 1), radians(yaw))
    return z @ y @ x


def wave(rig):
    """The right arm goes up and waves. The left one never moves, so it keeps walking."""
    poser = Poser(rig, "acenar")
    # A hanging arm goes up by the side when its lower end rolls out.
    up = lambda swing: {"arm.R": turn(roll=0) @ Quaternion((0, 1, 0), radians(115)),
                        "forearm.R": Quaternion((0, 1, 0), radians(172 + swing)),
                        "hand.R": Quaternion((0, 1, 0), radians(176 + swing * 1.5))}
    poser.key(0, {})
    for frame, swing in ((12, -18), (21, 24), (30, -18), (39, 24), (48, -18), (54, 10)):
        poser.key(frame, up(swing))
    poser.key(66, {})


def pick_up(rig):
    """Whole body: folds the knees, reaches the floor with the right hand and comes back."""
    poser = Poser(rig, "pegar")
    poser.key(0, {})
    hip, knee, ankle = (Vector(JOINTS["thigh"][0]), Vector(JOINTS["shin"][0]), Vector(JOINTS["foot"][0]))
    a, b = (knee - hip).length, (ankle - knee).length

    def down(amount):
        drop, back = .42 * amount, -.10 * amount
        dy, dz = ankle.y - (hip.y - drop), ankle.z - back
        reach = min(sqrt(dy * dy + dz * dz), a + b - .001)
        line = atan2(dz, -dy)  # From straight down to the front.
        bend = (a * a + reach * reach - b * b) / (2 * a * reach)
        thigh = line + acos(min(1, bend))
        ky, kz = -a * cos(thigh), a * sin(thigh)
        shin = atan2(dz - kz, -(dy - ky))
        rest_thigh, rest_shin = atan2(knee.z - hip.z, hip.y - knee.y), atan2(ankle.z - knee.z, knee.y - ankle.y)
        out = {"pelvis": turn(30 * amount), "spine": turn(62 * amount), "head": turn(30 * amount)}
        for side in "RL":
            out["thigh." + side] = turn(-(thigh - rest_thigh) * 180 / pi)
            out["shin." + side] = turn(-(shin - rest_shin) * 180 / pi)
            out["foot." + side] = out["toe." + side] = turn()
        out["arm.R"], out["forearm.R"], out["hand.R"] = turn(-38 * amount), turn(-30 * amount), turn(-20 * amount)
        out["arm.L"], out["forearm.L"], out["hand.L"] = turn(-4 * amount), turn(-48 * amount), turn(-40 * amount)
        return out, (0, -drop, back)

    for frame, amount in ((4, .15), (10, .70), (17, 1), (24, 1), (32, .62), (40, .10)):
        poser.key(frame, *down(amount))
    poser.key(45, {})


points, faces = read_body(sys.argv[sys.argv.index("--") + 1])

clear()
body(list(points), list(faces), armature(None), "corpo", None, None)
export("modelos/base.glb")

clear()
body(list(points), list(faces), armature(female), "mulher", paint(), female)
export("assets/mulher.glb")

clear()
rig = armature(None)
wave(rig)
pick_up(rig)
rig.animation_data.action = None
for action in list(bpy.data.actions):
    track = rig.animation_data.nla_tracks.new()
    track.name = action.name
    track.strips.new(action.name, int(action.frame_range[0]), action)
export("assets/animacoes.glb", True)
