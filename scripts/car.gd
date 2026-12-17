## A drivable car taken out of the street (arcade handling, no wheel physics: cheap on old PCs).
## The car rides on a downward ray, so kerbs and the driveway lips never stop it; the box
## collider starts 0.35 m above the ground and only meets walls, trees and other cars.
extends CharacterBody3D

const MAX_FWD := 24.0      # m/s, about 86 km/h
const MAX_REV := 6.0
const ACCEL := 7.5
const BRAKE := 18.0
const DRAG := 2.2

var key := ""
var model := 0
var speed := 0.0
var steer := 0.0
var hp := 100.0
var driver := -1          # player index driving it, -1 parked
var fwd_axis := Vector3(0, 0, 1)
var half_len := 2.0
var goal := Vector3.ZERO   # remote driven cars glide to this
var goal_yaw := 0.0
var lights: SpotLight3D
var bump_t := 0.0
signal crashed(force: float)

func setup(mesh: Mesh, ab: AABB, k: String, m: int) -> void:
	key = k
	model = m
	name = "Car_" + k.replace(":", "_")
	var mi := MeshInstance3D.new()
	mi.mesh = mesh
	mi.position.y = -ab.position.y
	add_child(mi)
	var long_x := ab.size.x > ab.size.z
	fwd_axis = Vector3(1, 0, 0) if long_x else Vector3(0, 0, 1)
	half_len = (ab.size.x if long_x else ab.size.z) * 0.5
	var cs := CollisionShape3D.new()
	var sh := BoxShape3D.new()
	var h := ab.size.y - 0.35
	sh.size = Vector3(ab.size.x, h, ab.size.z)
	cs.shape = sh
	var c := ab.get_center()
	cs.position = Vector3(c.x, 0.35 + h * 0.5, c.z)
	add_child(cs)
	lights = SpotLight3D.new()
	lights.spot_range = 40.0
	lights.spot_angle = 34.0
	lights.light_energy = 4.0
	lights.light_color = Color(1.0, 0.93, 0.78)
	lights.position = fwd_axis * half_len + Vector3.UP * 0.8
	lights.basis = Basis.looking_at(-fwd_axis + Vector3.DOWN * 0.08)
	lights.visible = false
	add_child(lights)
	collision_layer = 1
	collision_mask = 1
	motion_mode = CharacterBody3D.MOTION_MODE_FLOATING
	wall_min_slide_angle = 0.0

func forward() -> Vector3:
	return (global_transform.basis * fwd_axis).normalized()

## Local driving. thr in [-1,1], st in [-1,1] (positive = left), brake = handbrake.
func drive(dt: float, thr: float, st: float, brake: bool) -> void:
	bump_t = max(0.0, bump_t - dt)
	if thr > 0.0:
		speed += ACCEL * thr * dt * (1.0 if speed >= 0.0 else 2.5)
	elif thr < 0.0:
		speed += ACCEL * thr * dt * (2.5 if speed > 0.0 else 0.8)
	else:
		speed = move_toward(speed, 0.0, DRAG * dt)
	if brake:
		speed = move_toward(speed, 0.0, BRAKE * dt)
	speed = clamp(speed, -MAX_REV, MAX_FWD * hp_factor())
	steer = move_toward(steer, st, dt * 3.0)
	# turn rate grows with speed, then eases off at high speed (arcade feel)
	var turn = steer * clamp(abs(speed) / 6.0, 0.0, 1.0) * lerp(1.6, 0.75, clamp(abs(speed) / MAX_FWD, 0.0, 1.0))
	rotate_y(turn * dt * signf(speed))
	var before := speed
	velocity = forward() * speed
	move_and_slide()
	var real := Vector2(get_real_velocity().x, get_real_velocity().z).length()
	if get_slide_collision_count() > 0 and abs(before) > 3.0 and real < abs(before) * 0.6:
		var force: float = abs(before) - real
		speed = signf(before) * real * 0.4
		if bump_t <= 0.0:
			bump_t = 0.5
			hp = max(0.0, hp - force * 1.6)
			crashed.emit(force)
	_ground(dt)

func hp_factor() -> float:
	return 0.35 + 0.65 * clamp(hp / 100.0, 0.0, 1.0)

func _ground(dt: float) -> void:
	var from := global_position + Vector3.UP * 1.5
	var q := PhysicsRayQueryParameters3D.create(from, from + Vector3.DOWN * 4.0)
	q.exclude = [get_rid()]
	var r := get_world_3d().direct_space_state.intersect_ray(q)
	var y := 0.0
	if not r.is_empty():
		y = r.position.y
	global_position.y = lerp(global_position.y, y, min(1.0, dt * 10.0))

## Remote cars (driven by someone else) glide to the last state we got.
func glide(dt: float) -> void:
	global_position = global_position.lerp(goal, min(1.0, dt * 10.0))
	rotation.y = lerp_angle(rotation.y, goal_yaw, min(1.0, dt * 10.0))
