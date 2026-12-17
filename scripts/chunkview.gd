## Draws one level of one chunk: textured floors, road paint, walls, windows, stairs,
## furniture, doors, blood and bodies. Walls get light occluders (sight is blocked by them).
extends Node2D

const C := 32
const N := 64
var world
var L: Dictionary
var door_nodes := {}       # key -> Node2D
var occ := []              # LightOccluder2D nodes
var roofs: Node2D
var decal_node: Node2D
var objs_node: Node2D
var wall_node: Node2D

func build() -> void:
	texture_repeat = CanvasItem.TEXTURE_REPEAT_ENABLED
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	decal_node = Node2D.new()
	decal_node.draw.connect(_draw_decals)
	add_child(decal_node)
	objs_node = Node2D.new()
	objs_node.draw.connect(_draw_objs)
	objs_node.z_index = 2
	add_child(objs_node)
	wall_node = Node2D.new()
	wall_node.draw.connect(_draw_walls.bind(wall_node))
	wall_node.z_index = 4
	add_child(wall_node)
	for r in L.walls:
		var o := LightOccluder2D.new()
		var poly := OccluderPolygon2D.new()
		var rr := Rect2(Vector2(r.position) * C, Vector2(r.size) * C)
		poly.polygon = PackedVector2Array([rr.position, Vector2(rr.end.x, rr.position.y), rr.end, Vector2(rr.position.x, rr.end.y)])
		o.occluder = poly
		add_child(o)
		occ.append(o)
	for d in L.doors:
		var dn := Node2D.new()
		dn.set_meta("key", d.key)
		dn.set_meta("d", d)
		dn.z_index = 5
		var o := LightOccluder2D.new()
		var poly := OccluderPolygon2D.new()
		var w := float(d.len * C)
		poly.polygon = PackedVector2Array([Vector2(0, -3), Vector2(w, -3), Vector2(w, 3), Vector2(0, 3)])
		o.occluder = poly
		o.name = "Occ"
		dn.add_child(o)
		dn.draw.connect(_draw_door.bind(dn))
		add_child(dn)
		door_nodes[d.key] = dn
		update_door(d.key)
	if L.z == 0:
		roofs = Node2D.new()
		roofs.z_index = 40
		roofs.texture_repeat = CanvasItem.TEXTURE_REPEAT_ENABLED
		roofs.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
		roofs.draw.connect(_draw_roofs)
		var um := CanvasItemMaterial.new()
		um.light_mode = CanvasItemMaterial.LIGHT_MODE_UNSHADED
		roofs.material = um
		add_child(roofs)
	queue_redraw()

func set_active(on: bool) -> void:
	for o in occ:
		o.visible = on
	for k in door_nodes:
		door_nodes[k].get_node("Occ").visible = on
	if roofs:
		roofs.visible = on or world.z > 0
		roofs.queue_redraw()

func walls_changed() -> void:
	wall_node.queue_redraw()

func decals_changed() -> void:
	decal_node.queue_redraw()

func update_door(dk: String) -> void:
	var dn: Node2D = door_nodes.get(dk)
	if dn == null:
		return
	var d: Dictionary = dn.get_meta("d")
	var st: Dictionary = world.doors[dk]
	dn.visible = not st.broken
	# hinge at the first cell, the panel runs along the wall when closed
	var hinge := Vector2(d.x, d.y) * C + (Vector2(0, C * 0.5) if d.horiz else Vector2(C * 0.5, 0))
	dn.position = hinge
	var base := 0.0 if d.horiz else PI * 0.5
	dn.rotation = base + float(st.a)
	dn.queue_redraw()

func _floor_tex(f: int):
	return Lib.FLOORS.get(f)

func _draw() -> void:
	var fl: PackedByteArray = L.floor
	# floors as horizontal runs of the same material, textures aligned to the world
	var org := position
	for y in N:
		var x := 0
		while x < N:
			var f: int = fl[y * N + x]
			var x1 := x + 1
			while x1 < N and fl[y * N + x1] == f:
				x1 += 1
			if f != 0:
				var d: Array = Lib.FLOORS[f]
				var tx: Texture2D = Lib.t(d[0])
				var rect := Rect2(x * C, y * C, (x1 - x) * C, C)
				var k: float = tx.get_width() / (float(d[1]) * 64.0)
				var src := Rect2((org + rect.position) * k, rect.size * k)
				draw_texture_rect_region(tx, rect, src, d[2])
			x = x1
	# road paint
	if L.z == 0 and L.biome != 4:
		var rw := 12 * C
		for i in range(12, N, 3):
			draw_rect(Rect2(i * C + 8, rw * 0.5 - 3, C * 1.4, 6), Color(0.85, 0.8, 0.35, 0.8))
			draw_rect(Rect2(rw * 0.5 - 3, i * C + 8, 6, C * 1.4), Color(0.85, 0.8, 0.35, 0.8))
		# kerb
		draw_rect(Rect2(rw, rw, (N - 12) * C, 3), Color(0.25, 0.25, 0.25))
		draw_rect(Rect2(rw, rw, 3, (N - 12) * C), Color(0.25, 0.25, 0.25))
		# crossing stripes
		for i in 5:
			draw_rect(Rect2(rw + 10, 20 + i * 70, 40, 34), Color(0.85, 0.85, 0.82, 0.55))
			draw_rect(Rect2(20 + i * 70, rw + 10, 34, 40), Color(0.85, 0.85, 0.82, 0.55))
	# stairs: steps + arrow
	for s in L.stairs:
		var r := Rect2(Vector2(s.r.position) * C, Vector2(s.r.size) * C)
		var n := int(r.size.y / 10)
		for i in n:
			var t := float(i) / n
			var sh: float = (t if s.dir > 0 else 1.0 - t) * 0.5
			draw_rect(Rect2(r.position.x, r.position.y + i * 10, r.size.x, 9), Color(0.45 - sh * 0.5, 0.36 - sh * 0.4, 0.28 - sh * 0.3))
		var c := r.get_center()
		var a := Vector2(0, -1 if s.dir > 0 else 1)
		draw_colored_polygon(PackedVector2Array([c + a * 18, c + Vector2(-12, 0) - a * 4, c + Vector2(12, 0) - a * 4]), Color(0.95, 0.9, 0.7, 0.9))

func _draw_walls(node: Node2D) -> void:
	var dark := Color(0.13, 0.12, 0.12)
	var top := Color(0.36, 0.31, 0.27)
	var inner := Color(0.62, 0.58, 0.52)
	for r in L.walls:
		var rr := Rect2(Vector2(r.position) * C, Vector2(r.size) * C)
		var k: int = L.wall_kind.get(r.position.y * N + r.position.x, 1)
		node.draw_rect(rr, dark)
		node.draw_rect(rr.grow(-4), inner if k == 2 else top)
	var org := Vector2i(L.cx * N, L.cz * N)
	for r in L.windows:
		var rr := Rect2(Vector2(r.position) * C, Vector2(r.size) * C)
		node.draw_rect(rr, dark)
		var glass := rr.grow(-5)
		var broken: bool = world.broken_windows.has(Vector3i(org.x + r.position.x, org.y + r.position.y, L.z)) or \
			world.broken_windows.has(Vector3i(org.x + r.end.x - 1, org.y + r.end.y - 1, L.z))
		if broken:
			node.draw_rect(glass, Color(0.05, 0.05, 0.06, 0.9))
			node.draw_line(glass.position, glass.position + glass.size * Vector2(0.4, 0.7), Color(0.6, 0.75, 0.8, 0.8), 2)
			node.draw_line(glass.end, glass.end - glass.size * Vector2(0.3, 0.5), Color(0.6, 0.75, 0.8, 0.8), 2)
		else:
			node.draw_rect(glass, Color(0.55, 0.72, 0.8, 0.85))
			node.draw_line(glass.position, glass.end, Color(1, 1, 1, 0.35), 2)

func _draw_objs() -> void:
	for ob in L.objs:
		var tx: Texture2D = Lib.sprite("obj/" + ob[0])
		if tx == null:
			continue
		var rect := Rect2(Vector2(ob[1], ob[2]) * C, Vector2(ob[6], ob[7]) * C)
		var col := Color.WHITE
		if ob[5] != "" and world.looted.has(ob[5]):
			col = Color(0.65, 0.62, 0.6)
		if ob[3] != 0:
			objs_node.draw_set_transform(rect.get_center(), deg_to_rad(ob[3]), Vector2.ONE)
			objs_node.draw_texture_rect(tx, Rect2(-rect.size * 0.5, rect.size), false, col)
			objs_node.draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)
		else:
			objs_node.draw_texture_rect(tx, rect, false, col)

func objs_changed() -> void:
	objs_node.queue_redraw()

func _draw_door(dn: Node2D) -> void:
	var d: Dictionary = dn.get_meta("d")
	var w := float(d.len * C)
	dn.draw_rect(Rect2(0, -5, w, 10), Color(0.12, 0.08, 0.05))
	dn.draw_rect(Rect2(2, -3, w - 4, 6), Color(0.55, 0.36, 0.2) if not d.front else Color(0.42, 0.2, 0.14))
	dn.draw_circle(Vector2(w - 10, 0), 3, Color(0.85, 0.75, 0.4))

func _draw_decals() -> void:
	var list: Array = world.decals.get(Vector3i(L.cx, L.cz, L.z), [])
	for dc in list:
		var tx: Texture2D = Blood.tex(dc[0])
		decal_node.draw_set_transform(dc[1], dc[2], Vector2(dc[3], dc[3]))
		decal_node.draw_texture(tx, -tx.get_size() * 0.5, dc[4])
	decal_node.draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)

## pitched roofs over every building on the street level (hidden for the building you are in)
func _draw_roofs() -> void:
	var bl: Array = world.g.buildings(L.cx, L.cz)
	for b in bl:
		if world.inside_bid != null and world.inside_bid == b.id:
			continue
		var rr := Rect2(Vector2(b.x, b.y) * C - Vector2(6, 6), Vector2(b.w, b.h) * C + Vector2(12, 12))
		var d: Array = Lib.ROOF if b.kind in ["house", "cabin"] else (Lib.ROOF_METAL if b.kind == "warehouse" else Lib.ROOF_FLAT)
		var tx: Texture2D = Lib.t(d[0])
		var k: float = tx.get_width() / (float(d[1]) * 64.0)
		var tint = [Color(0.75, 0.5, 0.42), Color(0.5, 0.52, 0.58), Color(0.62, 0.55, 0.45), Color(0.45, 0.42, 0.4)][b.style % 4]
		if b.kind in ["apart", "tower"]:
			tint = Color(0.36, 0.36, 0.37)
		roofs.draw_texture_rect_region(tx, rr, Rect2((position + rr.position) * k, rr.size * k), tint)
		roofs.draw_rect(rr, Color(0.08, 0.07, 0.07), false, 6.0)
		if b.kind in ["house", "cabin"]:
			# ridge + shading of the two slopes
			var horiz: bool = rr.size.x >= rr.size.y
			if horiz:
				var my := rr.get_center().y
				roofs.draw_rect(Rect2(rr.position.x, rr.position.y, rr.size.x, my - rr.position.y), Color(0, 0, 0, 0.18))
				roofs.draw_line(Vector2(rr.position.x + rr.size.y * 0.35, my), Vector2(rr.end.x - rr.size.y * 0.35, my), Color(0.15, 0.1, 0.08), 6)
			else:
				var mx := rr.get_center().x
				roofs.draw_rect(Rect2(rr.position.x, rr.position.y, mx - rr.position.x, rr.size.y), Color(0, 0, 0, 0.18))
				roofs.draw_line(Vector2(mx, rr.position.y + rr.size.x * 0.35), Vector2(mx, rr.end.y - rr.size.x * 0.35), Color(0.15, 0.1, 0.08), 6)
		else:
			# flat roof: AC units and a hatch
			roofs.draw_rect(Rect2(rr.position + Vector2(40, 40), Vector2(90, 60)), Color(0.4, 0.42, 0.44))
			roofs.draw_rect(Rect2(rr.end - Vector2(130, 110), Vector2(70, 70)), Color(0.35, 0.36, 0.38))
			if b.kind == "tower":
				roofs.draw_string(ThemeDB.fallback_font, rr.get_center() - Vector2(40, 0), "%d F" % b.floors, HORIZONTAL_ALIGNMENT_LEFT, -1, 40, Color(1, 1, 1, 0.25))
