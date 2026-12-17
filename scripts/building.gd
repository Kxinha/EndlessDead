## Turns a building description (gen.gd) into geometry.
## near = full interior: floors, stairs, rooms, basement. far = one textured box.
extends RefCounted

const T := 0.3      # wall thickness
const SL := 0.2     # slab thickness
const DOOR_W := 1.8
const DOOR_H := 2.4

static func ext_mat(b: Dictionary) -> String:
	match b.kind:
		"tower": return "facade%d" % (b.tex % 5)
		"apart": return ["brick", "facade4", "stone", "facade0"][b.tex % 4]
		"house": return ["siding0", "siding1", "brick"][b.tex % 3]
		"warehouse": return ["corrugated", "rust"][b.tex % 2]
	return "concrete"

static func height(b: Dictionary) -> float:
	return b.floors * b.fh + (1.2 if b.kind != "house" else 0.0)

static func far(mb, b: Dictionary) -> void:
	var em := ext_mat(b)
	var top := "concrete" if b.kind != "house" else "roof"
	mb.box(Vector3(b.x, 0, b.z), Vector3(b.x + b.w, height(b), b.z + b.d), [em, em, "", top, em, em], false)
	if windowed(b):
		var o := 0.03
		for k in b.floors:
			var y0: float = k * b.fh + 0.9
			var y1: float = k * b.fh + 2.1
			for c in win_cols(b.x + T, b.x + b.w - T):
				mb.box(Vector3(c[0], y0, b.z - o), Vector3(c[1], y1, b.z), ["", "", "", "", "winfar", ""], false)
				mb.box(Vector3(c[0], y0, b.z + b.d), Vector3(c[1], y1, b.z + b.d + o), ["", "", "", "", "", "winfar"], false)
			for c in win_cols(b.z + T, b.z + b.d - T):
				mb.box(Vector3(b.x - o, y0, c[0]), Vector3(b.x, y1, c[1]), ["winfar", "", "", "", "", ""], false)
				mb.box(Vector3(b.x + b.w, y0, c[0]), Vector3(b.x + b.w + o, y1, c[1]), ["", "winfar", "", "", "", ""], false)
	if b.kind == "house":
		gable(mb, b)

## pitched roof on houses (visual only, the flat roof slab below still collides)
static func gable(mb, b: Dictionary) -> void:
	var em := ext_mat(b)
	var o := 0.45
	var top: float = b.floors * b.fh
	var x0: float = b.x - o; var x1: float = b.x + b.w + o
	var z0: float = b.z - o; var z1: float = b.z + b.d + o
	if b.w >= b.d:
		var zc := (z0 + z1) * 0.5
		var h: float = b.d * 0.38
		mb.quad_out("roof", Vector3(x0, top, z0), Vector3(x1, top, z0), Vector3(x1, top + h, zc), Vector3(x0, top + h, zc), Vector3(0, 1, -1))
		mb.quad_out("roof", Vector3(x0, top, z1), Vector3(x1, top, z1), Vector3(x1, top + h, zc), Vector3(x0, top + h, zc), Vector3(0, 1, 1))
		mb.quad_out("roof", Vector3(x0, top - 0.01, z0), Vector3(x1, top - 0.01, z0), Vector3(x1, top - 0.01, z1), Vector3(x0, top - 0.01, z1), Vector3.DOWN)
		mb.tri_out(em, Vector3(b.x, top, b.z), Vector3(b.x, top, b.z + b.d), Vector3(b.x, top + h, zc), Vector3.LEFT)
		mb.tri_out(em, Vector3(b.x + b.w, top, b.z), Vector3(b.x + b.w, top, b.z + b.d), Vector3(b.x + b.w, top + h, zc), Vector3.RIGHT)
	else:
		var xc := (x0 + x1) * 0.5
		var h: float = b.w * 0.38
		mb.quad_out("roof", Vector3(x0, top, z0), Vector3(x0, top, z1), Vector3(xc, top + h, z1), Vector3(xc, top + h, z0), Vector3(-1, 1, 0))
		mb.quad_out("roof", Vector3(x1, top, z0), Vector3(x1, top, z1), Vector3(xc, top + h, z1), Vector3(xc, top + h, z0), Vector3(1, 1, 0))
		mb.quad_out("roof", Vector3(x0, top - 0.01, z0), Vector3(x1, top - 0.01, z0), Vector3(x1, top - 0.01, z1), Vector3(x0, top - 0.01, z1), Vector3.DOWN)
		mb.tri_out(em, Vector3(b.x, top, b.z), Vector3(b.x + b.w, top, b.z), Vector3(xc, top + h, b.z), Vector3.FORWARD)
		mb.tri_out(em, Vector3(b.x, top, b.z + b.d), Vector3(b.x + b.w, top, b.z + b.d), Vector3(xc, top + h, b.z + b.d), Vector3.BACK)

## stair geometry parameters by kind
static func stair(b: Dictionary) -> Dictionary:
	var sw := 1.5; var run := 4.0; var land := 1.4
	if b.kind == "house":
		sw = 1.1; run = 3.2; land = 1.0
	var sx: float = b.x + T + 0.05
	var sz: float = b.z + T + 0.05
	# put the shaft in the corner far from the door
	var far_x: bool = b.door == 2   # door at -x -> shaft at +x
	var far_z: bool = b.door == 0
	if far_x:
		sx = b.x + b.w - T - 0.05 - 2 * sw
	if far_z:
		sz = b.z + b.d - T - 0.05 - (2 * land + run)
	return {"sx": sx, "sz": sz, "sw": sw, "run": run, "land": land, "flip": far_z, "fx": far_x,
		"rect": Rect2(sx, sz, 2 * sw, 2 * land + run)}

static func near(mb, b: Dictionary, g) -> void:
	var em := ext_mat(b)
	var fh: float = b.fh
	var x0: float = b.x; var z0: float = b.z
	var x1: float = b.x + b.w; var z1: float = b.z + b.d
	var lo: float = -b.base * fh
	var hi: float = b.floors * fh
	var par: float = height(b)
	var inner := "plaster" if b.kind != "warehouse" else "concrete"
	var s := stair(b)
	# ---- exterior walls, the door side gets an opening on the ground floor
	var walls := [
		[Vector3(x0, 0, z0), Vector3(x1, 0, z0 + T), 0],
		[Vector3(x0, 0, z1 - T), Vector3(x1, 0, z1), 1],
		[Vector3(x0, 0, z0 + T), Vector3(x0 + T, 0, z1 - T), 2],
		[Vector3(x1 - T, 0, z0 + T), Vector3(x1, 0, z1 - T), 3],
	]
	for w in walls:
		var mn: Vector3 = w[0]; var mx: Vector3 = w[1]; var side: int = w[2]
		var f := _wall_faces(side, em, inner)
		# underground part
		if lo < 0.0:
			mb.box(Vector3(mn.x, lo - SL, mn.z), Vector3(mx.x, 0.0, mx.z), _wall_faces(side, "basement", "basement"))
		var along_x: bool = side <= 1
		var a0: float = mn.x if along_x else mn.z
		var a1: float = mx.x if along_x else mx.z
		var win := windowed(b)
		var cols := []
		if win:
			for c in win_cols(a0, a1):
				var op := []
				for k in b.floors:
					op.append([k * fh + 0.9, k * fh + 2.1])
				cols.append([c[0], c[1], op])
		if side == b.door:
			var c := (a0 + a1) * 0.5
			var g0 := c - DOOR_W * 0.5
			var g1 := c + DOOR_W * 0.5
			if b.kind == "warehouse":
				g0 = c - 2.5; g1 = c + 2.5
			var dh := DOOR_H if b.kind != "warehouse" else 4.0
			var keep := []
			for col in cols:
				if col[1] < g0 - 0.5 or col[0] > g1 + 0.5:
					keep.append(col)
			var dop := [[0.0, dh]]
			if win:
				for k in range(1, b.floors):
					dop.append([k * fh + 0.9, k * fh + 2.1])
			keep.append([g0, g1, dop])
			keep.sort_custom(func(p, q): return p[0] < q[0])
			cols = keep
		_wall_open(mb, b, along_x, mn, mx, par, f, cols, side)
	# ---- slabs: every level from the lowest floor to the roof
	var lvl0: int = -b.base
	var ir := Rect2(x0 + T, z0 + T, b.w - 2 * T, b.d - 2 * T)
	var hole := Rect2(s.sx, s.sz + (0.0 if s.flip else s.land), 2 * s.sw, s.run + s.land)
	var roof_access: bool = b.kind != "house"
	for k in range(lvl0, b.floors + 1):
		var y := k * fh
		var fm := _floor_mat(b, k)
		var cm := "plaster" if k > lvl0 else "basement"
		if k == lvl0:
			mb.box(Vector3(ir.position.x, y - SL, ir.position.y), Vector3(ir.end.x, y, ir.end.y), ["", "", cm, fm, "", ""])
		elif k == b.floors and not roof_access:
			mb.box(Vector3(ir.position.x, y - SL, ir.position.y), Vector3(ir.end.x, y, ir.end.y), ["", "", "plaster", "roof", "", ""])
		else:
			var top := fm if k < b.floors else ("roof" if b.kind == "house" else "concrete")
			for r in _sub(ir, hole):
				mb.box(Vector3(r.position.x, y - SL, r.position.y), Vector3(r.end.x, y, r.end.y), ["concrete", "concrete", "plaster", top, "concrete", "concrete"])
			# rail around the hole on this level
			_rails(mb, s, y)
		# flights from level k up to k+1 (houses stop at the top floor)
		if k < b.floors - (0 if roof_access else 1):
			_flights(mb, s, y, fh, k)
		# rooms
		if k < b.floors:
			_rooms(mb, b, g, k, y, fh, ir, s.rect.grow(1.2))
			_furnish(mb, b, g, k, y, ir, s.rect.grow(1.4))
	if b.kind == "house":
		gable(mb, b)

static func _floor_mat(b: Dictionary, k: int) -> String:
	if k < 0:
		return "basement"
	match b.kind:
		"house": return "woodfloor" if k > 0 else ["tiles", "woodfloor", "planks"][b.tex % 3]
		"warehouse": return "concrete"
		"tower": return "tiles" if k == 0 else ["carpet", "tiles", "concrete"][(b.tex + k) % 3]
	return ["woodfloor", "carpet", "planks"][(b.tex + k) % 3]

## houses and brick blocks get real window openings (towers have windows in their facade texture)
static func windowed(b: Dictionary) -> bool:
	return b.kind == "house" or (b.kind == "apart" and ext_mat(b) in ["brick", "stone"])

## window columns along a wall from a0 to a1: [start, end]
static func win_cols(a0: float, a1: float) -> Array:
	var L := a1 - a0
	var n := int((L - 1.4) / 3.4)
	var out := []
	if n <= 0:
		return out
	var sp := L / n
	for i in n:
		var c := a0 + sp * (i + 0.5)
		out.append([c - 0.6, c + 0.6])
	return out

## a wall with openings: cols = [[a_start, a_end, [[y_bottom, y_top], ...]], ...] sorted along the wall
static func _wall_open(mb, b: Dictionary, along_x: bool, mn: Vector3, mx: Vector3, par: float, f: Array, cols: Array, side: int) -> void:
	var fb := f.duplicate()
	fb[2] = "concrete"     # underside of a lintel is seen from below
	var a0: float = mn.x if along_x else mn.z
	var a1: float = mx.x if along_x else mx.z
	var cur := a0
	var glass_f := ["", "", "", "", "glass", "glass"] if along_x else ["glass", "glass", "", "", "", ""]
	var mid := (mn.z + mx.z) * 0.5 if along_x else (mn.x + mx.x) * 0.5
	for col in cols:
		if col[0] > cur:
			_wpiece(mb, along_x, mn, mx, cur, col[0], 0.0, par, f)
		var y := 0.0
		for o in col[2]:
			if o[0] > y:
				_wpiece(mb, along_x, mn, mx, col[0], col[1], y, o[0], fb if y > 0.0 else f)
			# glass in most windows, the rest were smashed long ago
			if o[0] > 0.0 and (int(abs(col[0]) * 7.0) + int(o[0]) * 3 + abs(hash(b.id)) + side) % 5 < 3:
				if along_x:
					mb.box(Vector3(col[0], o[0], mid - 0.01), Vector3(col[1], o[1], mid + 0.01), glass_f, false)
				else:
					mb.box(Vector3(mid - 0.01, o[0], col[0]), Vector3(mid + 0.01, o[1], col[1]), glass_f, false)
			y = o[1]
		_wpiece(mb, along_x, mn, mx, col[0], col[1], y, par, fb)
		cur = col[1]
	if cur < a1:
		_wpiece(mb, along_x, mn, mx, cur, a1, 0.0, par, f)

static func _wpiece(mb, along_x: bool, mn: Vector3, mx: Vector3, a: float, e: float, y0: float, y1: float, f: Array) -> void:
	if e - a < 0.01 or y1 - y0 < 0.01:
		return
	if along_x:
		mb.box(Vector3(a, y0, mn.z), Vector3(e, y1, mx.z), f)
	else:
		mb.box(Vector3(mn.x, y0, a), Vector3(mx.x, y1, e), f)

static func _wall_faces(side: int, outer: String, inner: String) -> Array:
	# faces [-x, +x, -y, +y, -z, +z]
	match side:
		0: return ["concrete", "concrete", "", "concrete", outer, inner]
		1: return ["concrete", "concrete", "", "concrete", inner, outer]
		2: return [outer, inner, "", "concrete", "concrete", "concrete"]
		_: return [inner, outer, "", "concrete", "concrete", "concrete"]

## r minus h -> up to 4 rects
static func _sub(r: Rect2, h: Rect2) -> Array:
	var hi := r.intersection(h)
	if hi.size.x <= 0.0 or hi.size.y <= 0.0:
		return [r]
	var out := []
	if hi.position.y > r.position.y:
		out.append(Rect2(r.position.x, r.position.y, r.size.x, hi.position.y - r.position.y))
	if hi.end.y < r.end.y:
		out.append(Rect2(r.position.x, hi.end.y, r.size.x, r.end.y - hi.end.y))
	if hi.position.x > r.position.x:
		out.append(Rect2(r.position.x, hi.position.y, hi.position.x - r.position.x, hi.size.y))
	if hi.end.x < r.end.x:
		out.append(Rect2(hi.end.x, hi.position.y, r.end.x - hi.end.x, hi.size.y))
	return out

static func sub_many(r: Rect2, hs: Array) -> Array:
	var cur := [r]
	for h in hs:
		var nxt := []
		for c in cur:
			nxt.append_array(_sub(c, h))
		cur = nxt
	return cur

## two flights, A goes up along +z (or -z when flipped) on the left half, B comes back on the right
static func _flights(mb, s: Dictionary, y: float, fh: float, k: int) -> void:
	var sw: float = s.sw; var run: float = s.run; var land: float = s.land
	var sx: float = s.sx; var sz: float = s.sz
	var half := fh * 0.5
	var dirz := -1.0 if s.flip else 1.0
	# z where flights start (next to the floor landing) and end (mid landing)
	var zs: float = sz + land if not s.flip else sz + land + run
	var ze: float = zs + dirz * run
	var steps := int(ceil(half / 0.18))
	var rise := half / steps
	var tread := run / steps
	# flight A: x in [sx, sx+sw], from (zs, y) to (ze, y+half)
	for i in steps:
		var za := zs + dirz * tread * i
		var zb := zs + dirz * tread * (i + 1)
		mb.box(Vector3(sx, y + rise * i, min(za, zb)), Vector3(sx + sw, y + rise * (i + 1), max(za, zb)), ["concrete", "concrete", "", "concrete", "concrete", "concrete"], false)
	_ramp(mb, Vector3(sx, y, zs), Vector3(sx + sw, y + half, ze))
	# mid landing
	var ml0: float = ze if not s.flip else ze - land
	mb.box(Vector3(sx, y + half - SL, ml0), Vector3(sx + 2 * sw, y + half, ml0 + land), ["concrete", "concrete", "plaster", "concrete", "concrete", "concrete"])
	# flight B: x in [sx+sw, sx+2sw], from (ze, y+half) back to (zs, y+fh)
	for i in steps:
		var za := ze - dirz * tread * i
		var zb := ze - dirz * tread * (i + 1)
		mb.box(Vector3(sx + sw, y + half + rise * i, min(za, zb)), Vector3(sx + 2 * sw, y + half + rise * (i + 1), max(za, zb)), ["concrete", "concrete", "", "concrete", "concrete", "concrete"], false)
	_ramp(mb, Vector3(sx + sw, y + half, ze), Vector3(sx + 2 * sw, y + fh, zs))
	# thin wall between the flights
	mb.box(Vector3(sx + sw - 0.05, y, min(zs, ze)), Vector3(sx + sw + 0.05, y + half + 1.0, max(zs, ze)), ["plaster", "plaster", "", "plaster", "plaster", "plaster"])

## invisible collision ramp from a (low corner) to b (high corner); x range a.x..b.x
static func _ramp(mb, a: Vector3, b: Vector3) -> void:
	var dz := b.z - a.z
	var dy := b.y - a.y
	var length := sqrt(dz * dz + dy * dy)
	var ang := atan2(dy, abs(dz)) * (-1.0 if dz > 0 else 1.0)
	var c := Vector3((a.x + b.x) * 0.5, (a.y + b.y) * 0.5 + 0.03, (a.z + b.z) * 0.5)
	var tr := Transform3D(Basis(Vector3.RIGHT, ang), c)
	mb.ramps.append([tr, Vector3(abs(b.x - a.x), 0.1, length + 0.1)])

static func _rails(mb, s: Dictionary, y: float) -> void:
	var sw: float = s.sw; var sx: float = s.sx
	var r: Rect2 = s.rect
	# rail along the inner long side (x = sx + 2sw) beside the hole, and the far end
	var z_a: float = r.position.y + (0.0 if s.flip else s.land)
	var z_b: float = r.end.y - (s.land if s.flip else 0.0)
	var rx: float = sx - 0.08 if s.fx else sx + 2 * sw
	mb.box(Vector3(rx, y, z_a), Vector3(rx + 0.08, y + 1.0, z_b), ["metal", "metal", "", "metal", "metal", "metal"])
	var ze: float = r.end.y if not s.flip else r.position.y
	mb.box(Vector3(sx, y, ze - 0.04), Vector3(sx + 2 * sw, y + 1.0, ze + 0.04), ["metal", "metal", "", "metal", "metal", "metal"])

## partition walls with door gaps, never through the stair zone
static func _rooms(mb, b: Dictionary, g, k: int, y: float, fh: float, ir: Rect2, keep: Rect2) -> void:
	if b.kind == "warehouse" or (b.kind == "tower" and k == 0):
		return
	var wm := "plaster"
	if b.kind == "house":
		wm = "wallpaper%d" % (b.tex % 2)
	elif k < 0:
		wm = "basement"
	var h := fh - SL
	var id: Vector3i = b.id
	var rnd := func(i: int) -> float: return g.rf(id.x * 131 + id.z, id.y * 977 + k, 5000 + i)
	if k < 0:
		# basement: pillars for towers, nothing in houses
		if b.kind != "house":
			var px := ir.position.x + 6.0
			while px < ir.end.x - 3.0:
				var pz := ir.position.y + 6.0
				while pz < ir.end.y - 3.0:
					if not keep.has_point(Vector2(px, pz)):
						mb.box1(Vector3(px - 0.3, y, pz - 0.3), Vector3(px + 0.3, y + h, pz + 0.3), "basement")
					pz += 7.0
				px += 7.0
		return
	# a long wall splitting the floor, then cross walls every 5-8 m
	var along_x := ir.size.x >= ir.size.y
	var lines := []
	if along_x:
		var zc: float = ir.position.y + ir.size.y * (0.4 + rnd.call(0) * 0.2)
		lines.append([Vector2(ir.position.x, zc), Vector2(ir.end.x, zc), true])
		var x: float = ir.position.x + 5.0 + rnd.call(1) * 3.0
		var n := 0
		while x < ir.end.x - 4.0 and n < 8:
			var side := n % 2 == 0
			lines.append([Vector2(x, ir.position.y if side else zc), Vector2(x, zc if side else ir.end.y), false])
			x += 5.0 + rnd.call(2 + n) * 3.0
			n += 1
	else:
		var xc: float = ir.position.x + ir.size.x * (0.4 + rnd.call(0) * 0.2)
		lines.append([Vector2(xc, ir.position.y), Vector2(xc, ir.end.y), true])
		var z: float = ir.position.y + 5.0 + rnd.call(1) * 3.0
		var n := 0
		while z < ir.end.y - 4.0 and n < 8:
			var side := n % 2 == 0
			lines.append([Vector2(ir.position.x if side else xc, z), Vector2(xc if side else ir.end.x, z), false])
			z += 5.0 + rnd.call(2 + n) * 3.0
			n += 1
	var li := 0
	for L in lines:
		li += 1
		var a: Vector2 = L[0]; var e: Vector2 = L[1]
		var horiz: bool = abs(e.y - a.y) < 0.01
		var t0: float = a.x if horiz else a.y
		var t1: float = e.x if horiz else e.y
		var c: float = a.y if horiz else a.x
		# clip against the stair zone
		var segs := [[t0, t1]]
		var kr := keep
		var hit: bool = (c > kr.position.y and c < kr.end.y) if horiz else (c > kr.position.x and c < kr.end.x)
		if hit:
			var k0: float = kr.position.x if horiz else kr.position.y
			var k1: float = kr.end.x if horiz else kr.end.y
			segs = []
			if k0 > t0: segs.append([t0, min(k0, t1)])
			if k1 < t1: segs.append([max(k1, t0), t1])
		for sg in segs:
			var s0: float = sg[0]; var s1: float = sg[1]
			if s1 - s0 < 1.0:
				continue
			# door gaps every ~5 m on the long wall, one per short wall
			var gaps := []
			if L[2]:
				var p: float = s0 + 2.0 + rnd.call(40 + li) * 2.0
				while p < s1 - 2.0:
					gaps.append(p)
					p += 4.5 + rnd.call(60 + li) * 3.0
			elif s1 - s0 > 3.4:
				gaps.append(s0 + 1.7 + rnd.call(80 + li) * max(0.0, s1 - s0 - 3.4))
			elif s1 - s0 > 1.2:
				gaps.append((s0 + s1) * 0.5)
			var cur := s0
			for gp in gaps:
				var gA: float = gp - 0.5
				var gB: float = gp + 0.5
				if gA - cur > 0.05:
					_pw(mb, horiz, c, cur, gA, y, h, wm)
				# lintel above the door
				_pw(mb, horiz, c, gA, gB, y + 2.1, h - 2.1, wm)
				cur = gB
			if s1 - cur > 0.05:
				_pw(mb, horiz, c, cur, s1, y, h, wm)

static func _pw(mb, horiz: bool, c: float, a: float, e: float, y: float, h: float, m: String) -> void:
	var t := 0.06
	if horiz:
		mb.box(Vector3(a, y, c - t), Vector3(e, y + h, c + t), [m, m, "", m, m, m])
	else:
		mb.box(Vector3(c - t, y, a), Vector3(c + t, y + h, e), [m, m, "", m, m, m])

# furniture sets by kind (indices into props.gd FURN)
const SET_HOUSE0 := [2, 3, 4, 5, 5, 9, 10, 11, 12, 15, 16, 20, 22, 24]
const SET_HOUSE1 := [0, 1, 0, 8, 13, 14, 23, 24, 20, 3]
const SET_APART := [0, 1, 2, 4, 5, 9, 10, 12, 13, 15, 16, 8, 20, 24, 17]
const SET_OFFICE := [6, 7, 6, 7, 8, 23, 20, 19, 17, 18, 4, 5]
const SET_BASE := [17, 18, 17, 18, 21, 19, 23, 11]
const SET_WARE := [17, 18, 17, 18, 17, 18, 19]

static func _furnish(mb, b: Dictionary, g, k: int, y: float, ir: Rect2, keep: Rect2) -> void:
	const Props := preload("res://scripts/props.gd")
	if Props.furn_aabb.is_empty():
		return
	var set: Array = SET_APART
	var n := 9
	match b.kind:
		"house": set = SET_HOUSE0 if k == 0 else SET_HOUSE1; n = 8
		"tower": set = SET_OFFICE; n = 12 if k > 0 else 4
		"warehouse": set = SET_WARE; n = 16
	if k < 0:
		set = SET_BASE
		n = 7
	var id: Vector3i = b.id
	var placed := [keep]
	# keep the street door clear
	var c := Vector2(b.x + b.w * 0.5, b.z + b.d * 0.5)
	if k == 0:
		match int(b.door):
			0: placed.append(Rect2(c.x - 2.0, b.z, 4.0, 3.0))
			1: placed.append(Rect2(c.x - 2.0, b.z + b.d - 3.0, 4.0, 3.0))
			2: placed.append(Rect2(b.x, c.y - 2.0, 3.0, 4.0))
			3: placed.append(Rect2(b.x + b.w - 3.0, c.y - 2.0, 3.0, 4.0))
	for j in n * 3:
		if placed.size() - 2 >= n:
			break
		var r: float = g.rf(id.x * 17 + j, id.y * 31 + k, 7000 + id.z)
		var fi: int = set[int(r * set.size()) % set.size()]
		var ab: AABB = Props.furn_aabb[fi]
		var side: int = g.ri(id.x + j, id.y + k * 7, 7100 + id.z, 4)
		var t: float = g.rf(id.x * 3 + j, id.y + k, 7200 + id.z)
		# rotate so the back is on the wall
		var rot = [0.0, PI, PI * 0.5, -PI * 0.5][side]
		var w := ab.size.x
		var d := ab.size.z
		var pos := Vector2.ZERO
		var fp := Rect2()
		match side:
			0:
				pos = Vector2(ir.position.x + w * 0.5 + t * (ir.size.x - w), ir.position.y + d * 0.5 + 0.05)
				fp = Rect2(pos.x - w * 0.5, pos.y - d * 0.5, w, d)
			1:
				pos = Vector2(ir.position.x + w * 0.5 + t * (ir.size.x - w), ir.end.y - d * 0.5 - 0.05)
				fp = Rect2(pos.x - w * 0.5, pos.y - d * 0.5, w, d)
			2:
				pos = Vector2(ir.position.x + d * 0.5 + 0.05, ir.position.y + w * 0.5 + t * (ir.size.y - w))
				fp = Rect2(pos.x - d * 0.5, pos.y - w * 0.5, d, w)
			3:
				pos = Vector2(ir.end.x - d * 0.5 - 0.05, ir.position.y + w * 0.5 + t * (ir.size.y - w))
				fp = Rect2(pos.x - d * 0.5, pos.y - w * 0.5, d, w)
		if b.kind == "warehouse":
			# boxes in stacks in the open floor too
			pos = Vector2(ir.position.x + 2.0 + t * (ir.size.x - 4.0), ir.position.y + 2.0 + g.rf(id.x, j + k, 7300) * (ir.size.y - 4.0))
			fp = Rect2(pos.x - w * 0.5, pos.y - d * 0.5, w, d)
		var bad := false
		for q in placed:
			if q.grow(0.15).intersects(fp):
				bad = true
				break
		if bad:
			continue
		placed.append(fp)
		var sc: float = Props.furn_scale[fi]
		var basis := Basis(Vector3.UP, rot).scaled(Vector3.ONE * sc)
		var center := Vector3(ab.position.x + ab.size.x * 0.5, ab.position.y, ab.position.z + ab.size.z * 0.5)
		var tr := Transform3D(basis, Vector3(pos.x, y, pos.y) - Basis(Vector3.UP, rot) * center)
		mb.furn.append([fi, tr])
		if ab.size.y > 0.35:
			mb.boxes.append([Vector3(pos.x, y + ab.size.y * 0.5, pos.y), Vector3(fp.size.x, ab.size.y, fp.size.y)])
