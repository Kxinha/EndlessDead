## The roaming horde: per chunk a MultiMesh of zombie sprites moved by the GPU only.
## A zombie position is a pure function of (home, phase, pack, clock): the CPU knows it too
## (wander()), so nothing is sent over LAN and nothing costs CPU per frame.
## Zombies near a player are hidden here and become active ones (zombies.gd).
extends Node2D

const C := 32
const N := 64
const CPX := C * N
const STRIDE := 12        # 8 floats 2D transform + 4 custom
const R := 90.0           # wander radius px
var world
var chunks := {}          # Vector2i -> MultiMeshInstance2D
var data := {}            # Vector2i -> PackedFloat32Array (instance buffer, owned copy)
var killed := {}          # Vector2i -> {idx: true}
var mat: ShaderMaterial
var mesh: QuadMesh
var clock := 0.0
var hide_r := 640.0
var total := 0
var queue: Array = []
signal loaded(k: Vector2i)

func _ready() -> void:
	mat = ShaderMaterial.new()
	mat.shader = load("res://shaders/horde.gdshader")
	mesh = QuadMesh.new()
	mesh.size = Vector2(40, 40)

static func density(biome: int) -> int:
	var base: Array = [700, 420, 120, 260, 30, 50]
	return int(base[biome] * float(Lib.opt.density))

## home points avoid buildings; spawn area is calm
func make_buffer(k: Vector2i) -> PackedFloat32Array:
	var g = world.g
	var b: int = g.biome(k.x, k.y)
	var n := density(b)
	var dist := Vector2(k).length()
	if dist < 2.0:
		n = int(n * (0.15 if dist < 1.0 else 0.45))
	var bl: Array = g.buildings(k.x, k.y)
	var buf := PackedFloat32Array()
	buf.resize(n * STRIDE)
	var cnt := 0
	for i in n:
		var hx = 4.0 + g.rf(k.x * 31 + i, k.y, 901) * (CPX - 8.0)
		var hy = 4.0 + g.rf(k.x, k.y * 31 + i, 902) * (CPX - 8.0)
		var bad := false
		for bb in bl:
			if Rect2(Vector2(bb.x - 3, bb.y - 3) * C, Vector2(bb.w + 6, bb.h + 6) * C).has_point(Vector2(hx, hy)):
				bad = true
				break
		if bad or (Vector2(k) * CPX + Vector2(hx, hy)).distance_to(world.safe_center) < 1300.0:
			continue
		var r: float = g.rf(k.x + i * 7, k.y, 903)
		var kind := 0
		if r < 0.04: kind = 4        # mutant
		elif r < 0.12: kind = 3      # brute
		elif r < 0.27: kind = 2      # runner
		elif r < 0.31: kind = 5      # screamer
		elif r < 0.36: kind = 7      # burnt
		elif r < 0.40: kind = 6      # lurker
		elif r < 0.7: kind = 1
		var spd = g.ri(k.x, k.y + i * 3, 904, 16)
		var o := cnt * STRIDE
		buf[o + 0] = 1.0; buf[o + 1] = 0.0; buf[o + 2] = 0.0; buf[o + 3] = 0.0
		buf[o + 4] = 0.0; buf[o + 5] = 1.0; buf[o + 6] = 0.0; buf[o + 7] = 0.0
		buf[o + 8] = hx; buf[o + 9] = hy
		buf[o + 10] = g.rf(k.x, k.y, 905 + i) * 100.0
		buf[o + 11] = float(kind) + 8.0 + float(spd) * 16.0
		cnt += 1
	buf.resize(cnt * STRIDE)
	return buf

## same formula as the shader
static func wander(home: Vector2, ph: float, pk: float, clock: float) -> Vector2:
	var spd := floorf(pk / 16.0) / 16.0 + 0.35
	var t := clock * spd * 0.05 + ph
	return home + Vector2(sin(t * 1.3 + ph * 5.0), cos(t * 0.9 + ph * 3.0)) * R

static func kind_of(pk: float) -> int:
	return int(fmod(pk, 8.0))

func _process(_dt: float) -> void:
	mat.set_shader_parameter("clock", clock)
	var k: Vector2i = world.chunk_of(world.focus)
	var r: int = int(Lib.opt.hview)
	var want := {}
	for dy in range(-r, r + 1):
		for dx in range(-r, r + 1):
			want[k + Vector2i(dx, dy)] = true
	for key in chunks.keys():
		if not want.has(key):
			total -= chunks[key].multimesh.instance_count
			chunks[key].queue_free()
			chunks.erase(key)
			data.erase(key)
	# nearest first, a few per frame
	var todo := []
	for key in want:
		if not chunks.has(key):
			todo.append(key)
	todo.sort_custom(func(a, b): return (a - k).length_squared() < (b - k).length_squared())
	for i in min(4, todo.size()):
		_add(todo[i])

func _add(k: Vector2i) -> void:
	var buf := make_buffer(k)
	var kl: Dictionary = killed.get(k, {})
	for i in kl:
		if i * STRIDE + 11 < buf.size():
			var pk := buf[i * STRIDE + 11]
			buf[i * STRIDE + 11] = pk - 8.0 * floorf(fmod(pk, 16.0) / 8.0)
	var mm := MultiMesh.new()
	mm.transform_format = MultiMesh.TRANSFORM_2D
	mm.use_custom_data = true
	mm.mesh = mesh
	mm.instance_count = buf.size() / STRIDE
	if mm.instance_count > 0:
		mm.buffer = buf
	mm.custom_aabb = AABB(Vector3(-R - 40, -R - 40, -1), Vector3(CPX + 2 * R + 80, CPX + 2 * R + 80, 2))
	var mi := MultiMeshInstance2D.new()
	mi.multimesh = mm
	mi.texture = Lib.sprite("chars/zombie1_hold")
	mi.material = mat
	mi.position = Vector2(k) * CPX
	mi.z_index = 8
	add_child(mi)
	chunks[k] = mi
	data[k] = buf
	total += mm.instance_count
	loaded.emit(k)

func set_alive(k: Vector2i, i: int, alive: bool, permanent: bool = true) -> void:
	if not alive and permanent:
		killed.get_or_add(k, {})[i] = true
	if not data.has(k):
		return
	var buf: PackedFloat32Array = data[k]
	var o := i * STRIDE + 11
	if o >= buf.size():
		return
	var pk := buf[o]
	var a := floorf(fmod(pk, 16.0) / 8.0)
	buf[o] = pk + ((8.0 if alive else 0.0) - a * 8.0)
	chunks[k].multimesh.set_instance_custom_data(i, Color(buf[o - 3], buf[o - 2], buf[o - 1], buf[o]))

func set_players(ps: Array) -> void:
	var arr := PackedVector2Array()
	for p in ps:
		arr.append(p)
	while arr.size() < 10:
		arr.append(Vector2(1e9, 1e9))
	mat.set_shader_parameter("players", arr)
	mat.set_shader_parameter("hide_r", hide_r)

## instances near p (for activation): [[k, i, pos, kind, pk]]
func near(p: Vector2, r: float) -> Array:
	var out := []
	var k: Vector2i = world.chunk_of(p)
	for dy in range(-1, 2):
		for dx in range(-1, 2):
			var kk := k + Vector2i(dx, dy)
			if not data.has(kk):
				continue
			var buf: PackedFloat32Array = data[kk]
			var org := Vector2(kk) * CPX
			var n := buf.size() / STRIDE
			for i in n:
				var o := i * STRIDE
				var pk := buf[o + 11]
				if fmod(pk, 16.0) < 8.0:
					continue
				var home := org + Vector2(buf[o + 8], buf[o + 9])
				if abs(home.x - p.x) > r + R or abs(home.y - p.y) > r + R:
					continue
				var wp := wander(home, buf[o + 10], pk, clock)
				if wp.distance_to(p) < r:
					out.append([kk, i, wp, kind_of(pk), pk])
	return out
