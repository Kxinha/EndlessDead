## Active zombies: the ones close to players. They come out of the horde
## (horde.gd) or spawn inside buildings, think at ~10 Hz and move every frame.
extends Node3D

const Gen := preload("res://scripts/gen.gd")
const Horde := preload("res://scripts/horde.gd")
const ZModel := preload("res://scripts/zmodel.gd")

enum S { FOLLOW, CHASE, ROAM, DEAD }
# kind: [hp, walk speed, chase speed, damage, scale, name]
const KINDS := [
	[100.0, 1.0, 2.6, 12.0, 1.0, "Walker"],
	[90.0, 1.0, 2.8, 10.0, 0.95, "Walker"],
	[80.0, 1.2, 5.2, 9.0, 1.0, "Runner"],
	[260.0, 0.8, 2.0, 22.0, 1.12, "Brute"],
	[650.0, 1.3, 5.8, 34.0, 1.38, "Mutant"],
	[70.0, 1.0, 3.2, 8.0, 0.97, "Screamer"],
	[55.0, 1.4, 5.6, 9.0, 0.74, "Lurker"],
	[150.0, 1.0, 3.4, 16.0, 1.0, "Burnt"],
]
const MAX_ACTIVE := 450
const MAX_MODELS := 40
const THINK := 0.1

class Z:
	var id := 0
	var pos := Vector3.ZERO
	var yaw := 0.0
	var kind := 0
	var hp := 100.0
	var state := 0
	var src_k := Vector2i.ZERO
	var src_i := -1
	var bkey := ""
	var home := Vector2.ZERO
	var ph := 0.0
	var sp := 0.0
	var scl := 1.0
	var target := -1
	var think_t := 0.0
	var dir := Vector3.ZERO
	var speed := 0.0
	var atk_t := 0.0
	var atk_hit := -1.0
	var model: Node3D = null
	var anim := ""
	var trail_i := -1
	var goal := Vector3.ZERO
	var has_goal := false
	var gy := 0.0
	var dead_t := 0.0
	var lost_t := 0.0
	var groan_t := 0.0
	var visible := true

var world
var horde
var zs: Array[Z] = []
var by_src := {}            # "kx,ky,i" -> Z
var next_id := 1
var clock := 0.0
var hide_r := 32.0
var scan_q: Array[Vector2i] = []
var players: Array = []     # [{pos, crouch, run, flash, alive, trail: Array[Vector3]}]
var killed := {}            # Vector2i -> Dictionary(i -> true) horde deaths per chunk
var bkilled := {}           # building spawn key -> true
var model_pool: Array[Node3D] = []
var card_mm: MultiMeshInstance3D
var card_mat: ShaderMaterial
var think_acc := 0.0
var reassign_t := 0.0
var space: PhysicsDirectSpaceState3D
var bscan_t := 0.0
var night := 0.0
signal hurt(player_i: int, dmg: float, from: Vector3)
signal sound(kind: String, pos: Vector3)
signal died(z_pos: Vector3, kind: int, by: int)
signal horde_removed(k: Vector2i, i: int)
signal building_cleared(key: String)
var puppet := false         # LAN client: zombies come from the host snapshot
var by_id := {}

func setup(w, h) -> void:
	world = w
	horde = h
	ZModel._prep()
	card_mat = ShaderMaterial.new()
	card_mat.shader = load("res://shaders/cards.gdshader")
	card_mat.set_shader_parameter("atlas", load("res://assets/horde_atlas.png"))
	var q := QuadMesh.new()
	q.size = Vector2(1, 2)
	q.material = card_mat
	var mm := MultiMesh.new()
	mm.transform_format = MultiMesh.TRANSFORM_3D
	mm.use_custom_data = true
	mm.mesh = q
	mm.instance_count = MAX_ACTIVE
	mm.visible_instance_count = 0
	card_mm = MultiMeshInstance3D.new()
	card_mm.multimesh = mm
	card_mm.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	card_mm.extra_cull_margin = 16384.0
	add_child(card_mm)

func _skey(k: Vector2i, i: int) -> String:
	return "%d,%d,%d" % [k.x, k.y, i]

func is_killed(k: Vector2i, i: int) -> bool:
	return killed.has(k) and killed[k].has(i)

## horde chunk was (re)loaded: hide the ones we killed or took
func on_chunk_loaded(k: Vector2i) -> void:
	if killed.has(k):
		for i in killed[k]:
			horde.set_alive(k, i, false)

func step(dt: float, cam_pos: Vector3) -> void:
	clock += dt
	space = get_world_3d().direct_space_state
	if puppet:
		for z in zs:
			z.pos = z.pos.lerp(z.goal, min(1.0, dt * 10.0))
			if z.state == S.DEAD:
				z.dead_t += dt
		reassign_t -= dt
		if reassign_t <= 0.0:
			reassign_t = 0.25
			_assign_models(cam_pos)
		_draw(dt)
		return
	_scan(dt)
	think_acc += dt
	var batch := think_acc >= THINK
	if batch:
		think_acc = 0.0
	var i := 0
	while i < zs.size():
		var z := zs[i]
		if z.state == S.DEAD:
			z.dead_t += dt
			if z.dead_t > 25.0 or (z.dead_t > 3.0 and _near_player(z.pos) > 90.0):
				_remove(i)
				continue
			i += 1
			continue
		if batch:
			_think(z)
		_move(z, dt)
		if z.state == S.FOLLOW and _near_player(z.pos) > hide_r + 1.0:
			_remove(i)
			continue
		if z.state == S.ROAM and _near_player(z.pos) > hide_r + 40.0:
			_remove(i)
			continue
		i += 1
	reassign_t -= dt
	if reassign_t <= 0.0:
		reassign_t = 0.25
		_assign_models(cam_pos)
	_draw(dt)

func _near_player(p: Vector3) -> float:
	var best := 1e9
	for pl in players:
		if pl.alive:
			best = min(best, Vector2(pl.pos.x - p.x, pl.pos.z - p.z).length())
	return best

func _nearest_player(p: Vector3) -> int:
	var best := 1e9
	var bi := -1
	for j in players.size():
		var pl = players[j]
		if not pl.alive:
			continue
		var d: float = pl.pos.distance_to(p)
		if d < best:
			best = d
			bi = j
	return bi

# ------------------------------------------------------------ activation
func _scan(dt: float) -> void:
	if scan_q.is_empty():
		var seen := {}
		for pl in players:
			if not pl.alive:
				continue
			var c: Vector2i = world.key_of(pl.pos)
			for dz in range(-1, 2):
				for dx in range(-1, 2):
					var k := c + Vector2i(dx, dz)
					if not seen.has(k):
						seen[k] = true
						scan_q.append(k)
	# two chunks per frame
	for n in 2:
		if scan_q.is_empty():
			break
		_scan_chunk(scan_q.pop_back())
	bscan_t -= dt
	if bscan_t <= 0.0:
		bscan_t = 0.5
		_scan_buildings()

func _scan_chunk(k: Vector2i) -> void:
	if not horde.data.has(k) or zs.size() >= MAX_ACTIVE:
		return
	var buf: PackedFloat32Array = horde.data[k]
	var n := buf.size() / Horde.STRIDE
	var reach := hide_r + 5.0
	var pls := []
	for pl in players:
		if pl.alive:
			pls.append(Vector2(pl.pos.x, pl.pos.z))
	if pls.is_empty():
		return
	for i in n:
		var o := i * Horde.STRIDE
		if buf[o + 15] < 0.5:
			continue
		var h := Vector2(buf[o + 3], buf[o + 11])
		var close := false
		for pp in pls:
			if h.distance_squared_to(pp) < reach * reach:
				close = true
				break
		if not close:
			continue
		var key := _skey(k, i)
		if by_src.has(key):
			continue
		var p := Horde.wander(h, buf[o + 12], buf[o + 13], clock)
		var inr := false
		for pp in pls:
			if p.distance_squared_to(pp) < hide_r * hide_r:
				inr = true
				break
		if not inr:
			continue
		var z := Z.new()
		z.id = next_id
		next_id += 1
		z.kind = int(buf[o + 14])
		z.scl = buf[o]
		z.hp = KINDS[z.kind][0]
		z.state = S.FOLLOW
		z.src_k = k
		z.src_i = i
		z.home = h
		z.ph = buf[o + 12]
		z.sp = buf[o + 13]
		z.pos = Vector3(p.x, 0.05, p.y)
		z.gy = 0.05
		zs.append(z)
		by_src[key] = z
		if zs.size() >= MAX_ACTIVE:
			return

## zombies waiting inside buildings (rooms, basements, upper floors)
func _scan_buildings() -> void:
	for pl in players:
		if not pl.alive:
			continue
		var d = world.desc_at(pl.pos)
		if d == null:
			continue
		for b in d.buildings:
			var c := Vector2(b.x + b.w * 0.5, b.z + b.d * 0.5)
			if c.distance_to(Vector2(pl.pos.x, pl.pos.z)) > max(b.w, b.d) * 0.5 + 18.0:
				continue
			var fl := floori(pl.pos.y / b.fh + 0.3)
			for k in range(max(-b.base, fl - 1), min(b.floors, fl + 2)):
				_spawn_floor(b, k)

func _spawn_floor(b: Dictionary, k: int) -> void:
	var id: Vector3i = b.id
	var g = world.g
	var n = 1 + g.ri(id.x * 31 + id.z, id.y * 17 + k, 77, 3)
	if k < 0:
		n += 1   # basements are worse
	if b.kind == "tower" and k > 0:
		n += g.ri(id.x, id.y + k, 78, 3)
	for j in n:
		var key := "b%d,%d,%d,%d,%d" % [id.x, id.y, id.z, k, j]
		if bkilled.has(key) or by_src.has(key) or zs.size() >= MAX_ACTIVE:
			continue
		var p := Vector2(b.x + 1.0 + g.rf(id.x, id.y * 7 + k, 900 + j * 2 + id.z * 50) * (b.w - 2.0),
			b.z + 1.0 + g.rf(id.x, id.y * 7 + k, 901 + j * 2 + id.z * 50) * (b.d - 2.0))
		var y: float = k * b.fh + 0.05
		var z := Z.new()
		z.id = next_id
		next_id += 1
		var r: float = g.rf(id.x, id.y + k * 3, 950 + j + id.z * 13)
		z.kind = 4 if (k < 0 and r < 0.08) else (3 if r < 0.18 else g.ri(id.x, id.y + k, 960 + j, 3))
		z.scl = KINDS[z.kind][4]
		z.hp = KINDS[z.kind][0]
		z.state = S.ROAM
		z.bkey = key
		z.pos = Vector3(p.x, y, p.y)
		z.gy = y
		z.yaw = g.rf(id.x, k, 970 + j) * TAU
		zs.append(z)
		by_src[key] = z

func _remove(i: int) -> void:
	var z := zs[i]
	if z.model:
		_free_model(z)
	if z.src_i >= 0:
		by_src.erase(_skey(z.src_k, z.src_i))
	elif z.bkey != "":
		by_src.erase(z.bkey)
	zs.remove_at(i)

# ------------------------------------------------------------ brain
func _think(z: Z) -> void:
	var ti := _nearest_player(z.pos)
	if ti < 0:
		if z.state == S.CHASE:
			z.state = S.ROAM
		return
	var pl = players[ti]
	var to: Vector3 = pl.pos - z.pos
	var d := to.length()
	if z.state == S.FOLLOW or z.state == S.ROAM:
		var sight = lerp(17.0, 8.0, night)
		if pl.flash:
			sight = max(sight, 24.0)
		if pl.crouch:
			sight *= 0.55
		if pl.run:
			sight *= 1.35
		if abs(to.y) > 2.5:
			sight *= 0.4
		if d < 2.2 or (d < sight and _los(z.pos, pl.pos)):
			_aggro(z, ti)
		elif z.state == S.ROAM:
			# shuffle around
			if randf() < 0.03:
				z.yaw += randf_range(-1.5, 1.5)
			z.dir = Vector3(sin(z.yaw), 0, cos(z.yaw)) * (1.0 if randf() < 0.7 else 0.0)
			z.speed = KINDS[z.kind][1] * 0.6
			z.dir = _avoid(z, z.dir)
		z.groan_t -= THINK
		if z.groan_t <= 0.0:
			z.groan_t = randf_range(6.0, 20.0)
			if d < 25.0:
				sound.emit("groan", z.pos)
		return
	if z.state != S.CHASE:
		return
	z.target = ti
	var see := d < 40.0 and _los(z.pos, pl.pos)
	var speed: float = KINDS[z.kind][2] * (1.0 + 0.3 * night)
	if see:
		z.lost_t = 0.0
		z.goal = pl.pos
		z.has_goal = true
		z.trail_i = pl.trail.size() - 1
	else:
		z.lost_t += THINK
		# follow the player's breadcrumbs (works through doors and stairs)
		var tr: Array = pl.trail
		if z.has_goal and Vector2(z.goal.x - z.pos.x, z.goal.z - z.pos.z).length() < 0.9 and abs(z.goal.y - z.pos.y) < 1.5:
			z.has_goal = false
		if not z.has_goal and tr.size() > 0:
			if z.trail_i < 0 or z.trail_i >= tr.size():
				z.trail_i = _closest_trail(z, tr)
			else:
				z.trail_i = min(z.trail_i + 1, tr.size() - 1)
			z.goal = tr[z.trail_i]
			z.has_goal = true
		if z.lost_t > 25.0:
			z.state = S.ROAM
			return
	var gdir := Vector3.ZERO
	if z.has_goal:
		gdir = z.goal - z.pos
		gdir.y = 0
		if gdir.length() > 0.01:
			gdir = gdir.normalized()
	if d < 1.25 and abs(to.y) < 1.6:
		z.speed = 0.0
		z.dir = Vector3(to.x, 0, to.z).normalized()
		if z.atk_t <= 0.0:
			z.atk_t = 1.3
			z.atk_hit = 0.45
			_play(z, "attack")
	else:
		z.speed = speed
		z.dir = _avoid(z, gdir)
	z.groan_t -= THINK
	if z.groan_t <= 0.0:
		z.groan_t = randf_range(2.5, 7.0)
		if z.kind == 5:
			z.groan_t = randf_range(6.0, 9.0)
			sound.emit("shriek", z.pos)
			noise(z.pos, 75.0, ti)
		else:
			sound.emit("scream" if z.kind == 4 else "chase", z.pos)

func _closest_trail(z: Z, tr: Array) -> int:
	var best := 1e9
	var bi := tr.size() - 1
	var i := tr.size() - 1
	var n := 0
	while i >= 0 and n < 60:
		var d: float = tr[i].distance_to(z.pos)
		if d < best and abs(tr[i].y - z.pos.y) < 2.0:
			best = d
			bi = i
		i -= 1
		n += 1
	return bi

func _aggro(z: Z, ti: int) -> void:
	if z.state == S.CHASE:
		return
	if z.state == S.FOLLOW and z.src_i >= 0:
		# leaves the horde for good
		horde.set_alive(z.src_k, z.src_i, false)
		killed.get_or_add(z.src_k, {})[z.src_i] = true
		horde_removed.emit(z.src_k, z.src_i)
	z.state = S.CHASE
	z.target = ti
	z.lost_t = 0.0
	z.groan_t = randf_range(0.0, 1.0)
	if z.kind == 4:
		sound.emit("scream", z.pos)

func _los(a: Vector3, b: Vector3) -> bool:
	var q := PhysicsRayQueryParameters3D.create(a + Vector3.UP * 1.5, b + Vector3.UP * 1.4)
	q.collision_mask = 1
	q.collide_with_bodies = true
	var r := space.intersect_ray(q)
	if r.is_empty():
		return true
	# hit the player body itself counts as visible
	return r.collider is CharacterBody3D

func _avoid(z: Z, d: Vector3) -> Vector3:
	if d.length() < 0.01:
		return d
	var tries := [0.0, 0.6, -0.6, 1.2, -1.2, 1.9, -1.9]
	for a in tries:
		var dd := d.rotated(Vector3.UP, a)
		var q := PhysicsRayQueryParameters3D.create(z.pos + Vector3.UP * 0.7, z.pos + Vector3.UP * 0.7 + dd * 1.1)
		var r := space.intersect_ray(q)
		if r.is_empty() or r.collider is CharacterBody3D:
			return dd
	return Vector3.ZERO

func _ground(z: Z) -> void:
	var q := PhysicsRayQueryParameters3D.create(z.pos + Vector3.UP * 1.0, z.pos + Vector3.DOWN * 4.0)
	var r := space.intersect_ray(q)
	if not r.is_empty() and not (r.collider is CharacterBody3D):
		z.gy = r.position.y

# ------------------------------------------------------------ motion
func _move(z: Z, dt: float) -> void:
	if z.state == S.FOLLOW:
		var o := Horde.wander(z.home, z.ph, z.sp, clock)
		var o2 := Horde.wander(z.home, z.ph, z.sp, clock + 0.25)
		var v := o2 - o
		z.pos = Vector3(o.x, z.pos.y, o.y)
		z.speed = v.length() * 4.0
		if v.length() > 0.001:
			z.yaw = atan2(v.x, v.y)
		return
	if z.atk_t > 0.0:
		z.atk_t -= dt
		if z.atk_hit > 0.0:
			z.atk_hit -= dt
			if z.atk_hit <= 0.0 and z.target >= 0 and z.target < players.size():
				var pl = players[z.target]
				if pl.alive and pl.pos.distance_to(z.pos) < 1.9:
					hurt.emit(z.target, KINDS[z.kind][3], z.pos)
					sound.emit("bite", z.pos)
	if z.dir.length() > 0.01:
		var want := atan2(z.dir.x, z.dir.z)
		z.yaw = lerp_angle(z.yaw, want, min(1.0, dt * 8.0))
	if z.speed > 0.0 and z.atk_t <= 0.6:
		z.pos += z.dir * z.speed * dt
	# separation is cheap enough at this count when done per think on neighbours
	if Engine.get_process_frames() % 3 == z.id % 3:
		_ground(z)
	z.pos.y = move_toward(z.pos.y, z.gy, dt * 6.0)

# ------------------------------------------------------------ combat
## ray against active zombies: returns {z, dist, head} or {}
func ray_hit(from: Vector3, dir: Vector3, maxd: float) -> Dictionary:
	var best := {}
	var bd := maxd
	for z in zs:
		if z.state == S.DEAD:
			continue
		var c := z.pos + Vector3.UP * 1.0 * z.scl
		var t := (c - from).dot(dir)
		if t < 0.0 or t > bd:
			continue
		var closest := from + dir * t
		var off := closest - z.pos
		var r := 0.36 * z.scl
		var hor := Vector2(off.x, off.z).length()
		if hor < r and off.y > 0.0 and off.y < 1.85 * z.scl:
			bd = t
			best = {"z": z, "dist": t, "head": off.y > 1.45 * z.scl}
	return best

func damage(z: Z, amount: float, by: int, push: Vector3 = Vector3.ZERO) -> void:
	if z.state == S.DEAD:
		return
	z.hp -= amount
	if z.state != S.CHASE and by >= 0:
		_aggro(z, by)
	z.pos += push * 0.15
	if z.hp <= 0.0:
		_kill(z, by)
	else:
		sound.emit("hit", z.pos)

func _kill(z: Z, by: int) -> void:
	z.state = S.DEAD
	z.dead_t = 0.0
	z.speed = 0.0
	if z.src_i >= 0:
		horde.set_alive(z.src_k, z.src_i, false)
		killed.get_or_add(z.src_k, {})[z.src_i] = true
		horde_removed.emit(z.src_k, z.src_i)
	elif z.bkey != "":
		bkilled[z.bkey] = true
		building_cleared.emit(z.bkey)
	_play(z, "death")
	died.emit(z.pos, z.kind, by)
	sound.emit("die", z.pos)

## gunshots and screams pull zombies, including the horde far away
func noise(pos: Vector3, radius: float, who: int) -> void:
	for z in zs:
		if z.state == S.DEAD or z.state == S.CHASE:
			continue
		if z.pos.distance_to(pos) < radius:
			_aggro(z, who)
	# pull horde members inside the radius in as chasers
	var budget: int = MAX_ACTIVE - zs.size()
	if budget <= 0:
		return
	var c: Vector2i = world.key_of(pos)
	var rc := int(ceil(radius / Gen.CS))
	var p2 := Vector2(pos.x, pos.z)
	for dz in range(-rc, rc + 1):
		for dx in range(-rc, rc + 1):
			var k := c + Vector2i(dx, dz)
			if not horde.data.has(k):
				continue
			var buf: PackedFloat32Array = horde.data[k]
			var n := buf.size() / Horde.STRIDE
			var i := 0
			while i < n and budget > 0:
				var o := i * Horde.STRIDE
				if buf[o + 15] > 0.5:
					var h := Vector2(buf[o + 3], buf[o + 11])
					if h.distance_squared_to(p2) < radius * radius and not by_src.has(_skey(k, i)) and randf() < 0.5:
						var p := Horde.wander(h, buf[o + 12], buf[o + 13], clock)
						var z := Z.new()
						z.id = next_id
						next_id += 1
						z.kind = int(buf[o + 14])
						z.scl = buf[o]
						z.hp = KINDS[z.kind][0]
						z.state = S.FOLLOW
						z.src_k = k
						z.src_i = i
						z.home = h
						z.ph = buf[o + 12]
						z.sp = buf[o + 13]
						z.pos = Vector3(p.x, 0.05, p.y)
						z.gy = 0.05
						zs.append(z)
						by_src[_skey(k, i)] = z
						_aggro(z, who)
						z.goal = pos
						z.has_goal = true
						budget -= 1
				i += 1

# ------------------------------------------------------------ visuals
func _assign_models(cam: Vector3) -> void:
	var order := []
	for z in zs:
		var d := z.pos.distance_squared_to(cam)
		if d < 45.0 * 45.0:
			order.append([d, z])
	order.sort_custom(func(a, b): return a[0] < b[0])
	var keep := {}
	for i in min(order.size(), MAX_MODELS):
		keep[order[i][1]] = true
	for z in zs:
		if z.model and not keep.has(z):
			_free_model(z)
	for z in keep:
		if z.model == null:
			_give_model(z)

func _give_model(z: Z) -> void:
	var m: Node3D
	if model_pool.is_empty():
		m = ZModel.make(ZModel.skin_mats[0])
		add_child(m)
	else:
		m = model_pool.pop_back()
		m.visible = true
	var mesh: MeshInstance3D = m.find_children("*", "MeshInstance3D", true, false)[0]
	mesh.material_override = ZModel.skin_mats[z.kind]
	m.scale = Vector3.ONE * z.scl
	z.model = m
	z.anim = ""
	if z.state == S.DEAD:
		_play(z, "death")
		var ap: AnimationPlayer = m.get_meta("ap")
		ap.seek(ap.current_animation_length, true)

func _free_model(z: Z) -> void:
	z.model.visible = false
	model_pool.append(z.model)
	z.model = null

func _ap(z: Z) -> AnimationPlayer:
	return z.model.get_meta("ap")

func _play(z: Z, a: String) -> void:
	if z.model == null:
		z.anim = a
		return
	var ap := _ap(z)
	if z.anim == a and a != "attack":
		return
	z.anim = a
	ap.play(a, 0.15)

func _draw(dt: float) -> void:
	card_mat.set_shader_parameter("clock", clock)
	var mm := card_mm.multimesh
	var n := 0
	for z in zs:
		var show := z.state != S.FOLLOW or _near_player(z.pos) <= hide_r
		if z.model:
			z.model.visible = show
			z.model.position = z.pos
			z.model.rotation.y = z.yaw
			if z.state != S.DEAD and z.atk_t <= 0.6:
				var a := "idle"
				if z.speed > 2.4:
					a = "run"
				elif z.speed > 0.15:
					a = "walk"
				_play(z, a)
				var ap := _ap(z)
				if a == "walk":
					ap.speed_scale = clamp(z.speed / 1.1, 0.4, 1.6)
				elif a == "run":
					ap.speed_scale = clamp(z.speed / 4.5, 0.6, 1.5)
				else:
					ap.speed_scale = 1.0
			continue
		if not show or z.state == S.DEAD:
			continue
		mm.set_instance_transform(n, Transform3D(Basis().scaled(Vector3.ONE * z.scl), z.pos))
		var rate := 0.0
		if z.speed > 0.15:
			rate = 1.6 * z.speed / 1.2
		mm.set_instance_custom_data(n, Color(z.yaw, rate, float(z.kind), float(z.id % 7) / 7.0))
		n += 1
	mm.visible_instance_count = n

## ---------------------------------------------------------- LAN sync
func snapshot() -> PackedByteArray:
	var b := PackedByteArray()
	b.resize(zs.size() * 18 + 4)
	b.encode_u32(0, zs.size())
	var o := 4
	for z in zs:
		b.encode_u32(o, z.id)
		b.encode_float(o + 4, z.pos.x)
		b.encode_half(o + 8, z.pos.y)
		b.encode_float(o + 10, z.pos.z)
		b[o + 14] = int(fposmod(z.yaw, TAU) / TAU * 255.0)
		b[o + 15] = z.kind
		b[o + 16] = z.state | (16 if z.atk_t > 0.6 else 0)
		b[o + 17] = int(clamp(z.speed * 30.0, 0.0, 255.0))
		o += 18
	return b

func apply_snapshot(b: PackedByteArray) -> void:
	if b.size() < 4:
		return
	var n := b.decode_u32(0)
	var seen := {}
	var o := 4
	for j in n:
		if o + 18 > b.size():
			break
		var id := b.decode_u32(o)
		var p := Vector3(b.decode_float(o + 4), b.decode_half(o + 8), b.decode_float(o + 10))
		var z: Z = by_id.get(id)
		if z == null:
			z = Z.new()
			z.id = id
			z.pos = p
			zs.append(z)
			by_id[id] = z
		z.goal = p
		z.yaw = b[o + 14] / 255.0 * TAU
		z.kind = b[o + 15]
		z.scl = KINDS[z.kind][4]
		var st: int = b[o + 16]
		var was_dead := z.state == S.DEAD
		z.state = st & 15
		if st & 16 and z.atk_t <= 0.0:
			z.atk_t = 1.3
			_play(z, "attack")
		z.atk_t = max(0.0, z.atk_t - 0.08)
		if z.state == S.DEAD and not was_dead:
			_play(z, "death")
		z.speed = b[o + 17] / 30.0
		seen[id] = true
		o += 18
	var i := 0
	while i < zs.size():
		if not seen.has(zs[i].id):
			by_id.erase(zs[i].id)
			if zs[i].model:
				_free_model(zs[i])
			zs.remove_at(i)
		else:
			i += 1

func horde_gone(k: Vector2i, i: int) -> void:
	killed.get_or_add(k, {})[i] = true
	horde.set_alive(k, i, false)

func count_chasing() -> int:
	var c := 0
	for z in zs:
		if z.state == S.CHASE:
			c += 1
	return c
