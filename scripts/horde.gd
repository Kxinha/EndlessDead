## Owns one MultiMesh of horde cards per chunk.
extends Node3D

const Gen := preload("res://scripts/gen.gd")
const STRIDE := 16   # 12 transform + 4 custom floats per instance
const KINDS := 8
# spawn weights per kind: walker m/f, runner, brute, mutant, screamer, lurker, burnt
const WEIGHTS := [30.0, 28.0, 12.0, 7.0, 2.0, 7.0, 8.0, 6.0]

var g
var mat: ShaderMaterial
var quad: QuadMesh
var mms := {}           # Vector2i -> MultiMeshInstance3D
var data := {}          # Vector2i -> PackedFloat32Array (shared with the multimesh)
var total := 0
signal loaded(k: Vector2i)

func setup(gen) -> void:
	g = gen
	mat = ShaderMaterial.new()
	mat.shader = load("res://shaders/horde.gdshader")
	if ResourceLoader.exists("res://assets/horde_atlas.png"):
		mat.set_shader_parameter("atlas", load("res://assets/horde_atlas.png"))
	mat.set_shader_parameter("kinds", float(KINDS))
	quad = QuadMesh.new()
	quad.size = Vector2(1, 2)
	quad.material = mat

static func count_for(desc: Dictionary) -> int:
	# calmer near the first spawn so a new player can breathe
	var c := Vector2((desc.cx + 0.5) * Gen.CS, (desc.cz + 0.5) * Gen.CS)
	var calm := clampf(c.length() / 500.0, 0.12, 1.0)
	return int(Gen.HORDE[desc.biome] * float(Lib.opt.density) * calm)

## builds the instance buffer on a worker thread
static func make_buffer(g, desc: Dictionary) -> PackedFloat32Array:
	var n := count_for(desc)
	var buf := PackedFloat32Array()
	buf.resize(n * STRIDE)
	var opens: Array = desc.open
	var areas := []
	var tot := 0.0
	for r in opens:
		tot += r.get_area()
		areas.append(tot)
	var cx: int = desc.cx
	var cz: int = desc.cz
	var i := 0
	var tries := 0
	while i < n and tries < n * 4:
		tries += 1
		var a: float = g.rf(cx, cz, 100000 + tries) * tot
		var ri := 0
		while ri < areas.size() - 1 and a > areas[ri]:
			ri += 1
		var r: Rect2 = opens[ri]
		var p: Vector2 = r.position + Vector2(g.rf(cx, cz, 200000 + tries), g.rf(cx, cz, 300000 + tries)) * r.size
		if g.inside_building(desc, p, 3.2):
			continue
		var kind := _pick_kind(g.rf(cx, cz, 400000 + tries))
		var s: float = (0.92 + g.rf(cx, cz, 500000 + tries) * 0.18) * [1.0, 0.95, 1.0, 1.12, 1.38, 0.97, 0.74, 1.0][kind]
		var sp: float = 0.4 + g.rf(cx, cz, 700000 + tries) * 1.2
		if g.rf(cx, cz, 800000 + tries) < 0.2:
			sp = 0.0
		var o := i * STRIDE
		buf[o + 0] = s; buf[o + 1] = 0; buf[o + 2] = 0; buf[o + 3] = p.x
		buf[o + 4] = 0; buf[o + 5] = s; buf[o + 6] = 0; buf[o + 7] = 0.0
		buf[o + 8] = 0; buf[o + 9] = 0; buf[o + 10] = s; buf[o + 11] = p.y
		buf[o + 12] = g.rf(cx, cz, 900000 + tries)
		buf[o + 13] = sp
		buf[o + 14] = float(kind)
		buf[o + 15] = 1.0
		i += 1
	buf.resize(i * STRIDE)
	return buf

static func _pick_kind(r: float) -> int:
	var tot := 0.0
	for w in WEIGHTS:
		tot += w
	var a := r * tot
	for i in WEIGHTS.size():
		a -= WEIGHTS[i]
		if a <= 0.0:
			return i
	return 0

func has(k: Vector2i) -> bool:
	return mms.has(k)

func add(k: Vector2i, buf: PackedFloat32Array) -> void:
	var n := buf.size() / STRIDE
	if n == 0:
		return
	var mm := MultiMesh.new()
	mm.transform_format = MultiMesh.TRANSFORM_3D
	mm.use_custom_data = true
	mm.mesh = quad
	mm.instance_count = n
	mm.buffer = buf
	# cards move a few metres from home and are tall; widen the cull box
	mm.custom_aabb = AABB(Vector3(k.x * Gen.CS - 4, -1, k.y * Gen.CS - 4), Vector3(Gen.CS + 8, 5, Gen.CS + 8))
	var mi := MultiMeshInstance3D.new()
	mi.multimesh = mm
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(mi)
	mms[k] = mi
	data[k] = buf
	total += n
	loaded.emit(k)

func drop(k: Vector2i) -> void:
	if mms.has(k):
		total -= mms[k].multimesh.instance_count
		mms[k].queue_free()
		mms.erase(k)
		data.erase(k)

## same math as the shader (keep in sync)
static func wander(home: Vector2, ph: float, sp: float, t: float, r: float = 2.6) -> Vector2:
	var a := t * 0.09 * sp + ph * TAU
	var b := t * 0.071 * sp + ph * 17.0
	return home + r * Vector2(sin(a) + 0.35 * sin(2.3 * b), cos(b * 1.13) + 0.35 * sin(1.7 * a))

## kill (hide) one horde instance
func set_alive(k: Vector2i, i: int, alive: bool) -> void:
	if not data.has(k):
		return
	var buf: PackedFloat32Array = data[k]
	buf[i * STRIDE + 15] = 1.0 if alive else 0.0
	data[k] = buf
	mms[k].multimesh.set_instance_custom_data(i, Color(buf[i * STRIDE + 12], buf[i * STRIDE + 13], buf[i * STRIDE + 14], buf[i * STRIDE + 15]))

func set_players(list: Array, clock: float, hide_r: float) -> void:
	var arr := PackedVector4Array()
	for i in 10:
		if i < list.size():
			var p: Vector3 = list[i]
			arr.append(Vector4(p.x, p.y, p.z, 1.0))
		else:
			arr.append(Vector4(0, 0, 0, 0))
	mat.set_shader_parameter("players", arr)
	mat.set_shader_parameter("clock", clock)
	mat.set_shader_parameter("hide_r", hide_r)
