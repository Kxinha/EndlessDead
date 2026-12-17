## Deterministic infinite 2D world on a grid. No nodes, only data.
## 1 cell = 32 px = 0.5 m. A chunk is 64x64 cells (32 m), a city block with a road along
## its west and north border. Levels: 0 street, -1 basements, 1.. upper floors.
extends RefCounted

const C := 32             # px per cell
const N := 64             # cells per chunk side
const CPX := C * N        # px per chunk
const ROAD := 12          # road cells at the west/north border
const WALK := 3           # sidewalk cells

enum B { DOWNTOWN, CITY, SUBURB, INDUSTRIAL, FOREST, FARM }
const BIOME_NAMES := ["Downtown", "City", "Suburbs", "Industrial", "Forest", "Farmland"]
# zombies roaming outdoors per chunk, before the density option
const HORDE := [700, 420, 120, 260, 30, 50]

# floor materials
enum F { VOID, GRASS, ASPHALT, WALK, WOOD, TILES, CARPET, CONCRETE, BASEMENT, DIRT, GRAVEL, FOREST, PLANKS, METAL, LEAVES, STAIRS }
# cell blockers
enum K { FREE, WALL, WINDOW, OBJ }

var seed_i := 1337
var n_urban := FastNoiseLite.new()
var n_kind := FastNoiseLite.new()
var cache := {}           # Vector3i(cx, cz, z) -> level dict (small LRU)
var order: Array = []

func _init(s: int = 1337) -> void:
	seed_i = s
	n_urban.seed = s
	n_urban.frequency = 1.0 / 900.0
	n_urban.fractal_octaves = 3
	n_kind.seed = s * 7 + 3
	n_kind.frequency = 1.0 / 600.0

static func hash3(s: int, x: int, y: int, z: int) -> int:
	var h: int = s * 0x9E3779B1 + x * 374761393 + y * 668265263 + z * 1442695041
	h = (h ^ (h >> 15)) * 0x2C1B3C6D
	h = (h ^ (h >> 12)) * 0x297A2D39
	h = h ^ (h >> 15)
	return h & 0x7fffffff

func rf(x: int, y: int, z: int) -> float:
	return float(hash3(seed_i, x, y, z)) / 2147483647.0

func ri(x: int, y: int, z: int, n: int) -> int:
	return hash3(seed_i, x, y, z) % max(n, 1)

func biome(cx: int, cz: int) -> int:
	if abs(cx) <= 1 and abs(cz) <= 1:
		return B.SUBURB
	var wx := (cx + 0.5) * 32.0
	var wz := (cz + 0.5) * 32.0
	var u := n_urban.get_noise_2d(wx, wz)
	var k := n_kind.get_noise_2d(wx, wz)
	var d := Vector2(wx, wz).length()
	u += 0.22 * clamp(1.0 - d / 1500.0, 0.0, 1.0) * (1.0 if d > 160.0 else 0.0)
	if u > 0.3:
		return B.DOWNTOWN
	if u > 0.1:
		return B.INDUSTRIAL if k > 0.35 else B.CITY
	if u > -0.14:
		return B.SUBURB
	if u > -0.3:
		return B.FARM if k > 0.0 else B.SUBURB
	return B.FOREST if k < 0.25 else B.FARM

## buildings of a chunk: {x, y, w, h (cells, chunk local), kind, floors, base, door (0 N,1 S,2 W,3 E), id}
func buildings(cx: int, cz: int) -> Array:
	var b := biome(cx, cz)
	var out := []
	var id := 0
	match b:
		B.SUBURB:
			for ly in 2:
				for lx in 2:
					if ri(cx, cz, 10 + lx + ly * 2, 10) == 0 and not (cx == 0 and cz == 0):
						continue   # empty lot
					var w := 14 + ri(cx, cz, 20 + lx + ly * 2, 6)
					var h := 12 + ri(cx, cz, 30 + lx + ly * 2, 5)
					var ox := 15 + lx * 23 + (23 - w) / 2
					var oy := 15 + ly * 23 + (4 if ly == 0 else 23 - h - 3)
					out.append({"x": ox, "y": oy, "w": w, "h": h, "kind": "house", "floors": 1, "base": 1,
						"door": 0 if ly == 0 else 1, "id": Vector3i(cx, cz, id), "style": ri(cx, cz, 40 + id, 4)})
					id += 1
		B.CITY:
			var w := 36 + ri(cx, cz, 50, 6)
			var h := 30 + ri(cx, cz, 51, 10)
			out.append({"x": 17, "y": 18, "w": w, "h": h, "kind": "apart", "floors": 2 + ri(cx, cz, 52, 6), "base": 1,
				"door": 3, "id": Vector3i(cx, cz, 0), "style": ri(cx, cz, 53, 4)})
		B.DOWNTOWN:
			out.append({"x": 18, "y": 18, "w": 40, "h": 40, "kind": "tower", "floors": 8 + ri(cx, cz, 60, 23), "base": 1,
				"door": 3, "id": Vector3i(cx, cz, 0), "style": ri(cx, cz, 61, 4)})
		B.INDUSTRIAL:
			out.append({"x": 18, "y": 18, "w": 36, "h": 28 + ri(cx, cz, 70, 8), "kind": "warehouse", "floors": 1, "base": 0,
				"door": 0, "id": Vector3i(cx, cz, 0), "style": ri(cx, cz, 71, 4)})
		B.FARM:
			out.append({"x": 40, "y": 18, "w": 16, "h": 13, "kind": "house", "floors": 1, "base": 1,
				"door": 1, "id": Vector3i(cx, cz, 0), "style": ri(cx, cz, 80, 4)})
		B.FOREST:
			if ri(cx, cz, 90, 4) == 0:
				out.append({"x": 30, "y": 30, "w": 12, "h": 10, "kind": "cabin", "floors": 1, "base": 1,
					"door": 1, "id": Vector3i(cx, cz, 0), "style": 0})
	return out

func max_level(cx: int, cz: int) -> int:
	var m := 0
	for b in buildings(cx, cz):
		m = max(m, b.floors - 1)
	return m

func min_level(cx: int, cz: int) -> int:
	var m := 0
	for b in buildings(cx, cz):
		m = min(m, -b.base)
	return m

## one level of one chunk:
## floor, block: PackedByteArray N*N; doors: [{x,y,horiz,len,bid}] (cells); objs: [[name, cx, cy, rot, solid, container_key]]
## stairs: [{r: Rect2i, dir: +1/-1}]; rooms: [{r: Rect2i, type, bid}]; inside: PackedByteArray (building index+1)
func level(cx: int, cz: int, z: int) -> Dictionary:
	var key := Vector3i(cx, cz, z)
	if cache.has(key):
		return cache[key]
	var L := _new_level(cx, cz, z)
	if z == 0:
		_ground(L, cx, cz)
	var bl := buildings(cx, cz)
	for i in bl.size():
		var b: Dictionary = bl[i]
		if z >= -b.base and z < b.floors:
			_building(L, b, z, i)
	_finish(L)
	cache[key] = L
	order.append(key)
	if order.size() > 400:
		cache.erase(order.pop_front())
	return L

func _new_level(cx: int, cz: int, z: int) -> Dictionary:
	var fl := PackedByteArray(); fl.resize(N * N)
	var bk := PackedByteArray(); bk.resize(N * N)
	var ins := PackedByteArray(); ins.resize(N * N)
	return {"cx": cx, "cz": cz, "z": z, "floor": fl, "block": bk, "inside": ins, "wall_kind": {},
		"doors": [], "objs": [], "stairs": [], "rooms": [], "biome": biome(cx, cz)}

static func idx(x: int, y: int) -> int:
	return y * N + x

func _fill(L: Dictionary, r: Rect2i, f: int) -> void:
	var fl: PackedByteArray = L.floor
	for y in range(max(r.position.y, 0), min(r.end.y, N)):
		for x in range(max(r.position.x, 0), min(r.end.x, N)):
			fl[y * N + x] = f

func _block(L: Dictionary, r: Rect2i, k: int) -> void:
	var bk: PackedByteArray = L.block
	for y in range(max(r.position.y, 0), min(r.end.y, N)):
		for x in range(max(r.position.x, 0), min(r.end.x, N)):
			bk[y * N + x] = k

func _ground(L: Dictionary, cx: int, cz: int) -> void:
	var b: int = L.biome
	var base := F.GRASS
	match b:
		B.DOWNTOWN: base = F.CONCRETE
		B.INDUSTRIAL: base = F.GRAVEL
		B.FOREST: base = F.FOREST
		B.FARM: base = F.DIRT
	_fill(L, Rect2i(0, 0, N, N), base)
	if b == B.FOREST:
		_fill(L, Rect2i(0, 0, N, ROAD), F.DIRT)
		_fill(L, Rect2i(0, 0, ROAD, N), F.DIRT)
	else:
		_fill(L, Rect2i(0, 0, N, ROAD), F.ASPHALT)
		_fill(L, Rect2i(0, 0, ROAD, N), F.ASPHALT)
		_fill(L, Rect2i(ROAD, ROAD, N - ROAD, WALK), F.WALK)
		_fill(L, Rect2i(ROAD, ROAD, WALK, N - ROAD), F.WALK)
		_fill(L, Rect2i(ROAD, N - WALK, N - ROAD, WALK), F.WALK)
		_fill(L, Rect2i(N - WALK, ROAD, WALK, N - ROAD), F.WALK)
	# yard dressing
	var objs: Array = L.objs
	match b:
		B.SUBURB:
			for i in 6:
				var x := 16 + ri(cx, cz, 300 + i, 44)
				var y := 16 + ri(cx, cz, 320 + i, 44)
				_yard(L, "tree" if i % 2 == 0 else "bush", x, y, 0)
		B.FOREST:
			for i in 40:
				var x := ROAD + 1 + ri(cx, cz, 300 + i, N - ROAD - 2)
				var y := ROAD + 1 + ri(cx, cz, 400 + i, N - ROAD - 2)
				_yard(L, "tree" if i % 3 else "tree2", x, y, ri(cx, cz, 500 + i, 4) * 90)
			for i in 6:
				_yard(L, "rock" if i % 2 else "bush", ROAD + 2 + ri(cx, cz, 600 + i, 48), ROAD + 2 + ri(cx, cz, 620 + i, 48), 0)
		B.FARM:
			for r in range(16, 60, 4):
				_fill(L, Rect2i(16, r, 20, 2), F.LEAVES)
		B.INDUSTRIAL:
			for i in 5:
				var px := 16 + ri(cx, cz, 700 + i, 44)
				var py := 56 + ri(cx, cz, 710 + i, 3)
				_block(L, Rect2i(px, py, 2, 2), K.OBJ)
				objs.append(["crate_big", px, py, 0, true, "%d,%d,0,%d,%d" % [cx, cz, px, py], 2, 2])
		B.DOWNTOWN:
			for i in 4:
				_yard(L, "tree2", 16 + i * 13, 15, 0)

## yard object (2x2 cells), skipped where a building will stand
func _yard(L: Dictionary, name: String, x: int, y: int, rot: int) -> void:
	for b in buildings(L.cx, L.cz):
		if Rect2i(b.x - 2, b.y - 2, b.w + 4, b.h + 4).intersects(Rect2i(x, y, 2, 2)):
			return
	_block(L, Rect2i(x, y, 2, 2), K.OBJ)
	L.objs.append([name, x, y, rot, true, "", 2, 2])

## ------------------------------------------------------------------ buildings
func _building(L: Dictionary, b: Dictionary, z: int, bi: int) -> void:
	var r := Rect2i(b.x, b.y, b.w, b.h)
	var ins: PackedByteArray = L.inside
	for y in range(r.position.y, r.end.y):
		for x in range(r.position.x, r.end.x):
			ins[y * N + x] = bi + 1
	var kind: String = b.kind
	var under := z < 0
	var fmat := F.BASEMENT if under else (F.CONCRETE if kind == "warehouse" else (F.WOOD if kind in ["house", "cabin"] else F.TILES))
	_fill(L, r, fmat)
	_walls_ring(L, r, b, z)
	var inner := Rect2i(r.position + Vector2i.ONE, r.size - Vector2i(2, 2))
	var st := _stair_rect(b)
	if kind in ["house", "cabin"]:
		if under:
			L.rooms.append({"r": inner, "type": "basement", "bid": b.id})
			_basement_stuff(L, b, inner, st)
		else:
			_rooms(L, b, inner, z, st)
	elif kind == "warehouse":
		_warehouse(L, b, inner)
	else:
		if under:
			L.rooms.append({"r": inner, "type": "basement", "bid": b.id})
			_basement_stuff(L, b, inner, st)
		else:
			_apartments(L, b, inner, z, st)
	# stairs (U shaft: A and B halves swap up/down every level)
	if st.size.x > 0:
		var a := Rect2i(st.position, Vector2i(st.size.x / 2, st.size.y))
		var bb := Rect2i(st.position + Vector2i(st.size.x / 2, 0), Vector2i(st.size.x - st.size.x / 2, st.size.y))
		var up_r := a if posmod(z, 2) == 0 else bb
		var dn_r := bb if posmod(z, 2) == 0 else a
		if z < b.floors - 1:
			L.stairs.append({"r": up_r, "dir": 1, "bid": b.id})
			_fill(L, up_r, F.STAIRS)
		if z > -b.base:
			L.stairs.append({"r": dn_r, "dir": -1, "bid": b.id})
			_fill(L, dn_r, F.STAIRS)
		_block(L, st, K.FREE)

func _stair_rect(b: Dictionary) -> Rect2i:
	match b.kind:
		"house", "cabin":
			# back corner, away from the front door
			var sx: int = b.x + b.w - 5 if b.style % 2 == 0 else b.x + 1
			var sy: int = b.y + b.h - 4 if b.door == 0 else b.y + 1
			return Rect2i(sx, sy, 4, 3)
		"apart", "tower":
			var my: int = b.y + b.h / 2
			return Rect2i(b.x + 1, my - 3, 6, 6)
	return Rect2i()

func _walls_ring(L: Dictionary, r: Rect2i, b: Dictionary, z: int) -> void:
	var bk: PackedByteArray = L.block
	var wk: Dictionary = L.wall_kind
	for x in range(r.position.x, r.end.x):
		for y in [r.position.y, r.end.y - 1]:
			bk[y * N + x] = K.WALL
			wk[y * N + x] = 1
	for y in range(r.position.y, r.end.y):
		for x in [r.position.x, r.end.x - 1]:
			bk[y * N + x] = K.WALL
			wk[y * N + x] = 1
	if z >= 0:
		# windows every few cells on the long runs (not near corners)
		var step := 5
		for x in range(r.position.x + 3, r.end.x - 4, step):
			for y in [r.position.y, r.end.y - 1]:
				for i in 2:
					bk[y * N + x + i] = K.WINDOW
		for y in range(r.position.y + 3, r.end.y - 4, step):
			for x in [r.position.x, r.end.x - 1]:
				for i in 2:
					bk[(y + i) * N + x] = K.WINDOW
	if z == 0:
		# front door
		var horiz: bool = b.door <= 1
		var dx: int; var dy: int
		var dw := 2 if b.kind != "warehouse" else 4
		match int(b.door):
			0: dx = r.position.x + r.size.x / 2 - 1; dy = r.position.y
			1: dx = r.position.x + r.size.x / 2 - 1; dy = r.end.y - 1
			2: dx = r.position.x; dy = r.position.y + r.size.y / 2 - 1
			_: dx = r.end.x - 1; dy = r.position.y + r.size.y / 2 - 1
		if b.kind in ["apart", "tower"]:
			dy = r.position.y + r.size.y / 2 - 1    # corridor end
		_door(L, dx, dy, horiz, dw, b.id, true)

func _door(L: Dictionary, x: int, y: int, horiz: bool, n: int, bid: Vector3i, front: bool = false) -> void:
	var bk: PackedByteArray = L.block
	for i in n:
		var c := (y * N + x + i) if horiz else ((y + i) * N + x)
		bk[c] = K.FREE
	# doors keep their own state in world.gd; key is unique per level
	L.doors.append({"x": x, "y": y, "horiz": horiz, "len": n, "bid": bid, "front": front,
		"key": "%d,%d,%d,%d,%d" % [L.cx, L.cz, L.z, x, y]})

func _wall_line(L: Dictionary, horiz: bool, c: int, a: int, e: int) -> void:
	var bk: PackedByteArray = L.block
	for t in range(a, e):
		var i := (c * N + t) if horiz else (t * N + c)
		if bk[i] == K.FREE:
			bk[i] = K.WALL
			L.wall_kind[i] = 2

## houses: split the inside into rooms, interior doors, furniture by room type
func _rooms(L: Dictionary, b: Dictionary, inner: Rect2i, z: int, st: Rect2i) -> void:
	var rooms := [inner]
	var cuts := []
	var id: Vector3i = b.id
	var salt := id.x * 7 + id.y * 13 + id.z * 31
	for it in 3:
		# split the biggest room
		var bi := 0
		for i in rooms.size():
			if rooms[i].get_area() > rooms[bi].get_area():
				bi = i
		var rr: Rect2i = rooms[bi]
		var vertical := rr.size.x >= rr.size.y
		var span := rr.size.x if vertical else rr.size.y
		if span < 11:
			break
		var at := 5 + ri(salt, it, 210, span - 10)
		rooms.remove_at(bi)
		if vertical:
			var cxl := rr.position.x + at
			rooms.append(Rect2i(rr.position, Vector2i(at, rr.size.y)))
			rooms.append(Rect2i(cxl + 1, rr.position.y, rr.size.x - at - 1, rr.size.y))
			cuts.append([false, cxl, rr.position.y, rr.end.y])
		else:
			var cyl := rr.position.y + at
			rooms.append(Rect2i(rr.position, Vector2i(rr.size.x, at)))
			rooms.append(Rect2i(rr.position.x, cyl + 1, rr.size.x, rr.size.y - at - 1))
			cuts.append([true, cyl, rr.position.x, rr.end.x])
	for c in cuts:
		_wall_line(L, c[0], c[1], c[2], c[3])
		# doorway in the middle third, as a swinging door
		var len: int = c[3] - c[2]
		var at: int = c[2] + len / 2 - 1 + ri(salt, c[1], 230, 3) - 1
		if c[0]:
			_door(L, at, c[1], true, 2, b.id)
		else:
			_door(L, c[1], at, false, 2, b.id)
	# room types: biggest living, then kitchen, bedroom, bathroom
	rooms.sort_custom(func(p, q): return p.get_area() > q.get_area())
	var types := ["living", "kitchen", "bedroom", "bath"]
	for i in rooms.size():
		var t: String = types[min(i, 3)] if i < 4 else "bedroom"
		L.rooms.append({"r": rooms[i], "type": t, "bid": b.id})
		_fill(L, rooms[i], [F.WOOD, F.TILES, F.CARPET, F.TILES][min(i, 3)] if b.kind == "house" else F.PLANKS)
		_furnish(L, rooms[i], t, salt + i * 17, st)

func _free_spot(L: Dictionary, r: Rect2i, w: int, h: int, salt: int, st: Rect2i, wall_side: bool) -> Vector2i:
	# try a few positions (against a wall when asked), never on stairs, doors or other objects
	for t in 16:
		var x: int
		var y: int
		if wall_side:
			var side := ri(salt, t, 240, 4)
			match side:
				0: x = r.position.x + ri(salt, t, 241, max(1, r.size.x - w)); y = r.position.y
				1: x = r.position.x + ri(salt, t, 241, max(1, r.size.x - w)); y = r.end.y - h
				2: x = r.position.x; y = r.position.y + ri(salt, t, 242, max(1, r.size.y - h))
				_: x = r.end.x - w; y = r.position.y + ri(salt, t, 242, max(1, r.size.y - h))
		else:
			x = r.position.x + 1 + ri(salt, t, 243, max(1, r.size.x - w - 1))
			y = r.position.y + 1 + ri(salt, t, 244, max(1, r.size.y - h - 1))
		var fr := Rect2i(x, y, w, h)
		if not r.encloses(fr) or fr.grow(1).intersects(st):
			continue
		var ok := true
		for d in L.doors:
			var dr := Rect2i(d.x, d.y, d.len if d.horiz else 1, 1 if d.horiz else d.len).grow(2)
			if dr.intersects(fr):
				ok = false
				break
		if ok:
			for yy in range(fr.position.y, fr.end.y):
				for xx in range(fr.position.x, fr.end.x):
					if L.block[yy * N + xx] != K.FREE:
						ok = false
		if ok:
			return Vector2i(x, y)
	return Vector2i(-1, -1)

# object footprints in cells (w, h) when not rotated
const FOOT := {"sofa_green": [5, 2], "sofa_orange": [5, 2], "sofa_dark": [5, 2], "bed": [4, 2], "bed_small": [2, 2],
	"table": [4, 2], "table_round": [2, 2], "table_long": [6, 2], "tv": [4, 1], "kitchen": [4, 2], "counter": [4, 2],
	"sink": [2, 2], "stove": [2, 2], "crate": [2, 2], "crate_small": [1, 1], "crate_big": [2, 2], "pool_green": [6, 2],
	"chair_green": [2, 2], "chair_blue": [2, 2], "chair_orange": [2, 2], "aquarium": [2, 2], "plant": [1, 1], "trash": [1, 1]}
const SOLID := ["sofa_green", "sofa_orange", "sofa_dark", "bed", "bed_small", "table", "table_long", "kitchen", "counter",
	"sink", "stove", "crate", "crate_big", "pool_green", "aquarium", "tv", "table_round"]
const CONTAINER := ["kitchen", "counter", "crate", "crate_big", "crate_small", "bed", "tv", "sink", "stove", "trash", "table"]

func _put(L: Dictionary, name: String, r: Rect2i, salt: int, st: Rect2i, wall_side: bool) -> void:
	var f: Array = FOOT.get(name, [2, 2])
	var p := _free_spot(L, r, f[0], f[1], salt, st, wall_side)
	if p.x < 0:
		return
	var solid := name in SOLID
	if solid:
		_block(L, Rect2i(p, Vector2i(f[0], f[1])), K.OBJ)
	var key := ""
	if name in CONTAINER:
		key = "%d,%d,%d,%d,%d" % [L.cx, L.cz, L.z, p.x, p.y]
	# [name, cell x, cell y, rotation deg, solid, container key, w, h]
	L.objs.append([name, p.x, p.y, 0, solid, key, f[0], f[1]])

func _furnish(L: Dictionary, r: Rect2i, t: String, salt: int, st: Rect2i) -> void:
	match t:
		"living":
			_put(L, ["sofa_green", "sofa_orange", "sofa_dark"][salt % 3], r, salt, st, true)
			_put(L, "tv", r, salt + 1, st, true)
			_put(L, "table_round", r, salt + 2, st, false)
			_put(L, ["chair_green", "chair_blue", "chair_orange"][salt % 3], r, salt + 3, st, false)
			if salt % 5 == 0:
				_put(L, "aquarium", r, salt + 4, st, true)
		"kitchen":
			_put(L, "kitchen", r, salt, st, true)
			_put(L, "counter", r, salt + 1, st, true)
			_put(L, "table", r, salt + 2, st, false)
			_put(L, "trash", r, salt + 3, st, true)
		"bedroom":
			_put(L, "bed", r, salt, st, true)
			_put(L, "crate_small", r, salt + 1, st, true)
			_put(L, "plant", r, salt + 2, st, true)
		"bath":
			_put(L, "sink", r, salt, st, true)
			_put(L, "trash", r, salt + 1, st, true)

func _basement_stuff(L: Dictionary, b: Dictionary, inner: Rect2i, st: Rect2i) -> void:
	var id: Vector3i = b.id
	var salt := id.x * 11 + id.y * 5 + id.z * 3 + 999
	var n := 3 + ri(salt, 1, 250, 4) + (inner.get_area() / 120)
	for i in n:
		_put(L, ["crate", "crate_big", "crate_small", "table_long"][ri(salt, i, 251, 4)], inner, salt + i * 7, st, i % 2 == 0)

func _warehouse(L: Dictionary, b: Dictionary, inner: Rect2i) -> void:
	var id: Vector3i = b.id
	var salt := id.x * 3 + id.y * 17 + 555
	# office in a corner
	var off := Rect2i(inner.position, Vector2i(10, 8))
	_wall_line(L, false, off.end.x, off.position.y, off.end.y)
	_wall_line(L, true, off.end.y, off.position.x, off.end.x + 1)
	_door(L, off.end.x, off.position.y + 3, false, 2, b.id)
	_fill(L, off, F.CARPET)
	L.rooms.append({"r": off, "type": "office", "bid": b.id})
	L.rooms.append({"r": inner, "type": "warehouse", "bid": b.id})
	_put(L, "table", off, salt, Rect2i(), true)
	# rows of crates
	for row in range(inner.position.y + 10, inner.end.y - 3, 6):
		for col in range(inner.position.x + 13, inner.end.x - 3, 5):
			if ri(salt, row, col, 3) != 0:
				var p := Vector2i(col, row)
				_block(L, Rect2i(p, Vector2i(2, 2)), K.OBJ)
				L.objs.append(["crate_big" if (row + col) % 2 else "crate", p.x, p.y, 0, true, "%d,%d,%d,%d,%d" % [L.cx, L.cz, L.z, p.x, p.y], 2, 2])

## apartments and towers: corridor across the middle, flats on both sides, stair shaft at the west end
func _apartments(L: Dictionary, b: Dictionary, inner: Rect2i, z: int, st: Rect2i) -> void:
	var id: Vector3i = b.id
	var my: int = b.y + b.h / 2
	var cor := Rect2i(inner.position.x, my - 2, inner.size.x, 4)
	_fill(L, cor, F.CONCRETE if b.kind == "apart" else F.TILES)
	L.rooms.append({"r": cor, "type": "corridor", "bid": b.id})
	_wall_line(L, true, cor.position.y - 1, inner.position.x + 7, inner.end.x)
	_wall_line(L, true, cor.end.y, inner.position.x + 7, inner.end.x)
	# stair hall walls
	_wall_line(L, false, inner.position.x + 7, inner.position.y, cor.position.y - 1)
	_wall_line(L, false, inner.position.x + 7, cor.end.y + 1, inner.end.y)
	for side in 2:
		var y0: int = inner.position.y if side == 0 else cor.end.y + 1
		var y1: int = cor.position.y - 1 if side == 0 else inner.end.y
		var x := inner.position.x + 8
		var n := 0
		while x < inner.end.x - 6:
			var w := 9 + ri(id.x + z, id.y + side * 31, 260 + n, 5)
			if inner.end.x - (x + w) < 7:
				w = inner.end.x - x
			var flat := Rect2i(x, y0, w, y1 - y0)
			if x + w < inner.end.x:
				_wall_line(L, false, x + w, y0, y1)
			var dx := x + w / 2 - 1
			_door(L, dx, cor.position.y - 1 if side == 0 else cor.end.y, true, 2, b.id)
			var salt := id.x * 13 + id.y * 7 + z * 101 + side * 1000 + n * 37
			var t: String = ["living", "bedroom", "kitchen", "living"][ri(salt, 3, 270, 4)]
			_fill(L, flat, [F.WOOD, F.CARPET, F.TILES, F.PLANKS][ri(salt, 4, 271, 4)])
			L.rooms.append({"r": flat, "type": t, "bid": b.id})
			_furnish(L, flat, t, salt, st)
			if flat.size.x >= 12:
				_furnish(L, flat, "bedroom", salt + 5, st)
			x += w + 1
			n += 1
	# stair hall
	L.rooms.append({"r": Rect2i(inner.position.x, inner.position.y, 7, inner.size.y), "type": "hall", "bid": b.id})
	_fill(L, Rect2i(inner.position.x, inner.position.y, 7, inner.size.y), F.CONCRETE)

## doors close their cells for movement (world.gd opens them); merged wall rects for drawing/occluders
func _finish(L: Dictionary) -> void:
	var bk: PackedByteArray = L.block
	for d in L.doors:
		for i in d.len:
			var c: int = (d.y * N + d.x + i) if d.horiz else ((d.y + i) * N + d.x)
			bk[c] = K.FREE
	L["walls"] = merge_rects(bk, K.WALL)
	L["windows"] = merge_rects(bk, K.WINDOW)

static func merge_rects(bk: PackedByteArray, k: int) -> Array:
	var used := PackedByteArray(); used.resize(N * N)
	var out := []
	for y in N:
		var x := 0
		while x < N:
			if bk[y * N + x] != k or used[y * N + x] != 0:
				x += 1
				continue
			var x1 := x
			while x1 < N and bk[y * N + x1] == k and used[y * N + x1] == 0:
				x1 += 1
			var y1 := y + 1
			while y1 < N:
				var ok := true
				for xx in range(x, x1):
					if bk[y1 * N + xx] != k or used[y1 * N + xx] != 0:
						ok = false
						break
				if not ok:
					break
				y1 += 1
			for yy in range(y, y1):
				for xx in range(x, x1):
					used[yy * N + xx] = 1
			out.append(Rect2i(x, y, x1 - x, y1 - y))
			x = x1
	return out
