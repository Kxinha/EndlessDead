## Deterministic infinite world description. No nodes here, only data.
## A chunk is a 96 m city block: roads run along every chunk border.
extends RefCounted

const CS := 96.0          # chunk size (m)
const ROAD := 7.0         # half road band at each border (asphalt 5 + sidewalk 2)
const WALK := 2.0         # sidewalk width
const FH := 3.2           # floor height, towers
const HFH := 2.8          # floor height, houses

enum B { DOWNTOWN, CITY, SUBURB, INDUSTRIAL, FOREST, FARM }
const BIOME_NAMES := ["Downtown", "City", "Suburbs", "Industrial", "Forest", "Farmland"]
# zombies living in the open per chunk (scaled by the density option)
const HORDE := [2600, 1700, 520, 900, 160, 220]

var seed_i := 1337
var n_urban := FastNoiseLite.new()
var n_kind := FastNoiseLite.new()

func _init(s: int = 1337) -> void:
	seed_i = s
	n_urban.seed = s
	n_urban.frequency = 1.0 / 1400.0
	n_urban.fractal_octaves = 3
	n_kind.seed = s * 7 + 3
	n_kind.frequency = 1.0 / 900.0

static func hash3(s: int, x: int, y: int, z: int) -> int:
	var h: int = s * 0x9E3779B1 + x * 374761393 + y * 668265263 + z * 1442695041
	h = (h ^ (h >> 15)) * 0x2C1B3C6D
	h = (h ^ (h >> 12)) * 0x297A2D39
	h = h ^ (h >> 15)
	return h & 0x7fffffff

func rf(x: int, y: int, z: int) -> float:
	return float(hash3(seed_i, x, y, z)) / 2147483647.0

func ri(x: int, y: int, z: int, n: int) -> int:
	return hash3(seed_i, x, y, z) % n

func biome(cx: int, cz: int) -> int:
	# spawn area is always suburbs so the start is readable
	if abs(cx) <= 1 and abs(cz) <= 1:
		return B.SUBURB
	var wx := (cx + 0.5) * CS
	var wz := (cz + 0.5) * CS
	var u := n_urban.get_noise_2d(wx, wz)
	var k := n_kind.get_noise_2d(wx, wz)
	# distance from spawn pushes towards a big city in the first kilometres
	var d := Vector2(wx, wz).length()
	u += 0.25 * clamp(1.0 - d / 2500.0, 0.0, 1.0) * (1.0 if d > 300.0 else 0.0)
	if u > 0.32:
		return B.DOWNTOWN
	if u > 0.12:
		return B.INDUSTRIAL if k > 0.35 else B.CITY
	if u > -0.12:
		return B.SUBURB
	if u > -0.3:
		return B.FARM if k > 0.0 else B.SUBURB
	return B.FOREST if k < 0.25 else B.FARM

## Full description of one chunk.
## buildings: Array of Dictionary {x,z,w,d,floors,fh,kind,tex,base,door,id}
##   x,z,w,d in world metres (min corner + size); base = basement floors.
## trees: Array of Vector3 (world pos, y = scale)
## cars: Array of Vector4 (x, z, yaw, model)
## open: Array of Rect2 where the horde can stand
func chunk(cx: int, cz: int) -> Dictionary:
	var b := biome(cx, cz)
	var ox := cx * CS
	var oz := cz * CS
	var res := {"cx": cx, "cz": cz, "biome": b, "buildings": [], "trees": [], "cars": [],
		"open": [], "ground": 0, "lots": []}
	var inner := Rect2(ox + ROAD, oz + ROAD, CS - 2 * ROAD, CS - 2 * ROAD)
	var bid := 0
	match b:
		B.DOWNTOWN:
			res.ground = 1
			var split := ri(cx, cz, 1, 3)  # 0 = one tower, 1 = 2 towers, 2 = 4 towers
			var lots := _split(inner, split)
			for l in lots:
				var m := 4.0
				var w: float = l.size.x - 2 * m - rf(cx, cz, 10 + bid) * 6.0
				var d: float = l.size.y - 2 * m - rf(cx, cz, 20 + bid) * 6.0
				w = clamp(w, 16.0, 40.0)
				d = clamp(d, 16.0, 40.0)
				var fl := 10 + ri(cx, cz, 30 + bid, 21)  # 10 to 30 floors
				if split == 2:
					fl = 6 + ri(cx, cz, 30 + bid, 15)
				var p: Vector2 = l.position + (l.size - Vector2(w, d)) * 0.5
				res.buildings.append(_bld(cx, cz, bid, p, w, d, fl, FH, "tower", ri(cx, cz, 40 + bid, 5), 1))
				bid += 1
		B.CITY:
			res.ground = 1
			var lots := _split(inner, 2 if rf(cx, cz, 1) < 0.6 else 1)
			for l in lots:
				var w: float = l.size.x - 6.0 - rf(cx, cz, 10 + bid) * 8.0
				var d: float = l.size.y - 6.0 - rf(cx, cz, 20 + bid) * 8.0
				var fl := 3 + ri(cx, cz, 30 + bid, 8)
				var p: Vector2 = l.position + (l.size - Vector2(w, d)) * 0.5
				res.buildings.append(_bld(cx, cz, bid, p, w, d, fl, FH, "apart", ri(cx, cz, 40 + bid, 4), 1))
				bid += 1
		B.SUBURB, B.FARM:
			res.ground = 0
			var n := 3 if b == B.SUBURB else 1
			var lw := inner.size.x / n
			for i in n:
				for j in n:
					var lot := Rect2(inner.position + Vector2(i * lw, j * lw), Vector2(lw, lw))
					if b == B.SUBURB and rf(cx, cz, 50 + i * 3 + j) < 0.12:
						res.lots.append({"r": lot, "kind": "park"})
						continue
					var w := 9.0 + rf(cx, cz, 60 + bid) * 4.0
					var d := 8.0 + rf(cx, cz, 70 + bid) * 3.0
					var p := lot.position + (lot.size - Vector2(w, d)) * 0.5
					p += Vector2(rf(cx, cz, 80 + bid) - 0.5, rf(cx, cz, 90 + bid) - 0.5) * 3.0
					var fl := 1 + ri(cx, cz, 30 + bid, 2)
					res.buildings.append(_bld(cx, cz, bid, p, w, d, fl, HFH, "house", ri(cx, cz, 40 + bid, 3), 1))
					res.lots.append({"r": lot, "kind": "yard"})
					bid += 1
			if b == B.FARM:
				res.ground = 2
		B.INDUSTRIAL:
			res.ground = 3
			var lots := _split(inner, 1)
			for l in lots:
				if rf(cx, cz, 5 + bid) < 0.25:
					bid += 1
					continue
				var w: float = l.size.x - 8.0
				var d: float = l.size.y - 10.0 - rf(cx, cz, 20 + bid) * 6.0
				var p: Vector2 = l.position + (l.size - Vector2(w, d)) * 0.5
				res.buildings.append(_bld(cx, cz, bid, p, w, d, 1 + ri(cx, cz, 30 + bid, 2), 6.0, "warehouse", ri(cx, cz, 40 + bid, 2), 0))
				bid += 1
		B.FOREST:
			res.ground = 2
			if rf(cx, cz, 3) < 0.25:
				var p := inner.position + Vector2(20 + rf(cx, cz, 4) * 30, 20 + rf(cx, cz, 5) * 30)
				res.buildings.append(_bld(cx, cz, 0, p, 9.0, 8.0, 1, HFH, "house", 2, 1))
	# trees
	var nt: int = [0, 6, 14, 4, 140, 30][b]
	for i in nt:
		var p := Vector2(ox, oz) + Vector2(rf(cx, cz, 200 + i), rf(cx, cz, 400 + i)) * CS
		if b != B.FOREST:
			# city trees go along the sidewalks
			var side := ri(cx, cz, 600 + i, 4)
			var t := ROAD + rf(cx, cz, 700 + i) * (CS - 2 * ROAD)
			var o := ROAD - 1.0
			match side:
				0: p = Vector2(ox + t, oz + o)
				1: p = Vector2(ox + t, oz + CS - o)
				2: p = Vector2(ox + o, oz + t)
				3: p = Vector2(ox + CS - o, oz + t)
		if _blocked(res, p, 2.5):
			continue
		res.trees.append(Vector3(p.x, 0.8 + rf(cx, cz, 900 + i) * 0.6, p.y))
	# abandoned cars on the roads (south and west road halves belong to this chunk)
	var nc := 2 + ri(cx, cz, 1000, 5)
	if b == B.FOREST or b == B.FARM:
		nc = ri(cx, cz, 1000, 2)
	for i in nc:
		var along := 6.0 + rf(cx, cz, 1100 + i) * (CS - 12.0)
		var lane := 1.2 + rf(cx, cz, 1200 + i) * 2.6
		var yaw := (rf(cx, cz, 1300 + i) - 0.5) * 0.6
		if ri(cx, cz, 1400 + i, 2) == 0:
			res.cars.append(Vector4(ox + along, oz + lane, PI * 0.5 + yaw + (PI if ri(cx, cz, 1500 + i, 2) == 0 else 0.0), ri(cx, cz, 1600 + i, 8)))
		else:
			res.cars.append(Vector4(ox + lane, oz + along, yaw + (PI if ri(cx, cz, 1500 + i, 2) == 0 else 0.0), ri(cx, cz, 1600 + i, 8)))
	# open areas for the horde: the two road halves owned by this chunk + lots
	res.open.append(Rect2(ox, oz + 1.0, CS, ROAD - 1.5))
	res.open.append(Rect2(ox + 1.0, oz, ROAD - 1.5, CS))
	res.open.append(Rect2(ox, oz + CS - ROAD + 0.5, CS, ROAD - 1.5))
	res.open.append(Rect2(ox + CS - ROAD + 0.5, oz, ROAD - 1.5, CS))
	res.open.append(inner)
	return res

func _bld(cx: int, cz: int, i: int, p: Vector2, w: float, d: float, fl: int, fh: float, kind: String, tex: int, base: int) -> Dictionary:
	# door faces the nearest road
	var c := p + Vector2(w, d) * 0.5
	var lx := c.x - cx * CS
	var lz := c.y - cz * CS
	var dists := [lz, CS - lz, lx, CS - lx]  # -z, +z, -x, +x
	var door := 0
	for k in 4:
		if dists[k] < dists[door]:
			door = k
	return {"x": p.x, "z": p.y, "w": snappedf(w, 0.5), "d": snappedf(d, 0.5), "floors": fl, "fh": fh,
		"kind": kind, "tex": tex, "base": base, "door": door, "id": Vector3i(cx, cz, i)}

func _split(r: Rect2, mode: int) -> Array:
	if mode == 0:
		return [r]
	var h := r.size * 0.5
	if mode == 1:
		return [Rect2(r.position, Vector2(h.x, r.size.y)), Rect2(r.position + Vector2(h.x, 0), Vector2(h.x, r.size.y))]
	return [Rect2(r.position, h), Rect2(r.position + Vector2(h.x, 0), h),
		Rect2(r.position + Vector2(0, h.y), h), Rect2(r.position + h, h)]

func _blocked(res: Dictionary, p: Vector2, m: float) -> bool:
	for b in res.buildings:
		if p.x > b.x - m and p.x < b.x + b.w + m and p.y > b.z - m and p.y < b.z + b.d + m:
			return true
	return false

## true if point is inside any building footprint (+margin) of this chunk desc
func inside_building(res: Dictionary, p: Vector2, m: float = 0.0) -> bool:
	return _blocked(res, p, m)
