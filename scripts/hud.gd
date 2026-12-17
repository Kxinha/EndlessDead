## In-game HUD, drawn for a 1920x1080 reference and scaled to the window.
extends Control

var game
var prompt := ""
var msg := ""
var msg_t := 0.0
var hurt := 0.0
var progress := -1.0
var show_debug := false
var show_inv := false
var pops: Array = []
var show_map := false
var map_tex := {}         # Vector3i(cx, cz, z) -> ImageTexture (1 px per cell)       # [text, t]
var font: Font
var title_font: Font

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	font = UI.body()
	title_font = UI.title()

func say(t: String, d: float = 3.0) -> void:
	msg = t
	msg_t = d

func pop(t: String) -> void:
	pops.append([t, 1.2])

func flash_hurt(a: float) -> void:
	hurt = clampf(hurt + a, 0.0, 1.0)

func _process(dt: float) -> void:
	size = get_viewport_rect().size
	msg_t -= dt
	hurt = max(0.0, hurt - dt * 1.5)
	for p in pops.duplicate():
		p[1] -= dt
		if p[1] <= 0.0:
			pops.erase(p)
	queue_redraw()

func _t(p: Vector2, txt: String, al: int, w: float, fs: int, col: Color, f: Font = null) -> void:
	var ff := f if f else font
	for o in [Vector2(2, 2), Vector2(-1, -1), Vector2(2, -1), Vector2(-1, 2)]:
		draw_string(ff, p + o, txt, al, w, fs, Color(0, 0, 0, col.a * 0.85))
	draw_string(ff, p, txt, al, w, fs, col)

func _bar(p: Vector2, w: float, v: float, col: Color, label: String) -> void:
	draw_rect(Rect2(p, Vector2(w, 14)), Color(0, 0, 0, 0.6))
	draw_rect(Rect2(p + Vector2(2, 2), Vector2((w - 4) * clampf(v, 0.0, 1.0), 10)), col)
	_t(p + Vector2(w + 10, 13), label, HORIZONTAL_ALIGNMENT_LEFT, -1, 16, Color(0.9, 0.88, 0.82))

func _draw() -> void:
	if game == null or game.attract:
		return
	var sz := size
	var k := sz.y / 1080.0
	draw_set_transform(Vector2.ZERO, 0.0, Vector2(k, k))
	var W := sz.x / k
	var H := 1080.0
	var pl = game.player
	if hurt > 0.0:
		draw_rect(Rect2(0, 0, W, H), Color(0.6, 0, 0, hurt * 0.35))
	# vitals
	var y := H - 130.0
	draw_rect(Rect2(20, y - 14, 330, 118), Color(0, 0, 0, 0.45))
	_bar(Vector2(32, y), 200, pl.hp / 100.0, Color(0.78, 0.12, 0.1), "Health")
	_bar(Vector2(32, y + 24), 200, pl.stamina, Color(0.85, 0.75, 0.3), "Stamina")
	_bar(Vector2(32, y + 48), 200, game.hunger / 100.0, Color(0.6, 0.42, 0.2), "Hunger" if game.hunger < 30 else "Food")
	_bar(Vector2(32, y + 72), 200, game.thirst / 100.0, Color(0.25, 0.5, 0.9), "Thirst" if game.thirst < 30 else "Water")
	# weapon
	var w: Dictionary = pl.wdata()
	var ws: String = w.name
	if not w.melee:
		ws += "   %d / %d" % [pl.mag, game.inv.get(w.ammo, 0)]
	_t(Vector2(W - 520, H - 70), ws, HORIZONTAL_ALIGNMENT_RIGHT, 490, 34, Color(1, 0.95, 0.88), title_font)
	_t(Vector2(W - 620, H - 32), "[1] Eat %d  [2] Drink %d  [3] Bandage %d  [4] First aid %d" % [game.inv.get("food", 0) + game.inv.get("chips", 0),
		game.inv.get("water", 0) + game.inv.get("soda", 0), game.inv.get("bandage", 0), game.inv.get("medkit", 0)], HORIZONTAL_ALIGNMENT_RIGHT, 590, 17, Color(0.78, 0.76, 0.7))
	# time and place
	var hrs := int(game.tod * 24.0)
	var mins := int(fmod(game.tod * 24.0 * 60.0, 60.0))
	_t(Vector2(W - 330, 46), "Day %d   %02d:%02d" % [game.day, hrs, mins], HORIZONTAL_ALIGNMENT_RIGHT, 300, 30, Color(0.95, 0.92, 0.85), title_font)
	var lvl: int = pl.lz
	var where: String = ["Downtown", "City", "Suburbs", "Industrial", "Forest", "Farmland"][game.world.g.biome(game.world.chunk_of(pl.position).x, game.world.chunk_of(pl.position).y)]
	if lvl < 0:
		where += "  -  basement"
	elif lvl > 0:
		where += "  -  floor %d" % (lvl + 1)
	elif game.place == 1:
		where += "  -  indoors"
	_t(Vector2(W - 330, 76), where, HORIZONTAL_ALIGNMENT_RIGHT, 300, 18, Color(0.75, 0.72, 0.66))
	_t(Vector2(W - 330, 100), "Kills %d" % game.kills, HORIZONTAL_ALIGNMENT_RIGHT, 300, 18, Color(0.75, 0.72, 0.66))
	# combo pops (Hotline style)
	var py := 300.0
	for p in pops:
		var a: float = clampf(p[1] / 0.4, 0.0, 1.0)
		_t(Vector2(0, py - (1.2 - p[1]) * 60.0), p[0], HORIZONTAL_ALIGNMENT_CENTER, W, 56, Color(1.0, 0.2 + 0.6 * sin(p[1] * 20.0) * 0.5, 0.5, a), title_font)
		py += 60
	if prompt != "":
		_t(Vector2(0, H * 0.5 + 90), prompt, HORIZONTAL_ALIGNMENT_CENTER, W, 24, Color(1, 1, 0.9))
	if progress >= 0.0:
		draw_rect(Rect2(W * 0.5 - 100, H * 0.5 + 110, 200, 12), Color(0, 0, 0, 0.7))
		draw_rect(Rect2(W * 0.5 - 98, H * 0.5 + 112, 196 * progress, 8), Color(0.9, 0.8, 0.4))
	if msg_t > 0.0:
		_t(Vector2(0, H * 0.22), msg, HORIZONTAL_ALIGNMENT_CENTER, W, 30, Color(1, 0.95, 0.85, clampf(msg_t, 0.0, 1.0)))
	if show_map:
		_map(Rect2(W * 0.5 - 480, H * 0.5 - 480, 960, 960), 2.0, 7)
	else:
		_map(Rect2(W - 250, 130, 220, 220), 1.0, 2)
	if show_inv:
		_inventory(W, H)
	if show_debug:
		_t(Vector2(16, 30), "FPS %d  zombies %d  horde %d  frame %d us  pos %s  z %d" % [Engine.get_frames_per_second(), game.zombies.zs.size(),
			game.world.horde.total, game.prof.get("all", 0), str(pl.position.round()), pl.lz], HORIZONTAL_ALIGNMENT_LEFT, -1, 16, Color(0.6, 1, 0.6))
	if pl.dead:
		draw_rect(Rect2(0, 0, W, H), Color(0, 0, 0, 0.55))
		_t(Vector2(0, H * 0.45), "YOU DIED", HORIZONTAL_ALIGNMENT_CENTER, W, 96, Color(0.85, 0.1, 0.1), title_font)
		_t(Vector2(0, H * 0.45 + 60), "Day %d   %d kills.   Click or press R to wake up again." % [game.day, game.kills], HORIZONTAL_ALIGNMENT_CENTER, W, 26, Color(0.9, 0.88, 0.82))
	# crosshair at the mouse
	var m := get_viewport().get_mouse_position() / k
	var cc := Color(1, 0.25, 0.25) if not w.melee else Color(1, 0.9, 0.8)
	var ring := PackedVector2Array()
	for i in 21:
		ring.append(m + Vector2.from_angle(i * TAU / 20.0) * 11.0)
	draw_polyline(ring, Color(0, 0, 0, 0.7), 4.0)
	draw_polyline(ring, cc, 2.0)
	draw_circle(m, 2, cc)
	draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)

func _inventory(W: float, H: float) -> void:
	var r := Rect2(W * 0.5 - 300, H * 0.5 - 230, 600, 460)
	draw_rect(r, Color(0.03, 0.03, 0.03, 0.92))
	draw_rect(r, Color(0.5, 0.1, 0.07), false, 2)
	_t(r.position + Vector2(24, 48), "Backpack", HORIZONTAL_ALIGNMENT_LEFT, -1, 36, Color(1, 0.9, 0.85), title_font)
	var y := r.position.y + 90
	var pl = game.player
	_t(Vector2(r.position.x + 24, y), "In hands: %s" % pl.wdata().name, HORIZONTAL_ALIGNMENT_LEFT, -1, 22, Color(0.95, 0.85, 0.6))
	y += 36
	for k in game.inv:
		if game.inv[k] <= 0:
			continue
		_t(Vector2(r.position.x + 24, y), "%s" % Items.label(k), HORIZONTAL_ALIGNMENT_LEFT, -1, 20, Color(0.88, 0.86, 0.8))
		_t(Vector2(r.position.x + 24, y), "x%d" % game.inv[k], HORIZONTAL_ALIGNMENT_RIGHT, 550, 20, Color(0.88, 0.86, 0.8))
		y += 30
	_t(Vector2(r.position.x + 24, r.end.y - 20), "Tab closes. Right click throws what you hold.", HORIZONTAL_ALIGNMENT_LEFT, -1, 16, Color(0.6, 0.58, 0.55))

## map from the level grids: 1 px per cell (2 in the big map)
const MAPCOL := {1: Color(0.27, 0.36, 0.22), 2: Color(0.2, 0.2, 0.22), 3: Color(0.45, 0.42, 0.38), 4: Color(0.5, 0.38, 0.26),
	5: Color(0.6, 0.6, 0.62), 6: Color(0.5, 0.3, 0.3), 7: Color(0.45, 0.45, 0.45), 8: Color(0.3, 0.3, 0.32), 9: Color(0.42, 0.34, 0.24),
	10: Color(0.38, 0.38, 0.36), 11: Color(0.2, 0.28, 0.18), 12: Color(0.48, 0.4, 0.3), 13: Color(0.4, 0.4, 0.42), 14: Color(0.35, 0.4, 0.22), 15: Color(0.6, 0.5, 0.3)}

var made := 0
func _chunk_tex(cx: int, cz: int, lz: int):
	var key := Vector3i(cx, cz, lz)
	if map_tex.has(key):
		return map_tex[key]
	if made >= 4:
		return null      # a few new chunks per frame, the big map fills in quickly
	made += 1
	var L: Dictionary = game.world.level(cx, cz, lz)
	var img := Image.create(64, 64, false, Image.FORMAT_RGBA8)
	var fl: PackedByteArray = L.floor
	var bk: PackedByteArray = L.block
	for i in 4096:
		var c: Color = MAPCOL.get(fl[i], Color(0, 0, 0, 0))
		if bk[i] == 1:
			c = Color(0.08, 0.07, 0.07)
		elif bk[i] == 2:
			c = Color(0.5, 0.65, 0.75)
		elif bk[i] == 3:
			c = c.darkened(0.3)
		img.set_pixel(i % 64, i / 64, c)
	var t := ImageTexture.create_from_image(img)
	map_tex[key] = t
	if map_tex.size() > 300:
		map_tex.erase(map_tex.keys()[0])
	return t

func _map(r: Rect2, sc: float, rad: int) -> void:
	made = 0
	var pl = game.player
	draw_rect(r.grow(4), Color(0, 0, 0, 0.75))
	var cell: Vector2 = pl.position / 32.0
	var k: Vector2i = game.world.chunk_of(pl.position)
	var center := r.get_center()
	for dy in range(-rad, rad + 1):
		for dx in range(-rad, rad + 1):
			var cc := k + Vector2i(dx, dy)
			var p := center + (Vector2(cc) * 64.0 - cell) * sc
			var cr := Rect2(p, Vector2(64, 64) * sc)
			if not cr.intersects(r):
				continue
			var vis := cr.intersection(r)
			var src := Rect2((vis.position - p) / sc, vis.size / sc)
			var tx = _chunk_tex(cc.x, cc.y, pl.lz)
			if tx:
				draw_texture_rect_region(tx, vis, src)
	for i in game.remote:
		var o = game.remote[i]
		if o.lz == pl.lz:
			var op: Vector2 = center + (o.position / 32.0 - cell) * sc
			if r.has_point(op):
				draw_circle(op, 4, Color(0.4, 1, 0.4))
	var a := Vector2.from_angle(pl.aim)
	draw_colored_polygon(PackedVector2Array([center + a * 8, center + a.rotated(2.5) * 5, center + a.rotated(-2.5) * 5]), Color(1, 0.9, 0.3))
	draw_rect(r, Color(0.5, 0.1, 0.07), false, 2)
	if sc > 1.5:
		_t(r.position + Vector2(16, 34), "Map  (M closes)", HORIZONTAL_ALIGNMENT_LEFT, -1, 26, Color(1, 0.9, 0.85), title_font)
