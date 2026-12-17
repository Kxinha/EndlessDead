## Main menu, character, options, LAN join, credits, pause.
extends Control

const UI := preload("res://scripts/ui.gd")
const Outfit := preload("res://scripts/outfit.gd")
const Avatar := preload("res://scripts/avatar.gd")

signal play_solo
signal new_world
signal host_lan
signal join_lan(addr: String)
signal resume
signal quit_to_menu
signal options_changed

var app
var screen := ""
var box: Control
var in_game := false
var hosts := {}          # addr -> [name, players, t]
var host_list: VBoxContainer
var ip_edit: LineEdit
var preview_vp: SubViewport
var avatar: Node3D

const PRESETS := [
	{"name": "Potato", "view": 3, "hview": 5, "density": 0.35, "shadows": 0, "normalmaps": 0, "render_scale": 0.6},
	{"name": "Low", "view": 4, "hview": 7, "density": 0.6, "shadows": 0, "normalmaps": 0, "render_scale": 0.8},
	{"name": "Medium", "view": 5, "hview": 10, "density": 1.0, "shadows": 1, "normalmaps": 1, "render_scale": 1.0},
	{"name": "High", "view": 7, "hview": 12, "density": 1.0, "shadows": 1, "normalmaps": 1, "render_scale": 1.0},
	{"name": "Ultra (1M zombies)", "view": 8, "hview": 15, "density": 1.3, "shadows": 1, "normalmaps": 1, "render_scale": 1.0},
]

func _ready() -> void:
	theme = UI.make_theme()
	set_anchors_preset(Control.PRESET_FULL_RECT)
	show_main()

func _clear() -> void:
	for c in get_children():
		c.queue_free()
	preview_vp = null
	avatar = null

func _shade(a: float = 0.55) -> void:
	var r := ColorRect.new()
	r.color = Color(0, 0, 0, a)
	r.set_anchors_preset(Control.PRESET_FULL_RECT)
	r.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(r)

func _title(t: String, sub: String = "") -> VBoxContainer:
	var v := VBoxContainer.new()
	v.add_child(UI.label(t, 96, Color(0.78, 0.1, 0.07), UI.title_font))
	if sub != "":
		v.add_child(UI.label(sub, 22, Color(0.7, 0.66, 0.6)))
	return v

func show_main() -> void:
	screen = "main"
	_clear()
	_shade(0.35)
	var root := VBoxContainer.new()
	root.position = Vector2(120, 140)
	root.add_theme_constant_override("separation", 14)
	add_child(root)
	root.add_child(_title("ENDLESS DEAD", "An infinite city. A million of them. Stay quiet."))
	var sp := Control.new()
	sp.custom_minimum_size = Vector2(0, 30)
	root.add_child(sp)
	if in_game:
		root.add_child(UI.button("Resume", func(): resume.emit()))
	var Game := preload("res://scripts/game.gd")
	if Game.has_save() and not in_game:
		root.add_child(UI.button("Continue your world", func(): play_solo.emit()))
		root.add_child(UI.button("New world", func(): new_world.emit()))
	elif not in_game:
		root.add_child(UI.button("Play alone", func(): new_world.emit()))
	if not in_game:
		root.add_child(UI.button("Host LAN game (your world)", func(): host_lan.emit()))
		root.add_child(UI.button("Join LAN game", show_join))
	root.add_child(UI.button("Survivor (skin, clothes)", show_char))
	root.add_child(UI.button("Options", show_options))
	root.add_child(UI.button("How to play", show_help))
	root.add_child(UI.button("Credits", show_credits))
	if in_game:
		root.add_child(UI.button("Leave to title", func(): quit_to_menu.emit()))
	root.add_child(UI.button("Quit", func(): get_tree().quit()))
	var ver := UI.label("v0.2  |  F flashlight  E use / drive  R reload  1-3 weapons  4-7 items  V camera  Shift run  Ctrl crouch", 16, Color(0.55, 0.55, 0.5))
	ver.position = Vector2(120, 1030)
	add_child(ver)

func _panel(title: String) -> VBoxContainer:
	_clear()
	_shade(0.5)
	var pc := PanelContainer.new()
	pc.position = Vector2(120, 110)
	pc.custom_minimum_size = Vector2(820, 0)
	add_child(pc)
	var v := VBoxContainer.new()
	v.add_theme_constant_override("separation", 12)
	pc.add_child(v)
	v.add_child(UI.label(title, 54, Color(0.78, 0.1, 0.07), UI.title_font))
	return v

func _row(v: Control, name: String, ctl: Control) -> void:
	var h := HBoxContainer.new()
	var l := UI.label(name, 22)
	l.custom_minimum_size = Vector2(300, 0)
	h.add_child(l)
	ctl.custom_minimum_size.x = max(ctl.custom_minimum_size.x, 420)
	h.add_child(ctl)
	v.add_child(h)

func _opt(items: Array, cur: int, cb: Callable) -> OptionButton:
	var o := OptionButton.new()
	for i in items:
		o.add_item(str(i))
	o.selected = clamp(cur, 0, items.size() - 1)
	o.item_selected.connect(cb)
	return o

func _slider(mn: float, mx: float, st: float, val: float, cb: Callable) -> HBoxContainer:
	var h := HBoxContainer.new()
	var s := HSlider.new()
	s.min_value = mn; s.max_value = mx; s.step = st; s.value = val
	s.custom_minimum_size = Vector2(320, 30)
	var l := UI.label(str(val), 20)
	l.custom_minimum_size = Vector2(80, 0)
	s.value_changed.connect(func(x): l.text = str(snappedf(x, 0.01)); cb.call(x))
	h.add_child(s)
	h.add_child(l)
	return h

func show_options() -> void:
	screen = "options"
	var v := _panel("Options")
	var o: Dictionary = Lib.opt
	var names := []
	for p in PRESETS:
		names.append(p.name)
	_row(v, "Graphics preset", _opt(names, int(o.preset), func(i):
		o.preset = i
		for k in PRESETS[i]:
			if k != "name":
				o[k] = PRESETS[i][k]
		Lib.save_cfg()
		options_changed.emit()
		show_options()))
	_row(v, "Building distance", _slider(2, 10, 1, o.view, func(x): o.view = int(x)))
	_row(v, "Horde distance", _slider(3, 18, 1, o.hview, func(x): o.hview = int(x)))
	_row(v, "Horde density", _slider(0.1, 2.0, 0.05, o.density, func(x): o.density = x))
	_row(v, "Shadows", _opt(["Off", "On"], int(o.shadows), func(i): o.shadows = i))
	_row(v, "Detail textures (normal maps)", _opt(["Off", "On"], int(o.normalmaps), func(i): o.normalmaps = i))
	_row(v, "Render scale", _slider(0.4, 1.0, 0.05, o.render_scale, func(x): o.render_scale = x))
	_row(v, "Field of view", _slider(60, 110, 1, o.fov, func(x): o.fov = x))
	_row(v, "Mouse sensitivity", _slider(0.05, 1.0, 0.01, o.sens, func(x): o.sens = x))
	_row(v, "Window", _opt(["Windowed", "Fullscreen"], int(o.fullscreen), func(i): o.fullscreen = i))
	_row(v, "VSync", _opt(["Off", "On"], int(o.vsync), func(i): o.vsync = i))
	_row(v, "Max FPS", _opt(["Unlimited", "30", "60", "120", "144", "240"], [0, 30, 60, 120, 144, 240].find(int(o.maxfps)), func(i): o.maxfps = [0, 30, 60, 120, 144, 240][i]))
	_row(v, "Master volume", _slider(0, 1, 0.05, o.vol_master, func(x): o.vol_master = x))
	_row(v, "Effects volume", _slider(0, 1, 0.05, o.vol_sfx, func(x): o.vol_sfx = x))
	_row(v, "Ambience volume", _slider(0, 1, 0.05, o.vol_music, func(x): o.vol_music = x))
	v.add_child(UI.label("Distance and density changes apply on the next game.", 16, Color(0.6, 0.6, 0.55)))
	v.add_child(UI.button("Back", func():
		Lib.save_cfg()
		options_changed.emit()
		show_main()))

func show_char() -> void:
	screen = "char"
	var v := _panel("Survivor")
	var o: Dictionary = Lib.opt
	var name_e := LineEdit.new()
	name_e.text = str(o.name)
	name_e.max_length = 16
	name_e.text_changed.connect(func(t): o.name = t)
	_row(v, "Name", name_e)
	_row(v, "Body", _opt(Outfit.BODY_NAMES, int(o.body), func(i): o.body = i; _rebuild_avatar()))
	_row(v, "Face and hair", _opt(Outfit.SKIN_NAMES, int(o.face), func(i): o.face = i; _rebuild_avatar()))
	_row(v, "Top", _opt(Outfit.SKIN_NAMES, int(o.top), func(i): o.top = i; _rebuild_avatar()))
	_row(v, "Pants and shoes", _opt(Outfit.SKIN_NAMES, int(o.legs), func(i): o.legs = i; _rebuild_avatar()))
	v.add_child(UI.button("Random look", func():
		o.body = randi() % 4; o.face = randi() % 9; o.top = randi() % 9; o.legs = randi() % 9
		show_char()))
	v.add_child(UI.button("Back", func(): Lib.save_cfg(); show_main()))
	# 3D preview
	var svc := SubViewportContainer.new()
	svc.position = Vector2(1080, 120)
	svc.custom_minimum_size = Vector2(560, 820)
	svc.stretch = true
	add_child(svc)
	preview_vp = SubViewport.new()
	preview_vp.own_world_3d = true
	preview_vp.transparent_bg = true
	svc.add_child(preview_vp)
	var cam := Camera3D.new()
	cam.position = Vector3(0, 1.0, 3.8)
	cam.fov = 40
	preview_vp.add_child(cam)
	var l := DirectionalLight3D.new()
	l.rotation_degrees = Vector3(-35, 30, 0)
	preview_vp.add_child(l)
	var we := WorldEnvironment.new()
	var e := Environment.new()
	e.background_mode = Environment.BG_CLEAR_COLOR
	e.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	e.ambient_light_color = Color(0.5, 0.45, 0.45)
	we.environment = e
	preview_vp.add_child(we)
	avatar = Avatar.new()
	preview_vp.add_child(avatar)
	_rebuild_avatar()

func _rebuild_avatar() -> void:
	if avatar == null:
		return
	var o: Dictionary = Lib.opt
	avatar.build(int(o.body), int(o.face), int(o.top), int(o.legs))
	avatar.play("idle")

func _process(dt: float) -> void:
	if avatar:
		avatar.rotation.y += dt * 0.5
	if screen == "join":
		_refresh_hosts()

func show_join() -> void:
	screen = "join"
	var v := _panel("Join LAN game")
	v.add_child(UI.label("Games found on your network:", 22))
	host_list = VBoxContainer.new()
	v.add_child(host_list)
	ip_edit = LineEdit.new()
	ip_edit.placeholder_text = "or type the host IP (example 192.168.0.10)"
	ip_edit.text = str(Lib.cfg.get_value("net", "last_ip", ""))
	_row(v, "Host address", ip_edit)
	v.add_child(UI.button("Connect", func():
		Lib.cfg.set_value("net", "last_ip", ip_edit.text)
		Lib.save_cfg()
		join_lan.emit(ip_edit.text.strip_edges())))
	v.add_child(UI.label("Works on the same LAN or VPNs like ZeroTier / Radmin. UDP port 47900.", 16, Color(0.6, 0.6, 0.55)))
	v.add_child(UI.button("Back", show_main))
	_refresh_hosts(true)

var _hl_t := 0.0
func _refresh_hosts(force: bool = false) -> void:
	_hl_t -= get_process_delta_time()
	if not force and _hl_t > 0.0:
		return
	_hl_t = 1.0
	if app and app.has_method("lan_hosts"):
		hosts = app.lan_hosts()
	if host_list == null:
		return
	for c in host_list.get_children():
		c.queue_free()
	if hosts.is_empty():
		host_list.add_child(UI.label("  searching...", 20, Color(0.55, 0.55, 0.5)))
	for addr in hosts:
		var h: Array = hosts[addr]
		host_list.add_child(UI.button("%s  (%s)  %d/10" % [h[0], addr, h[1]], func(): join_lan.emit(addr), 700))

func show_credits() -> void:
	screen = "credits"
	var v := _panel("Credits")
	var f := FileAccess.open("res://CREDITS.txt", FileAccess.READ)
	var t := RichTextLabel.new()
	t.custom_minimum_size = Vector2(1100, 700)
	t.bbcode_enabled = false
	t.text = f.get_as_text() if f else "Endless Dead"
	t.add_theme_font_size_override("normal_font_size", 16)
	v.add_child(t)
	v.add_child(UI.button("Back", show_main))

const HELP := [
	["ON FOOT", "W A S D move   Shift run   Ctrl crouch (quieter)   Space jump   Mouse look"],
	["FIGHT", "Left click attack / shoot   R reload   1 melee   2 pistol   3 long gun   Mouse wheel switch"],
	["SURVIVE", "4 bandage   5 eat   6 drink   7 first aid kit   F flashlight   V third person   F3 debug"],
	["DRIVE", "E near a car to get in or out   W S throttle   A D steer   Space brake   F headlights"],
	["", ""],
	["NOISE", "Guns, cars and running are heard far away. The horde walks toward noise."],
	["DARK", "Basements are pitch black and never empty. Night is long. Every third night the moon turns red."],
	["SCREAMERS", "Pale zombies that shriek call the whole street. Kill them first."],
	["LOOT", "Every floor of every building has something. Towers go up to 30 floors."],
	["LAN", "Host LAN game shares your world. Friends on the same network press Join (up to 10)."],
]

func show_help() -> void:
	screen = "help"
	var v := _panel("How to play")
	for r in HELP:
		var h := HBoxContainer.new()
		h.add_theme_constant_override("separation", 24)
		var a := UI.label(r[0], 20, Color(0.85, 0.3, 0.25))
		a.custom_minimum_size = Vector2(150, 0)
		h.add_child(a)
		h.add_child(UI.label(r[1], 20))
		v.add_child(h)
	v.add_child(UI.button("Back", show_main))

func show_message(t: String) -> void:
	var v := _panel("Endless Dead")
	v.add_child(UI.label(t, 24))
	v.add_child(UI.button("Back", show_main))
