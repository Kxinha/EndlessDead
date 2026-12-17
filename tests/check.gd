## Compiles every script: godot --headless --path . --script res://tests/check.gd
extends SceneTree
func _init() -> void:
	var bad := 0
	for f in DirAccess.get_files_at("res://scripts"):
		if f.ends_with(".gd"):
			var s = load("res://scripts/" + f)
			if s == null or not s.can_instantiate():
				print("FAIL ", f)
				bad += 1
	print("check done, bad=%d" % bad)
	quit()
