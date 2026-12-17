## save -> load round trip (run headless with XDG_DATA_HOME=/tmp/ed-data)
extends SceneTree
func _init() -> void:
	_run.call_deferred()
func _run() -> void:
	var G = load("res://scripts/game.gd")
	DirAccess.remove_absolute(ProjectSettings.globalize_path(G.SAVE))
	var a = G.new()
	a.seed_i = 4242
	root.add_child(a)
	for i in 5: await process_frame
	a.player.global_position = Vector3(123, 0.5, 77)
	a.kills = 17
	a.weapons.ammo["12ga"] = 9
	a.weapons.give_weapon("shotgun")
	a.zombies.killed[Vector2i(3, -2)] = {5: true, 9: true}
	a.loot.taken["l1,2,3,0,1"] = true
	a.save_game()
	a.queue_free()
	await process_frame
	var b = G.new()
	b.seed_i = G.save_seed()
	root.add_child(b)
	for i in 3: await process_frame
	var ok: bool = b.load_game()
	var bad := 0
	for c in [[ok, true], [b.kills, 17], [int(b.weapons.ammo["12ga"]), 9], [b.weapons.slots[2], "shotgun"],
			[b.zombies.killed.get(Vector2i(3, -2), {}).has(9), true], [b.loot.taken.has("l1,2,3,0,1"), true],
			[b.player.global_position.distance_to(Vector3(123, 0.7, 77)) < 0.5, true], [b.seed_i, 4242]]:
		if c[0] != c[1]:
			print("FAIL ", c)
			bad += 1
	print("save test bad=", bad)
	quit(bad)
