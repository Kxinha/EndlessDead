## Renders the horde card atlas: KINDS x 8 directions (rows) x 8 walk frames (cols).
## Run: env -u WAYLAND_DISPLAY -u DISPLAY xvfb-run -a godot --display-driver x11 --rendering-driver opengl3 --path . --script res://tools/bake_atlas.gd
extends SceneTree

const SKINS := ["zombie-masculine", "zombie-feminine", "zombieA", "zombieC", "shadow-creature", "zombie-screamer", "zombie-crawler", "zombie-burnt"]
const ANIMS := ["walk", "walk", "run", "walk", "run", "walk", "run", "walk"]
const PER_ROW := 2   # kinds side by side, keeps the atlas at 1024 x 4096 for old GPUs
const FW := 64
const FH := 128
const FR := 8
const DIRS := 8

func _init() -> void:
	_run.call_deferred()

func _run() -> void:
	var vp := SubViewport.new()
	vp.size = Vector2i(FW, FH)
	vp.transparent_bg = true
	vp.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	vp.own_world_3d = true
	root.add_child(vp)
	var env := WorldEnvironment.new()
	var e := Environment.new()
	e.background_mode = Environment.BG_CLEAR_COLOR
	e.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	e.ambient_light_color = Color(0.55, 0.55, 0.6)
	e.ambient_light_energy = 1.0
	env.environment = e
	vp.add_child(env)
	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-50, 30, 0)
	sun.light_energy = 1.1
	vp.add_child(sun)
	var cam := Camera3D.new()
	cam.projection = Camera3D.PROJECTION_ORTHOGONAL
	cam.size = 2.0
	cam.position = Vector3(0, 1.0, 10)
	vp.add_child(cam)
	var atlas := Image.create(FW * FR * PER_ROW, FH * DIRS * SKINS.size() / PER_ROW, false, Image.FORMAT_RGBA8)
	for k in SKINS.size():
		var ch: Node3D = load("res://assets/chars/anim_%s.glb" % ANIMS[k]).instantiate()
		vp.add_child(ch)
		var mesh: MeshInstance3D = ch.find_children("*", "MeshInstance3D")[0]
		var ap: AnimationPlayer = ch.find_children("*", "AnimationPlayer")[0]
		var aabb := mesh.get_aabb()
		ch.scale = Vector3.ONE * (1.8 / aabb.size.y)
		var an := ""
		for n in ap.get_animation_list():
			if not n.begins_with("0_"):
				an = n
		ap.play(an)
		ap.pause()
		var alen := ap.get_animation(an).length
		var ox := (k % PER_ROW) * FW * FR
		var oy := (k / PER_ROW) * FH * DIRS
		var m := StandardMaterial3D.new()
		m.albedo_texture = load("res://assets/skins/%s.png" % SKINS[k])
		m.roughness = 1.0
		mesh.material_override = m
		for d in DIRS:
			ch.rotation.y = PI + d * PI / 4.0
			for f in FR:
				ap.seek(alen * f / FR, true)
				await RenderingServer.frame_post_draw
				await RenderingServer.frame_post_draw
				var img := vp.get_texture().get_image()
				img.convert(Image.FORMAT_RGBA8)
				atlas.blit_rect(img, Rect2i(0, 0, FW, FH), Vector2i(ox + f * FW, oy + d * FH))
		ch.queue_free()
	# alpha bleed so mipmaps do not get dark halos
	atlas.fix_alpha_edges()
	atlas.save_png("res://assets/horde_atlas.png")
	print("saved atlas ", atlas.get_size())
	quit()
