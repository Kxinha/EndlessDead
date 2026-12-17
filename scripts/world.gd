## Streams chunk views around the local player for the level they stand on, answers grid
## questions (solid cells, line of sight) for every level, and keeps door / loot state.
extends Node2D

const Gen := preload("res://scripts/gen.gd")
const ChunkView := preload("res://scripts/chunkview.gd")
const Horde := preload("res://scripts/horde.gd")
const C := 32
const N := 64

var g: Gen
var views := {}            # Vector3i(cx, cz, z) -> ChunkView
var focus := Vector2.ZERO
var z := 0                 # level shown (local player)
var inside_bid = null      # building the local player is in (roof hidden)
var doors := {}            # door key -> {"a": angle, "hp": float, "broken": bool}
var door_cells := {}       # Vector3i(gx, gy, z) -> door key
var door_info := {}        # door key -> door dict from gen (with absolute cell coords)
var looted := {}           # container key -> true
var decals := {}           # Vector3i(cx, cz, z) -> Array of [kind, pos, rot, scale, color]
var horde: Node2D
var radius := 2
var lv := {}               # Vector3i(cx,cz,z) -> level dict with its doors registered
var lv_order: Array = []
var roof_tint := Color.WHITE
var broken_windows := {}   # Vector3i(gx, gy, z) -> true
var safe_center := Vector2(INF, INF)   # the start house: nobody spawns around it
signal door_moved(key: String)

func setup(seed_i: int) -> void:
	g = Gen.new(seed_i)
	horde = Horde.new()
	horde.name = "Horde"
	horde.world = self

func _process(_dt: float) -> void:
	_stream()

func chunk_of(p: Vector2) -> Vector2i:
	return Vector2i(floori(p.x / (C * N)), floori(p.y / (C * N)))

func cell_of(p: Vector2) -> Vector2i:
	return Vector2i(floori(p.x / C), floori(p.y / C))

func _stream() -> void:
	var k := chunk_of(focus)
	var want := {}
	var r := radius if z == 0 else 1
	for dy in range(-r, r + 1):
		for dx in range(-r, r + 1):
			want[Vector3i(k.x + dx, k.y + dy, z)] = true
			if z != 0:
				# the street stays visible, dimmed, below upper floors
				if z > 0:
					want[Vector3i(k.x + dx, k.y + dy, 0)] = true
	for key in views.keys():
		if not want.has(key):
			views[key].queue_free()
			views.erase(key)
	var made := 0
	for key in want:
		if views.has(key):
			continue
		if made >= 2:
			break    # spread chunk building over frames
		made += 1
		var L := level(key.x, key.y, key.z)
		var v := ChunkView.new()
		v.world = self
		v.L = L
		v.position = Vector2(key.x, key.y) * (C * N)
		add_child(v)
		v.build()
		views[key] = v
	for key in views:
		var v: Node2D = views[key]
		var on: bool = key.z == z
		v.visible = on or (z > 0 and key.z == 0)
		v.modulate = Color.WHITE if on else Color(0.3, 0.3, 0.34)
		v.z_index = 0 if on else -10
		v.set_active(on)
		if v.roofs:
			v.roofs.modulate = roof_tint

func ready_at(p: Vector2) -> bool:
	return views.has(Vector3i(chunk_of(p).x, chunk_of(p).y, z))

## level data, registering its doors once
func level(cx: int, cz: int, lz: int) -> Dictionary:
	var key := Vector3i(cx, cz, lz)
	var L = lv.get(key)
	if L != null:
		return L
	L = g.level(cx, cz, lz)
	lv[key] = L
	lv_order.append(key)
	if lv_order.size() > 1500:
		lv.erase(lv_order.pop_front())
	var dm := PackedByteArray()
	dm.resize(N * N)
	for d in L.doors:
		var dk: String = d.key
		var gx: int = cx * N + d.x
		var gy: int = cz * N + d.y
		door_info[dk] = {"gx": gx, "gy": gy, "horiz": d.horiz, "len": d.len, "z": lz, "front": d.front}
		if not doors.has(dk):
			# front doors start closed, inside doors are half the time open
			var open := 0.0 if d.front or g.ri(gx, gy, 77, 2) == 0 else (PI * 0.5 if g.ri(gx, gy, 78, 2) == 0 else -PI * 0.5)
			doors[dk] = {"a": open, "hp": 100.0, "broken": false}
		for i in d.len:
			var c := Vector3i(gx + (i if d.horiz else 0), gy + (0 if d.horiz else i), lz)
			door_cells[c] = dk
			dm[(d.y + (0 if d.horiz else i)) * N + d.x + (i if d.horiz else 0)] = 1
	L["dmask"] = dm
	return L

func door_closed(dk: String) -> bool:
	var d: Dictionary = doors[dk]
	return not d.broken and abs(d.a) < 0.35

## cell test used by players, zombies, bullets. kind: 0 free, 1 wall, 2 window, 3 object, 4 closed door
func cell(gx: int, gy: int, lz: int) -> int:
	var cx := gx >> 6
	var cz := gy >> 6
	var key := Vector3i(cx, cz, lz)
	var L = lv.get(key)
	if L == null:
		L = level(cx, cz, lz)
	var i := (gy & 63) * N + (gx & 63)
	var k: int = L.block[i]
	if k == 0:
		if L.dmask[i] == 1:
			var dk = door_cells.get(Vector3i(gx, gy, lz))
			if dk != null and door_closed(dk):
				return 4
		if lz != 0 and L.floor[i] == 0:
			return 1     # no floor up here: outside the building
	return k

func floor_at(p: Vector2, lz: int) -> int:
	var c := cell_of(p)
	var cx := floori(float(c.x) / N)
	var cz := floori(float(c.y) / N)
	var L := level(cx, cz, lz)
	return L.floor[(c.y - cz * N) * N + (c.x - cx * N)]

func solid(p: Vector2, lz: int) -> bool:
	var c := cell_of(p)
	return cell(c.x, c.y, lz) != 0

## circle (radius r px) against the grid: returns the corrected position after moving from a to b
func slide(a: Vector2, b: Vector2, r: float, lz: int) -> Vector2:
	var p := a
	var nx := Vector2(b.x, p.y)
	if not _box_hit(nx, r, lz):
		p = nx
	var ny := Vector2(p.x, b.y)
	if not _box_hit(ny, r, lz):
		p = ny
	return p

func _box_hit(p: Vector2, r: float, lz: int) -> bool:
	var x0 := floori((p.x - r) / C)
	var x1 := floori((p.x + r) / C)
	var y0 := floori((p.y - r) / C)
	var y1 := floori((p.y + r) / C)
	for y in range(y0, y1 + 1):
		for x in range(x0, x1 + 1):
			if cell(x, y, lz) != 0:
				return true
	return false

## grid ray (DDA). sight=true lets windows through. Returns the free distance in px.
func ray(a: Vector2, b: Vector2, lz: int, sight: bool = true) -> float:
	var d := b - a
	var len := d.length()
	if len < 1.0:
		return len
	var dir := d / len
	var cxy := cell_of(a)
	var step := Vector2i(1 if dir.x > 0 else -1, 1 if dir.y > 0 else -1)
	var tmax := Vector2(INF, INF)
	var tdel := Vector2(INF, INF)
	if dir.x != 0.0:
		var nx := (cxy.x + (1 if dir.x > 0 else 0)) * C
		tmax.x = (nx - a.x) / dir.x
		tdel.x = C / abs(dir.x)
	if dir.y != 0.0:
		var ny := (cxy.y + (1 if dir.y > 0 else 0)) * C
		tmax.y = (ny - a.y) / dir.y
		tdel.y = C / abs(dir.y)
	var t := 0.0
	for i in 400:
		if tmax.x < tmax.y:
			t = tmax.x
			tmax.x += tdel.x
			cxy.x += step.x
		else:
			t = tmax.y
			tmax.y += tdel.y
			cxy.y += step.y
		if t >= len:
			return len
		var k := cell(cxy.x, cxy.y, lz)
		if k == 1 or k == 4 or (k == 2 and not sight):
			return t
	return len

func clear_line(a: Vector2, b: Vector2, lz: int, sight: bool = true) -> bool:
	return ray(a, b, lz, sight) >= a.distance_to(b) - 1.0

## building index at a world point on a level (or null)
func building_at(p: Vector2, lz: int):
	var c := cell_of(p)
	var cx := floori(float(c.x) / N)
	var cz := floori(float(c.y) / N)
	var L := level(cx, cz, lz)
	var bi: int = L.inside[(c.y - cz * N) * N + (c.x - cx * N)]
	if bi == 0:
		return null
	return g.buildings(cx, cz)[bi - 1]

## stair under p: {dir, bid} or null
func stair_at(p: Vector2, lz: int):
	var c := cell_of(p)
	var cx := floori(float(c.x) / N)
	var cz := floori(float(c.y) / N)
	var L := level(cx, cz, lz)
	var lc := Vector2i(c.x - cx * N, c.y - cz * N)
	for s in L.stairs:
		if s.r.has_point(lc):
			return s
	return null

## room under p: {r, type, bid} (r in chunk cells) or null
func room_at(p: Vector2, lz: int):
	var c := cell_of(p)
	var cx := floori(float(c.x) / N)
	var cz := floori(float(c.y) / N)
	var L := level(cx, cz, lz)
	var lc := Vector2i(c.x - cx * N, c.y - cz * N)
	for r in L.rooms:
		if r.r.has_point(lc) and r.type != "corridor" and r.type != "hall":
			return r
	for r in L.rooms:
		if r.r.has_point(lc):
			return r
	return null

## ------------------------------------------------------------------ doors
func door_px(dk: String) -> Rect2:
	var i: Dictionary = door_info[dk]
	return Rect2(Vector2(i.gx, i.gy) * C, Vector2(i.len if i.horiz else 1, 1 if i.horiz else i.len) * C)

## push a door open away from `from` (player or zombie position). Returns true if it moved.
func push_door(dk: String, from: Vector2) -> bool:
	var d: Dictionary = doors[dk]
	if d.broken or not door_closed(dk):
		return false
	var i: Dictionary = door_info[dk]
	var r := door_px(dk)
	var c := r.get_center()
	var side: float
	if i.horiz:
		side = 1.0 if from.y < c.y else -1.0
	else:
		side = -1.0 if from.x < c.x else 1.0
	d.a = PI * 0.5 * side
	door_moved.emit(dk)
	_refresh_door(dk)
	return true

func level_for_key(dk: String) -> void:
	var p := dk.split(",")
	if p.size() == 5:
		level(int(p[0]), int(p[1]), int(p[2]))

func set_door(dk: String, a: float, broken: bool = false) -> void:
	if not doors.has(dk):
		return
	doors[dk].a = a
	doors[dk].broken = broken
	_refresh_door(dk)

func close_door(dk: String) -> void:
	doors[dk].a = 0.0
	door_moved.emit(dk)
	_refresh_door(dk)

func _refresh_door(dk: String) -> void:
	var i: Dictionary = door_info[dk]
	var cx := floori(float(i.gx) / N)
	var cz := floori(float(i.gy) / N)
	var v = views.get(Vector3i(cx, cz, i.z))
	if v:
		v.update_door(dk)

func door_near(p: Vector2, lz: int, r: float) -> String:
	var c := cell_of(p)
	var best := ""
	var bd := r
	for dy in range(-2, 3):
		for dx in range(-2, 3):
			var dk = door_cells.get(Vector3i(c.x + dx, c.y + dy, lz))
			if dk != null:
				var dd := door_px(dk).get_center().distance_to(p)
				if dd < bd:
					bd = dd
					best = dk
	return best

## ------------------------------------------------------------------ decals (blood, corpses)
func add_decal(p: Vector2, lz: int, kind: int, rot: float, sc: float, col: Color) -> void:
	var k := Vector3i(chunk_of(p).x, chunk_of(p).y, lz)
	var list: Array = decals.get_or_add(k, [])
	list.append([kind, p - Vector2(k.x, k.y) * (C * N), rot, sc, col])
	if list.size() > 700:
		list.pop_front()
	var v = views.get(k)
	if v:
		v.decals_changed()

## ------------------------------------------------------------------ containers
func container_near(p: Vector2, lz: int, r: float):
	var k := chunk_of(p)
	var best = null
	var bd := r
	for dy in range(-1, 2):
		for dx in range(-1, 2):
			var L := level(k.x + dx, k.y + dy, lz)
			var o := Vector2(k.x + dx, k.y + dy) * (C * N)
			for ob in L.objs:
				if ob[5] == "" or looted.has(ob[5]):
					continue
				var rc := Rect2(o + Vector2(ob[1], ob[2]) * C, Vector2(ob[6], ob[7]) * C)
				var d = rc.grow(4).get_center().distance_to(p) - min(rc.size.x, rc.size.y) * 0.5
				if d < bd:
					bd = d
					best = [ob, rc]
	return best

func redraw_at(p: Vector2, lz: int) -> void:
	var k := chunk_of(p)
	var v = views.get(Vector3i(k.x, k.y, lz))
	if v:
		v.walls_changed()
