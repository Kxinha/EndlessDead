## Trees, cars and street furniture as MultiMeshes per chunk.
extends RefCounted

const CARS := [["BasicCar", "CarTexture"], ["SimpleCarHigh", "CarTexture"], ["SimpleCarShort", "CarTexture"],
	["Taxi", "TaxiTexture"], ["CopCar", "CopTexture"], ["RaceCar", "RaceCarTexture"], ["Truck", "TruckTexture"], ["BasicCar", "CarTexture"]]
const CAR_SCALE := 1.0

# furniture: name, max horizontal size in metres
const FURN := [["bedSingle", 2.0], ["bedDouble", 2.1], ["loungeSofa", 2.1], ["loungeChair", 0.9], ["table", 1.6],
	["chair", 0.5], ["desk", 1.5], ["chairDesk", 0.6], ["bookcaseClosedWide", 1.6], ["kitchenFridge", 0.8],
	["kitchenStove", 0.75], ["kitchenCabinet", 0.75], ["kitchenSink", 0.75], ["toilet", 0.7], ["bathtub", 1.7],
	["cabinetTelevision", 1.5], ["televisionVintage", 0.7], ["cardboardBoxClosed", 0.6], ["cardboardBoxOpen", 0.6],
	["trashcan", 0.45], ["pottedPlant", 0.5], ["washer", 0.7], ["lampRoundFloor", 0.45], ["bookcaseOpen", 1.2], ["sideTableDrawers", 0.6]]
static var furn_meshes := []
static var furn_aabb := []      # scaled AABBs (thread safe read only)
static var furn_scale := []

static func load_furniture() -> void:
	if not furn_meshes.is_empty():
		return
	for f in FURN:
		var m: Mesh = load("res://assets/furniture/%s.obj" % f[0])
		var ab := m.get_aabb()
		var sc: float = f[1] / max(0.01, max(ab.size.x, ab.size.z))
		furn_meshes.append(m)
		furn_scale.append(sc)
		furn_aabb.append(AABB(ab.position * sc, ab.size * sc))

var car_meshes := []
var car_sizes := []
var trunk: Mesh
var crown: Mesh
var pine: Mesh
var lamp: Mesh
var city_trees := []
var wild_trees := []
const CITY_T := ["tree_default", "tree_oak", "tree_detailed", "tree_fat", "tree_default_fall"]
const WILD_T := ["tree_pineTallA", "tree_pineRoundA", "tree_tall_dark", "tree_simple", "tree_oak"]

func _init() -> void:
	load_furniture()
	for c in CARS:
		var m: Mesh = load("res://assets/props/cars/%s.obj" % c[0])
		var mat := StandardMaterial3D.new()
		mat.albedo_texture = load("res://assets/props/cars/%s.png" % c[1])
		mat.albedo_color = Color(0.62, 0.6, 0.56)   # dusty, abandoned
		mat.roughness = 0.7
		mat.metallic = 0.2
		var mm := m.duplicate() as Mesh
		for s in mm.get_surface_count():
			mm.surface_set_material(s, mat)
		car_meshes.append(mm)
		car_sizes.append(mm.get_aabb())
	var t := CylinderMesh.new()
	t.top_radius = 0.12; t.bottom_radius = 0.2; t.height = 3.0; t.radial_segments = 6; t.rings = 1
	t.material = Lib.mat("bark")
	trunk = t
	var c := SphereMesh.new()
	c.radius = 1.8; c.height = 3.2; c.radial_segments = 8; c.rings = 4
	var lm := StandardMaterial3D.new()
	lm.albedo_texture = load("res://assets/tex/Grass004_c.jpg")
	lm.albedo_color = Color(0.55, 0.7, 0.45)
	lm.uv1_scale = Vector3(2, 2, 2)
	lm.roughness = 1.0
	c.material = lm
	crown = c
	var p := CylinderMesh.new()
	p.top_radius = 0.0; p.bottom_radius = 1.8; p.height = 5.0; p.radial_segments = 7; p.rings = 2
	var pm := lm.duplicate()
	pm.albedo_color = Color(0.32, 0.45, 0.3)
	p.material = pm
	pine = p
	lamp = load("res://assets/props/street/Streetlight_Single.obj")
	for tn in CITY_T:
		city_trees.append(_glb_mesh("res://assets/trees/%s.glb" % tn))
	for tn in WILD_T:
		wild_trees.append(_glb_mesh("res://assets/trees/%s.glb" % tn))

func _glb_mesh(path: String) -> Mesh:
	var sc: Node = load(path).instantiate()
	var mi: MeshInstance3D = sc.find_children("*", "MeshInstance3D")[0]
	var m: Mesh = mi.mesh
	sc.free()
	return m

func populate(node: Node3D, desc: Dictionary, near: bool) -> void:
	var forest: bool = desc.biome == 4
	# trees (Kenney nature kit), one multimesh per model
	var n: int = desc.trees.size()
	if n > 0:
		var set: Array = wild_trees if forest or desc.biome == 5 else city_trees
		var groups := {}
		for i in n:
			var t: Vector3 = desc.trees[i]
			var ti := int(abs(t.x * 7.31 + t.z * 3.17)) % set.size()
			groups.get_or_add(ti, []).append(t)
		for ti in groups:
			var list: Array = groups[ti]
			var mm := _mm(set[ti], list.size())
			mm.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON
			for i in list.size():
				var t: Vector3 = list[i]
				var sc := 4.5 * t.y
				mm.multimesh.set_instance_transform(i, Transform3D(Basis(Vector3.UP, t.x * 1.7).scaled(Vector3.ONE * sc), Vector3(t.x, 0, t.z)))
			node.add_child(mm)
		if near:
			var body := StaticBody3D.new()
			for t in desc.trees:
				var cs := CollisionShape3D.new()
				var sh := CylinderShape3D.new()
				sh.radius = 0.3; sh.height = 3.0
				cs.shape = sh
				cs.position = Vector3(t.x, 1.5, t.z)
				body.add_child(cs)
			node.add_child(body)
	# cars, grouped by model
	var by := {}
	for c in desc.cars:
		by.get_or_add(int(c.w), []).append(c)
	var cbody: StaticBody3D = null
	for m in by:
		var list: Array = by[m]
		var mi := _mm(car_meshes[m], list.size())
		var ab: AABB = car_sizes[m]
		for i in list.size():
			var c: Vector4 = list[i]
			var tr := Transform3D(Basis(Vector3.UP, c.z).scaled(Vector3.ONE * CAR_SCALE), Vector3(c.x, -ab.position.y * CAR_SCALE, c.y))
			mi.multimesh.set_instance_transform(i, tr)
			if near:
				if cbody == null:
					cbody = StaticBody3D.new()
				var cs := CollisionShape3D.new()
				var sh := BoxShape3D.new()
				sh.size = ab.size * CAR_SCALE
				cs.shape = sh
				cs.transform = tr * Transform3D(Basis(), ab.get_center())
				cbody.add_child(cs)
		node.add_child(mi)
	if cbody:
		node.add_child(cbody)
	# street lamps at the block corners (not in the wild)
	if desc.biome < 4 and lamp:
		var ox: float = desc.cx * 96.0
		var oz: float = desc.cz * 96.0
		var pts := [Vector3(ox + 6.0, 0, oz + 30.0), Vector3(ox + 66.0, 0, oz + 6.0), Vector3(ox + 90.0, 0, oz + 60.0), Vector3(ox + 30.0, 0, oz + 90.0)]
		var ml := _mm(lamp, pts.size())
		for i in pts.size():
			ml.multimesh.set_instance_transform(i, Transform3D(Basis(Vector3.UP, i * PI * 0.5), pts[i]))
		node.add_child(ml)

func furnish(node: Node3D, list: Array) -> void:
	if list.is_empty():
		return
	var by := {}
	for e in list:
		by.get_or_add(int(e[0]), []).append(e[1])
	for i in by:
		var ts: Array = by[i]
		var mi := _mm(furn_meshes[i], ts.size())
		for j in ts.size():
			mi.multimesh.set_instance_transform(j, ts[j])
		node.add_child(mi)

func _mm(mesh: Mesh, n: int) -> MultiMeshInstance3D:
	var mm := MultiMesh.new()
	mm.transform_format = MultiMesh.TRANSFORM_3D
	mm.mesh = mesh
	mm.instance_count = n
	var mi := MultiMeshInstance3D.new()
	mi.multimesh = mm
	return mi
