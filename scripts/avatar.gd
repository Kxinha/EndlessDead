## A survivor body (other players, menu preview, third person).
extends Node3D

const Outfit := preload("res://scripts/outfit.gd")
const ZModel := preload("res://scripts/zmodel.gd")

var ap: AnimationPlayer
var mesh: MeshInstance3D
var anim := ""
var label: Label3D

func build(body: int, face: int, top: int, legs: int, name_txt: String = "") -> void:
	for c in get_children():
		c.queue_free()
	ZModel._prep()
	var sc: Node3D = load("res://assets/chars/%s.glb" % Outfit.BODIES[body % Outfit.BODIES.size()]).instantiate()
	for old in sc.find_children("*", "AnimationPlayer"):
		old.get_parent().remove_child(old)
		old.free()
	ap = AnimationPlayer.new()
	sc.add_child(ap)
	ap.add_animation_library("", ZModel.lib)
	mesh = sc.find_children("*", "MeshInstance3D")[0]
	mesh.material_override = Outfit.material(face, top, legs)
	var h := mesh.get_aabb().size.y
	var hs = [1.8, 1.72, 1.9, 1.6][body % 4]
	sc.scale = Vector3.ONE * (hs / h)
	add_child(sc)
	anim = ""
	if name_txt != "":
		label = Label3D.new()
		label.text = name_txt
		label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
		label.position.y = 2.15
		label.font_size = 42
		label.outline_size = 8
		label.no_depth_test = true
		label.fixed_size = false
		label.pixel_size = 0.006
		add_child(label)
	play("idle")

func play(a: String, spd: float = 1.0) -> void:
	if ap == null:
		return
	ap.speed_scale = spd
	if a == anim:
		return
	anim = a
	ap.play(a, 0.2)
