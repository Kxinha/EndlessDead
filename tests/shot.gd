## Screenshot rig: SHOT_POS="x,y,z" SHOT_YAW=deg SHOT_PITCH=deg SHOT_TOD=0.4 SHOT_OUT=/tmp/ed.png SHOT_WAIT=frames
extends SceneTree

func _init() -> void:
	_run.call_deferred()

func _env(k: String, d: String) -> String:
	var v := OS.get_environment(k)
	return v if v != "" else d

func _run() -> void:
	var app = load("res://scenes/main.tscn").instantiate()
	root.add_child(app)
	await process_frame
	var main = app.game
	main.god = true
	var pp := _env("SHOT_POS", "48,1,2.5").split(",")
	var pos := Vector3(float(pp[0]), float(pp[1]), float(pp[2]))
	main.player.global_position = pos
	main.player.yaw = deg_to_rad(float(_env("SHOT_YAW", "0")))
	main.player.pitch = deg_to_rad(float(_env("SHOT_PITCH", "0")))
	main.tod = float(_env("SHOT_TOD", "0.4"))
	main.day_len = 1e9
	if _env("SHOT_WEAPON", "") != "":
		main.weapons.give_weapon(_env("SHOT_WEAPON", ""))
	main.day = int(_env("SHOT_DAY", "1"))
	if _env("SHOT_RAIN", "0") == "1":
		main.rain = 1.0
		main.rain_target = 1.0
		main.rain_t = 1e9
	if _env("SHOT_FLASH", "0") == "1":
		main.player.flash.visible = true
	var wait := int(_env("SHOT_WAIT", "400"))
	for i in wait:
		main.player.global_position = pos
		main.player.velocity = Vector3.ZERO
		main.player.hp = 100.0
		main.dead = false
		await process_frame
		if i > 60 and main.world.jobs.is_empty() and i > 120:
			break
	for i in 10:
		await process_frame
	main.hud.show_debug = true
	await RenderingServer.frame_post_draw
	var img := root.get_texture().get_image()
	img.save_png(_env("SHOT_OUT", "/tmp/ed.png"))
	print("shot ", img.get_size(), " chunks ", main.world.chunks.size(), " horde ", main.world.horde.total)
	quit()
