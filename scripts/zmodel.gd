## Pool of skinned zombie models (Kenney retro characters) with all animations merged.
extends RefCounted

const ANIMS := ["idle", "walk", "run", "attack", "death", "punch", "kick", "shoot", "crouch", "jump"]
const SKINS := ["zombie-masculine", "zombie-feminine", "zombieA", "zombieC", "shadow-creature", "zombie-screamer", "zombie-crawler", "zombie-burnt"]

static var lib: AnimationLibrary
static var skin_mats := []
static var height := 1.0

static func _prep() -> void:
	if lib != null:
		return
	lib = AnimationLibrary.new()
	for a in ANIMS:
		var sc: Node = load("res://assets/chars/anim_%s.glb" % a).instantiate()
		var ap: AnimationPlayer = sc.find_children("*", "AnimationPlayer")[0]
		for n in ap.get_animation_list():
			if n.begins_with("0_"):
				continue
			var an: Animation = ap.get_animation(n).duplicate()
			an.loop_mode = Animation.LOOP_LINEAR if a in ["idle", "walk", "run", "crouch"] else Animation.LOOP_NONE
			lib.add_animation(a, an)
		sc.free()
	for s in SKINS:
		var m := StandardMaterial3D.new()
		m.albedo_texture = load("res://assets/skins/%s.png" % s)
		m.roughness = 0.95
		skin_mats.append(m)

## returns a Node3D with an AnimationPlayer child "AP" and mesh, already scaled to ~1.8 m
static func make(skin_mat: Material, target_h: float = 1.8) -> Node3D:
	_prep()
	var sc: Node3D = load("res://assets/chars/anim_walk.glb").instantiate()
	var old: AnimationPlayer = sc.find_children("*", "AnimationPlayer")[0]
	old.get_parent().remove_child(old)
	old.free()
	var ap := AnimationPlayer.new()
	ap.name = "AP"
	sc.add_child(ap)
	ap.add_animation_library("", lib)
	var mesh: MeshInstance3D = sc.find_children("*", "MeshInstance3D")[0]
	mesh.material_override = skin_mat
	mesh.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON
	var h := mesh.get_aabb().size.y
	var root := Node3D.new()
	root.add_child(sc)
	root.set_meta("ap", ap)
	sc.scale = Vector3.ONE * (target_h / h)
	return root
