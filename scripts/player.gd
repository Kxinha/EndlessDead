## First person survivor (local player).
extends CharacterBody3D

const WALK := 4.2
const RUN := 7.2
const CROUCH := 2.0
const JUMP := 4.6
const GRAV := 14.0

var cam: Camera3D
var head: Node3D
var flash: SpotLight3D
var yaw := 0.0
var pitch := 0.0
var stamina := 1.0
var hp := 100.0
var crouch := false
var bob := 0.0
var input_enabled := true
var step_dist := 0.0
var trail: Array = []
signal footstep(surface: String, run: bool)

func _ready() -> void:
	var cs := CollisionShape3D.new()
	var sh := CapsuleShape3D.new()
	sh.radius = 0.32
	sh.height = 1.75
	cs.shape = sh
	cs.position.y = 0.875
	add_child(cs)
	head = Node3D.new()
	head.position.y = 1.62
	add_child(head)
	cam = Camera3D.new()
	cam.fov = float(Lib.opt.fov)
	cam.near = 0.05
	cam.far = 1600.0
	head.add_child(cam)
	cam.current = true
	flash = SpotLight3D.new()
	flash.spot_range = 28.0
	flash.spot_angle = 26.0
	flash.spot_attenuation = 1.2
	flash.light_energy = 3.0
	flash.light_color = Color(1.0, 0.95, 0.82)
	flash.shadow_enabled = false
	flash.position = Vector3(0.18, -0.15, 0)
	flash.visible = false
	cam.add_child(flash)
	floor_max_angle = deg_to_rad(50)
	floor_snap_length = 0.4

func _unhandled_input(e: InputEvent) -> void:
	if not input_enabled:
		return
	if e is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		var s: float = float(Lib.opt.sens) * 0.01
		yaw -= e.relative.x * s
		pitch = clamp(pitch - e.relative.y * s, -1.5, 1.5)
	elif e is InputEventKey and e.pressed and not e.echo:
		if e.keycode == KEY_F:
			flash.visible = not flash.visible

func _physics_process(dt: float) -> void:
	rotation.y = yaw
	head.rotation.x = pitch
	var dir := Vector3.ZERO
	var run := false
	if input_enabled:
		var f := Input.get_axis("move_back", "move_fwd")
		var r := Input.get_axis("move_left", "move_right")
		dir = (transform.basis * Vector3(r, 0, -f))
		dir.y = 0
		if dir.length() > 1.0:
			dir = dir.normalized()
		crouch = Input.is_action_pressed("crouch")
		run = Input.is_action_pressed("sprint") and f > 0.1 and stamina > 0.05 and not crouch
		if Input.is_action_just_pressed("jump") and is_on_floor():
			velocity.y = JUMP
	var sp := RUN if run else (CROUCH if crouch else WALK)
	if run:
		stamina = max(0.0, stamina - dt * 0.16)
	else:
		stamina = min(1.0, stamina + dt * 0.12)
	var target := dir * sp
	var acc := 12.0 if is_on_floor() else 2.5
	velocity.x = move_toward(velocity.x, target.x, acc * sp * dt)
	velocity.z = move_toward(velocity.z, target.z, acc * sp * dt)
	velocity.y -= GRAV * dt
	move_and_slide()
	var hs := Vector2(velocity.x, velocity.z).length()
	head.position.y = lerp(head.position.y, 1.0 if crouch else 1.62, dt * 10.0)
	if is_on_floor() and hs > 0.5:
		bob += dt * hs * 1.9
		cam.position.y = sin(bob) * 0.035
		cam.position.x = cos(bob * 0.5) * 0.02
		step_dist += hs * dt
		var stride := 2.3 if run else 1.6
		if step_dist > stride:
			step_dist = 0.0
			footstep.emit(surface_below(), run)
	if is_on_floor() and (trail.is_empty() or trail[-1].distance_to(global_position) > 1.2):
		trail.append(global_position)
		if trail.size() > 400:
			trail.pop_front()
	if global_position.y < -60.0:
		global_position.y = 2.0
		velocity = Vector3.ZERO

func surface_below() -> String:
	var q := PhysicsRayQueryParameters3D.create(global_position + Vector3.UP * 0.3, global_position + Vector3.DOWN * 0.6)
	q.exclude = [get_rid()]
	var r := get_world_3d().direct_space_state.intersect_ray(q)
	if r.is_empty():
		return "concrete"
	var y := global_position.y
	if y < -0.5:
		return "concrete"
	if y > 0.5:
		return "wood"
	return "concrete"
