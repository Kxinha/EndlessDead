## Title screen, pause menu (Esc), options with live audio/video/game settings,
## survivor picker, LAN join list, how to play, credits.
extends Control

signal play_continue
signal play_new
signal host_lan
signal join_lan(addr: String)
signal resume
signal quit_to_title
signal settings_changed

var in_game := false
var screen := "main"
var back_to := "main"
var hosts := {}
var host_list: VBoxContainer
var ip_edit: LineEdit

func _ready() -> void:
	theme = UI.make_theme()
	set_anchors_preset(Control.PRESET_FULL_RECT)
	process_mode = Node.PROCESS_MODE_ALWAYS
	show_main()

func _clear() -> void:
	for c in get_children():
		c.queue_free()

func _shade(a: float) -> void:
	var bg := ColorRect.new()
	bg.color = Color(0, 0, 0, a)
	bg.set_anchors_preset(Control.PRESET_FULL_RECT)
	bg.mouse_filter = Control.MOUSE_FILTER_STOP
	add_child(bg)

func _title_block(parent: Control, big: String, small: String) -> void:
	var t := UI.label(big, 104, Color(0.82, 0.08, 0.06), UI.title())
	parent.add_child(t)
	parent.add_child(UI.label(small, 24, Color(0.75, 0.72, 0.66)))

func show_main() -> void:
	screen = "main" if not in_game else "pause"
	back_to = screen
	_clear()
	_shade(0.25 if not in_game else 0.55)
	var root := VBoxContainer.new()
	root.position = Vector2(120, 110)
	root.add_theme_constant_override("separation", 12)
	add_child(root)
	if in_game:
		_title_block(root, "PAUSED", "The dead do not wait. Neither does the clock.")
	else:
		_title_block(root, "ENDLESS DEAD", "An infinite town. Too many of them. Stay quiet.")
	var sp := Control.new()
	sp.custom_minimum_size = Vector2(0, 24)
	root.add_child(sp)
	var Game := preload("res://scripts/game.gd")
	if in_game:
		root.add_child(UI.button("Resume", func(): resume.emit()))
	else:
		if Game.has_save():
			root.add_child(UI.button("Continue your world", func(): play_continue.emit()))
			root.add_child(UI.button("New world", func(): play_new.emit()))
		else:
			root.add_child(UI.button("New world", func(): play_new.emit()))
		root.add_child(UI.button("Host LAN game", func(): host_lan.emit()))
		root.add_child(UI.button("Join LAN game", show_join))
		root.add_child(UI.button("Survivor", show_char))
	root.add_child(UI.button("Options", show_options))
	root.add_child(UI.button("How to play", show_help))
	if in_game:
		root.add_child(UI.button("Save and quit to title", func(): quit_to_title.emit()))
	else:
		root.add_child(UI.button("Credits", show_credits))
	root.add_child(UI.button("Quit game", func(): get_tree().quit()))
	var ver := UI.label("v0.3 (2D)   Esc menu   WASD move   Mouse aim   Left click attack   Right click throw / pick up   Space finish   E use", 16, Color(0.55, 0.55, 0.5))
	ver.position = Vector2(120, 1030)
	add_child(ver)

func _panel(title: String, w: float = 900) -> VBoxContainer:
	_clear()
	_shade(0.6)
	var pc := PanelContainer.new()
	pc.position = Vector2(120, 90)
	pc.custom_minimum_size = Vector2(w, 0)
	add_child(pc)
	var v := VBoxContainer.new()
	v.add_theme_constant_override("separation", 12)
	pc.add_child(v)
	v.add_child(UI.label(title, 48, Color(0.9, 0.15, 0.1), UI.title()))
	return v

func _back() -> void:
	show_main()

## ------------------------------------------------------------------ options
func show_options() -> void:
	screen = "options"
	var v := _panel("Options", 1000)
	var tabs := TabContainer.new()
	tabs.custom_minimum_size = Vector2(960, 640)
	v.add_child(tabs)
	# audio
	var a := _tab(tabs, "Audio")
	_slider(a, "Master volume", "vol_master", 0.0, 1.0, func(): Lib.apply_audio())
	_slider(a, "Effects (guns, zombies, steps)", "vol_sfx", 0.0, 1.0, func(): Lib.apply_audio(); _test_sound())
	_slider(a, "Ambience (night, rain, basement)", "vol_amb", 0.0, 1.0, func(): Lib.apply_audio())
	_check(a, "Mute everything", "mute", func(): Lib.apply_audio())
	# video
	var vd := _tab(tabs, "Video")
	_check(vd, "Fullscreen", "fullscreen", func(): Lib.apply_display(get_window()))
	_check(vd, "VSync", "vsync", func(): Lib.apply_display(get_window()))
	_choice(vd, "Max FPS", "maxfps", [["Unlimited", 0], ["30", 30], ["60", 60], ["120", 120], ["144", 144], ["240", 240]], func(): Lib.apply_display(get_window()))
	_check(vd, "Walls block sight (shadows)", "shadows", func(): settings_changed.emit())
	_slider(vd, "Camera zoom", "zoom", 0.8, 2.0, func(): pass)
	_choice(vd, "Horde size", "hview", [["Small (light PCs)", 3], ["Normal", 6], ["Big", 10], ["Huge (1,000,000)", 16]], func(): Lib.opt.density = 2.4 if int(Lib.opt.hview) >= 16 else 1.0)
	# game
	var gm := _tab(tabs, "Game")
	_choice(gm, "Difficulty", "difficulty", [["Easy (bites hurt less)", 0], ["Normal", 1], ["Hotline (one bite kills)", 2]], func(): pass)
	_check(gm, "Screen shake", "shake", func(): pass)
	_check(gm, "Blood", "blood", func(): pass)
	var nh := HBoxContainer.new()
	nh.add_child(_lab("Your name"))
	var ne := LineEdit.new()
	ne.text = str(Lib.opt.name)
	ne.custom_minimum_size = Vector2(300, 44)
	ne.max_length = 16
	ne.text_changed.connect(func(t): Lib.opt.name = t; Lib.save_cfg())
	nh.add_child(ne)
	gm.add_child(nh)
	# controls
	var ct := _tab(tabs, "Controls")
	for r in HELP_KEYS:
		var h := HBoxContainer.new()
		var k := UI.label(r[0], 20, Color(0.95, 0.75, 0.4))
		k.custom_minimum_size = Vector2(260, 0)
		h.add_child(k)
		h.add_child(UI.label(r[1], 20))
		ct.add_child(h)
	v.add_child(UI.button("Back", _back))

const HELP_KEYS := [["W A S D / arrows", "move"], ["Mouse", "aim"], ["Left click", "attack / shoot"],
	["Right click", "throw what you hold / pick up a weapon"], ["Space", "finish a zombie on the floor"], ["E", "take, search furniture (hold), open or close doors"],
	["R", "reload from your ammo"], ["Shift", "run (noisy)"], ["Ctrl", "sneak (quiet, harder to see)"], ["F", "flashlight"],
	["1 2 3 4", "eat, drink, bandage, first aid kit"], ["Tab", "backpack"], ["M", "map"], ["Mouse wheel", "zoom"], ["Esc", "menu"], ["F3", "debug info"]]

func _tab(tabs: TabContainer, name: String) -> VBoxContainer:
	var sc := ScrollContainer.new()
	sc.name = name
	var v := VBoxContainer.new()
	v.add_theme_constant_override("separation", 16)
	v.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	var m := MarginContainer.new()
	for s in ["left", "right", "top"]:
		m.add_theme_constant_override("margin_" + s, 20)
	m.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	m.add_child(v)
	sc.add_child(m)
	tabs.add_child(sc)
	return v

func _lab(t: String) -> Label:
	var l := UI.label(t, 22)
	l.custom_minimum_size = Vector2(380, 0)
	return l

func _slider(parent: Control, label: String, key: String, lo: float, hi: float, cb: Callable) -> void:
	var h := HBoxContainer.new()
	h.add_child(_lab(label))
	var s := HSlider.new()
	s.min_value = lo
	s.max_value = hi
	s.step = (hi - lo) / 100.0
	s.value = float(Lib.opt[key])
	s.custom_minimum_size = Vector2(360, 36)
	var val := UI.label("%d%%" % int(100.0 * (s.value - lo) / (hi - lo)) if hi <= 1.0 else "%.2f" % s.value, 20)
	s.value_changed.connect(func(x):
		Lib.opt[key] = x
		val.text = ("%d%%" % int(100.0 * (x - lo) / (hi - lo))) if hi <= 1.0 else "%.2f" % x
		cb.call()
		Lib.save_cfg())
	h.add_child(s)
	h.add_child(val)
	parent.add_child(h)

func _check(parent: Control, label: String, key: String, cb: Callable) -> void:
	var c := CheckBox.new()
	c.text = label
	c.button_pressed = bool(Lib.opt[key]) if typeof(Lib.opt[key]) == TYPE_BOOL else int(Lib.opt[key]) == 1
	c.add_theme_font_size_override("font_size", 22)
	c.toggled.connect(func(on):
		Lib.opt[key] = on if typeof(Lib.opt[key]) == TYPE_BOOL else (1 if on else 0)
		cb.call()
		Lib.save_cfg())
	parent.add_child(c)

func _choice(parent: Control, label: String, key: String, opts: Array, cb: Callable) -> void:
	var h := HBoxContainer.new()
	h.add_child(_lab(label))
	var o := OptionButton.new()
	o.custom_minimum_size = Vector2(360, 44)
	for i in opts.size():
		o.add_item(opts[i][0], i)
		if int(Lib.opt[key]) == int(opts[i][1]):
			o.select(i)
	o.item_selected.connect(func(i):
		Lib.opt[key] = opts[i][1]
		cb.call()
		Lib.save_cfg())
	h.add_child(o)
	parent.add_child(h)

var _snd: AudioStreamPlayer
func _test_sound() -> void:
	if _snd == null:
		_snd = AudioStreamPlayer.new()
		_snd.bus = "SFX"
		add_child(_snd)
		_snd.stream = load("res://assets/sfx/groan_0.ogg")
	if not _snd.playing:
		_snd.play()

## ------------------------------------------------------------------ survivor
func show_char() -> void:
	screen = "char"
	var v := _panel("Survivor", 1100)
	var nh := HBoxContainer.new()
	nh.add_child(_lab("Name"))
	var ne := LineEdit.new()
	ne.text = str(Lib.opt.name)
	ne.max_length = 16
	ne.custom_minimum_size = Vector2(320, 44)
	ne.text_changed.connect(func(t): Lib.opt.name = t; Lib.save_cfg())
	nh.add_child(ne)
	v.add_child(nh)
	var grid := GridContainer.new()
	grid.columns = 4
	grid.add_theme_constant_override("h_separation", 18)
	grid.add_theme_constant_override("v_separation", 18)
	v.add_child(grid)
	var names := ["Blue jacket", "Brown coat", "Old man", "Green top", "Hitman", "Soldier", "Survivor", "Robot"]
	var Player := preload("res://scripts/player.gd")
	for i in Player.SKINS.size():
		var b := Button.new()
		b.custom_minimum_size = Vector2(240, 150)
		b.toggle_mode = true
		b.button_pressed = int(Lib.opt.skin) == i
		var vb := VBoxContainer.new()
		vb.mouse_filter = Control.MOUSE_FILTER_IGNORE
		vb.set_anchors_preset(Control.PRESET_FULL_RECT)
		var tr := TextureRect.new()
		tr.texture = Lib.sprite("chars/%s_gun" % Player.SKINS[i])
		tr.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
		tr.custom_minimum_size = Vector2(0, 100)
		tr.mouse_filter = Control.MOUSE_FILTER_IGNORE
		tr.rotation = -PI * 0.5
		tr.pivot_offset = Vector2(120, 50)
		vb.add_child(tr)
		var l := UI.label(names[i], 20)
		l.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		vb.add_child(l)
		b.add_child(vb)
		b.pressed.connect(func():
			Lib.opt.skin = i
			Lib.save_cfg()
			show_char())
		grid.add_child(b)
	v.add_child(UI.button("Back", _back))

## ------------------------------------------------------------------ LAN
func show_join() -> void:
	screen = "join"
	var v := _panel("Join LAN game")
	v.add_child(UI.label("Games found on your network:", 22))
	host_list = VBoxContainer.new()
	v.add_child(host_list)
	_fill_hosts()
	var h := HBoxContainer.new()
	h.add_child(UI.label("Or type the host IP:", 22))
	ip_edit = LineEdit.new()
	ip_edit.placeholder_text = "192.168.0.10"
	ip_edit.custom_minimum_size = Vector2(300, 44)
	h.add_child(ip_edit)
	h.add_child(UI.button("Join", func(): if ip_edit.text.strip_edges() != "": join_lan.emit(ip_edit.text.strip_edges()), 140))
	v.add_child(h)
	v.add_child(UI.button("Back", _back))

func set_hosts(h: Dictionary) -> void:
	hosts = h
	if screen == "join" and host_list:
		_fill_hosts()

func _fill_hosts() -> void:
	for c in host_list.get_children():
		c.queue_free()
	if hosts.is_empty():
		host_list.add_child(UI.label("  searching...", 20, Color(0.55, 0.55, 0.5)))
	for addr in hosts:
		var hh: Array = hosts[addr]
		host_list.add_child(UI.button("%s  (%s)  %d/10" % [hh[0], addr, hh[1]], func(): join_lan.emit(addr), 700))

## ------------------------------------------------------------------ help, credits, messages
const HELP := [
	["FIGHT", "Everything kills in one or two hits, including you. Melee is quiet, guns call the street."],
	["KNOCK", "Fists and doors knock zombies down. Press Space over one to finish it."],
	["THROW", "Right click throws what you hold: blades kill, the rest knocks down. Right click again to pick up."],
	["SEARCH", "Hold E at kitchens, beds, crates and tables. Weapons fall at your feet."],
	["SIGHT", "You only see what your survivor sees. Walls hide them. Night is short sighted, use F."],
	["NOISE", "Running, shooting and bashing doors are heard. Sneak with Ctrl."],
	["HOUSES", "Doors stop them for a while. Stairs lead to basements and upper floors. Basements are never empty."],
	["SURVIVE", "Eat (1) and drink (2) or you starve. Bandage (3), first aid kit (4)."],
	["LAN", "Host LAN game shares your world. Friends press Join (up to 10)."],
]

func show_help() -> void:
	screen = "help"
	var v := _panel("How to play", 1300)
	for r in HELP:
		var h := HBoxContainer.new()
		h.add_theme_constant_override("separation", 24)
		var a := UI.label(r[0], 22, Color(0.9, 0.3, 0.25))
		a.custom_minimum_size = Vector2(140, 0)
		h.add_child(a)
		h.add_child(UI.label(r[1], 22))
		v.add_child(h)
	v.add_child(UI.button("Back", _back))

func show_credits() -> void:
	screen = "credits"
	var v := _panel("Credits", 1300)
	var f := FileAccess.open("res://CREDITS.txt", FileAccess.READ)
	var t := RichTextLabel.new()
	t.custom_minimum_size = Vector2(1250, 720)
	t.text = f.get_as_text() if f else "Endless Dead"
	t.add_theme_font_size_override("normal_font_size", 17)
	v.add_child(t)
	v.add_child(UI.button("Back", _back))

func show_message(t: String) -> void:
	var v := _panel("Endless Dead")
	v.add_child(UI.label(t, 24))
	v.add_child(UI.button("Back", _back))

## Esc inside a sub screen goes back
func esc() -> bool:
	if screen in ["options", "char", "join", "help", "credits"]:
		show_main()
		return true
	return false
