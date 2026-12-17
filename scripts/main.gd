## App root: title over a live town, Esc pause menu, starting solo / LAN games, test hooks.
extends Node

const Game := preload("res://scripts/game.gd")
const Menu := preload("res://scripts/menu.gd")
const Net := preload("res://scripts/net.gd")

var game: Node2D
var menu: Control
var menu_layer: CanvasLayer
var net
var playing := false
var _shot_t := -1.0
var _drv := {}

func _ready() -> void:
	Lib.init()
	_first_run()
	Lib.apply_audio()
	Lib.apply_display(get_window())
	get_window().min_size = Vector2i(960, 540)
	net = Net.new()
	net.name = "Net"
	add_child(net)
	net.main = self
	menu_layer = CanvasLayer.new()
	menu_layer.layer = 20
	menu_layer.process_mode = Node.PROCESS_MODE_ALWAYS
	add_child(menu_layer)
	_title()
	var auto := OS.get_environment("ED_AUTOSTART")
	if auto == "solo":
		start_game(false, 1337, false)
	elif auto == "host":
		start_host()
	elif auto.begins_with("join:"):
		start_join(auto.substr(5))

## first launch: software GPUs and old Intel graphics start with a small horde
func _first_run() -> void:
	if int(Lib.opt.preset) != -1:
		return
	var gpu := RenderingServer.get_video_adapter_name().to_lower()
	var weak := false
	for soft in ["llvmpipe", "softpipe", "basic render", "swiftshader", "warp"]:
		if soft in gpu:
			weak = true
	if "intel" in gpu and not ("arc" in gpu or "iris xe" in gpu):
		weak = true
	Lib.opt.hview = 3 if weak else 6
	Lib.opt.preset = 0 if weak else 1
	print("first run: GPU '%s' -> horde %s" % [gpu, "small" if weak else "normal"])
	Lib.save_cfg()

func _title() -> void:
	playing = false
	get_tree().paused = false
	Engine.time_scale = 1.0
	if game:
		game.queue_free()
	game = Game.new()
	game.attract = true
	game.seed_i = Game.save_seed() if Game.has_save() else 1337
	add_child(game)
	_menu(false)

func _menu(in_game: bool) -> void:
	if menu:
		menu.queue_free()
	menu = Menu.new()
	menu.in_game = in_game
	menu_layer.add_child(menu)
	menu.play_continue.connect(func(): start_game(false, Game.save_seed(), true))
	menu.play_new.connect(func(): _new_world())
	menu.host_lan.connect(start_host)
	menu.join_lan.connect(start_join)
	menu.resume.connect(_resume)
	menu.quit_to_title.connect(_quit_to_title)
	menu.settings_changed.connect(_apply_settings)
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
	if not in_game:
		net.listen_lan(true)

func _new_world() -> void:
	if Game.has_save():
		DirAccess.remove_absolute(ProjectSettings.globalize_path(Game.SAVE))
	start_game(false, randi() % 100000 + 1, false)

func start_game(online: bool, seed_i: int, cont: bool) -> void:
	net.listen_lan(false)
	if game:
		game.queue_free()
	if menu:
		menu.queue_free()
		menu = null
	game = Game.new()
	game.seed_i = seed_i
	add_child(game)
	if cont:
		game.load_game()
	if online:
		game.net = net
		net.game = game
	playing = true
	Input.mouse_mode = Input.MOUSE_MODE_HIDDEN

func start_host() -> void:
	var seed_i := Game.save_seed() if Game.has_save() else randi() % 100000 + 1
	if net.host() != OK:
		_menu(false)
		menu.show_message("Could not open the LAN port 47900 (already in use?).")
		return
	start_game(true, seed_i, Game.has_save())
	game.say("Hosting on your network. Friends press Join LAN game.", 6.0)

func start_join(addr: String) -> void:
	if menu:
		menu.show_message("Connecting to %s ..." % addr)
	var ok: bool = await net.join(addr)
	if not ok:
		_menu(false)
		menu.show_message("Could not reach %s." % addr)
		return
	start_game(true, net.seed_i, false)
	net.apply_pending()

func _resume() -> void:
	get_tree().paused = false
	if menu:
		menu.queue_free()
		menu = null
	Input.mouse_mode = Input.MOUSE_MODE_HIDDEN
	if game:
		game.blocked = false
		game.block_t = 0.2
	_apply_settings()

func _pause() -> void:
	# LAN games keep running under the menu
	if not net.online():
		get_tree().paused = true
	Engine.time_scale = 1.0
	if game:
		game.blocked = true
	_menu(true)

func _quit_to_title() -> void:
	if game:
		game.save_game()
	net.leave()
	_title()

func _apply_settings() -> void:
	if game and game.player and game.player.light_vision:
		game.player.light_vision.shadow_enabled = int(Lib.opt.shadows) == 1
		game.player.light_flash.shadow_enabled = int(Lib.opt.shadows) == 1

func _unhandled_input(e: InputEvent) -> void:
	if e is InputEventKey and e.pressed and not e.echo and e.keycode == KEY_ESCAPE:
		if playing:
			if menu == null:
				_pause()
			elif not menu.esc():
				_resume()
		elif menu:
			menu.esc()
		get_viewport().set_input_as_handled()

func _process(dt: float) -> void:
	if menu and not playing:
		menu.set_hosts(net.found)
	_test_hooks(dt)

## ED_SHOT_AT=seconds ED_SHOT_OUT=png : screenshot + SHOT line + quit (isolated test runs)
func _test_hooks(dt: float) -> void:
	if _shot_t < 0.0 and OS.get_environment("ED_SHOT_AT") != "":
		_shot_t = float(OS.get_environment("ED_SHOT_AT"))
	if _shot_t > 0.0:
		_shot_t -= dt
		if game and not game.attract and OS.get_environment("ED_GOD") == "1":
			game.god = true
		if game and not game.attract and OS.get_environment("ED_TP") != "" and not _drv.has("tp"):
			_drv["tp"] = true
			var tp := OS.get_environment("ED_TP").split(",")
			game.player.position = Vector2(float(tp[0]), float(tp[1]))
		if _shot_t <= 0.0:
			var st := "fps=%d zs=%d horde=%d all=%dus remote=%d" % [Engine.get_frames_per_second(), game.zombies.zs.size() if game else -1,
				game.world.horde.total if game else 0, game.prof.get("all", 0) if game else 0, game.remote.size() if game else -1]
			print("SHOT ", st, " host ", net.is_host(), " idx ", net.my_idx)
			get_viewport().get_texture().get_image().save_png(OS.get_environment("ED_SHOT_OUT"))
			get_tree().quit()
