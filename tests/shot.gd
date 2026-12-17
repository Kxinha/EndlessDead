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
	var pos: Vector3 = Vector3(float(pp[0]), float(pp[1]), float(pp[2])) if pp.size() == 3 else main.player.global_position
	print("POS ", pos)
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
	var drive := float(_env("SHOT_DRIVE", "0"))
	if drive > 0.0:
		var best = null
		var bd := 1e9
		for ck in main.world.chunks:
			var n = main.world.chunks[ck].get("node")
			if n and n.has_meta("cars"):
				var refs: Dictionary = n.get_meta("cars")
				for k in refs:
					var v: Vector4 = refs[k][3]
					var d := Vector2(v.x - pos.x, v.y - pos.z).length()
					if d < bd and int(v.w) != 6:
						bd = d
						best = [k, v]
		print("DRIVE car ", best, " dist ", bd)
		main._enter_car(best)
		Input.mouse_mode = Input.MOUSE_MODE_CAPTURED
		Input.action_press("move_fwd")
		var t0 := Time.get_ticks_msec()
		var steer_at := float(_env("SHOT_STEER", "-1"))
		var start = main.driving.global_position
		var kills0: int = main.kills
		while Time.get_ticks_msec() - t0 < drive * 1000.0:
			main.player.hp = 100.0
			var el := (Time.get_ticks_msec() - t0) / 1000.0
			if steer_at >= 0.0 and el > steer_at and el < steer_at + 1.0:
				Input.action_press("move_left")
			else:
				Input.action_release("move_left")
			await process_frame
		Input.action_release("move_fwd")
		var c = main.driving
		print("DRIVE end speed=%.1f km/h moved=%.1f m hp=%.0f kills=%d crashed_pos=%s" % [c.speed * 3.6, c.global_position.distance_to(start), c.hp, main.kills - kills0, c.global_position])
		if _env("SHOT_LEAVE", "0") == "1":
			main._leave_car()
			for i in 30:
				await process_frame
			print("LEFT player at ", main.player.global_position, " car parked ", c.global_position, " driver ", c.driver)
	for i in 10:
		await process_frame
	main.hud.show_debug = true
	await RenderingServer.frame_post_draw
	var img := root.get_texture().get_image()
	img.save_png(_env("SHOT_OUT", "/tmp/ed.png"))
	print("shot ", img.get_size(), " chunks ", main.world.chunks.size(), " horde ", main.world.horde.total)
	quit()
