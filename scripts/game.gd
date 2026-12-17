## Gameplay root: world, player, zombies, sound, HUD, day/night, survival.
extends Node3D

const World := preload("res://scripts/world.gd")
const Player := preload("res://scripts/player.gd")
const Zombies := preload("res://scripts/zombies.gd")
const Sfx := preload("res://scripts/sfx.gd")
const Weapons := preload("res://scripts/weapons.gd")
const Loot := preload("res://scripts/loot.gd")
const Hud := preload("res://scripts/hud.gd")
const Items := preload("res://scripts/items.gd")
const Avatar := preload("res://scripts/avatar.gd")

var world: Node3D
var player: CharacterBody3D
var zombies: Node3D
var sfx: Node3D
var weapons: Node3D
var loot: Node3D
var hud: Control
var sun: DirectionalLight3D
var moon: DirectionalLight3D
var env: Environment
var sky: ProceduralSkyMaterial
var clock := 0.0
var day_len := 1440.0      # 24 real minutes per day
var tod := 0.30
var day := 1
var night := 0.0
var rain := 0.0
var rain_target := 0.0
var rain_t := 300.0
var food := 100.0
var water := 100.0
var kills := 0
var dead := false
var respawn_t := 0.0
var seed_i := 1337
var paused := false
var net = null            # set by main when multiplayer
var my_index := 0
var remote := {}          # peer -> Node3D (other players)
var tension := 0.0
var place := 0
var attract := false
var orbit := 0.0
var third := false
var me_avatar: Node3D
var spawned_near_host := false
var prof := {"z": 0.0, "rest": 0.0}
signal want_menu

func _ready() -> void:
	Lib.init()
	_input_map()
	_make_env()
	world = World.new()
	world.name = "World"
	add_child(world)
	world.setup(seed_i)
	zombies = Zombies.new()
	zombies.name = "Zombies"
	add_child(zombies)
	zombies.setup(world, world.horde)
	world.horde.loaded.connect(zombies.on_chunk_loaded)
	world.horde.loaded.connect(_on_horde_loaded)
	sfx = Sfx.new()
	sfx.name = "Sfx"
	add_child(sfx)
	loot = Loot.new()
	add_child(loot)
	loot.setup(world)
	player = Player.new()
	player.name = "Player"
	add_child(player)
	_spawn_point()
	weapons = Weapons.new()
	add_child(weapons)
	weapons.setup(player.cam)
	weapons.shoot.connect(_on_shoot)
	weapons.melee.connect(_on_melee)
	weapons.sfx.connect(func(c, db, p): sfx.play2d(c, db, p))
	player.footstep.connect(_on_step)
	zombies.hurt.connect(_on_hurt)
	zombies.sound.connect(_on_zsound)
	zombies.died.connect(func(_p, _k, by): if by == my_index: kills += 1)
	world.focus = player.global_position
	var cl := CanvasLayer.new()
	add_child(cl)
	hud = Hud.new()
	hud.game = self
	cl.add_child(hud)
	me_avatar = Avatar.new()
	add_child(me_avatar)
	me_avatar.build(int(Lib.opt.body), int(Lib.opt.face), int(Lib.opt.top), int(Lib.opt.legs))
	me_avatar.visible = false
	if attract:
		hud.visible = false
		player.set_physics_process(false)
		player.input_enabled = false
		weapons.visible = false
		weapons.vm.visible = false
		tod = 0.72
		return
	Input.mouse_mode = Input.MOUSE_MODE_CAPTURED
	hud.say("Find shelter. Find supplies. Stay quiet.", 6.0)

## start inside the nearest house of the spawn block, the street cleared around it
func _spawn_point() -> void:
	var d: Dictionary = world.g.chunk(0, 0)
	var p := Vector3(48.0, 0.3, 2.5)
	for b in d.buildings:
		if b.kind == "house":
			p = Vector3(b.x + b.w * 0.5, 0.3, b.z + b.d * 0.5)
			var s: Dictionary = preload("res://scripts/building.gd").stair(b)
			# keep away from the stair hole
			if s.rect.grow(1.0).has_point(Vector2(p.x, p.z)):
				p.x = b.x + b.w - 1.2 if s.fx == false else b.x + 1.2
			break
	player.global_position = p
	player.yaw = -PI * 0.5
	spawn_clear = Vector2(p.x, p.z)

var spawn_clear := Vector2(INF, INF)

func _on_horde_loaded(k: Vector2i) -> void:
	# nobody waits right outside the door on the first visit
	if spawn_clear.x == INF or net and not net.is_host():
		return
	var buf: PackedFloat32Array = world.horde.data[k]
	for i in buf.size() / 16:
		var h := Vector2(buf[i * 16 + 3], buf[i * 16 + 11])
		if h.distance_to(spawn_clear) < 34.0:
			zombies.killed.get_or_add(k, {})[i] = true
			world.horde.set_alive(k, i, false)

func attach_net(n) -> void:
	net = n
	n.game = self
	if not n.is_host():
		zombies.puppet = true
	else:
		zombies.horde_removed.connect(func(k, i): net.send_hkill(k, i))
		zombies.building_cleared.connect(func(key): net.send_bkill(key))
		zombies.sound.connect(func(kind, pos): net.send_zsound(kind, pos))

func _input_map() -> void:
	var m := {"move_fwd": KEY_W, "move_back": KEY_S, "move_left": KEY_A, "move_right": KEY_D,
		"sprint": KEY_SHIFT, "crouch": KEY_CTRL, "jump": KEY_SPACE, "use": KEY_E, "reload": KEY_R,
		"slot1": KEY_1, "slot2": KEY_2, "slot3": KEY_3, "bandage": KEY_4, "eat": KEY_5, "drink": KEY_6, "medkit": KEY_7,
		"flashlight": KEY_F, "debug": KEY_F3, "view": KEY_V}
	for a in m:
		if not InputMap.has_action(a):
			InputMap.add_action(a)
			var ev := InputEventKey.new()
			ev.physical_keycode = m[a]
			InputMap.action_add_event(a, ev)
	if not InputMap.has_action("fire"):
		InputMap.add_action("fire")
		var mb := InputEventMouseButton.new()
		mb.button_index = MOUSE_BUTTON_LEFT
		InputMap.action_add_event("fire", mb)

func _make_env() -> void:
	var we := WorldEnvironment.new()
	env = Environment.new()
	env.background_mode = Environment.BG_SKY
	var s := Sky.new()
	sky = ProceduralSkyMaterial.new()
	s.sky_material = sky
	env.sky = s
	env.ambient_light_source = Environment.AMBIENT_SOURCE_SKY
	env.tonemap_mode = Environment.TONE_MAPPER_FILMIC
	env.tonemap_exposure = 0.9
	env.fog_enabled = true
	env.fog_mode = Environment.FOG_MODE_DEPTH
	env.fog_depth_begin = 60.0
	env.fog_depth_end = 900.0
	we.environment = env
	add_child(we)
	sun = DirectionalLight3D.new()
	sun.shadow_enabled = int(Lib.opt.shadows) == 1
	sun.directional_shadow_max_distance = 70.0
	sun.directional_shadow_mode = DirectionalLight3D.SHADOW_PARALLEL_2_SPLITS
	add_child(sun)
	moon = DirectionalLight3D.new()
	moon.light_color = Color(0.5, 0.6, 0.9)
	moon.light_energy = 0.07
	add_child(moon)

func _unhandled_input(e: InputEvent) -> void:
	if e.is_action_pressed("ui_cancel"):
		want_menu.emit()
	if e.is_action_pressed("debug"):
		hud.show_debug = not hud.show_debug
	if e is InputEventMouseButton and e.pressed and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		if e.button_index == MOUSE_BUTTON_WHEEL_UP:
			_cycle(-1)
		elif e.button_index == MOUSE_BUTTON_WHEEL_DOWN:
			_cycle(1)

func _cycle(d: int) -> void:
	var i: int = weapons.cur
	for n in 3:
		i = (i + d + 3) % 3
		if weapons.slots[i] != "":
			weapons.switch(i)
			return

func _process(dt: float) -> void:
	if paused:
		return
	if attract:
		_attract(dt)
		return
	var tA := Time.get_ticks_usec()
	clock += dt
	var old := tod
	tod = fmod(tod + dt / day_len, 1.0)
	if tod < old:
		day += 1
		hud.say("Day %d" % day, 4.0)
	_update_sky(dt)
	prof.sky = lerp(float(prof.get("sky", 0.0)), float(Time.get_ticks_usec() - tA), 0.05)
	var ppos := player.global_position
	world.focus = ppos
	var plist := []
	for i in 10:
		plist.append({"pos": Vector3.ZERO, "crouch": false, "run": false, "flash": false, "alive": false, "trail": []})
	plist[my_index] = {"pos": ppos, "crouch": player.crouch, "run": player.stamina < 0.98 and Input.is_action_pressed("sprint"),
		"flash": player.flash.visible, "alive": not dead, "trail": player.trail}
	for k in remote:
		var r: Node3D = remote[k]
		plist[k] = {"pos": r.position, "crouch": r.get_meta("crouch", false), "run": false, "flash": r.get_meta("flash", false),
			"alive": not r.get_meta("dead", false), "trail": r.get_meta("trail")}
	_remote_step(dt)
	_third_person()
	zombies.players = plist
	zombies.night = night
	var ppos_list := []
	for p in plist:
		if p.alive:
			ppos_list.append(p.pos)
	var t0 := Time.get_ticks_usec()
	world.horde.set_players(ppos_list, zombies.clock, zombies.hide_r)
	zombies.step(dt, player.cam.global_position)
	var t1 := Time.get_ticks_usec()
	loot.step(dt, ppos)
	_survival(dt)
	_autosave(dt)
	_controls(dt)
	_ambience(dt)
	var t2 := Time.get_ticks_usec()
	prof.z = lerp(float(prof.z), float(t1 - t0), 0.05)
	prof.rest = lerp(float(prof.rest), float(t2 - t1), 0.05)
	prof.all = lerp(float(prof.get("all", 0.0)), float(Time.get_ticks_usec() - tA), 0.05)

func _controls(dt: float) -> void:
	var cap := Input.mouse_mode == Input.MOUSE_MODE_CAPTURED and not dead
	player.input_enabled = cap
	weapons.process(dt, cap and Input.is_action_just_pressed("fire"), cap and Input.is_action_pressed("fire"), cap and Input.is_action_just_pressed("reload"))
	player.cam.rotation.x = weapons.kick * 0.6
	if not cap:
		return
	for i in 3:
		if Input.is_action_just_pressed("slot%d" % (i + 1)):
			weapons.switch(i)
	if Input.is_action_just_pressed("flashlight"):
		player.flash.visible = not player.flash.visible
		sfx.play2d("st_tile", -10.0, 2.8)
	var it: Dictionary = weapons.items
	if Input.is_action_just_pressed("bandage") and it.bandage > 0 and player.hp < 100:
		it.bandage -= 1
		player.hp = min(100.0, player.hp + 25.0)
		hud.say("Bandaged (+25)", 2.0)
	if Input.is_action_just_pressed("medkit") and it.medkit > 0 and player.hp < 100:
		it.medkit -= 1
		player.hp = 100.0
		hud.say("First aid (full health)", 2.0)
	if Input.is_action_just_pressed("eat") and it.food > 0:
		it.food -= 1
		food = min(100.0, food + 40.0)
		hud.say("Ate canned food", 2.0)
	if Input.is_action_just_pressed("drink") and it.water > 0:
		it.water -= 1
		water = min(100.0, water + 45.0)
		hud.say("Drank water", 2.0)
	# pickups
	var fwd = -player.cam.global_transform.basis.z
	var lk: Node3D = loot.looked(player.cam.global_position, fwd)
	hud.prompt = ""
	if lk:
		var item: String = lk.get_meta("item")
		hud.prompt = "[E] Take %s" % Items.label(item)
		if Input.is_action_just_pressed("use"):
			_take(item)
			if net:
				net.send_take(lk.get_meta("key"))
			loot.take(lk)

func _take(item: String) -> void:
	sfx.play2d("door_open", -14.0, 1.8)
	if item.begins_with("W:"):
		var id := item.substr(2)
		weapons.give_weapon(id)
		hud.say("Picked up %s" % Items.W[id].name, 2.5)
		return
	var r := randi_range(Items.LOOT[item].n[0], Items.LOOT[item].n[1])
	if weapons.ammo.has(item):
		weapons.ammo[item] += r
	else:
		weapons.items[item] = int(weapons.items.get(item, 0)) + r
	hud.say("+%d %s" % [r, Items.LOOT[item].name], 2.0)

func _survival(dt: float) -> void:
	if dead:
		respawn_t -= dt
		if respawn_t <= 0.0:
			_respawn()
		return
	food = max(0.0, food - dt * 100.0 / (day_len * 1.6))
	water = max(0.0, water - dt * 100.0 / (day_len * 1.1))
	if food <= 0.0 or water <= 0.0:
		player.hp -= dt * 0.5
	elif food > 60 and water > 60 and player.hp < 100:
		player.hp = min(100.0, player.hp + dt * 0.15)
	if player.hp <= 0.0:
		_die()

func _die() -> void:
	if OS.get_environment("ED_NETDBG") == "1": print("DIE hp=", player.hp, " food=", food, " water=", water, " ", get_stack())
	dead = true
	respawn_t = 8.0
	player.hp = 0.0
	sfx.play2d("pdie", 0.0)
	player.input_enabled = false

func _respawn() -> void:
	dead = false
	player.hp = 100.0
	food = 80.0
	water = 80.0
	weapons.slots = ["knife", "pistol", ""]
	weapons.cur = 1
	weapons.mags = {"pistol": 15}
	weapons.ammo = {"9mm": 15, ".357": 0, "12ga": 0, "5.56": 0, ".308": 0}
	weapons._show()
	# somewhere on a road a bit away
	var a := randf() * TAU
	var p := player.global_position + Vector3(cos(a), 0, sin(a)) * 300.0
	p.x = floor(p.x / 96.0) * 96.0 + 48.0
	p.z = floor(p.z / 96.0) * 96.0 + 2.5
	player.global_position = Vector3(p.x, 0.5, p.z)
	player.velocity = Vector3.ZERO
	player.trail.clear()
	hud.say("You wake up somewhere else...", 4.0)

func _on_hurt(pi: int, dmg: float, from: Vector3) -> void:
	if pi != my_index:
		if net:
			net.send_hurt(pi, dmg, from)
		return
	apply_hurt(dmg, from)

var god := false   # test rigs only

func apply_hurt(dmg: float, from: Vector3) -> void:
	if dead or god:
		return
	player.hp -= dmg
	hud.flash_hurt(dmg / 30.0)
	sfx.play2d("pain", -2.0)
	player.velocity += (player.global_position - from).normalized() * 2.0
	if player.hp <= 0.0:
		_die()

func _on_shoot(origin: Vector3, dir: Vector3, wid: String, pellets: int, s: int) -> void:
	var d: Dictionary = Items.W[wid]
	sfx.play2d(d.snd, 0.0, float(d.get("pitch", 1.0)))
	if net and not net.is_host():
		net.send_shot(origin, dir, wid, s)
		return
	fire_hits(my_index, origin, dir, wid, s)

## authoritative hit test (host / solo)
func fire_hits(by: int, origin: Vector3, dir: Vector3, wid: String, s: int) -> void:
	var d: Dictionary = Items.W[wid]
	var rng := RandomNumberGenerator.new()
	rng.seed = s
	var space := get_world_3d().direct_space_state
	for k in int(d.get("pellets", 1)):
		var sp: float = d.spread
		var dd := (dir + Vector3(rng.randf_range(-sp, sp), rng.randf_range(-sp, sp), rng.randf_range(-sp, sp))).normalized()
		var q := PhysicsRayQueryParameters3D.create(origin, origin + dd * 300.0)
		q.exclude = [player.get_rid()]
		var r := space.intersect_ray(q)
		var wall := 300.0
		if not r.is_empty():
			wall = origin.distance_to(r.position)
		var pierce := int(d.get("pierce", 1))
		var from := origin
		var left := wall
		while pierce > 0:
			var h: Dictionary = zombies.ray_hit(from, dd, left)
			if h.is_empty():
				if not r.is_empty() and k == 0:
					sfx.play3d("hit", r.position, -18.0, 2.0)
				break
			var dmg: float = d.dmg * (2.6 if h.head else 1.0)
			zombies.damage(h.z, dmg, by, dd)
			_blood(from + dd * h.dist)
			from = from + dd * (h.dist + 0.5)
			left -= h.dist + 0.5
			pierce -= 1
	zombies.noise(origin, float(d.noise), by)

func _on_melee(origin: Vector3, dir: Vector3, wid: String) -> void:
	if net and not net.is_host():
		net.send_melee(origin, dir, wid)
		return
	melee_hits(my_index, origin, dir, wid)

func melee_hits(by: int, origin: Vector3, dir: Vector3, wid: String) -> void:
	var d: Dictionary = Items.W[wid]
	var hits := 0
	for z in zombies.zs:
		if z.state == zombies.S.DEAD:
			continue
		var to: Vector3 = z.pos + Vector3.UP * 1.1 - origin
		if to.length() > d.range:
			continue
		if to.normalized().dot(dir) < 0.55:
			continue
		zombies.damage(z, d.dmg, by, dir * float(d.get("push", 1.0)))
		_blood(z.pos + Vector3.UP * 1.3)
		sfx.play3d("hit", z.pos, -4.0)
		hits += 1
		if hits >= 2:
			break
	zombies.noise(origin, float(d.noise), by)

func _blood(p: Vector3) -> void:
	var b := CPUParticles3D.new()
	b.one_shot = true
	b.emitting = true
	b.amount = 14
	b.lifetime = 0.6
	b.explosiveness = 1.0
	b.direction = Vector3.UP
	b.spread = 70.0
	b.initial_velocity_min = 1.5
	b.initial_velocity_max = 3.5
	b.gravity = Vector3(0, -9.8, 0)
	b.scale_amount_min = 0.04
	b.scale_amount_max = 0.09
	var m := SphereMesh.new()
	m.radius = 0.5; m.height = 1.0; m.radial_segments = 4; m.rings = 2
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(0.35, 0.02, 0.02)
	m.material = mat
	b.mesh = m
	add_child(b)
	b.global_position = p
	get_tree().create_timer(1.2).timeout.connect(b.queue_free)

func _surface() -> String:
	var p := player.global_position
	if place == 2:
		return "concrete"
	if place == 1:
		return "wood" if p.y > 0.5 or randf() < 0.5 else "tile"
	var b: int = world.g.biome(floori(p.x / 96.0), floori(p.z / 96.0))
	var lx := fposmod(p.x, 96.0)
	var lz := fposmod(p.z, 96.0)
	var inner := lx > 7.0 and lx < 89.0 and lz > 7.0 and lz < 89.0
	if inner and b in [2, 4, 5]:
		return "grass"
	if inner and b == 3:
		return "gravel"
	return "concrete"

func _on_step(_surf: String, run: bool) -> void:
	var c := "st_concrete"
	match _surface():
		"grass": c = "st_grass"
		"wood": c = "st_wood"
		"tile": c = "st_tile"
		"gravel": c = "st_gravel"
	sfx.play2d(c, -8.0 if run else -13.0)
	if run:
		zombies.noise(player.global_position, 9.0, my_index)

func _on_zsound(kind: String, pos: Vector3) -> void:
	match kind:
		"groan": sfx.play3d("groan", pos, -6.0, 1.0, 0.12, 45.0)
		"chase": sfx.play3d("chase", pos, -2.0, 1.0, 0.12, 70.0)
		"scream": sfx.play3d("scream", pos, 4.0, 0.85, 0.08, 160.0)
		"shriek":
			sfx.play3d("scream", pos, 6.0, 1.35, 0.1, 200.0)
			if pos.distance_to(player.global_position) < 60.0:
				hud.say("A screamer is calling the horde!", 2.5)
		"bite": sfx.play3d("bite", pos, -4.0)
		"hit": sfx.play3d("hit", pos, -8.0)
		"die": sfx.play3d("zdie", pos, -4.0, 1.0, 0.12, 60.0)

var rain_fx: CPUParticles3D

func _make_rain() -> void:
	rain_fx = CPUParticles3D.new()
	rain_fx.amount = 900
	rain_fx.lifetime = 0.9
	rain_fx.emission_shape = CPUParticles3D.EMISSION_SHAPE_BOX
	rain_fx.emission_box_extents = Vector3(18, 0.5, 18)
	rain_fx.direction = Vector3(0.08, -1, 0.03)
	rain_fx.spread = 2.0
	rain_fx.gravity = Vector3(0, -12, 0)
	rain_fx.initial_velocity_min = 16.0
	rain_fx.initial_velocity_max = 20.0
	rain_fx.local_coords = false
	var q := QuadMesh.new()
	q.size = Vector2(0.015, 0.55)
	var m := StandardMaterial3D.new()
	m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	m.albedo_color = Color(0.75, 0.8, 0.9, 0.35)
	m.billboard_mode = BaseMaterial3D.BILLBOARD_FIXED_Y
	q.material = m
	rain_fx.mesh = q
	rain_fx.emitting = false
	add_child(rain_fx)

# every third night the moon turns red and the horde walks towards the living
var horde_night := false
var pull_t := 0.0

func _horde_night(dt: float) -> void:
	var hour := tod * 24.0
	var want := day % 3 == 0 and (hour > 22.0 or hour < 4.5)
	if want != horde_night:
		horde_night = want
		if want:
			hud.say("BLOOD MOON. The horde is coming for you.", 6.0)
			sfx.play2d("scream", 0.0, 0.6)
		else:
			hud.say("The blood moon is over.", 4.0)
	if not horde_night or (net and not net.is_host()):
		return
	pull_t -= dt
	if pull_t <= 0.0:
		pull_t = 15.0
		for i in zombies.players.size():
			var p = zombies.players[i]
			if p.alive:
				zombies.noise(p.pos, 110.0, i)

func _rain_visual() -> void:
	if rain_fx == null:
		_make_rain()
	var on := rain > 0.15 and place == 0
	rain_fx.emitting = on
	if on:
		rain_fx.global_position = player.global_position + Vector3(0, 12, 0) + player.velocity * 0.5
	# wet streets shine
	for k in ["road", "asphalt", "walk", "concrete"]:
		Lib.mats[k].roughness = lerp(float(Lib.MATS[k][3]), 0.25, rain)

func _ambience(dt: float) -> void:
	var p := player.global_position
	place = 0
	var d = world.desc_at(p)
	if d != null:
		for b in d.buildings:
			if p.x > b.x and p.x < b.x + b.w and p.z > b.z and p.z < b.z + b.d:
				place = 2 if p.y < -0.5 else 1
	if p.y < -0.5:
		place = 2
	var chasing: int = zombies.count_chasing()
	var near := 0
	for z in zombies.zs:
		if z.state != zombies.S.DEAD and z.pos.distance_to(p) < 12.0:
			near += 1
	var t: float = clamp(chasing * 0.12 + near * 0.15, 0.0, 1.0)
	tension = move_toward(tension, t, dt * 0.3)
	rain_t -= dt
	if rain_t <= 0.0:
		rain_t = randf_range(240.0, 700.0)
		rain_target = 1.0 if randf() < 0.3 else 0.0
	rain = move_toward(rain, rain_target, dt * 0.02)
	sfx.ambience(dt, place, night, tension, rain, player.hp, player.cam.global_position)
	_rain_visual()
	_horde_night(dt)

func _update_sky(dt: float) -> void:
	var ang := (tod - 0.25) * TAU
	var el := sin(ang)
	sun.rotation = Vector3(-ang, deg_to_rad(35), 0)
	var dayl := clampf(el * 3.0 + 0.15, 0.0, 1.0)
	night = 1.0 - dayl
	sun.light_energy = 0.95 * dayl * (1.0 - rain * 0.55)
	sun.visible = dayl > 0.01
	var dusk := clampf(1.0 - abs(el) * 4.0, 0.0, 1.0)
	sun.light_color = Color(1.0, 0.95, 0.88).lerp(Color(1.0, 0.55, 0.3), dusk)
	moon.rotation = Vector3(-(ang + PI), deg_to_rad(-20), 0)
	moon.visible = dayl < 0.5
	var grey := rain * 0.6
	var top := Color(0.25, 0.4, 0.62).lerp(Color(0.4, 0.42, 0.45), grey).lerp(Color(0.006, 0.008, 0.016), night)
	var hor := Color(0.6, 0.63, 0.65).lerp(Color(0.5, 0.5, 0.52), grey).lerp(Color(0.02, 0.022, 0.03), night).lerp(Color(0.72, 0.42, 0.28), dusk * 0.5)
	sky.sky_top_color = top
	sky.sky_horizon_color = hor
	sky.ground_horizon_color = hor
	sky.ground_bottom_color = hor * 0.5
	sky.sun_angle_max = 20.0
	env.fog_light_color = hor
	env.ambient_light_energy = lerp(0.05, 0.5, dayl)
	env.fog_depth_end = lerp(110.0, 1100.0, dayl) * (1.0 - rain * 0.6)
	env.fog_depth_begin = lerp(4.0, 80.0, dayl) * (1.0 - rain * 0.5)
	# indoors gets darker than the street, basements are pitch black
	if place >= 1:
		env.ambient_light_energy *= 0.6 if place == 1 else 0.03
		sun.light_energy *= 0.3 if place == 1 else 0.0
		env.fog_light_color = env.fog_light_color.darkened(0.85 if place == 1 else 0.97)
		env.fog_depth_begin = 14.0
		moon.visible = moon.visible and place == 1
	world.horde.mat.set_shader_parameter("night", night)
	if horde_night:
		moon.light_color = Color(0.9, 0.25, 0.2)
		moon.light_energy = 0.12
		sky.sky_top_color = sky.sky_top_color.lerp(Color(0.12, 0.0, 0.0), 0.4)
		sky.sky_horizon_color = sky.sky_horizon_color.lerp(Color(0.22, 0.03, 0.02), 0.35)
		env.fog_light_color = sky.sky_horizon_color
	else:
		moon.light_color = Color(0.5, 0.6, 0.9)
		moon.light_energy = 0.07

# ------------------------------------------------------------ other players
func add_remote(i: int, nm: String, look: Array) -> void:
	if remote.has(i):
		return
	var a := Avatar.new()
	add_child(a)
	a.build(int(look[0]), int(look[1]), int(look[2]), int(look[3]), nm)
	a.set_meta("trail", [])
	a.set_meta("goal", Vector3.ZERO)
	a.set_meta("yaw", 0.0)
	a.set_meta("fresh", true)
	var fl := SpotLight3D.new()
	fl.spot_range = 24.0
	fl.spot_angle = 26.0
	fl.light_energy = 2.5
	fl.position = Vector3(0.2, 1.5, -0.3)
	fl.rotation.y = PI
	fl.visible = false
	fl.name = "Flash"
	a.add_child(fl)
	remote[i] = a

func remove_remote(i: int) -> void:
	if remote.has(i):
		remote[i].queue_free()
		remote.erase(i)

func remote_state(i: int, pos: Vector3, yaw: float, pitch: float, flags: int, wid: String) -> void:
	if OS.get_environment("ED_NETDBG") == "1" and Engine.get_process_frames() % 60 == 0: print("remote_state ", i, " has ", remote.has(i), " names ", net.names.keys() if net else "nonet")
	if not remote.has(i):
		if net and net.names.has(i):
			add_remote(i, net.names[i][0], net.names[i][1])
		else:
			return
	var a: Node3D = remote[i]
	a.set_meta("goal", pos)
	a.set_meta("yaw", yaw)
	a.set_meta("crouch", flags & 1 != 0)
	a.set_meta("flash", flags & 2 != 0)
	a.set_meta("dead", flags & 4 != 0)
	a.set_meta("run", flags & 8 != 0)
	a.set_meta("move", flags & 16 != 0)
	if a.get_meta("fresh"):
		a.position = pos
		a.set_meta("fresh", false)
		# a guest arrives next to the host
		if i == 0 and net and not net.is_host() and not spawned_near_host:
			spawned_near_host = true
			player.global_position = pos + Vector3(1.2, 0.4, 1.2)
			player.velocity = Vector3.ZERO
	var tr: Array = a.get_meta("trail")
	if tr.is_empty() or tr[-1].distance_to(pos) > 1.2:
		tr.append(pos)
		if tr.size() > 400:
			tr.pop_front()

func _remote_step(dt: float) -> void:
	for i in remote:
		var a: Node3D = remote[i]
		a.position = a.position.lerp(a.get_meta("goal"), min(1.0, dt * 12.0))
		a.rotation.y = lerp_angle(a.rotation.y, a.get_meta("yaw") + PI, min(1.0, dt * 12.0))
		a.get_node("Flash").visible = a.get_meta("flash", false)
		if a.get_meta("dead", false):
			a.play("death")
		elif a.get_meta("run", false):
			a.play("run")
		elif a.get_meta("move", false):
			a.play("crouch" if a.get_meta("crouch", false) else "walk")
		else:
			a.play("crouch" if a.get_meta("crouch", false) else "idle")

func remote_shot_fx(_i: int, origin: Vector3, wid: String) -> void:
	var d: Dictionary = Items.W[wid]
	sfx.play3d(d.snd, origin, 2.0, float(d.get("pitch", 1.0)), 0.05, 300.0)

func _third_person() -> void:
	if Input.is_action_just_pressed("view") and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		third = not third
	me_avatar.visible = third
	weapons.vm.visible = not third
	if third:
		me_avatar.position = player.global_position
		me_avatar.rotation.y = player.yaw + PI
		var mv := Vector2(player.velocity.x, player.velocity.z).length()
		me_avatar.play("death" if dead else ("run" if mv > 5.0 else ("walk" if mv > 0.5 else "idle")))
		var back = player.head.global_transform.basis.z
		var want := Vector3(0.6, 0.2, 2.8)
		var q := PhysicsRayQueryParameters3D.create(player.head.global_position, player.head.global_position + player.head.global_transform.basis * want)
		q.exclude = [player.get_rid()]
		var r := get_world_3d().direct_space_state.intersect_ray(q)
		var dist := 1.0
		if not r.is_empty():
			dist = clamp(player.head.global_position.distance_to(r.position) / want.length() - 0.1, 0.1, 1.0)
		player.cam.position = want * dist
	else:
		player.cam.position = Vector3(player.cam.position.x, player.cam.position.y, 0.0) if player.cam.position.z < 0.5 else Vector3.ZERO

func _attract(dt: float) -> void:
	orbit += dt * 0.03
	var c := Vector3(48.0, 0, 48.0)
	var p := c + Vector3(cos(orbit), 0, sin(orbit)) * 90.0 + Vector3(0, 24.0, 0)
	world.focus = p
	_update_sky(dt)
	world.horde.set_players([], zombies.clock, 0.0)
	zombies.clock += dt
	player.cam.global_position = p
	player.cam.look_at(c + Vector3(0, 6, 0))
	sfx.ambience(dt, 0, night, 0.0, 0.0, 100.0, p)

# ------------------------------------------------------------ save / load
const SAVE := "user://world.json"
var save_t := 60.0

static func has_save() -> bool:
	return FileAccess.file_exists(SAVE)

static func save_seed() -> int:
	var f := FileAccess.open(SAVE, FileAccess.READ)
	if f == null:
		return -1
	var d = JSON.parse_string(f.get_as_text())
	return int(d.get("seed", -1)) if d is Dictionary else -1

func save_game() -> void:
	if attract or (net and not net.is_host()):
		return
	var kl := {}
	for k in zombies.killed:
		kl["%d,%d" % [k.x, k.y]] = zombies.killed[k].keys()
	var p := player.global_position
	var d := {"v": 1, "seed": seed_i, "clock": zombies.clock, "tod": tod, "day": day, "kills": kills,
		"pos": [p.x, p.y, p.z], "yaw": player.yaw, "hp": player.hp, "food": food, "water": water,
		"slots": weapons.slots, "cur": weapons.cur, "mags": weapons.mags, "ammo": weapons.ammo, "items": weapons.items,
		"killed": kl, "bkilled": zombies.bkilled.keys(), "taken": loot.taken.keys()}
	var tmp := SAVE + ".tmp"
	var f := FileAccess.open(tmp, FileAccess.WRITE)
	if f == null:
		return
	f.store_string(JSON.stringify(d))
	f.close()
	DirAccess.rename_absolute(ProjectSettings.globalize_path(tmp), ProjectSettings.globalize_path(SAVE))

func load_game() -> bool:
	var f := FileAccess.open(SAVE, FileAccess.READ)
	if f == null:
		return false
	var d = JSON.parse_string(f.get_as_text())
	if not d is Dictionary or int(d.get("seed", -1)) != seed_i:
		return false
	zombies.clock = float(d.clock)
	tod = float(d.tod)
	day = int(d.day)
	kills = int(d.kills)
	player.global_position = Vector3(d.pos[0], d.pos[1] + 0.2, d.pos[2])
	player.yaw = float(d.yaw)
	player.hp = float(d.hp)
	food = float(d.food)
	water = float(d.water)
	weapons.slots = Array(d.slots)
	weapons.cur = int(d.cur)
	weapons.mags = d.mags
	for k in d.ammo:
		weapons.ammo[k] = int(d.ammo[k])
	for k in d.items:
		weapons.items[k] = int(d.items[k])
	for key in d.mags:
		weapons.mags[key] = int(d.mags[key])
	for ks in d.killed:
		var parts: PackedStringArray = ks.split(",")
		var k := Vector2i(int(parts[0]), int(parts[1]))
		var dd := {}
		for i in d.killed[ks]:
			dd[int(i)] = true
		zombies.killed[k] = dd
	for k in d.bkilled:
		zombies.bkilled[k] = true
	for k in d.taken:
		loot.taken[k] = true
	spawn_clear = Vector2(INF, INF)
	weapons._show()
	world.focus = player.global_position
	hud.say("Day %d. You are still alive." % day, 4.0)
	return true

func _autosave(dt: float) -> void:
	save_t -= dt
	if save_t <= 0.0:
		save_t = 60.0
		save_game()

func _notification(what: int) -> void:
	if what == NOTIFICATION_WM_CLOSE_REQUEST or what == NOTIFICATION_PREDELETE:
		if not attract and is_inside_tree():
			save_game()

func clock_text() -> String:
	var mins := int(tod * 1440.0)
	return "%02d:%02d" % [mins / 60, mins % 60]

func place_text() -> String:
	var p := player.global_position
	var b: int = world.g.biome(floori(p.x / 96.0), floori(p.z / 96.0))
	var s: String = world.g.BIOME_NAMES[b]
	if place == 1:
		s += " - indoors, floor %d" % (floori(p.y / 3.2 + 0.3))
	elif place == 2:
		s += " - basement"
	return s

func debug_text() -> String:
	var p := player.global_position
	return "FPS %d  pos %.1f %.1f %.1f\nhorde %d  active %d  chasing %d  chunks %d  jobs %d" % [Engine.get_frames_per_second(), p.x, p.y, p.z,
		world.horde.total, zombies.zs.size(), zombies.count_chasing(), world.chunks.size(), world.jobs.size()]
