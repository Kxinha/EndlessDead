## Pickups inside buildings: ammo, food, water, meds, weapons. Deterministic per floor.
extends Node3D

const Items := preload("res://scripts/items.gd")

var world
var taken := {}           # key -> true
var live := {}            # key -> Node3D
var box_mesh: BoxMesh
var scan_t := 0.0

func setup(w) -> void:
	world = w
	box_mesh = BoxMesh.new()
	box_mesh.size = Vector3(0.42, 0.28, 0.32)
	var m := StandardMaterial3D.new()
	m.albedo_texture = load("res://assets/tex/Planks021_c.jpg")
	m.albedo_color = Color(0.8, 0.7, 0.55)
	box_mesh.material = m

func step(dt: float, pos: Vector3) -> void:
	scan_t -= dt
	if scan_t > 0.0:
		return
	scan_t = 0.5
	var want := {}
	var d = world.desc_at(pos)
	if d != null:
		for b in d.buildings:
			var c := Vector2(b.x + b.w * 0.5, b.z + b.d * 0.5)
			if c.distance_to(Vector2(pos.x, pos.z)) > max(b.w, b.d) * 0.5 + 14.0:
				continue
			var fl := floori(pos.y / b.fh + 0.3)
			for k in range(max(-b.base, fl - 1), min(b.floors, fl + 2)):
				_floor(b, k, want)
	for key in live.keys():
		if not want.has(key):
			live[key].queue_free()
			live.erase(key)

func _floor(b: Dictionary, k: int, want: Dictionary) -> void:
	var g = world.g
	var id: Vector3i = b.id
	var n = 2 + g.ri(id.x * 7 + k, id.y * 3 + id.z, 41, 3)
	for j in n:
		var key := "l%d,%d,%d,%d,%d" % [id.x, id.y, id.z, k, j]
		if taken.has(key):
			continue
		want[key] = true
		if live.has(key):
			continue
		var item: String = Items.pick(b.kind, g.rf(id.x * 13 + j, id.y + k * 5, 4100 + id.z))
		var p := Vector3(b.x + 1.2 + g.rf(id.x, id.y * 11 + k, 4200 + j + id.z * 9) * (b.w - 2.4),
			k * b.fh + 0.14, b.z + 1.2 + g.rf(id.x, id.y * 11 + k, 4300 + j + id.z * 9) * (b.d - 2.4))
		var node := Node3D.new()
		node.position = p
		node.rotation.y = g.rf(id.x, k, 4400 + j) * TAU
		var mi := MeshInstance3D.new()
		if item.begins_with("W:"):
			var wd: Dictionary = Items.W[item.substr(2)]
			var m: Mesh = load("res://assets/weapons/%s.obj" % wd.model)
			mi.mesh = m
			var ab := m.get_aabb()
			var sc: float = wd.len / max(ab.size.x, max(ab.size.y, ab.size.z))
			mi.scale = Vector3.ONE * sc
			mi.position = -ab.get_center() * sc + Vector3(0, 0.0, 0)
			if ab.size.y >= ab.size.x and ab.size.y >= ab.size.z:
				mi.rotation.x = PI * 0.5
		else:
			mi.mesh = box_mesh
		node.add_child(mi)
		node.set_meta("item", item)
		node.set_meta("key", key)
		add_child(node)
		live[key] = node

## the pickup the player is looking at (within reach)
func looked(from: Vector3, dir: Vector3) -> Node3D:
	var best: Node3D = null
	var bd := 0.0
	for key in live:
		var n: Node3D = live[key]
		var to := n.global_position - from
		var dist := to.length()
		if dist > 2.6:
			continue
		var dot := to.normalized().dot(dir)
		if dot > 0.88 and dot > bd:
			bd = dot
			best = n
	return best

func take(n: Node3D) -> void:
	var key: String = n.get_meta("key")
	taken[key] = true
	live.erase(key)
	n.queue_free()

func forget(key: String) -> void:
	if live.has(key):
		live[key].queue_free()
		live.erase(key)
