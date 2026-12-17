## Builds the static geometry of one chunk (runs on a worker thread).
extends RefCounted

const MeshB := preload("res://scripts/meshb.gd")
const Bld := preload("res://scripts/building.gd")
const Gen := preload("res://scripts/gen.gd")

const GROUND_MAT := ["grass", "concrete", "forest", "gravel"]

## returns {mesh_arrays: MeshB, near: bool}
static func build(g, desc: Dictionary, near: bool) -> Object:
	var mb := MeshB.new()
	var CS := Gen.CS
	var R := Gen.ROAD
	var ox: float = desc.cx * CS
	var oz: float = desc.cz * CS
	var aw := R - Gen.WALK   # asphalt half width (5)
	var b: int = desc.biome
	var road_m := "road"
	# ---- roads (texture lane lines along the road), corners plain asphalt
	_road(mb, Rect2(ox + aw, oz, CS - 2 * aw, aw), true, 0.5, road_m)
	_road(mb, Rect2(ox + aw, oz + CS - aw, CS - 2 * aw, aw), true, 0.0, road_m)
	_road(mb, Rect2(ox, oz + aw, aw, CS - 2 * aw), false, 0.5, road_m)
	_road(mb, Rect2(ox + CS - aw, oz + aw, aw, CS - 2 * aw), false, 0.0, road_m)
	for c in [Vector2(ox, oz), Vector2(ox + CS - aw, oz), Vector2(ox, oz + CS - aw), Vector2(ox + CS - aw, oz + CS - aw)]:
		mb.floor_rect(Rect2(c, Vector2(aw, aw)), 0.0, "asphalt")
	# ---- sidewalk ring with a curb
	var outer := Rect2(ox + aw, oz + aw, CS - 2 * aw, CS - 2 * aw)
	var inner := Rect2(ox + R, oz + R, CS - 2 * R, CS - 2 * R)
	var wm := "walk" if b != Gen.B.FOREST and b != Gen.B.FARM else "dirt"
	var ch := 0.08
	for r in Bld._sub(outer, inner):
		mb.box(Vector3(r.position.x, -0.2, r.position.y), Vector3(r.end.x, ch, r.end.y), ["concrete", "concrete", "", wm, "concrete", "concrete"], false)
	# ---- inner ground minus footprints
	var holes := []
	for bd in desc.buildings:
		holes.append(Rect2(bd.x, bd.z, bd.w, bd.d))
	var gm: String = GROUND_MAT[desc.ground]
	if b == Gen.B.SUBURB:
		gm = "grass"
	for r in Bld.sub_many(inner, holes):
		mb.floor_rect(r, 0.02, gm)
	# suburb driveways / footpaths from the door to the road
	if b == Gen.B.SUBURB or b == Gen.B.FARM or b == Gen.B.FOREST:
		for bd in desc.buildings:
			var p := _path_rect(bd, inner)
			if p.size.x > 0:
				mb.floor_rect(p, 0.04, "concrete" if b == Gen.B.SUBURB else "dirt")
	# ---- buildings
	for bd in desc.buildings:
		if near:
			Bld.near(mb, bd, g)
		else:
			Bld.far(mb, bd)
	# ---- ground collision (only near chunks get physics)
	if near:
		mb.boxes.append([Vector3(ox + CS * 0.5, -0.5, oz + R * 0.5), Vector3(CS, 1.0, R)])
		mb.boxes.append([Vector3(ox + CS * 0.5, -0.5, oz + CS - R * 0.5), Vector3(CS, 1.0, R)])
		mb.boxes.append([Vector3(ox + R * 0.5, -0.5, oz + CS * 0.5), Vector3(R, 1.0, CS - 2 * R)])
		mb.boxes.append([Vector3(ox + CS - R * 0.5, -0.5, oz + CS * 0.5), Vector3(R, 1.0, CS - 2 * R)])
		for r in Bld.sub_many(inner, holes):
			mb.boxes.append([Vector3(r.get_center().x, -0.5, r.get_center().y), Vector3(r.size.x, 1.0, r.size.y)])
	else:
		mb.boxes.clear()
		mb.ramps.clear()
	return mb

static func _road(mb, r: Rect2, along_x: bool, t0: float, m: String) -> void:
	var p := [Vector3(r.position.x, 0, r.end.y), Vector3(r.end.x, 0, r.end.y), Vector3(r.end.x, 0, r.position.y), Vector3(r.position.x, 0, r.position.y)]
	var uv := []
	for q in p:
		if along_x:
			uv.append(Vector2(t0 + (q.z - r.position.y) / 10.0, q.x / 10.0))
		else:
			uv.append(Vector2(t0 + (q.x - r.position.x) / 10.0, q.z / 10.0))
	mb.quad_uv(m, p, uv, Vector3.UP)

static func _path_rect(bd: Dictionary, inner: Rect2) -> Rect2:
	var cx: float = bd.x + bd.w * 0.5
	var cz: float = bd.z + bd.d * 0.5
	match int(bd.door):
		0: return Rect2(cx - 0.8, inner.position.y, 1.6, bd.z - inner.position.y)
		1: return Rect2(cx - 0.8, bd.z + bd.d, 1.6, inner.end.y - bd.z - bd.d)
		2: return Rect2(inner.position.x, cz - 0.8, bd.x - inner.position.x, 1.6)
		3: return Rect2(bd.x + bd.w, cz - 0.8, inner.end.x - bd.x - bd.w, 1.6)
	return Rect2()
