## App root: title screen over a live city, options, solo and LAN games.
extends Node

const Game := preload("res://scripts/game.gd")
const Menu := preload("res://scripts/menu.gd")
const Net := preload("res://scripts/net.gd")

var game: Node3D
var menu: Control
var net: Node
var ui_layer: CanvasLayer

func _ready() -> void:
	Lib.init()
	_first_run_preset()
	# test hook: ED_PRESET=0..4 forces a graphics preset without saving it
	if OS.get_environment("ED_PRESET") != "":
		var pr: Dictionary = preload("res://scripts/menu.gd").PRESETS[int(OS.get_environment("ED_PRESET"))]
		for k in pr:
			if k != "name":
				Lib.opt[k] = pr[k]
	apply_display()
	net = Net.new()
	net.name = "Net"
	add_child(net)
	net.failed.connect(_net_failed)
	ui_layer = CanvasLayer.new()
	ui_layer.layer = 10
	add_child(ui_layer)
	var auto := OS.get_environment("ED_AUTOSTART")
	if auto == "solo":
		start_game(false)
	elif auto == "host":
		_host()
	elif auto.begins_with("join:"):
		_join(auto.substr(5))
	else:
		_title()

## first launch: pick a preset that fits the GPU (software renderers get Potato)
func _first_run_preset() -> void:
	if Lib.cfg.has_section_key("opt", "preset") or OS.get_environment("ED_PRESET") != "":
		return
	var gpu := RenderingServer.get_video_adapter_name().to_lower()
	var pr := 2
	for soft in ["llvmpipe", "softpipe", "basic render", "swiftshader", "warp"]:
		if soft in gpu:
			pr = 0
	if "intel" in gpu and not ("arc" in gpu or "iris xe" in gpu):
		pr = 1
	var p: Dictionary = preload("res://scripts/menu.gd").PRESETS[pr]
	for k in p:
		if k != "name":
			Lib.opt[k] = p[k]
	Lib.opt.preset = pr
	Lib.save_cfg()
	for k in Lib.MATS:
		Lib._make(k)
	print("first run: GPU '%s' -> preset %s" % [gpu, p.name])

func apply_display() -> void:
	var o: Dictionary = Lib.opt
	var w := get_window()
	if OS.get_environment("ED_WINDOWED") == "" and DisplayServer.get_name() != "headless":
		w.mode = Window.MODE_EXCLUSIVE_FULLSCREEN if int(o.fullscreen) == 1 else Window.MODE_WINDOWED
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_ENABLED if int(o.vsync) == 1 else DisplayServer.VSYNC_DISABLED)
	Engine.max_fps = int(o.maxfps)
	get_viewport().scaling_3d_scale = float(o.render_scale)
	get_viewport().scaling_3d_mode = Viewport.SCALING_3D_MODE_BILINEAR

func _title() -> void:
	_free_game()
	net.game = null
	game = Game.new()
	game.attract = true
	game.name = "Attract"
	add_child(game)
	_show_menu(false)
	net.listen_lan(false)

func _show_menu(in_game: bool) -> void:
	if menu:
		menu.queue_free()
	menu = Menu.new()
	menu.app = self
	menu.in_game = in_game
	ui_layer.add_child(menu)
	menu.play_solo.connect(func(): start_game(false, Game.save_seed(), true))
	menu.new_world.connect(func():
		var sd := randi() % 1000000
		Lib.cfg.set_value("world", "seed", sd)
		Lib.save_cfg()
		DirAccess.remove_absolute(ProjectSettings.globalize_path(Game.SAVE))
		start_game(false, sd))
	menu.host_lan.connect(_host)
	menu.join_lan.connect(_join)
	menu.resume.connect(_resume)
	menu.quit_to_menu.connect(_leave)
	menu.options_changed.connect(apply_display)
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
	if not in_game:
		net.listen_lan(false)

func _free_game() -> void:
	if game:
		game.queue_free()
		game = null

func start_game(online: bool, seed_i: int = -1, cont: bool = false) -> void:
	_free_game()
	if menu:
		menu.queue_free()
		menu = null
	game = Game.new()
	game.name = "Game"
	game.seed_i = seed_i if seed_i >= 0 else int(Lib.cfg.get_value("world", "seed", 1337))
	add_child(game)
	game.want_menu.connect(_pause)
	if cont or (online and net.is_host()):
		game.load_game()
	if online:
		game.attach_net(net)
	else:
		net.game = null
	Input.mouse_mode = Input.MOUSE_MODE_CAPTURED

func _host() -> void:
	if net.host():
		start_game(true, Game.save_seed() if Game.has_save() else -1)
		game.hud.say("Hosting on LAN, UDP port %d. Friends: Join LAN game." % net.PORT, 6.0)

func _join(addr: String) -> void:
	if addr == "":
		return
	if menu:
		menu.show_message("Connecting to %s ..." % addr)
	net.join(addr)
	var seed_i: int = await net.joined
	start_game(true, seed_i)
	net.apply_pending()

func _net_failed(msg: String) -> void:
	net.leave()
	_title()
	menu.show_message(msg)

func _notification(what: int) -> void:
	if what == NOTIFICATION_WM_CLOSE_REQUEST and game and not game.attract:
		game.save_game()

func _pause() -> void:
	if menu:
		return
	_show_menu(true)
	if net.peer == null:
		game.paused = true
		get_tree().paused = false

func _resume() -> void:
	if menu:
		menu.queue_free()
		menu = null
	if game:
		game.paused = false
	Input.mouse_mode = Input.MOUSE_MODE_CAPTURED

func _leave() -> void:
	if game and not game.attract:
		game.save_game()
	net.leave()
	_title()

func lan_hosts() -> Dictionary:
	net.listen_lan(true)
	return net.found

var _shot_t := -1.0
func _process(dt: float) -> void:
	# test hook: ED_SHOT_AT=seconds ED_SHOT_OUT=/tmp/x.png -> screenshot + quit
	if _shot_t < 0.0 and OS.get_environment("ED_SHOT_AT") != "":
		_shot_t = float(OS.get_environment("ED_SHOT_AT"))
	if _shot_t > 0.0:
		_shot_t -= dt
		if game and not game.attract and OS.get_environment("ED_GOD") == "1":
			game.god = true
		if game and not game.attract and OS.get_environment("ED_DRIVE_AT") != "" and _shot_t < float(OS.get_environment("ED_DRIVE_AT")) and game.driving == null and game.test_thr == 0.0:
			game.test_drive()
		if _shot_t <= 0.0:
			var st := "remote=%d zs=%d fps=%d horde=%d proc_ms=%.2f" % [game.remote.size() if game else -1, game.zombies.zs.size() if game else -1,
				Engine.get_frames_per_second(), game.world.horde.total if game else 0, Performance.get_monitor(Performance.TIME_PROCESS) * 1000.0]
			if game:
				st += " all=%dus sky=%dus phys_ms=%.1f objs=%d nodes=%d" % [game.prof.get("all", 0), game.prof.get("sky", 0), Performance.get_monitor(Performance.TIME_PHYSICS_PROCESS) * 1000.0, Performance.get_monitor(Performance.OBJECT_COUNT), Performance.get_monitor(Performance.OBJECT_NODE_COUNT)]
				st += " cars=%d driving=%s" % [game.cars.size(), str(game.driving != null)]
				for ck in game.cars:
					st += " car[%s]=%s drv=%d" % [ck, game.cars[ck].global_position.snapped(Vector3.ONE * 0.1), game.cars[ck].driver]
				st += " prof z=%dus rest=%dus fin=%dus sch=%dus jobs=%d chunks=%d" % [game.prof.z, game.prof.rest, game.world.prof.fin, game.world.prof.sch, game.world.jobs.size(), game.world.chunks.size()]
			print("SHOT ", st, " idx ", net.my_idx, " host ", net.is_host())
			get_viewport().get_texture().get_image().save_png(OS.get_environment("ED_SHOT_OUT"))
			get_tree().quit()

func _unhandled_input(e: InputEvent) -> void:
	if menu and e.is_action_pressed("ui_cancel") and menu.in_game:
		_resume()
