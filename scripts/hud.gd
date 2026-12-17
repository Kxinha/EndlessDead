## In game HUD drawn by hand (cheap on old GPUs).
extends Control

var game
var font: Font
var hurt_a := 0.0
var msg := ""
var msg_t := 0.0
var prompt := ""
var show_debug := false

func _ready() -> void:
	set_anchors_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	font = ThemeDB.fallback_font

func flash_hurt(a: float) -> void:
	hurt_a = min(0.7, hurt_a + a)

func say(t: String, secs: float = 3.0) -> void:
	msg = t
	msg_t = secs

func _process(dt: float) -> void:
	size = get_viewport_rect().size
	hurt_a = max(0.0, hurt_a - dt * 0.6)
	msg_t -= dt
	queue_redraw()

func _t(p: Vector2, txt: String, al: int, w: float, fs: int, col: Color) -> void:
	draw_string_outline(font, p, txt, al, w, fs, max(4, fs / 5), Color(0, 0, 0, 0.85 * col.a))
	draw_string(font, p, txt, al, w, fs, col)

## compass strip with N/E/S/W and the other survivors
func _compass(sz: Vector2) -> void:
	var w := 640.0
	var x0 := (sz.x - w) * 0.5
	draw_rect(Rect2(x0, 14, w, 30), Color(0, 0, 0, 0.35))
	var yaw: float = game.player.yaw
	var marks := {"N": 0.0, "E": -PI * 0.5, "S": PI, "W": PI * 0.5}
	for m in marks:
		var a: float = wrapf(marks[m] - yaw, -PI, PI)
		if abs(a) < PI * 0.5:
			var x := x0 + w * 0.5 - a / (PI * 0.5) * w * 0.5
			_t(Vector2(x - 10, 36), m, HORIZONTAL_ALIGNMENT_CENTER, 20, 20, Color(0.95, 0.9, 0.8))
	var me: Vector3 = game.player.global_position
	for i in game.remote:
		var r: Node3D = game.remote[i]
		var d := r.position - me
		var a2: float = wrapf(atan2(-d.x, -d.z) - yaw, -PI, PI)
		if abs(a2) < PI * 0.5:
			var x := x0 + w * 0.5 - a2 / (PI * 0.5) * w * 0.5
			draw_circle(Vector2(x, 29), 6, Color(0.3, 0.9, 0.4))
			_t(Vector2(x - 60, 62), "%s %dm" % [r.label.text if r.label else "?", d.length()], HORIZONTAL_ALIGNMENT_CENTER, 120, 14, Color(0.6, 1, 0.6))
	draw_line(Vector2(sz.x * 0.5, 14), Vector2(sz.x * 0.5, 44), Color(1, 1, 1, 0.5), 2)

func _bar(p: Vector2, w: float, v: float, col: Color, label: String) -> void:
	draw_rect(Rect2(p, Vector2(w, 12)), Color(0, 0, 0, 0.55))
	draw_rect(Rect2(p + Vector2(2, 2), Vector2((w - 4) * clamp(v, 0.0, 1.0), 8)), col)
	_t(p + Vector2(w + 8, 11), label, HORIZONTAL_ALIGNMENT_LEFT, -1, 14, Color(0.85, 0.85, 0.8))

func _draw() -> void:
	if game == null or game.player == null:
		return
	# everything is laid out for 1080p and scaled to the real height
	var k: float = size.y / 1080.0
	draw_set_transform(Vector2.ZERO, 0.0, Vector2(k, k))
	var sz := size / k
	var pl = game.player
	if hurt_a > 0.01:
		draw_rect(Rect2(Vector2.ZERO, sz), Color(0.5, 0.0, 0.0, hurt_a * 0.5))
	# crosshair
	var c := sz * 0.5
	var g = 6.0 + game.weapons.kick * 120.0
	var cc := Color(0.9, 0.9, 0.85, 0.8)
	draw_line(c + Vector2(-g - 8, 0), c + Vector2(-g, 0), cc, 2)
	draw_line(c + Vector2(g, 0), c + Vector2(g + 8, 0), cc, 2)
	draw_line(c + Vector2(0, -g - 8), c + Vector2(0, -g), cc, 2)
	draw_line(c + Vector2(0, g), c + Vector2(0, g + 8), cc, 2)
	# vitals
	var y := sz.y - 110
	draw_rect(Rect2(Vector2(18, y - 14), Vector2(360, 104)), Color(0, 0, 0, 0.35))
	draw_rect(Rect2(Vector2(sz.x - 440, sz.y - 108), Vector2(422, 90)), Color(0, 0, 0, 0.35))
	_bar(Vector2(30, y), 240, pl.hp / 100.0, Color(0.75, 0.12, 0.1), "Health %d" % pl.hp)
	_bar(Vector2(30, y + 20), 240, pl.stamina, Color(0.85, 0.75, 0.3), "Stamina")
	_bar(Vector2(30, y + 40), 240, game.food / 100.0, Color(0.55, 0.4, 0.2), "Food")
	_bar(Vector2(30, y + 60), 240, game.water / 100.0, Color(0.25, 0.5, 0.85), "Water")
	# weapon
	var ws: String = game.weapons.status()
	if game.driving:
		ws = "%d km/h   Car %d%%" % [absf(game.driving.speed) * 3.6, game.driving.hp]
	_t(Vector2(sz.x - 420, sz.y - 70), ws, HORIZONTAL_ALIGNMENT_RIGHT, 390, 26, Color(0.95, 0.92, 0.85))
	var it = game.weapons.items
	_t(Vector2(sz.x - 420, sz.y - 40), "[4] Bandage %d   [5] Food %d   [6] Water %d   [7] Medkit %d" % [it.bandage, it.food, it.water, it.medkit], HORIZONTAL_ALIGNMENT_RIGHT, 390, 14, Color(0.75, 0.75, 0.7))
	# clock and place
	_t(Vector2(sz.x - 300, 40), game.clock_text(), HORIZONTAL_ALIGNMENT_RIGHT, 270, 22, Color(0.9, 0.9, 0.85))
	_t(Vector2(sz.x - 300, 64), game.place_text(), HORIZONTAL_ALIGNMENT_RIGHT, 270, 15, Color(0.7, 0.7, 0.65))
	_t(Vector2(sz.x - 300, 86), "Kills %d   Day %d" % [game.kills, game.day], HORIZONTAL_ALIGNMENT_RIGHT, 270, 15, Color(0.7, 0.7, 0.65))
	_compass(sz)
	if prompt != "":
		_t(c + Vector2(-300, 70), prompt, HORIZONTAL_ALIGNMENT_CENTER, 600, 20, Color(1, 1, 0.9))
	if msg_t > 0.0:
		_t(Vector2(0, sz.y * 0.3), msg, HORIZONTAL_ALIGNMENT_CENTER, sz.x, 28, Color(1, 0.95, 0.85, clamp(msg_t, 0.0, 1.0)))
	if show_debug:
		_t(Vector2(14, 24), game.debug_text(), HORIZONTAL_ALIGNMENT_LEFT, -1, 14, Color(0.6, 1, 0.6))
	if game.dead:
		draw_rect(Rect2(Vector2.ZERO, sz), Color(0, 0, 0, 0.6))
		_t(Vector2(0, sz.y * 0.45), "YOU DIED", HORIZONTAL_ALIGNMENT_CENTER, sz.x, 64, Color(0.8, 0.1, 0.1))
		_t(Vector2(0, sz.y * 0.45 + 50), "Survived %d days, %d kills.  Respawn in %d" % [game.day, game.kills, ceil(game.respawn_t)], HORIZONTAL_ALIGNMENT_CENTER, sz.x, 22, Color(0.9, 0.9, 0.85))
