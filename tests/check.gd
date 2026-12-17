extends SceneTree
func _init() -> void:
	var bad := 0
	for d in ["res://scripts/", "res://tools/", "res://tests/"]:
		for f in DirAccess.get_files_at(d):
			if f.ends_with(".gd") and f != "check.gd":
				var s = load(d + f)
				if s == null or not s.can_instantiate():
					print("FAIL ", d + f)
					bad += 1
	print("check done, bad=", bad)
	quit(bad)
