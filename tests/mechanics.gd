## Gameplay checks without input devices. Prints PASS/FAIL lines and "mechanics bad=N".
extends SceneTree

var bad := 0
func ok(name: String, cond: bool, info: String = "") -> void:
	print(("PASS " if cond else "FAIL ") + name + ("  " + info if info != "" else ""))
	if not cond:
		bad += 1

func _init() -> void:
	_run.call_deferred()

func frames(n: int) -> void:
	for i in n:
		await process_frame

func _clear(g) -> void:
	for z in g.zombies.zs.duplicate():
		g.zombies.remove(z)

func _run() -> void:
	var app = load("res://scenes/main.tscn").instantiate()
	root.add_child(app)
	await frames(5)
	app.start_game(false, 7, false)
	var g = app.game
	await frames(60)
	ok("spawn inside a building, street level", g.world.building_at(g.player.position, 0) != null and g.player.lz == 0, "lz=%d" % g.player.lz)
	var safe_z := 0
	for z in g.zombies.zs:
		if z.lz == 0 and z.pos.distance_to(g.player.position) < 500.0:
			safe_z += 1
	ok("no zombie near the spawn", safe_z == 0, "near=%d" % safe_z)
	# --- search a container in the house
	var c = g.world.container_near(g.player.position, 0, 2000.0)
	ok("container in the house", c != null)
	if c:
		g._loot(c[0])
		ok("container marked looted", g.world.looted.has(c[0][5]))
	# --- fists knock down, Space finishes
	g.god = true
	g.zombies.MAX_ACTIVE
	var home: Vector2 = g.player.position
	var p := Vector2(20 * 32, 6 * 32)
	g.player.position = p
	_clear(g)
	var z = g.zombies.spawn(p + Vector2(40, 0), 0, 0, "t:1")
	g.player.aim = 0.0
	g.player.weapon = "fists"
	g.player.cool = 0.0
	print("dbg clear=", g.world.clear_line(p, z.pos, 0, false), " cool=", g.player.cool, " melee=", g.player.wdata().melee, " zs=", g.zombies.zs.size(), " lz=", g.player.lz, " zlz=", z.lz)
	g.attack()
	ok("punch knocks down", z.state == g.zombies.S.DOWN, "state=%d hp=%.1f" % [z.state, z.hp])
	g.execute()
	await frames(2)
	ok("execute kills", not g.zombies.zs.has(z))
	# --- thrown knife kills, lands on the floor, can be picked up
	z = g.zombies.spawn(p + Vector2(160, 0), 0, 0, "t:2")
	if g.world.solid(z.pos, 0):
		z.pos = p + Vector2(-160, 0)
		g.player.aim = PI
	g.player.weapon = "knife"
	g.player.aim = (z.pos - g.player.position).angle()
	var k0: int = g.kills
	g.throw_or_pick()
	await frames(40)
	print("dbg throw zs=", g.zombies.zs.size(), " zpos=", z.pos, " p=", p, " fly=", g.flying.size(), " drops=", g.drops)
	ok("thrown knife kills", g.kills > k0, "kills %d -> %d" % [k0, g.kills])
	ok("knife lies on the floor", g.drops.size() > 0)
	if g.drops.size() > 0:
		g.player.position = g.drops[0].pos
		ok("pick up", g.pick_up() and g.player.weapon == "knife")
	# --- pistol: one shot one kill, the noise alerts others
	g.player.position = p
	g.player.weapon = "pistol"
	g.player.mag = 12
	g.player.cool = 0.0
	var tz = null
	for a in [0.0, PI * 0.5, PI, -PI * 0.5]:
		var q: Vector2 = p + Vector2.from_angle(a) * 120.0
		if g.world.clear_line(p, q, 0, false):
			tz = g.zombies.spawn(q, 0, 0, "t:3")
			g.player.aim = a
			break
	k0 = g.kills
	g.attack()
	await frames(2)
	ok("pistol kills in one shot", tz != null and g.kills > k0)
	ok("pistol used a round", g.player.mag == 11)
	# --- a door pushed open knocks the zombie behind it down
	var L: Dictionary = g.world.level(0, 0, 0)
	var dk := ""
	for d in L.doors:
		if d.bid == g.safe_bid and d.front:
			dk = d.key
	ok("front door found", dk != "")
	if dk != "":
		g.world.doors[dk].a = 0.0
		var r: Rect2 = g.world.door_px(dk)
		var info: Dictionary = g.world.door_info[dk]
		var out := r.get_center() + (Vector2(0, -50) if info.horiz else Vector2(-50, 0))
		var inn := r.get_center() + (Vector2(0, 50) if info.horiz else Vector2(50, 0))
		if g.world.solid(out, 0) or g.world.building_at(out, 0) != null:
			var t := out; out = inn; inn = t
		_clear(g)
		var dz = g.zombies.spawn(out, 0, 0, "t:4")
		ok("closed door blocks", g.world.door_closed(dk) and g.world.solid(r.get_center(), 0))
		g.world.push_door(dk, inn)
		ok("door opened by a push", not g.world.door_closed(dk))
		ok("swinging door knocks the zombie down", dz.state == g.zombies.S.DOWN)
	# --- zombies bash a closed door until it breaks
	if dk != "":
		g.world.set_door(dk, 0.0, false)
		g.world.doors[dk].hp = 20.0
		_clear(g)
		var r2: Rect2 = g.world.door_px(dk)
		var info2: Dictionary = g.world.door_info[dk]
		var out2 := r2.get_center() + (Vector2(0, -40) if info2.horiz else Vector2(-40, 0))
		if g.world.building_at(out2, 0) != null:
			out2 = r2.get_center() + (Vector2(0, 40) if info2.horiz else Vector2(40, 0))
		var bz = g.zombies.spawn(out2, 0, 3, "t:5")
		g.player.position = r2.get_center() * 2.0 - out2
		bz.state = g.zombies.S.CHASE
		bz.target = 0
		bz.see = false
		bz.goal = g.player.position
		var t0 := Time.get_ticks_msec()
		while Time.get_ticks_msec() - t0 < 6000 and not g.world.doors[dk].broken:
			await process_frame
		ok("zombie breaks a closed door", g.world.doors[dk].broken)
	# --- a zombie sees you through a window, smashes it and climbs in
	var Lw: Dictionary = g.world.level(0, 0, 0)
	var came_in := false
	_clear(g)
	for wr in Lw.windows:
		var wc := Vector2(wr.position) * 32.0 + Vector2(16, 16)
		var pair := []
		for dvec in [Vector2(0, 56), Vector2(56, 0)]:
			var a: Vector2 = wc + dvec
			var b2: Vector2 = wc - dvec
			var ba = g.world.building_at(a, 0)
			var bb = g.world.building_at(b2, 0)
			if (ba == null) != (bb == null) and not g.world._box_hit(a, 13.0, 0) and not g.world._box_hit(b2, 13.0, 0):
				pair = [a, b2] if ba != null else [b2, a]
				break
		if pair.is_empty():
			continue
		g.player.position = pair[0]
		var wz = g.zombies.spawn(pair[1], 0, 0, "t:6")
		var t0 := Time.get_ticks_msec()
		while Time.get_ticks_msec() - t0 < 8000 and g.world.building_at(wz.pos, 0) == null and g.zombies.zs.has(wz):
			g.player.hp = 100.0
			await process_frame
		came_in = g.world.building_at(wz.pos, 0) != null
		break
	ok("zombie smashes a window and climbs in", came_in)
	_clear(g)
	g.world.broken_windows.clear()
	# --- climb out through a window of the start house
	var L0: Dictionary = g.world.level(0, 0, 0)
	var climbed := false
	for wr in L0.windows:
		var wc := Vector2(wr.position) * 32.0 + Vector2(16, 16)
		for dvec in [Vector2(0, 40), Vector2(0, -40), Vector2(40, 0), Vector2(-40, 0)]:
			var inside: Vector2 = wc + dvec
			var b = g.world.building_at(inside, 0)
			if b == null or b.id != g.safe_bid or g.world._box_hit(inside, 13.0, 0):
				continue
			g.player.position = inside
			g.player.aim = (wc - inside).angle()
			var wn = g._window_ahead()
			if wn == null:
				continue
			g._climb(wn)
			await frames(40)
			climbed = g.world.building_at(g.player.position, 0) == null
			break
		if climbed:
			break
	ok("climb out of a window", climbed, str(g.player.position))
	ok("window glass broke", g.world.broken_windows.size() > 0)
	# --- save and load
	g.player.position = home
	g.save_game()
	ok("save written", g.has_save())
	var g2 = app.game
	app.start_game(false, 7, true)
	await frames(10)
	ok("load keeps looted containers", app.game.world.looted.size() > 0)
	print("mechanics bad=%d" % bad)
	quit()
