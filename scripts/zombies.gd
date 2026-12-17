## Active zombies near players: sight, hearing, chase with a flow field (doors, rooms),
## door bashing, lunge + bite, knockdowns. Drawn in one pass, only where sight reaches.
extends Node2D

const C := 32
const N := 64
const Horde := preload("res://scripts/horde.gd")
enum S { IDLE, ALERT, CHASE, DOWN }
# hp, speed px/s, chase speed, bite dmg, scale, name, tint
const KINDS := [
	[1.0, 40.0, 95.0, 34.0, 1.0, "Walker", Color(1, 1, 1)],
	[1.0, 36.0, 85.0, 34.0, 1.0, "Walker", Color(0.9, 0.95, 0.9)],
	[1.0, 55.0, 230.0, 30.0, 0.95, "Runner", Color(1.0, 0.92, 0.85)],
	[3.0, 30.0, 80.0, 50.0, 1.3, "Brute", Color(0.75, 0.8, 0.7)],
	[10.0, 35.0, 150.0, 75.0, 1.75, "Mutant", Color(1.0, 0.55, 0.5)],
	[1.0, 40.0, 110.0, 25.0, 0.97, "Screamer", Color(1.3, 1.25, 1.25)],
	[1.0, 30.0, 250.0, 30.0, 0.75, "Lurker", Color(0.7, 0.65, 0.8)],
	[2.0, 38.0, 100.0, 40.0, 1.0, "Burnt", Color(0.45, 0.32, 0.28)],
]
var MAX_ACTIVE := 220

class Z:
	var id := 0
	var pos := Vector2.ZERO
	var lz := 0
	var rot := 0.0
	var kind := 0
	var hp := 1.0
	var state := 0
	var target := -1
	var goal := Vector2.ZERO
	var think := 0.0
	var wind := 0.0
	var cool := 0.0
	var down := 0.0
	var key := ""          # "h:kx:ky:i" horde, "b:..." building
	var anim := 0.0
	var bash := 0.0
	var see := false
	var scream := 0.0
	var push := Vector2.ZERO
	var snd := 0.0
	var win := 0

var world
var game
var zs: Array = []
var by_key := {}
var next_id := 1
var players: Array = []        # [{pos, z, alive, noise, flash, aim}]
var fields := {}               # player index -> [origin cell, PackedInt32Array, z]
var field_t := 0.0
var scan_t := 0.0
var puppet := false            # LAN guests only draw the host's zombies
var bkilled := {}              # building spawn key -> true
var visited := {}              # building/level keys already populated this session
var rng := RandomNumberGenerator.new()
var frame := 0
var prof := {"think": 0.0, "move": 0.0, "all": 0.0}
var pt := 0
var pm := 0
var tex: Texture2D
var night := 0.0
signal hurt(pi: int, dmg: float, from: Vector2)
signal sound(kind: String, pos: Vector2, z: int)
signal died(z: Z, by: int)

func _ready() -> void:
	MAX_ACTIVE = 130 if int(Lib.opt.hview) <= 3 else 220
	tex = Lib.sprite("chars/zombie1_hold")
	var m := CanvasItemMaterial.new()
	m.light_mode = CanvasItemMaterial.LIGHT_MODE_LIGHT_ONLY
	material = m
	z_index = 9

func spawn(pos: Vector2, lz: int, kind: int, key: String) -> Z:
	var z := Z.new()
	z.id = next_id
	next_id += 1
	z.pos = pos
	z.lz = lz
	z.kind = kind
	z.hp = KINDS[kind][0]
	z.key = key
	z.rot = rng.randf() * TAU
	z.goal = pos
	z.think = rng.randf() * 0.3
	zs.append(z)
	by_key[key] = z
	return z

func remove(z: Z) -> void:
	zs.erase(z)
	by_key.erase(z.key)

## ------------------------------------------------------------------ activation
func _activate() -> void:
	var h = world.horde
	for pi in players.size():
		var p = players[pi]
		if not p.alive or p.z != 0:
			continue
		for e in h.near(p.pos, h.hide_r):
			var key := "h:%d:%d:%d" % [e[0].x, e[0].y, e[1]]
			if by_key.has(key) or zs.size() >= MAX_ACTIVE:
				continue
			if world.solid(e[2], 0):
				continue
			h.set_alive(e[0], e[1], false, false)
			spawn(e[2], 0, e[3], key)
	# zombies waiting inside buildings
	for pi in players.size():
		var p = players[pi]
		if not p.alive:
			continue
		_populate(p.pos, p.z)

func _populate(pos: Vector2, lz: int) -> void:
	var k: Vector2i = world.chunk_of(pos)
	for dy in range(-1, 2):
		for dx in range(-1, 2):
			var kk := k + Vector2i(dx, dy)
			var L: Dictionary = world.level(kk.x, kk.y, lz)
			for ri in L.rooms.size():
				var rm: Dictionary = L.rooms[ri]
				var vk := "%d,%d,%d,%d" % [kk.x, kk.y, lz, ri]
				if visited.has(vk):
					continue
				var rr := Rect2(Vector2(kk) * (C * N) + Vector2(rm.r.position) * C, Vector2(rm.r.size) * C)
				if rr.grow(C * 18).has_point(pos) == false:
					continue
				visited[vk] = true
				if game.safe_bid != null and rm.bid == game.safe_bid and lz == 0:
					continue
				if lz == 0 and rr.get_center().distance_to(world.safe_center) < 900.0:
					continue    # the neighbours of the start house are empty too
				var g = world.g
				var n := 0
				var r: float = g.rf(kk.x * 7 + ri, kk.y * 3 + lz, 990)
				match rm.type:
					"basement": n = 1 + int(r * 3.0)
					"corridor", "hall": n = 0 if r < 0.5 else 1 + int(r * 2.0)
					"warehouse": n = 2 + int(r * 4.0)
					_: n = 1 if r < 0.45 else 0
				for j in n:
					var key := "b:%s:%d" % [vk, j]
					if bkilled.has(key) or by_key.has(key) or zs.size() >= MAX_ACTIVE:
						continue
					var cpos := Vector2i(rm.r.position.x + 1 + g.ri(kk.x + j, kk.y + ri, 991 + lz, max(1, rm.r.size.x - 2)),
						rm.r.position.y + 1 + g.ri(kk.x, kk.y + j + ri, 992 + lz, max(1, rm.r.size.y - 2)))
					var wp := Vector2(kk) * (C * N) + (Vector2(cpos) + Vector2(0.5, 0.5)) * C
					if world.solid(wp, lz):
						continue
					var kr: float = g.rf(kk.x + j, kk.y + ri * 3, 993 + lz)
					var kind := 0
					if rm.type == "basement":
						kind = 6 if kr < 0.45 else (3 if kr < 0.6 else 0)
					else:
						kind = 0 if kr < 0.55 else (1 if kr < 0.75 else (2 if kr < 0.88 else (7 if kr < 0.95 else 3)))
					var z := spawn(wp, lz, kind, key)
					z.state = S.IDLE

func _deactivate() -> void:
	for z in zs.duplicate():
		if z.state == S.CHASE:
			continue
		var near := false
		for p in players:
			if p.alive and p.z == z.lz and p.pos.distance_to(z.pos) < world.horde.hide_r + 260.0:
				near = true
				break
		if near:
			continue
		if z.key.begins_with("h:"):
			var parts: PackedStringArray = z.key.split(":")
			world.horde.set_alive(Vector2i(int(parts[1]), int(parts[2])), int(parts[3]), true, false)
		remove(z)

## ------------------------------------------------------------------ main loop
func step(dt: float) -> void:
	if puppet:
		_puppet_step(dt)
		queue_redraw()
		return
	scan_t -= dt
	if scan_t <= 0.0:
		scan_t = 0.25
		_activate()
		_deactivate()
	field_t -= dt
	if field_t <= 0.0:
		field_t = 0.4
		_fields()
	var t0 := Time.get_ticks_usec()
	# separation grid
	var grid := {}
	for z in zs:
		var c := Vector2i(floori(z.pos.x / 48.0), floori(z.pos.y / 48.0))
		grid.get_or_add(c, []).append(z)
	frame += 1
	for z in zs:
		# idle zombies far from everyone think and walk at half rate
		if z.state == S.IDLE and (z.id + frame) % 2 == 0 and _far(z):
			continue
		var d2 := dt * (2.0 if z.state == S.IDLE and _far(z) else 1.0)
		var ta := Time.get_ticks_usec()
		_think(z, d2)
		var tb := Time.get_ticks_usec()
		_move(z, d2, grid)
		pt += tb - ta
		pm += Time.get_ticks_usec() - tb
	prof.think = lerp(float(prof.think), float(pt), 0.1)
	prof.move = lerp(float(prof.move), float(pm), 0.1)
	prof.all = lerp(float(prof.all), float(Time.get_ticks_usec() - t0), 0.1)
	pt = 0
	pm = 0
	queue_redraw()

func _far(z: Z) -> bool:
	for p in players:
		if p.alive and p.pos.distance_squared_to(z.pos) < 810000.0:
			return false
	return true

func _think(z: Z, dt: float) -> void:
	z.cool = max(0.0, z.cool - dt)
	z.anim += dt
	if z.state == S.DOWN:
		z.down -= dt
		if z.down <= 0.0:
			z.state = S.CHASE if z.target >= 0 else S.IDLE
		return
	z.think -= dt
	if z.think > 0.0:
		return
	z.think = 0.18 + rng.randf() * 0.1
	# sight
	var best := -1
	var bd := 1e9
	for pi in players.size():
		var p = players[pi]
		if not p.alive or p.z != z.lz:
			continue
		var d: float = p.pos.distance_to(z.pos)
		var sight = lerp(560.0, 260.0, night) * (0.55 if p.sneak else 1.0)
		if p.flash:
			sight = max(sight, 520.0)
		if d > sight and not (z.state == S.CHASE and z.target == pi and d < 900.0):
			continue
		if d < bd and world.clear_line(z.pos, p.pos, z.lz, true):
			bd = d
			best = pi
	z.see = best >= 0
	if best >= 0:
		if z.state != S.CHASE:
			z.snd = 0.0
			if z.kind == 5 and z.scream <= 0.0:
				z.scream = 12.0
				sound.emit("scream", z.pos, z.lz)
				noise(z.pos, 900.0, z.lz)
			else:
				sound.emit("chase", z.pos, z.lz)
		z.state = S.CHASE
		z.target = best
		z.goal = players[best].pos
	elif z.state == S.CHASE:
		# lost sight: follow the flow field of the target for a while
		if z.target < 0 or z.target >= players.size() or not players[z.target].alive or players[z.target].z != z.lz:
			z.state = S.ALERT
		elif players[z.target].pos.distance_to(z.pos) > 1400.0:
			z.state = S.ALERT
	z.scream = max(0.0, z.scream - 0.2)
	if z.state == S.IDLE and rng.randf() < 0.04:
		z.goal = z.pos + Vector2(rng.randf_range(-120, 120), rng.randf_range(-120, 120))
	z.snd -= 0.2
	if z.snd <= 0.0:
		z.snd = rng.randf_range(4.0, 11.0)
		sound.emit("groan", z.pos, z.lz)

func _dir_field(z: Z) -> Vector2:
	var f = fields.get(z.target)
	if f == null or f[2] != z.lz:
		return Vector2.ZERO
	var org: Vector2i = f[0]
	var arr: PackedInt32Array = f[1]
	var W: int = f[3]
	var c: Vector2i = world.cell_of(z.pos) - org
	if c.x < 1 or c.y < 1 or c.x >= W - 1 or c.y >= W - 1:
		return Vector2.ZERO
	var here: int = arr[c.y * W + c.x]
	var best := here
	var bv := Vector2.ZERO
	for d in [Vector2i(1, 0), Vector2i(-1, 0), Vector2i(0, 1), Vector2i(0, -1), Vector2i(1, 1), Vector2i(-1, 1), Vector2i(1, -1), Vector2i(-1, -1)]:
		var n = c + d
		var v: int = arr[n.y * W + n.x]
		if v >= 0 and (best < 0 or v < best):
			# no corner cutting through walls
			if d.x != 0 and d.y != 0 and (arr[c.y * W + n.x] < 0 or arr[n.y * W + c.x] < 0):
				continue
			best = v
			bv = Vector2(d)
	return bv.normalized()

func _move(z: Z, dt: float, grid: Dictionary) -> void:
	var k: Array = KINDS[z.kind]
	var want := Vector2.ZERO
	var spd: float = k[1]
	if z.state == S.DOWN:
		z.push = z.push.lerp(Vector2.ZERO, dt * 6.0)
		z.pos = world.slide(z.pos, z.pos + z.push * dt, 12.0, z.lz)
		return
	if z.state == S.CHASE and z.target >= 0 and z.target < players.size():
		var p = players[z.target]
		spd = k[2] * (1.15 if night > 0.5 else 1.0)
		var d: float = p.pos.distance_to(z.pos)
		if z.see:
			want = (p.pos - z.pos).normalized()
			z.goal = p.pos
		else:
			want = _dir_field(z)
			if want == Vector2.ZERO:
				want = (z.goal - z.pos).normalized() if z.goal.distance_to(z.pos) > 20.0 else Vector2.ZERO
		# bite
		if d < 44.0 and z.wind <= 0.0 and z.cool <= 0.0 and p.alive:
			z.wind = 0.38 if z.kind != 4 else 0.55
		if z.wind > 0.0:
			z.wind -= dt
			spd *= 0.35
			if z.wind <= 0.0:
				z.cool = 0.9
				if p.pos.distance_to(z.pos) < 58.0 and p.alive:
					hurt.emit(z.target, k[3], z.pos)
					sound.emit("bite", z.pos, z.lz)
	elif z.state == S.ALERT:
		spd = k[1] * 1.6
		if z.goal.distance_to(z.pos) > 24.0:
			want = (z.goal - z.pos).normalized()
		else:
			z.state = S.IDLE
	else:
		if z.goal.distance_to(z.pos) > 16.0:
			want = (z.goal - z.pos).normalized()
	# separation
	var sep := Vector2.ZERO
	var c := Vector2i(floori(z.pos.x / 48.0), floori(z.pos.y / 48.0))
	var seen := 0
	for dy in range(-1, 2):
		for dx in range(-1, 2):
			var cellz = grid.get(c + Vector2i(dx, dy))
			if cellz == null:
				continue
			for o in cellz:
				if o == z or o.lz != z.lz:
					continue
				seen += 1
				if seen > 10:
					break    # in a crowd a few neighbours are enough
				var dv: Vector2 = z.pos - o.pos
				var dl2 := dv.length_squared()
				if dl2 < 676.0 and dl2 > 0.0001:
					var dl := sqrt(dl2)
					sep += dv / dl * (26.0 - dl)
	var vel := want * spd + sep * 4.0 + z.push
	z.push = z.push.lerp(Vector2.ZERO, dt * 5.0)
	if want != Vector2.ZERO:
		z.rot = lerp_angle(z.rot, want.angle(), min(1.0, dt * 8.0))
	var np: Vector2 = world.slide(z.pos, z.pos + vel * dt, 12.0, z.lz)
	# blocked by a closed door: bash it
	z.bash -= dt
	if want != Vector2.ZERO and z.bash <= 0.0 and np.distance_to(z.pos) < spd * dt * 0.3:
		var dk: String = world.door_near(z.pos + want * 30.0, z.lz, 44.0)
		z.bash = 0.4
		if dk != "" and world.door_closed(dk):
			if true:
				z.bash = 0.9
				var d: Dictionary = world.doors[dk]
				d.hp -= 9.0 if z.kind != 4 else 40.0
				sound.emit("door_bang", z.pos, z.lz)
				noise(z.pos, 260.0, z.lz)
				if d.hp <= 0.0:
					world.set_door(dk, d.a, true)
					game.door_broken(dk)
		elif z.state == S.CHASE:
			# a window between it and you: smash the glass, then climb through
			var wc: Vector2i = world.cell_of(z.pos + want * 28.0)
			if world.cell(wc.x, wc.y, z.lz) == 2:
				z.bash = 0.7
				var wk := Vector3i(wc.x, wc.y, z.lz)
				if not world.broken_windows.has(wk):
					z.win += 1
					sound.emit("door_bang", z.pos, z.lz)
					if z.win >= 3:
						world.broken_windows[wk] = true
						world.redraw_at(Vector2(wc) * C, z.lz)
						sound.emit("glass", z.pos, z.lz)
						noise(z.pos, 400.0, z.lz)
						if game.net:
							game.net.send_window(wc.x, wc.y, z.lz)
				else:
					var horiz: bool = world.cell(wc.x - 1, wc.y, z.lz) in [1, 2] or world.cell(wc.x + 1, wc.y, z.lz) in [1, 2]
					var cc := (Vector2(wc) + Vector2(0.5, 0.5)) * C
					var side := Vector2(0, signf(cc.y - z.pos.y)) if horiz else Vector2(signf(cc.x - z.pos.x), 0)
					var land := cc + side * C * 1.3
					if not world._box_hit(land, 12.0, z.lz):
						np = land
						z.down = 0.0
	z.pos = np

## ------------------------------------------------------------------ fields (BFS on the grid around each chasing target)
func _fields() -> void:
	var need := {}
	for z in zs:
		if z.state == S.CHASE and not z.see and z.target >= 0:
			need[z.target] = true
	fields.clear()
	for pi in need:
		if pi >= players.size():
			continue
		var p = players[pi]
		fields[pi] = _bfs(p.pos, p.z, 36)

func _bfs(pos: Vector2, lz: int, rad: int) -> Array:
	var W := rad * 2 + 1
	var org: Vector2i = world.cell_of(pos) - Vector2i(rad, rad)
	var blk := PackedByteArray()
	blk.resize(W * W)
	# copy block arrays of the touched chunks
	var k0: Vector2i = Vector2i(floori(float(org.x) / N), floori(float(org.y) / N))
	var k1: Vector2i = Vector2i(floori(float(org.x + W - 1) / N), floori(float(org.y + W - 1) / N))
	for cy in range(k0.y, k1.y + 1):
		for cx in range(k0.x, k1.x + 1):
			var L: Dictionary = world.level(cx, cy, lz)
			var bk: PackedByteArray = L.block
			var fl: PackedByteArray = L.floor
			for ly in N:
				var wy := cy * N + ly - org.y
				if wy < 0 or wy >= W:
					continue
				for lx in N:
					var wx := cx * N + lx - org.x
					if wx < 0 or wx >= W:
						continue
					var v := bk[ly * N + lx]
					if v == 2:
						v = 1
					if lz != 0 and fl[ly * N + lx] == 0:
						v = 1
					blk[wy * W + wx] = v
			for d in L.doors:
				if world.door_closed(d.key):
					for i in d.len:
						var wx: int = cx * N + d.x + (i if d.horiz else 0) - org.x
						var wy: int = cy * N + d.y + (0 if d.horiz else i) - org.y
						if wx >= 0 and wy >= 0 and wx < W and wy < W:
							blk[wy * W + wx] = 5   # door: passable for the field (they bash it)
	var dist := PackedInt32Array()
	dist.resize(W * W)
	dist.fill(-1)
	var q := PackedInt32Array()
	var s := rad * W + rad
	dist[s] = 0
	q.append(s)
	var h := 0
	while h < q.size():
		var c := q[h]
		h += 1
		var cx := c % W
		var cy := c / W
		var dv := dist[c] + 1
		for o in [-1, 1, -W, W]:
			var n = c + o
			if n < 0 or n >= W * W:
				continue
			if (o == -1 and cx == 0) or (o == 1 and cx == W - 1):
				continue
			if dist[n] >= 0:
				continue
			var b := blk[n]
			if b != 0 and b != 5:
				continue
			dist[n] = dv
			q.append(n)
	return [org, dist, lz, W]

## ------------------------------------------------------------------ events
func noise(pos: Vector2, radius: float, lz: int) -> void:
	if puppet:
		if game.net:
			game.net.send_noise(pos, radius, lz)
		return
	for z in zs:
		if z.lz != lz or z.state == S.CHASE or z.state == S.DOWN:
			continue
		var d = z.pos.distance_to(pos)
		if d < radius:
			# walls muffle: half range through walls
			if d > radius * 0.5 and not world.clear_line(z.pos, pos, lz, true):
				continue
			z.state = S.ALERT
			z.goal = pos + Vector2(rng.randf_range(-40, 40), rng.randf_range(-40, 40))
	# far horde instances drift toward big noises: wake them into active zombies
	if radius > 700.0 and lz == 0:
		var h = world.horde
		var added := 0
		for e in h.near(pos, min(radius, h.hide_r + 500.0)):
			if added > 40 or zs.size() >= MAX_ACTIVE:
				break
			var key := "h:%d:%d:%d" % [e[0].x, e[0].y, e[1]]
			if by_key.has(key) or world.solid(e[2], 0):
				continue
			h.set_alive(e[0], e[1], false, false)
			var z := spawn(e[2], 0, e[3], key)
			z.state = S.ALERT
			z.goal = pos
			added += 1

## dmg in "walker hits"; knock: fall down; returns true if it died
func damage(z: Z, dmg: float, by: int, push: Vector2, knock: bool) -> bool:
	z.hp -= dmg
	z.push = push
	if z.hp <= 0.0:
		kill(z, by, push)
		return true
	if knock and z.kind != 4 and z.kind != 3:
		z.state = S.DOWN
		z.down = 2.2
	elif knock:
		z.wind = 0.0
	z.target = by if by >= 0 else z.target
	if z.state != S.DOWN:
		z.state = S.CHASE
	return false

func kill(z: Z, by: int, push: Vector2) -> void:
	if z.key.begins_with("h:"):
		var parts: PackedStringArray = z.key.split(":")
		world.horde.set_alive(Vector2i(int(parts[1]), int(parts[2])), int(parts[3]), false, true)
	elif z.key.begins_with("b:"):
		bkilled[z.key] = true
	remove(z)
	died.emit(z, by)

func downed_near(p: Vector2, lz: int, r: float) -> Z:
	var best: Z = null
	var bd := r
	for z in zs:
		if z.lz == lz and z.state == S.DOWN:
			var d = z.pos.distance_to(p)
			if d < bd:
				bd = d
				best = z
	return best

## ------------------------------------------------------------------ LAN snapshot (host -> guests)
func snapshot(lz_filter: int = 999) -> PackedByteArray:
	var b := StreamPeerBuffer.new()
	for z in zs:
		b.put_32(z.id)
		b.put_float(z.pos.x)
		b.put_float(z.pos.y)
		b.put_8(z.lz)
		b.put_8(z.kind)
		b.put_8(z.state)
		b.put_8(int(fposmod(z.rot, TAU) / TAU * 255.0))
	return b.data_array

func apply_snapshot(data: PackedByteArray) -> void:
	var b := StreamPeerBuffer.new()
	b.data_array = data
	var seen := {}
	while b.get_position() + 16 <= data.size():
		var id := b.get_32()
		var x := b.get_float()
		var y := b.get_float()
		var lz := b.get_8()
		var kind := b.get_u8()
		var st := b.get_u8()
		var rot := b.get_u8() / 255.0 * TAU
		seen[id] = true
		var z: Z = by_key.get("n:%d" % id)
		if z == null:
			z = spawn(Vector2(x, y), lz, kind, "n:%d" % id)
		z.goal = Vector2(x, y)
		z.lz = lz
		z.state = st
		z.rot = rot
	for z in zs.duplicate():
		if not seen.has(int(z.key.substr(2))):
			remove(z)

func _puppet_step(dt: float) -> void:
	for z in zs:
		z.anim += dt
		z.pos = z.pos.lerp(z.goal, min(1.0, dt * 12.0))

## ------------------------------------------------------------------ drawing
func _draw() -> void:
	var lz: int = world.z
	for z in zs:
		if z.lz != lz:
			continue
		var k: Array = KINDS[z.kind]
		var sc: float = k[4]
		var col: Color = k[6]
		if z.state == S.DOWN:
			draw_set_transform(z.pos, z.rot + PI * 0.5, Vector2(sc, sc) * 0.95)
			draw_texture(tex, -tex.get_size() * 0.5, col.darkened(0.35))
		else:
			var bob := sin(z.anim * (14.0 if z.state == S.CHASE else 6.0)) * 0.08
			var lunge := 10.0 if z.wind > 0.0 else 0.0
			draw_set_transform(z.pos + Vector2.from_angle(z.rot) * lunge, z.rot + bob, Vector2(sc, sc))
			draw_texture(tex, -tex.get_size() * 0.5, col)
	draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)
