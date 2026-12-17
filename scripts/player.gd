## A survivor (local or remote puppet). Moves on the grid, aims with the mouse,
## draws the Kenney sprite with the pose of the held weapon and the swing.
extends Node2D

const SKINS := ["manBlue", "manBrown", "manOld", "womanGreen", "hitman1", "soldier1", "survivor1", "robot1"]
const WALK := 215.0
const RUN := 320.0
const SNEAK := 105.0
const R := 13.0

var world
var lz := 0
var vel := Vector2.ZERO
var aim := 0.0
var hp := 100.0
var stamina := 1.0
var sneak := false
var running := false
var weapon := "fists"
var mag := 0                # rounds in the held gun
var swing := 0.0            # >0 while swinging (s left)
var swing_side := 1.0
var shoot_t := 0.0
var cool := 0.0
var skin := 6
var nick := ""
var dead := false
var local := true
var flash_on := false
var light_vision: PointLight2D
var light_flash: PointLight2D
var muzzle := 0.0
var step_d := 0.0
var stair_armed := true
var kick := 0.0
signal footstep(run: bool)

func _ready() -> void:
	z_index = 10
	if local:
		light_vision = PointLight2D.new()
		light_vision.texture = _radial(256)
		light_vision.texture_scale = 9.0
		light_vision.shadow_enabled = int(Lib.opt.shadows) == 1
		light_vision.shadow_filter = Light2D.SHADOW_FILTER_PCF5
		light_vision.shadow_filter_smooth = 3.0
		light_vision.energy = 1.0
		light_vision.blend_mode = Light2D.BLEND_MODE_ADD
		add_child(light_vision)
		light_flash = PointLight2D.new()
		light_flash.texture = _cone(256)
		light_flash.texture_scale = 9.0
		light_flash.shadow_enabled = int(Lib.opt.shadows) == 1
		light_flash.shadow_filter = Light2D.SHADOW_FILTER_PCF5
		light_flash.energy = 1.3
		light_flash.color = Color(1.0, 0.95, 0.8)
		light_flash.visible = false
		add_child(light_flash)

## soft round light (GradientTexture2D does not work as a light texture here, so an Image)
static func _radial(s: int) -> Texture2D:
	var img := Image.create(s, s, false, Image.FORMAT_RGBA8)
	for y in s:
		for x in s:
			var d := Vector2(x - s * 0.5, y - s * 0.5).length() / (s * 0.5)
			var v := clampf(1.0 - d, 0.0, 1.0)
			img.set_pixel(x, y, Color(1, 1, 1, clampf(v * 1.8, 0.0, 1.0)))
	return ImageTexture.create_from_image(img)

## apex in the middle of the texture: shadows are cast from the light position itself
static func _cone(s: int) -> Texture2D:
	var img := Image.create(s, s, false, Image.FORMAT_RGBA8)
	for y in s:
		for x in s:
			var p := Vector2(x - s * 0.5, y - s * 0.5)
			var d := p.length() / (s * 0.5)
			var a: float = abs(p.angle())
			var v := clampf(1.0 - a / 0.42, 0.0, 1.0) * clampf(1.0 - d, 0.0, 1.0) * (1.0 if x > 0 else 0.0)
			img.set_pixel(x, y, Color(1, 1, 1, clampf(v * 1.6, 0.0, 1.0)))
	return ImageTexture.create_from_image(img)

func wdata() -> Dictionary:
	return Items.W.get(weapon, Items.W.fists)

func pose() -> String:
	if dead:
		return "stand"
	return wdata().pose

## local movement from input. dir is a normalized wish direction.
func move(dt: float, dir: Vector2) -> void:
	var sp := WALK
	running = false
	if sneak:
		sp = SNEAK
	elif Input.is_action_pressed("sprint") and dir != Vector2.ZERO and stamina > 0.05:
		sp = RUN
		running = true
	if running:
		stamina = max(0.0, stamina - dt * 0.22)
	else:
		stamina = min(1.0, stamina + dt * 0.15)
	vel = vel.move_toward(dir * sp, dt * 2600.0)
	var to := position + vel * dt
	var np: Vector2 = world.slide(position, to, R, lz)
	if np.distance_to(to) > 0.5 and dir != Vector2.ZERO:
		# walked into a closed door: it swings open (Hotline style)
		var dk: String = world.door_near(position + dir * 26.0, lz, 40.0)
		if dk != "" and world.door_closed(dk):
			world.push_door(dk, position)
	var moved := np.distance_to(position)
	position = np
	step_d += moved
	if step_d > (58.0 if running else 46.0) and not sneak:
		step_d = 0.0
		footstep.emit(running)

func _process(dt: float) -> void:
	swing = max(0.0, swing - dt)
	cool = max(0.0, cool - dt)
	muzzle = max(0.0, muzzle - dt)
	kick = move_toward(kick, 0.0, dt * 60.0)
	if light_flash:
		light_flash.rotation = aim
		light_flash.visible = flash_on and not dead
	queue_redraw()

func _draw() -> void:
	var p := pose()
	var tx: Texture2D = Lib.sprite("chars/%s_%s" % [SKINS[skin % SKINS.size()], p])
	if dead:
		draw_set_transform(Vector2.ZERO, aim + PI * 0.5, Vector2.ONE)
		draw_texture(tx, -tx.get_size() * 0.5, Color(0.6, 0.45, 0.45))
		draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)
		return
	var d := wdata()
	draw_set_transform(Vector2.from_angle(aim) * -kick, aim, Vector2.ONE)
	if d.melee and d.spr != "":
		# held weapon swings through an arc
		var t = 1.0 - swing / max(0.01, float(d.rate))
		var arc := 0.0
		if swing > 0.0:
			arc = lerp(-1.3, 1.3, t) * swing_side
		else:
			arc = 0.5
		var wt: Texture2D = Lib.sprite(d.spr)
		var sc: float = float(d.get("scale", 1.0)) * (float(d.get("len", 40.0)) / max(wt.get_width(), wt.get_height())) * 1.3
		draw_set_transform(Vector2.from_angle(aim) * -kick + Vector2(10, 12).rotated(aim), aim + arc, Vector2(sc, sc))
		draw_texture(wt, Vector2(0, -wt.get_height() * 0.5), d.get("tint", Color.WHITE))
		draw_set_transform(Vector2.from_angle(aim) * -kick, aim, Vector2.ONE)
	elif weapon == "fists" and swing > 0.0:
		draw_circle(Vector2(26, 8 * swing_side), 7, Color(0.85, 0.65, 0.5))
	draw_texture(tx, -Vector2(tx.get_width() * 0.4, tx.get_height() * 0.5))
	if muzzle > 0.0:
		draw_circle(Vector2(34, 10), 9, Color(1, 0.85, 0.4, 0.9))
		draw_circle(Vector2(40, 10), 5, Color(1, 1, 0.8))
	draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)
	if nick != "" and not local:
		draw_string(ThemeDB.fallback_font, Vector2(-40, -36), nick, HORIZONTAL_ALIGNMENT_CENTER, 80, 14, Color(0.8, 1, 0.8))
