## Collects textured boxes/quads per material and makes one ArrayMesh.
## UVs are world space so textures line up across pieces.
extends RefCounted

var st := {}        # material name -> [verts, normals, uvs, indices]
var boxes := []     # collision: [center Vector3, size Vector3]
var ramps := []     # collision: [Transform3D, size Vector3]
var furn := []      # [model index, Transform3D]

func _arr(m: String) -> Array:
	if not st.has(m):
		st[m] = [PackedVector3Array(), PackedVector3Array(), PackedVector2Array(), PackedInt32Array()]
	return st[m]

## quad with corners a b c d (counter clockwise seen from the front), normal n
func quad(m: String, a: Vector3, b: Vector3, c: Vector3, d: Vector3, n: Vector3) -> void:
	if m == "":
		return
	var s: Vector2 = Lib.scale[m]
	var A := _arr(m)
	var base: int = A[0].size()
	for p in [a, b, c, d]:
		A[0].append(p)
		A[1].append(n)
		var uv: Vector2
		if abs(n.y) > 0.5:
			uv = Vector2(p.x, p.z)
		elif abs(n.x) > 0.5:
			uv = Vector2(-p.z * sign(n.x), -p.y)
		else:
			uv = Vector2(p.x * sign(n.z), -p.y)
		A[2].append(uv * s)
	A[3].append_array([base, base + 2, base + 1, base, base + 3, base + 2])

## axis aligned box; faces: [-x, +x, -y, +y, -z, +z] material names ("" skips)
func box(mn: Vector3, mx: Vector3, f: Array, collide: bool = true) -> void:
	var x0 := mn.x; var y0 := mn.y; var z0 := mn.z
	var x1 := mx.x; var y1 := mx.y; var z1 := mx.z
	# Godot front faces are clockwise: list corners so that the face looks outwards
	quad(f[0], Vector3(x0, y0, z1), Vector3(x0, y1, z1), Vector3(x0, y1, z0), Vector3(x0, y0, z0), Vector3.LEFT)
	quad(f[1], Vector3(x1, y0, z0), Vector3(x1, y1, z0), Vector3(x1, y1, z1), Vector3(x1, y0, z1), Vector3.RIGHT)
	quad(f[2], Vector3(x0, y0, z0), Vector3(x1, y0, z0), Vector3(x1, y0, z1), Vector3(x0, y0, z1), Vector3.DOWN)
	quad(f[3], Vector3(x0, y1, z1), Vector3(x1, y1, z1), Vector3(x1, y1, z0), Vector3(x0, y1, z0), Vector3.UP)
	quad(f[4], Vector3(x1, y0, z0), Vector3(x0, y0, z0), Vector3(x0, y1, z0), Vector3(x1, y1, z0), Vector3.FORWARD)
	quad(f[5], Vector3(x0, y0, z1), Vector3(x1, y0, z1), Vector3(x1, y1, z1), Vector3(x0, y1, z1), Vector3.BACK)
	if collide:
		boxes.append([(mn + mx) * 0.5, mx - mn])

func box1(mn: Vector3, mx: Vector3, m: String, collide: bool = true) -> void:
	box(mn, mx, [m, m, m, m, m, m], collide)

## flat ground rect at height y (top face only)
func floor_rect(r: Rect2, y: float, m: String) -> void:
	quad(m, Vector3(r.position.x, y, r.end.y), Vector3(r.end.x, y, r.end.y),
		Vector3(r.end.x, y, r.position.y), Vector3(r.position.x, y, r.position.y), Vector3.UP)

## quad that faces "out" whatever the corner order
func quad_out(m: String, a: Vector3, b: Vector3, c: Vector3, d: Vector3, out: Vector3) -> void:
	var n := (b - a).cross(c - a)
	if n.dot(out) < 0.0:
		var t := b
		b = d
		d = t
		n = -n
	quad(m, a, b, c, d, n.normalized())

func tri_out(m: String, a: Vector3, b: Vector3, c: Vector3, out: Vector3) -> void:
	quad_out(m, a, b, c, c, out)

## quad with explicit uvs (roads)
func quad_uv(m: String, p: Array, uv: Array, n: Vector3) -> void:
	var A := _arr(m)
	var base: int = A[0].size()
	for i in 4:
		A[0].append(p[i]); A[1].append(n); A[2].append(uv[i])
	A[3].append_array([base, base + 2, base + 1, base, base + 3, base + 2])

var final := []

## heavy part, safe on a worker thread
func prepare(tangents: bool = true) -> void:
	final = []
	for m in st:
		var A: Array = st[m]
		if A[3].is_empty():
			continue
		var arrays := []
		arrays.resize(Mesh.ARRAY_MAX)
		arrays[Mesh.ARRAY_VERTEX] = A[0]
		arrays[Mesh.ARRAY_NORMAL] = A[1]
		arrays[Mesh.ARRAY_TEX_UV] = A[2]
		arrays[Mesh.ARRAY_INDEX] = A[3]
		if tangents and Lib.mats[m].normal_enabled:
			var t := SurfaceTool.new()
			t.create_from_arrays(arrays)
			t.generate_tangents()
			arrays = t.commit_to_arrays()
		final.append([arrays, m])
	st.clear()

func commit(tangents: bool = true) -> ArrayMesh:
	if final.is_empty() and not st.is_empty():
		prepare(tangents)
	var mesh := ArrayMesh.new()
	for f in final:
		mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, f[0])
		mesh.surface_set_material(mesh.get_surface_count() - 1, Lib.mats[f[1]])
	return mesh

func make_body() -> StaticBody3D:
	if boxes.is_empty() and ramps.is_empty():
		return null
	var body := StaticBody3D.new()
	for b in boxes:
		var cs := CollisionShape3D.new()
		var sh := BoxShape3D.new()
		sh.size = b[1]
		cs.shape = sh
		cs.position = b[0]
		body.add_child(cs)
	for r in ramps:
		var cs := CollisionShape3D.new()
		var sh := BoxShape3D.new()
		sh.size = r[1]
		cs.shape = sh
		cs.transform = r[0]
		body.add_child(cs)
	return body
