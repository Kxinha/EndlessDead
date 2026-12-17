## Scenario screenshots + bot fight. Env: SHOT_POS="x,y"|spawn|street  SHOT_Z  SHOT_TOD  SHOT_WEAPON
## SHOT_FLASH=1  SHOT_WAIT=s  SHOT_FIGHT=s (bot aims and attacks the nearest zombie)  SHOT_ZOOM  SHOT_OUT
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
	await process_frame
	var g = app.game
	if _env("SHOT_HVIEW", "") != "":
		Lib.opt.hview = int(_env("SHOT_HVIEW", "6"))
		Lib.opt.density = float(_env("SHOT_DENSITY", "1.0"))
		for k in g.world.horde.chunks.keys():
			g.world.horde.total -= g.world.horde.chunks[k].multimesh.instance_count
			g.world.horde.chunks[k].queue_free()
		g.world.horde.chunks.clear()
		g.world.horde.data.clear()
	g.god = _env("SHOT_GOD", "1") == "1"
	var pos: String = _env("SHOT_POS", "spawn")
	if pos == "stairs":
		var L: Dictionary = g.world.level(0, 0, 0)
		for st in L.stairs:
			if st.bid == g.safe_bid:
				g.player.position = (Vector2(st.r.position) + Vector2(st.r.size) * 0.5) * 32.0
	elif pos == "street":
		g.player.position = Vector2(20 * 32, 6 * 32)
	elif pos != "spawn":
		var p := pos.split(",")
		g.player.position = Vector2(float(p[0]), float(p[1]))
	g.player.lz = int(_env("SHOT_Z", "0"))
	g.tod = float(_env("SHOT_TOD", "0.42"))
	g.day_len = 1e9
	g.zoom = float(_env("SHOT_ZOOM", "1.0"))
	if _env("SHOT_WEAPON", "") != "":
		g.player.weapon = _env("SHOT_WEAPON", "")
		g.player.mag = int(Items.W[g.player.weapon].get("mag", 0))
		g.inv["9mm"] = 60
	g.player.flash_on = _env("SHOT_FLASH", "0") == "1"
	g.cam.position = g.player.position
	g.cam.reset_smoothing()
	var t0 := Time.get_ticks_msec()
	var wait := float(_env("SHOT_WAIT", "6"))
	while Time.get_ticks_msec() - t0 < wait * 1000.0:
		await process_frame
	var fight := float(_env("SHOT_FIGHT", "0"))
	if fight > 0.0:
		var k0: int = g.kills
		var t1 := Time.get_ticks_msec()
		var lowest := 100.0
		g.god = false
		while Time.get_ticks_msec() - t1 < fight * 1000.0:
			g.player.hp = max(g.player.hp, 1.0)
			var best = null
			var bd := 1e9
			for z in g.zombies.zs:
				if z.lz == g.player.lz and z.pos.distance_to(g.player.position) < bd:
					bd = z.pos.distance_to(g.player.position)
					best = z
			if best:
				g.player.aim = (best.pos - g.player.position).angle()
				if bd < 80.0 or not g.player.wdata().melee:
					g.attack()
				if best.state == g.zombies.S.DOWN:
					g.execute()
			lowest = min(lowest, g.player.hp)
			await process_frame
		print("FIGHT kills=%d zs=%d lowest_hp=%.0f" % [g.kills - k0, g.zombies.zs.size(), lowest])
	await RenderingServer.frame_post_draw
	var img := root.get_texture().get_image()
	img.save_png(_env("SHOT_OUT", "/tmp/ed2.png"))
	print("ZPROF ", g.zombies.prof)
	print("SHOT fps=%d zs=%d horde=%d all=%dus pos=%s z=%d" % [Engine.get_frames_per_second(), g.zombies.zs.size(), g.world.horde.total, g.prof.get("all", 0), str(g.player.position.round()), g.player.lz])
	quit()
