## Gameplay root: world, survivors, zombies, combat, loot, day and night, sound, HUD.
extends Node2D

const World := preload("res://scripts/world.gd")
const Zombies := preload("res://scripts/zombies.gd")
const Player := preload("res://scripts/player.gd")
const Sfx := preload("res://scripts/sfx.gd")
const Hud := preload("res://scripts/hud.gd")
const C := 32
const N := 64
const SAVE := "user://world.json"

var world
var zombies
var player
var sfx
var hud
var cam: Camera2D
var dark: CanvasModulate
var drops_node: Node2D
var fx_node: Node2D
var seed_i := 1337
var attract := false
var net = null
var my_index := 0
var remote := {}               # index -> Player puppet
var safe_bid = null
var spawn_pos := Vector2.ZERO
var clock := 0.0
var day_len := 1200.0          # 20 real minutes per day
var tod := 0.32
var day := 1
var night := 0.0
var hunger := 100.0
var thirst := 100.0
var inv := {"food": 1, "water": 1, "bandage": 1}
var stock := {}                # ammo type -> rounds
var drops: Array = []          # {id, pos, z, mag, rot}
var flying: Array = []         # thrown weapons {id, pos, vel, rot, z, mag, by}
var tracers: Array = []        # [a, b, t]
var gibs: Array = []           # flying blood drops [pos, vel, t, z]
var kills := 0
var combo := 0
var combo_t := 0.0
var shake := 0.0
var hitstop := 0.0
var zoom := 1.0
var search: Dictionary = {}    # {"ob", "rect", "t"}
var exec_t := 0.0
var dead_t := 0.0
var place := 0
var tension := 0.0
var save_t := 60.0
var god := false
var msg_queue := []
var prof := {}
var blocked := false        # a menu is open over a LAN game
var block_t := 0.0          # the click that closed the menu is not an attack
signal want_menu

func _ready() -> void:
	Lib.init()
	_input_map()
	world = World.new()
	world.name = "World"
	add_child(world)
	world.setup(seed_i)
	world.add_child(world.horde)
	world.door_moved.connect(_on_door_moved)
	drops_node = Node2D.new()
	drops_node.z_index = 6
	drops_node.draw.connect(_draw_drops)
	add_child(drops_node)
	zombies = Zombies.new()
	zombies.name = "Zombies"
	zombies.world = world
	zombies.game = self
	add_child(zombies)
	zombies.hurt.connect(_on_hurt)
	zombies.sound.connect(_on_zsound)
	zombies.died.connect(_on_zdied)
	player = Player.new()
	player.world = world
	player.skin = int(Lib.opt.skin)
	player.nick = str(Lib.opt.name)
	add_child(player)
	player.footstep.connect(_on_step)
	fx_node = Node2D.new()
	fx_node.z_index = 30
	fx_node.draw.connect(_draw_fx)
	add_child(fx_node)
	cam = Camera2D.new()
	cam.position_smoothing_enabled = true
	cam.position_smoothing_speed = 9.0
	add_child(cam)
	cam.make_current()
	dark = CanvasModulate.new()
	add_child(dark)
	sfx = Sfx.new()
	add_child(sfx)
	var cl := CanvasLayer.new()
	cl.layer = 5
	add_child(cl)
	hud = Hud.new()
	hud.game = self
	cl.add_child(hud)
	_spawn_point()
	if attract:
		hud.visible = false
		player.visible = false
		tod = 0.55
	else:
		Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
		say("You wake up in your house. Find supplies. Stay quiet.", 6.0)
		block_t = 0.3

func _input_map() -> void:
	var m := {"up": KEY_W, "down": KEY_S, "left": KEY_A, "right": KEY_D, "sprint": KEY_SHIFT, "sneak": KEY_CTRL,
		"use": KEY_E, "reload": KEY_R, "execute": KEY_SPACE, "flash": KEY_F, "eat": KEY_1, "drink": KEY_2,
		"bandage": KEY_3, "medkit": KEY_4, "inventory": KEY_TAB, "debug": KEY_F3, "map": KEY_M}
	for a in m:
		if not InputMap.has_action(a):
			InputMap.add_action(a)
			var ev := InputEventKey.new()
			ev.physical_keycode = m[a]
			InputMap.action_add_event(a, ev)
	for a in [["fire", MOUSE_BUTTON_LEFT], ["throw", MOUSE_BUTTON_RIGHT]]:
		if not InputMap.has_action(a[0]):
			InputMap.add_action(a[0])
			var mb := InputEventMouseButton.new()
			mb.button_index = a[1]
			InputMap.action_add_event(a[0], mb)
	# arrows move too
	for a in [["up", KEY_UP], ["down", KEY_DOWN], ["left", KEY_LEFT], ["right", KEY_RIGHT]]:
		var ev := InputEventKey.new()
		ev.physical_keycode = a[1]
		InputMap.action_add_event(a[0], ev)

## the first house of the start block, inside its biggest room, doors shut, nobody inside
func _spawn_point() -> void:
	var bl: Array = world.g.buildings(0, 0)
	var b: Dictionary = bl[0]
	for bb in bl:
		if bb.kind == "house":
			b = bb
			break
	safe_bid = b.id
	var L: Dictionary = world.level(0, 0, 0)
	var best = null
	for r in L.rooms:
		if r.bid == b.id and (best == null or r.r.get_area() > best.r.get_area()):
			best = r
	var c: Vector2 = (Vector2(best.r.position) + Vector2(best.r.size) * 0.5) * C
	# nearest free cell to the room centre
	var p := c
	for rad in range(0, 8):
		var found := false
		for dy in range(-rad, rad + 1):
			for dx in range(-rad, rad + 1):
				var q := c + Vector2(dx, dy) * C
				if not world._box_hit(q, 16.0, 0) and world.stair_at(q, 0) == null and world.stair_at(q + Vector2(24, 0), 0) == null \
						and world.stair_at(q - Vector2(24, 0), 0) == null and world.stair_at(q + Vector2(0, 24), 0) == null and world.stair_at(q - Vector2(0, 24), 0) == null:
					p = q
					found = true
					break
			if found:
				break
		if found:
			break
	spawn_pos = p
	world.safe_center = (Vector2(b.x, b.y) + Vector2(b.w, b.h) * 0.5) * C
	player.position = p
	player.lz = 0
	world.z = 0
	world.focus = p
	cam.position = p
	cam.reset_smoothing()
	# shut every door of the safe house
	for d in L.doors:
		if d.bid == b.id:
			world.level(0, 0, 0)
			world.doors[d.key] = {"a": 0.0, "hp": 160.0, "broken": false}

## ------------------------------------------------------------------ frame
func _process(dt: float) -> void:
	var t0 := Time.get_ticks_usec()
	if hitstop > 0.0:
		hitstop -= dt / max(Engine.time_scale, 0.01)
		if hitstop <= 0.0:
			Engine.time_scale = 1.0
	clock += dt
	var old := tod
	tod = fmod(tod + dt / day_len, 1.0)
	if tod < old:
		day += 1
		say("Day %d" % day, 4.0)
	if attract:
		_attract(dt)
	else:
		_local(dt)
	world.focus = player.position
	world.z = player.lz
	var ps := _player_list()
	zombies.players = ps
	zombies.night = night
	var hp := []
	for p in ps:
		if p.alive and p.z == 0:
			hp.append(p.pos)
	world.horde.clock = clock
	world.horde.set_players(hp)
	world.horde.visible = player.lz == 0
	zombies.step(dt)
	_fly(dt)
	_light(dt)
	_camera(dt)
	_ambience(dt)
	_remote_step(dt)
	fx_node.queue_redraw()
	prof["all"] = lerp(float(prof.get("all", 0.0)), float(Time.get_ticks_usec() - t0), 0.05)

func _player_list() -> Array:
	var out := []
	for i in 10:
		out.append({"pos": Vector2(1e9, 1e9), "z": 0, "alive": false, "sneak": false, "flash": false})
	out[my_index] = {"pos": player.position, "z": player.lz, "alive": not player.dead and not attract, "sneak": player.sneak, "flash": player.flash_on}
	for i in remote:
		var r = remote[i]
		out[i] = {"pos": r.position, "z": r.lz, "alive": not r.dead, "sneak": r.sneak, "flash": r.flash_on}
	return out

func _local(dt: float) -> void:
	if blocked or block_t > 0.0:
		block_t -= dt
		player.vel = Vector2.ZERO
		return
	combo_t -= dt
	if combo_t <= 0.0:
		combo = 0
	exec_t = max(0.0, exec_t - dt)
	if player.dead:
		dead_t += dt
		return
	var dir := Input.get_vector("left", "right", "up", "down")
	player.sneak = Input.is_action_pressed("sneak")
	if exec_t > 0.0 or not search.is_empty():
		dir = Vector2.ZERO
	player.move(dt, dir)
	player.aim = (get_global_mouse_position() - player.position).angle()
	_stairs()
	_survival(dt)
	if Input.is_action_just_pressed("flash"):
		if inv.get("battery", 0) > 0 or player.flash_on or true:
			player.flash_on = not player.flash_on
			sfx.play2d("st_tile", -12.0, 2.6)
	var w: Dictionary = player.wdata()
	if exec_t <= 0.0 and search.is_empty():
		if w.get("auto", false):
			if Input.is_action_pressed("fire"):
				attack()
		elif Input.is_action_just_pressed("fire"):
			attack()
		if Input.is_action_just_pressed("throw"):
			throw_or_pick()
		if Input.is_action_just_pressed("execute"):
			execute()
		if Input.is_action_just_pressed("reload"):
			reload()
	_interact(dt)
	_use_items()
	world.inside_bid = _inside_id()
	_autosave(dt)

func _inside_id():
	var b = world.building_at(player.position, player.lz)
	return b.id if b != null else null

## ------------------------------------------------------------------ stairs
func _stairs() -> void:
	var s = world.stair_at(player.position, player.lz)
	if s == null:
		player.stair_armed = true
		return
	if not player.stair_armed:
		return
	player.stair_armed = false
	player.lz += int(s.dir)
	sfx.play2d("st_wood", -4.0, 0.9)
	var lvl: int = player.lz
	say("Basement" if lvl < 0 else ("Street level" if lvl == 0 else "Floor %d" % (lvl + 1)), 2.0)

## ------------------------------------------------------------------ combat
func attack() -> void:
	if player.cool > 0.0:
		return
	var w: Dictionary = player.wdata()
	var origin: Vector2 = player.position
	var aim: float = player.aim
	if w.melee:
		player.cool = w.rate
		player.swing = w.rate
		player.swing_side = -player.swing_side
		sfx.play_at("swish", origin, -6.0, 1.0 if player.weapon != "fists" else 1.3)
		var hits := 0
		var maxh := 1 if player.weapon in ["knife", "fists"] else 2
		var list: Array = zombies.zs.duplicate()
		list.sort_custom(func(a, b): return a.pos.distance_to(origin) < b.pos.distance_to(origin))
		for z in list:
			if z.lz != player.lz:
				continue
			var to: Vector2 = z.pos - origin
			var reach: float = w.range + 12.0 * zombies.KINDS[z.kind][4]
			if to.length() > reach:
				continue
			if abs(angle_difference(aim, to.angle())) > float(w.arc) * 0.75 and to.length() > 30.0:
				continue
			if not world.clear_line(origin, z.pos, player.lz, false):
				continue
			_hit(z, float(w.dmg), Vector2.from_angle(aim) * (260.0 if w.get("knock", false) else 120.0), w.get("knock", false) or w.dmg <= 0.0)
			hits += 1
			if hits >= maxh:
				break
		if hits > 0:
			sfx.play_at("hit", origin, -2.0, 1.0 if player.weapon != "fists" else 1.4)
			shake = max(shake, 5.0)
		zombies.noise(origin, float(w.noise), player.lz)
		return
	# guns
	if player.mag <= 0:
		player.cool = 0.25
		sfx.play2d("st_tile", -6.0, 3.0)
		say("Empty. R to reload", 1.2)
		return
	player.mag -= 1
	player.cool = w.rate
	player.muzzle = 0.06
	player.kick = 6.0
	shake = max(shake, 7.0 if player.weapon in ["shotgun", "hunting"] else 3.5)
	sfx.play_at(w.snd, origin, -1.0 if not w.get("quiet", false) else -14.0, 1.0 if not w.get("quiet", false) else 1.6)
	var pellets: int = w.get("pellets", 1)
	for i in pellets:
		var a: float = aim + randf_range(-w.spread, w.spread)
		_shot(origin + Vector2.from_angle(aim) * 30.0, a, float(w.dmg), int(w.get("pierce", 1)), float(w.get("range", 1800.0)))
	zombies.noise(origin, float(w.noise), player.lz)
	if net:
		net.send_shot_fx(origin, aim, player.weapon)

func _shot(a: Vector2, ang: float, dmg: float, pierce: int, rng_px: float) -> void:
	var dir := Vector2.from_angle(ang)
	var far: float = world.ray(a, a + dir * rng_px, player.lz, false)
	var hit := []
	for z in zombies.zs:
		if z.lz != player.lz:
			continue
		var t: float = (z.pos - a).dot(dir)
		if t < 0.0 or t > far:
			continue
		var perp: float = abs((z.pos - a).cross(dir))
		if perp < 16.0 * zombies.KINDS[z.kind][4]:
			hit.append([t, z])
	hit.sort_custom(func(p, q): return p[0] < q[0])
	var end := a + dir * far
	for i in min(pierce, hit.size()):
		_hit(hit[i][1], dmg, dir * 220.0, false)
		if i == min(pierce, hit.size()) - 1 and pierce <= hit.size():
			end = a + dir * hit[i][0]
	tracers.append([a, end, 0.07])

func _hit(z, dmg: float, push: Vector2, knock: bool) -> void:
	var p: Vector2 = z.pos
	var lz: int = z.lz
	if net and not net.is_host():
		net.send_hit(z.key, dmg, push, knock)
		_blood(p, lz, push, 1)
		return
	var died: bool = zombies.damage(z, dmg, my_index, push, knock)
	_blood(p, lz, push, 2 if died else 1)

func _blood(p: Vector2, lz: int, push: Vector2, amount: int) -> void:
	if int(Lib.opt.blood) == 0:
		return
	for i in amount:
		var off := push.normalized() * randf_range(10, 60) + Vector2(randf_range(-14, 14), randf_range(-14, 14))
		world.add_decal(p + off, lz, randi() % 6, randf() * TAU, randf_range(0.5, 1.1), Color(1, 1, 1, randf_range(0.75, 1.0)))
	for i in 8 * amount:
		gibs.append([p, push.normalized().rotated(randf_range(-0.7, 0.7)) * randf_range(120, 420), randf_range(0.15, 0.4), lz])

func _on_zdied(z, by: int) -> void:
	world.add_decal(z.pos, z.lz, 10 + z.kind, z.rot + PI * 0.5 + randf_range(-0.4, 0.4), zombies.KINDS[z.kind][4], zombies.KINDS[z.kind][6].darkened(0.45))
	sfx.play_at("zdie", z.pos, -4.0)
	if net:
		net.send_zdied(z.key, z.pos, z.lz, z.kind, by)
	if by == my_index:
		kills += 1
		combo += 1
		combo_t = 2.6
		if combo >= 2:
			hud.pop("COMBO x%d" % combo)
		hitstop = 0.045
		Engine.time_scale = 0.08

func execute() -> void:
	var z = zombies.downed_near(player.position, player.lz, 54.0)
	if z == null:
		return
	exec_t = 0.35
	player.swing = 0.3
	player.position = player.position.lerp(z.pos, 0.4)
	player.aim = (z.pos - player.position).angle()
	sfx.play_at("hit", z.pos, 0.0, 0.8)
	sfx.play_at("hit", z.pos, -2.0, 0.65)
	shake = max(shake, 9.0)
	_hit(z, 99.0, Vector2.ZERO, false)
	_blood(z.pos, player.lz, Vector2.from_angle(randf() * TAU) * 100.0, 3)
	zombies.noise(player.position, 90.0, player.lz)

func throw_or_pick() -> void:
	if player.weapon == "fists":
		pick_up()
		return
	flying.append({"id": player.weapon, "pos": player.position + Vector2.from_angle(player.aim) * 20.0,
		"vel": Vector2.from_angle(player.aim) * 1150.0, "rot": 0.0, "z": player.lz, "mag": player.mag, "by": my_index, "t": 0.8})
	sfx.play_at("swish", player.position, -3.0, 0.8)
	player.weapon = "fists"
	player.mag = 0

func pick_up() -> bool:
	var best := -1
	var bd := 56.0
	for i in drops.size():
		var d: Dictionary = drops[i]
		if d.z != player.lz:
			continue
		var dd: float = d.pos.distance_to(player.position)
		if dd < bd:
			bd = dd
			best = i
	if best < 0:
		return false
	var d: Dictionary = drops[best]
	drops.remove_at(best)
	if Items.W.has(d.id):
		if player.weapon != "fists":
			drops.append({"id": player.weapon, "pos": player.position, "z": player.lz, "mag": player.mag, "rot": randf() * TAU})
		player.weapon = d.id
		player.mag = d.mag
		say("Picked up %s" % Items.label(d.id), 1.6)
	else:
		inv[d.id] = inv.get(d.id, 0) + int(d.mag)
		say("Picked up %s" % Items.label(d.id), 1.6)
	sfx.play2d("st_tile", -8.0, 1.6)
	drops_changed()
	return true

func drops_changed() -> void:
	drops_node.queue_redraw()
	if net:
		net.send_drops()

func reload() -> void:
	var w: Dictionary = player.wdata()
	if w.melee:
		return
	var need: int = int(w.mag) - player.mag
	var have: int = inv.get(w.ammo, 0)
	if need <= 0:
		return
	if have <= 0:
		say("No %s" % Items.label(w.ammo), 1.5)
		return
	var n: int = min(need, have)
	inv[w.ammo] = have - n
	player.mag += n
	player.cool = 1.0
	sfx.play2d("door_close", -14.0, 2.4)
	say("Reloaded (%d left)" % inv[w.ammo], 1.2)

func _fly(dt: float) -> void:
	for f in flying.duplicate():
		f.t -= dt
		f.rot += dt * 18.0
		var np: Vector2 = f.pos + f.vel * dt
		var stop := false
		if world.solid(np, f.z) or f.t <= 0.0:
			stop = true
			np = f.pos
		for z in zombies.zs:
			if z.lz == f.z and z.pos.distance_to(np) < 22.0 * zombies.KINDS[z.kind][4]:
				var w: Dictionary = Items.W[f.id]
				var blade: bool = f.id in ["knife", "machete", "axe"]
				_hit(z, 1.0 if blade else 0.0, f.vel.normalized() * 260.0, not blade)
				sfx.play_at("hit", z.pos, -4.0, 1.2)
				stop = true
				break
		f.pos = np
		if stop:
			flying.erase(f)
			drops.append({"id": f.id, "pos": f.pos, "z": f.z, "mag": f.mag, "rot": f.rot})
			drops_changed()
	for g in gibs.duplicate():
		g[2] -= dt
		g[0] += g[1] * dt
		g[1] *= 0.86
		if g[2] <= 0.0:
			gibs.erase(g)
			if randf() < 0.3:
				world.add_decal(g[0], g[3], 4 + randi() % 2, randf() * TAU, randf_range(0.2, 0.45), Color(1, 1, 1, 0.9))
	for t in tracers.duplicate():
		t[2] -= dt
		if t[2] <= 0.0:
			tracers.erase(t)

func _on_hurt(pi: int, dmg: float, from: Vector2) -> void:
	if pi != my_index:
		if net:
			net.send_hurt(pi, dmg, from)
		return
	apply_hurt(dmg, from)

func apply_hurt(dmg: float, from: Vector2) -> void:
	if player.dead or god or attract:
		return
	match int(Lib.opt.difficulty):
		0: dmg *= 0.55
		2: dmg = 999.0
	player.hp -= dmg
	hud.flash_hurt(dmg / 40.0)
	shake = max(shake, 10.0)
	sfx.play2d("pain", -3.0)
	player.vel += (player.position - from).normalized() * 260.0
	_blood(player.position, player.lz, player.position - from, 1)
	if player.hp <= 0.0:
		_die()

func _die() -> void:
	player.dead = true
	player.hp = 0.0
	dead_t = 0.0
	sfx.play2d("pdie", 0.0)
	world.add_decal(player.position, player.lz, 0, randf() * TAU, 1.3, Color.WHITE)
	# what you held stays on the floor
	if player.weapon != "fists":
		drops.append({"id": player.weapon, "pos": player.position, "z": player.lz, "mag": player.mag, "rot": randf() * TAU})
		drops_changed()

func respawn() -> void:
	player.dead = false
	player.hp = 100.0
	player.stamina = 1.0
	player.weapon = "fists"
	player.mag = 0
	hunger = 80.0
	thirst = 80.0
	inv = {"food": 1, "water": 1, "bandage": 1}
	player.position = spawn_pos
	player.lz = 0
	cam.position = spawn_pos
	cam.reset_smoothing()
	say("Back in your house. Day %d." % day, 4.0)

## ------------------------------------------------------------------ doors: swinging open knocks zombies down
func _on_door_moved(dk: String) -> void:
	var r: Rect2 = world.door_px(dk)
	var i: Dictionary = world.door_info[dk]
	sfx.play_at("door_open", r.get_center(), -6.0, 1.15)
	var sweep := r.grow(46.0)
	for z in zombies.zs:
		if z.lz == i.z and sweep.has_point(z.pos) and abs(world.doors[dk].a) > 0.3:
			_hit(z, 0.0, (z.pos - r.get_center()).normalized() * 300.0, true)
	if net:
		net.send_door(dk, world.doors[dk].a, world.doors[dk].broken)

func door_broken(dk: String) -> void:
	var r: Rect2 = world.door_px(dk)
	sfx.play_at("door_close", r.get_center(), 2.0, 0.55)
	if net:
		net.send_door(dk, world.doors[dk].a, true)

## ------------------------------------------------------------------ E: pick up, search, doors
func _interact(dt: float) -> void:
	hud.prompt = ""
	if not search.is_empty():
		search.t -= dt
		hud.progress = 1.0 - search.t / 1.3
		if search.t <= 0.0 or not Input.is_action_pressed("use"):
			if search.t <= 0.0:
				_loot(search.ob)
			search = {}
			hud.progress = -1.0
		return
	hud.progress = -1.0
	# weapon on the floor
	for d in drops:
		if d.z == player.lz and d.pos.distance_to(player.position) < 56.0:
			hud.prompt = "[E] Take %s" % Items.label(d.id)
			if Input.is_action_just_pressed("use"):
				pick_up()
			return
	var c = world.container_near(player.position, player.lz, 40.0)
	if c != null:
		hud.prompt = "[E hold] Search %s" % str(c[0][0]).replace("_", " ")
		if Input.is_action_just_pressed("use"):
			search = {"ob": c[0], "t": 1.3}
			sfx.play_at("door_open", player.position, -16.0, 2.0)
		return
	# windows: climb through (the glass breaks the first time, loud)
	var wn = _window_ahead()
	if wn != null:
		hud.prompt = "[E] Climb through the window"
		if Input.is_action_just_pressed("use"):
			_climb(wn)
		return
	var dk: String = world.door_near(player.position + Vector2.from_angle(player.aim) * 20.0, player.lz, 60.0)
	if dk != "" and not world.doors[dk].broken:
		var closed: bool = world.door_closed(dk)
		hud.prompt = "[E] %s door" % ("Open" if closed else "Close")
		if Input.is_action_just_pressed("use"):
			if closed:
				world.push_door(dk, player.position)
			else:
				# never close a door on yourself
				if not world.door_px(dk).grow(10).has_point(player.position):
					world.close_door(dk)
					sfx.play_at("door_close", world.door_px(dk).get_center(), -4.0)

## window cell in front of the survivor and where to land: [cell, landing pos] or null
func _window_ahead():
	var dir := Vector2.from_angle(player.aim)
	for dist in [20.0, 36.0]:
		var c: Vector2i = world.cell_of(player.position + dir * dist)
		if world.cell(c.x, c.y, player.lz) != 2:
			continue
		# wall runs along x if the neighbours left/right are wall or window too
		var horiz: bool = world.cell(c.x - 1, c.y, player.lz) in [1, 2] or world.cell(c.x + 1, c.y, player.lz) in [1, 2]
		var cc := (Vector2(c) + Vector2(0.5, 0.5)) * C
		var side := Vector2(0, signf(cc.y - player.position.y)) if horiz else Vector2(signf(cc.x - player.position.x), 0)
		var land := cc + side * C * 1.3
		if not world._box_hit(land, 13.0, player.lz):
			return [c, land]
	return null

func _climb(wn: Array) -> void:
	var c: Vector2i = wn[0]
	if not world.broken_windows.has(Vector3i(c.x, c.y, player.lz)):
		world.broken_windows[Vector3i(c.x, c.y, player.lz)] = true
		sfx.play_at("hit", player.position, 2.0, 1.7)
		sfx.play_at("st_tile", player.position, 0.0, 0.7)
		zombies.noise(player.position, 520.0, player.lz)
		world.redraw_at(Vector2(c) * C, player.lz)
		if net:
			net.send_window(c.x, c.y, player.lz)
	exec_t = 0.5
	var tw := create_tween()
	tw.tween_property(player, "position", wn[1], 0.45)
	say("You climb through the window", 1.2)

func _windows_out() -> Array:
	var out := []
	for k in world.broken_windows:
		out.append([k.x, k.y, k.z])
	return out

func _loot(ob: Array) -> void:
	var key: String = ob[5]
	if world.looted.has(key):
		return
	world.looted[key] = true
	var got := Items.roll(ob[0], key)
	if got.is_empty():
		say("Nothing useful.", 1.5)
	var names := []
	for e in got:
		if Items.W.has(e[0]):
			var w: Dictionary = Items.W[e[0]]
			drops.append({"id": e[0], "pos": player.position + Vector2(randf_range(-20, 20), randf_range(-20, 20)), "z": player.lz,
				"mag": int(w.get("mag", 0)) / 2 + 1 if not w.melee else 0, "rot": randf() * TAU})
		else:
			inv[e[0]] = inv.get(e[0], 0) + int(e[1])
		names.append(("%s x%d" % [Items.label(e[0]), e[1]]) if e[1] > 1 else Items.label(e[0]))
	if not names.is_empty():
		say("Found: " + ", ".join(names), 3.0)
	drops_changed()
	var v = world.views.get(Vector3i(world.chunk_of(player.position).x, world.chunk_of(player.position).y, player.lz))
	if v:
		v.objs_changed()
	if net:
		net.send_looted(key)

func _use_items() -> void:
	if Input.is_action_just_pressed("eat"):
		for k in ["food", "chips"]:
			if inv.get(k, 0) > 0:
				inv[k] -= 1
				hunger = min(100.0, hunger + (40.0 if k == "food" else 15.0))
				say("Ate %s" % Items.label(k), 1.5)
				return
	if Input.is_action_just_pressed("drink"):
		for k in ["water", "soda"]:
			if inv.get(k, 0) > 0:
				inv[k] -= 1
				thirst = min(100.0, thirst + (45.0 if k == "water" else 25.0))
				say("Drank %s" % Items.label(k), 1.5)
				return
	if Input.is_action_just_pressed("bandage") and inv.get("bandage", 0) > 0 and player.hp < 100.0:
		inv.bandage -= 1
		player.hp = min(100.0, player.hp + 30.0)
		say("Bandaged (+30)", 1.5)
	if Input.is_action_just_pressed("medkit") and inv.get("medkit", 0) > 0 and player.hp < 100.0:
		inv.medkit -= 1
		player.hp = 100.0
		say("First aid kit (full health)", 1.5)

func _survival(dt: float) -> void:
	hunger = max(0.0, hunger - dt * 100.0 / 1500.0)
	thirst = max(0.0, thirst - dt * 100.0 / 1000.0)
	if (hunger <= 0.0 or thirst <= 0.0) and not god:
		player.hp -= dt * 0.8
		if player.hp <= 0.0:
			_die()
	elif hunger > 60.0 and thirst > 60.0 and player.hp < 100.0:
		player.hp = min(100.0, player.hp + dt * 0.25)

func _on_step(run: bool) -> void:
	var f: int = world.floor_at(player.position, player.lz)
	var s := "st_concrete"
	match f:
		1, 9, 11, 14: s = "st_grass"
		4, 12, 15, 6: s = "st_wood"
		5: s = "st_tile"
		10: s = "st_gravel"
	sfx.play_at(s, player.position, -6.0 if run else -11.0)
	zombies.noise(player.position, 300.0 if run else 120.0, player.lz)

func _on_zsound(kind: String, pos: Vector2, lz: int) -> void:
	if lz != player.lz:
		return
	match kind:
		"door_bang": sfx.play_at("door_close", pos, 0.0, randf_range(0.5, 0.7))
		"glass": sfx.play_at("hit", pos, 2.0, 1.7)
		"scream": sfx.play_at("scream", pos, 3.0)
		"chase": sfx.play_at("chase", pos, -3.0)
		"bite": sfx.play_at("bite", pos, -1.0)
		_: sfx.play_at("groan", pos, -9.0, randf_range(0.85, 1.1))

## ------------------------------------------------------------------ light, camera, sound
func _light(dt: float) -> void:
	var ang := (tod - 0.25) * TAU
	var el := sin(ang)
	var dayl := clampf(el * 3.0 + 0.2, 0.0, 1.0)
	night = 1.0 - dayl
	place = 0
	if player.lz < 0:
		place = 2
	elif world.building_at(player.position, player.lz) != null:
		place = 1
	var dusk := clampf(1.0 - abs(el) * 4.0, 0.0, 1.0)
	var out := Color(0.5, 0.5, 0.54).lerp(Color(0.05, 0.055, 0.09), night).lerp(Color(0.5, 0.33, 0.25), dusk * 0.4)
	var want := out
	if place == 1:
		want = out * Color(0.55, 0.55, 0.55)
	elif place == 2:
		want = Color(0.012, 0.012, 0.016)
	dark.color = dark.color.lerp(want, min(1.0, dt * 3.0))
	# roofs are not lit by sight: undo the darkness of the canvas so they read as daylight
	var rt := Color(2.0, 2.0, 1.95).lerp(Color(0.5, 0.55, 0.8), night).lerp(Color(2.0, 1.5, 1.2), dusk * 0.3)
	world.roof_tint = rt
	if player.light_vision:
		var e = lerp(0.62, 0.42, night)
		var sc = lerp(9.0, 4.2, night)
		if place == 2:
			e = 0.22
			sc = 2.4
		player.light_vision.energy = lerp(player.light_vision.energy, e, min(1.0, dt * 3.0))
		player.light_vision.texture_scale = lerp(player.light_vision.texture_scale, sc, min(1.0, dt * 3.0))
		player.light_flash.energy = 1.5 if night > 0.4 or place != 0 else 0.6

func _camera(dt: float) -> void:
	if attract:
		return
	var vp := get_viewport_rect().size
	var mouse := get_viewport().get_mouse_position() - vp * 0.5
	var look = mouse * 0.28 / max(cam.zoom.x, 0.1)
	cam.position = player.position + look
	shake = max(0.0, shake - dt * 40.0)
	cam.offset = Vector2(randf_range(-1, 1), randf_range(-1, 1)) * shake * float(Lib.opt.shake)
	var z := float(Lib.opt.zoom) * zoom
	cam.zoom = cam.zoom.lerp(Vector2(z, z), min(1.0, dt * 8.0))

func _unhandled_input(e: InputEvent) -> void:
	if attract or blocked:
		return
	if e is InputEventMouseButton and e.pressed:
		if e.button_index == MOUSE_BUTTON_WHEEL_UP:
			zoom = clampf(zoom * 1.1, 0.45, 1.8)
		elif e.button_index == MOUSE_BUTTON_WHEEL_DOWN:
			zoom = clampf(zoom / 1.1, 0.45, 1.8)
	if e.is_action_pressed("debug"):
		hud.show_debug = not hud.show_debug
	if e.is_action_pressed("inventory"):
		hud.show_inv = not hud.show_inv
	if e.is_action_pressed("map"):
		hud.show_map = not hud.show_map
	if player.dead and dead_t > 1.5 and (e.is_action_pressed("reload") or (e is InputEventMouseButton and e.pressed)):
		respawn()

func _ambience(dt: float) -> void:
	tension = 0.0
	for z in zombies.zs:
		if z.state == zombies.S.CHASE and z.target == my_index:
			tension = max(tension, clampf(1.0 - z.pos.distance_to(player.position) / 700.0, 0.0, 1.0))
	sfx.ambience(dt, place, night, tension, 0.0, player.hp, player.position)

func _attract(dt: float) -> void:
	# slow drift over the start streets for the title screen
	var t := clock * 0.02
	player.position = spawn_pos + Vector2(cos(t), sin(t * 0.7)) * 900.0
	cam.position = player.position
	cam.zoom = Vector2(0.7, 0.7)
	player.lz = 0

## ------------------------------------------------------------------ remote survivors (LAN)
func add_remote(i: int, nm: String, skin: int) -> void:
	if remote.has(i):
		return
	var p := Player.new()
	p.local = false
	p.world = world
	p.nick = nm
	p.skin = skin
	add_child(p)
	p.set_meta("goal", p.position)
	remote[i] = p

func remove_remote(i: int) -> void:
	if remote.has(i):
		remote[i].queue_free()
		remote.erase(i)

func remote_state(i: int, pos: Vector2, lz: int, aim: float, weapon: String, flags: int) -> void:
	var p = remote.get(i)
	if p == null:
		return
	if p.get_meta("goal") == Vector2.ZERO or p.position.distance_to(pos) > 600.0:
		p.position = pos
	p.set_meta("goal", pos)
	p.lz = lz
	p.aim = aim
	p.weapon = weapon
	p.dead = flags & 1 != 0
	p.flash_on = flags & 2 != 0
	p.sneak = flags & 4 != 0
	if flags & 8 != 0 and p.swing <= 0.0:
		p.swing = Items.W[weapon].rate if Items.W.has(weapon) else 0.3

func _remote_step(dt: float) -> void:
	for i in remote:
		var p = remote[i]
		p.position = p.position.lerp(p.get_meta("goal"), min(1.0, dt * 14.0))
		p.visible = p.lz == player.lz

## ------------------------------------------------------------------ drawing of drops and effects
func _draw_drops() -> void:
	for d in drops:
		if d.z != player.lz:
			continue
		var spr: String = Items.W[d.id].spr if Items.W.has(d.id) else ""
		if spr == "":
			drops_node.draw_circle(d.pos, 8, Color(0.9, 0.85, 0.3))
			continue
		var tx: Texture2D = Lib.sprite(spr)
		var w: Dictionary = Items.W[d.id]
		var sc: float = float(w.get("scale", 1.0)) * (float(w.get("len", 40.0)) / max(tx.get_width(), tx.get_height())) * 1.3 if w.melee else 1.0
		drops_node.draw_set_transform(d.pos, d.rot, Vector2(sc, sc))
		drops_node.draw_texture(tx, -tx.get_size() * 0.5, w.get("tint", Color.WHITE))
	drops_node.draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)

func _draw_fx() -> void:
	for f in flying:
		if f.z != player.lz:
			continue
		var w: Dictionary = Items.W[f.id]
		var tx: Texture2D = Lib.sprite(w.spr) if w.spr != "" else null
		if tx:
			var sc: float = float(w.get("scale", 1.0)) * (float(w.get("len", 40.0)) / max(tx.get_width(), tx.get_height())) * 1.3 if w.melee else 1.0
			fx_node.draw_set_transform(f.pos, f.rot, Vector2(sc, sc))
			fx_node.draw_texture(tx, -tx.get_size() * 0.5, w.get("tint", Color.WHITE))
	fx_node.draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)
	for t in tracers:
		fx_node.draw_line(t[0], t[1], Color(1, 0.9, 0.5, clampf(t[2] / 0.07, 0.0, 1.0) * 0.8), 2.0)
	for g in gibs:
		if g[3] == player.lz:
			fx_node.draw_circle(g[0], 3.0, Color(0.5, 0.02, 0.02))

## ------------------------------------------------------------------ messages
func say(t: String, d: float = 3.0) -> void:
	if hud:
		hud.say(t, d)

## ------------------------------------------------------------------ save / load (host or solo)
static func has_save() -> bool:
	return FileAccess.file_exists(SAVE)

static func save_seed() -> int:
	var f := FileAccess.open(SAVE, FileAccess.READ)
	if f == null:
		return -1
	var d = JSON.parse_string(f.get_as_text())
	return int(d.get("seed", -1)) if d is Dictionary else -1

func _autosave(dt: float) -> void:
	save_t -= dt
	if save_t <= 0.0:
		save_t = 45.0
		save_game()

func save_game() -> void:
	if attract or (net and not net.is_host()) or player.dead:
		return
	var hk := {}
	for k in world.horde.killed:
		hk["%d,%d" % [k.x, k.y]] = world.horde.killed[k].keys()
	var dd := {}
	for k in world.doors:
		var d: Dictionary = world.doors[k]
		dd[k] = [d.a, d.hp, d.broken]
	var dr := []
	for d in drops:
		dr.append([d.id, d.pos.x, d.pos.y, d.z, d.mag])
	var s := {"v": 2, "seed": seed_i, "day": day, "tod": tod, "clock": clock, "kills": kills,
		"pos": [player.position.x, player.position.y], "z": player.lz, "hp": player.hp, "hunger": hunger, "thirst": thirst,
		"weapon": player.weapon, "mag": player.mag, "inv": inv, "hkilled": hk, "bkilled": zombies.bkilled.keys(),
		"looted": world.looted.keys(), "doors": dd, "drops": dr, "windows": _windows_out()}
	var f := FileAccess.open(SAVE + ".tmp", FileAccess.WRITE)
	if f == null:
		return
	f.store_string(JSON.stringify(s))
	f.close()
	DirAccess.rename_absolute(ProjectSettings.globalize_path(SAVE + ".tmp"), ProjectSettings.globalize_path(SAVE))

func load_game() -> bool:
	var f := FileAccess.open(SAVE, FileAccess.READ)
	if f == null:
		return false
	var s = JSON.parse_string(f.get_as_text())
	if not s is Dictionary or int(s.get("seed", -1)) != seed_i or int(s.get("v", 0)) != 2:
		return false
	day = int(s.day)
	tod = float(s.tod)
	clock = float(s.clock)
	kills = int(s.kills)
	player.position = Vector2(s.pos[0], s.pos[1])
	player.lz = int(s.z)
	player.hp = float(s.hp)
	hunger = float(s.hunger)
	thirst = float(s.thirst)
	player.weapon = str(s.weapon)
	player.mag = int(s.mag)
	inv = {}
	for k in s.inv:
		inv[k] = int(s.inv[k])
	for ks in s.hkilled:
		var p: PackedStringArray = ks.split(",")
		var dct := {}
		for i in s.hkilled[ks]:
			dct[int(i)] = true
		world.horde.killed[Vector2i(int(p[0]), int(p[1]))] = dct
	for k in s.bkilled:
		zombies.bkilled[k] = true
	for k in s.looted:
		world.looted[k] = true
	for k in s.doors:
		var d: Array = s.doors[k]
		world.doors[k] = {"a": float(d[0]), "hp": float(d[1]), "broken": bool(d[2])}
	for w in s.get("windows", []):
		world.broken_windows[Vector3i(int(w[0]), int(w[1]), int(w[2]))] = true
	drops = []
	for d in s.drops:
		drops.append({"id": d[0], "pos": Vector2(d[1], d[2]), "z": int(d[3]), "mag": int(d[4]), "rot": randf() * TAU})
	cam.position = player.position
	cam.reset_smoothing()
	world.focus = player.position
	world.z = player.lz
	say("Day %d. Still alive." % day, 4.0)
	return true
