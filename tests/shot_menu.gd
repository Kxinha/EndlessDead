## Menu screenshots: SHOT_SCREEN=main|char|options|join, SHOT_OUT
extends SceneTree
func _init() -> void:
	_run.call_deferred()
func _run() -> void:
	var app = load("res://scenes/main.tscn").instantiate()
	root.add_child(app)
	for i in 240:
		await process_frame
	var sc := OS.get_environment("SHOT_SCREEN")
	if sc == "char": app.menu.show_char()
	elif sc == "options": app.menu.show_options()
	elif sc == "join": app.menu.show_join()
	elif sc == "credits": app.menu.show_credits()
	elif sc == "help": app.menu.show_help()
	for i in 30:
		await process_frame
	await RenderingServer.frame_post_draw
	root.get_texture().get_image().save_png(OS.get_environment("SHOT_OUT") if OS.get_environment("SHOT_OUT") != "" else "/tmp/ed_menu.png")
	quit()
