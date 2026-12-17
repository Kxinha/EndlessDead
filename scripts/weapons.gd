## Local player's arsenal: inventory, viewmodel, firing and melee.
extends Node3D

const Items := preload("res://scripts/items.gd")

var cam: Camera3D
var slots := ["knife", "pistol", ""]     # melee, sidearm, primary
var cur := 1
var mags := {"pistol": 15}
var ammo := {"9mm": 30, ".357": 0, "12ga": 0, "5.56": 0, ".308": 0}
var items := {"bandage": 1, "food": 1, "water": 1, "medkit": 0, "battery": 1}
var cool := 0.0
var reload_t := 0.0
var swing_t := 0.0
var swing_hit := false
var kick := 0.0
var vm: Node3D            # viewmodel root
var vm_mesh: MeshInstance3D
var flash_light: OmniLight3D
var flash_t := 0.0
var meshes := {}
var sway := Vector2.ZERO
signal shoot(origin: Vector3, dir: Vector3, wid: String, pellets: int, seed_i: int)
signal melee(origin: Vector3, dir: Vector3, wid: String)
signal sfx(cat: String, db: float, pitch: float)

func setup(c: Camera3D) -> void:
	cam = c
	vm = Node3D.new()
	cam.add_child(vm)
	vm_mesh = MeshInstance3D.new()
	vm_mesh.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	vm.add_child(vm_mesh)
	flash_light = OmniLight3D.new()
	flash_light.light_color = Color(1.0, 0.75, 0.4)
	flash_light.omni_range = 9.0
	flash_light.light_energy = 0.0
	flash_light.position = Vector3(0.15, -0.1, -0.8)
	cam.add_child(flash_light)
	_show()

func wid() -> String:
	return slots[cur]

func def() -> Dictionary:
	return Items.W.get(wid(), {})

func _mesh(id: String) -> Mesh:
	if meshes.has(id):
		return meshes[id]
	var d: Dictionary = Items.W[id]
	var m: Mesh = load("res://assets/weapons/%s.obj" % d.model)
	meshes[id] = m
	return m

func _show() -> void:
	if wid() == "":
		vm_mesh.mesh = null
		return
	var d := def()
	var m := _mesh(wid())
	vm_mesh.mesh = m
	# orient: longest axis of the model becomes the barrel / blade (-Z)
	var ab := m.get_aabb()
	var s := ab.size
	var b := Basis()
	var long := s.x
	if s.x >= s.y and s.x >= s.z:
		b = Basis(Vector3.UP, PI * 0.5)
	elif s.y >= s.x and s.y >= s.z:
		b = Basis(Vector3.RIGHT, -PI * 0.5)
		long = s.y
	else:
		long = s.z
	var sc: float = d.len / max(long, 0.001)
	b = b.scaled(Vector3.ONE * sc)
	var center := ab.get_center()
	vm_mesh.transform = Transform3D(b, -(b * center))
	if d.melee:
		vm.transform = Transform3D(Basis(Vector3.RIGHT, 0.9).rotated(Vector3.FORWARD, -0.35), Vector3(0.32, -0.3, -0.45))
	else:
		vm.transform = Transform3D(Basis(), Vector3(0.17, -0.17, -0.42 - d.len * 0.3))

func switch(i: int) -> void:
	if i == cur or slots[i] == "":
		return
	cur = i
	reload_t = 0.0
	cool = 0.35
	_show()
	sfx.emit("st_tile", -14.0, 1.6)

func give_weapon(id: String) -> bool:
	var sl: int = Items.SLOT[id]
	var had: String = slots[sl]
	slots[sl] = id
	if not mags.has(id) and not Items.W[id].melee:
		mags[id] = int(Items.W[id].mag * 0.5)
	if had == "" or cur == sl:
		cur = sl
		_show()
	return true

func process(dt: float, fire_pressed: bool, fire_held: bool, reload_pressed: bool) -> void:
	cool = max(0.0, cool - dt)
	kick = move_toward(kick, 0.0, dt * 0.5)
	flash_t -= dt
	flash_light.light_energy = 2.5 if flash_t > 0.0 else 0.0
	var d := def()
	if d.is_empty():
		return
	if reload_t > 0.0:
		reload_t -= dt
		vm.position.y = lerp(vm.position.y, -0.45, dt * 10.0)
		if reload_t <= 0.0:
			var need: int = d.mag - int(mags.get(wid(), 0))
			var take: int = min(need, int(ammo.get(d.ammo, 0)))
			mags[wid()] = int(mags.get(wid(), 0)) + take
			ammo[d.ammo] = int(ammo[d.ammo]) - take
			_show()
		return
	if d.melee:
		if swing_t > 0.0:
			swing_t -= dt
			var k: float = 1.0 - swing_t / d.rate
			vm.rotation.z = -0.35 + sin(k * PI) * 1.2
			vm.rotation.x = 0.9 - sin(k * PI) * 1.4
			if not swing_hit and k > 0.3:
				swing_hit = true
				melee.emit(cam.global_position, -cam.global_transform.basis.z, wid())
			return
		if fire_pressed or fire_held:
			if cool <= 0.0:
				cool = d.rate
				swing_t = d.rate
				swing_hit = false
				sfx.emit("breath", -16.0, 1.3)
		return
	if reload_pressed and int(mags.get(wid(), 0)) < d.mag and int(ammo.get(d.ammo, 0)) > 0:
		reload_t = d.reload
		sfx.emit("door_close", -12.0, 2.2)
		return
	var want: bool = fire_held if d.auto else fire_pressed
	if want and cool <= 0.0:
		if int(mags.get(wid(), 0)) <= 0:
			cool = 0.3
			sfx.emit("st_tile", -6.0, 2.5)
			if int(ammo.get(d.ammo, 0)) > 0:
				reload_t = d.reload
			return
		mags[wid()] = int(mags[wid()]) - 1
		cool = d.rate
		flash_t = 0.05
		kick += d.kick
		var dir := -cam.global_transform.basis.z
		shoot.emit(cam.global_position, dir, wid(), int(d.get("pellets", 1)), randi())
	# recoil pose
	vm.position.z = lerp(vm.position.z, -0.42 - float(d.len) * 0.3 + kick * 2.0, dt * 20.0)
	vm.position.y = lerp(vm.position.y, -0.17, dt * 10.0)

func status() -> String:
	var d := def()
	if d.is_empty():
		return ""
	if d.melee:
		return d.name
	if reload_t > 0.0:
		return "%s  reloading..." % d.name
	return "%s  %d / %d" % [d.name, int(mags.get(wid(), 0)), int(ammo.get(d.ammo, 0))]
