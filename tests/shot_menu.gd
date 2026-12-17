## Menu screenshots: SHOT_SCREEN=main|options|char|join|help|credits|pause|pause_options, SHOT_OUT
extends SceneTree
func _init() -> void:
	_run.call_deferred()
func _run() -> void:
	var app = load("res://scenes/main.tscn").instantiate()
	root.add_child(app)
	for i in 90:
		await process_frame
	var sc := OS.get_environment("SHOT_SCREEN")
	if sc.begins_with("pause"):
		app.start_game(false, 1337, false)
		for i in 60:
			await process_frame
		var ev := InputEventKey.new()
		ev.keycode = KEY_ESCAPE
		ev.pressed = true
		app._unhandled_input(ev)
		for i in 5:
			await process_frame
		print("paused=", app.get_tree().paused, " menu=", app.menu != null)
		if sc == "pause_options":
			app.menu.show_options()
			# move the master slider like a player would
			Lib.opt.vol_master = 0.4
			Lib.apply_audio()
			print("master_db=", AudioServer.get_bus_volume_db(0))
	elif sc == "options": app.menu.show_options()
	elif sc == "char": app.menu.show_char()
	elif sc == "join": app.menu.show_join()
	elif sc == "help": app.menu.show_help()
	elif sc == "credits": app.menu.show_credits()
	for i in 20:
		await process_frame
	await RenderingServer.frame_post_draw
	root.get_texture().get_image().save_png(OS.get_environment("SHOT_OUT"))
	quit()
