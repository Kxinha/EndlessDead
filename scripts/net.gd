## LAN co-op, up to 10 survivors. ENet on UDP 47900, discovery broadcast on 47901.
## The host runs the zombies; the horde never travels (same seed + clock everywhere).
extends Node

const PORT := 47900
const DISC_PORT := 47901
const MAX_PLAYERS := 10
const VERSION := 3

var main
var game
var peer: ENetMultiplayerPeer
var my_idx := 0
var idx_of := {}          # peer id -> survivor index (host)
var names := {}           # index -> [name, skin]
var disc_out: PacketPeerUDP
var disc_in: PacketPeerUDP
var disc_t := 0.0
var found := {}           # ip -> [name, players, msec]
var state_t := 0.0
var snap_t := 0.0
var time_t := 0.0
var seed_i := 0
var pending := {}
signal welcomed(ok: bool)

func is_host() -> bool:
	return peer != null and multiplayer.has_multiplayer_peer() and multiplayer.is_server()

func online() -> bool:
	return peer != null and peer.get_connection_status() == MultiplayerPeer.CONNECTION_CONNECTED

func host() -> int:
	leave()
	peer = ENetMultiplayerPeer.new()
	var err := peer.create_server(PORT, MAX_PLAYERS - 1)
	if err != OK:
		peer = null
		return err
	multiplayer.multiplayer_peer = peer
	if not multiplayer.peer_disconnected.is_connected(_on_gone):
		multiplayer.peer_disconnected.connect(_on_gone)
	my_idx = 0
	names = {0: [str(Lib.opt.name), int(Lib.opt.skin)]}
	idx_of = {}
	disc_out = PacketPeerUDP.new()
	disc_out.set_broadcast_enabled(true)
	return OK

func join(addr: String) -> bool:
	leave()
	peer = ENetMultiplayerPeer.new()
	if peer.create_client(addr, PORT) != OK:
		peer = null
		return false
	multiplayer.multiplayer_peer = peer
	if not multiplayer.connected_to_server.is_connected(_on_connected):
		multiplayer.connected_to_server.connect(_on_connected)
		multiplayer.connection_failed.connect(func(): welcomed.emit(false))
		multiplayer.server_disconnected.connect(_on_host_gone)
	var timer := get_tree().create_timer(8.0)
	timer.timeout.connect(func(): if pending.is_empty(): welcomed.emit(false))
	var ok: bool = await welcomed
	if not ok:
		leave()
	return ok

func _on_connected() -> void:
	rpc_id(1, "hello", str(Lib.opt.name), int(Lib.opt.skin), VERSION)

func _on_host_gone() -> void:
	if main and main.playing:
		main._quit_to_title()
		main.menu.show_message("The host closed the game.")

func leave() -> void:
	if peer:
		peer.close()
	multiplayer.multiplayer_peer = null
	peer = null
	game = null
	pending = {}
	if disc_out:
		disc_out.close()
		disc_out = null

## ------------------------------------------------------------------ discovery
func listen_lan(on: bool) -> void:
	if on and disc_in == null:
		disc_in = PacketPeerUDP.new()
		if disc_in.bind(DISC_PORT) != OK:
			disc_in = null
	elif not on and disc_in:
		disc_in.close()
		disc_in = null
		found.clear()

func _process(dt: float) -> void:
	if disc_in:
		while disc_in.get_available_packet_count() > 0:
			var pkt := disc_in.get_packet()
			var ip := disc_in.get_packet_ip()
			var d = JSON.parse_string(pkt.get_string_from_utf8())
			if d is Dictionary and d.get("g") == "endless-dead-2d":
				found[ip] = [str(d.get("n", "?")), int(d.get("p", 1)), Time.get_ticks_msec()]
		for k in found.keys():
			if Time.get_ticks_msec() - found[k][2] > 4000:
				found.erase(k)
	if disc_out and is_host():
		disc_t -= dt
		if disc_t <= 0.0:
			disc_t = 1.0
			var msg := JSON.stringify({"g": "endless-dead-2d", "n": "%s's game" % Lib.opt.name, "p": names.size(), "v": VERSION})
			disc_out.set_dest_address("255.255.255.255", DISC_PORT)
			disc_out.put_packet(msg.to_utf8_buffer())
	if game == null or not is_instance_valid(game) or peer == null or not online():
		return
	state_t -= dt
	if state_t <= 0.0:
		state_t = 0.05
		_send_state()
	if is_host() and multiplayer.get_peers().size() > 0:
		snap_t -= dt
		if snap_t <= 0.0:
			snap_t = 0.08
			rpc("zsnap", game.zombies.snapshot())
		time_t -= dt
		if time_t <= 0.0:
			time_t = 3.0
			rpc("time_sync", game.clock, game.tod, game.day)

## ------------------------------------------------------------------ joining
func _on_gone(id: int) -> void:
	if idx_of.has(id):
		var i: int = idx_of[id]
		idx_of.erase(id)
		names.erase(i)
		rpc("player_left", i)
		if game:
			game.remove_remote(i)
			game.say("Survivor %d left" % i, 3.0)

@rpc("any_peer", "reliable")
func hello(nm: String, skin: int, ver: int) -> void:
	if not is_host() or game == null:
		return
	var id := multiplayer.get_remote_sender_id()
	if ver != VERSION:
		peer.disconnect_peer(id)
		return
	var i := 1
	while names.has(i) and i < MAX_PLAYERS:
		i += 1
	if i >= MAX_PLAYERS:
		peer.disconnect_peer(id)
		return
	nm = nm.strip_edges().substr(0, 16)
	idx_of[id] = i
	names[i] = [nm, skin]
	var hk := []
	for k in game.world.horde.killed:
		for j in game.world.horde.killed[k]:
			hk.append(Vector3i(k.x, k.y, j))
	var dd := {}
	for k in game.world.doors:
		var d: Dictionary = game.world.doors[k]
		dd[k] = [d.a, d.broken]
	rpc_id(id, "welcome", i, game.seed_i, game.clock, game.tod, game.day, hk, game.zombies.bkilled.keys(),
		game.world.looted.keys(), dd, _drops_out(), names, game._windows_out())
	rpc("player_joined", i, nm, skin)
	game.add_remote(i, nm, skin)
	game.say("%s joined" % nm, 3.0)

@rpc("authority", "reliable")
func welcome(i: int, s: int, clock: float, tod: float, day: int, hk: Array, bk: Array, looted: Array, dd: Dictionary, drops: Array, all: Dictionary, wins: Array) -> void:
	my_idx = i
	seed_i = s
	pending = {"clock": clock, "tod": tod, "day": day, "hk": hk, "bk": bk, "looted": looted, "doors": dd, "drops": drops, "names": all, "wins": wins}
	welcomed.emit(true)

## main calls this once the guest game exists
func apply_pending() -> void:
	if pending.is_empty() or game == null:
		return
	var p := pending
	game.my_index = my_idx
	game.clock = p.clock
	game.tod = p.tod
	game.day = p.day
	game.zombies.puppet = true
	for v in p.hk:
		game.world.horde.killed.get_or_add(Vector2i(v.x, v.y), {})[v.z] = true
	for k in p.bk:
		game.zombies.bkilled[k] = true
	for k in p.looted:
		game.world.looted[k] = true
	for k in p.doors:
		game.world.doors[k] = {"a": float(p.doors[k][0]), "hp": 100.0, "broken": bool(p.doors[k][1])}
	_drops_in(p.drops)
	for w in p.wins:
		game.world.broken_windows[Vector3i(int(w[0]), int(w[1]), int(w[2]))] = true
	for j in p.names:
		if int(j) != my_idx:
			game.add_remote(int(j), p.names[j][0], int(p.names[j][1]))
	names = p.names
	pending = {}
	game.say("Joined the game. Find the others.", 5.0)

@rpc("authority", "reliable")
func player_joined(i: int, nm: String, skin: int) -> void:
	if game and i != my_idx:
		game.add_remote(i, nm, skin)
		game.say("%s joined" % nm, 3.0)

@rpc("authority", "reliable")
func player_left(i: int) -> void:
	if game:
		game.remove_remote(i)

## ------------------------------------------------------------------ state
func _send_state() -> void:
	var p = game.player
	var flags := (1 if p.dead else 0) | (2 if p.flash_on else 0) | (4 if p.sneak else 0) | (8 if p.swing > 0.0 else 0)
	if is_host():
		rpc("pstate", my_idx, p.position, p.lz, p.aim, p.weapon, flags)
	else:
		rpc_id(1, "pstate", my_idx, p.position, p.lz, p.aim, p.weapon, flags)

@rpc("any_peer", "unreliable_ordered")
func pstate(i: int, pos: Vector2, lz: int, aim: float, weapon: String, flags: int) -> void:
	if game == null:
		return
	if is_host():
		var id := multiplayer.get_remote_sender_id()
		if idx_of.get(id, -1) != i:
			return
		for other in multiplayer.get_peers():
			if other != id:
				rpc_id(other, "pstate", i, pos, lz, aim, weapon, flags)
	if i != my_idx:
		game.remote_state(i, pos, lz, aim, weapon, flags)

@rpc("authority", "unreliable_ordered")
func zsnap(data: PackedByteArray) -> void:
	if game:
		game.zombies.apply_snapshot(data)

@rpc("authority", "unreliable")
func time_sync(clock: float, tod: float, day: int) -> void:
	if game:
		if abs(game.clock - clock) > 1.0:
			game.clock = clock
		game.tod = tod
		game.day = day

## ------------------------------------------------------------------ combat events
func send_hit(key: String, dmg: float, push: Vector2, knock: bool) -> void:
	rpc_id(1, "hit", key, dmg, push, knock)

@rpc("any_peer", "reliable")
func hit(key: String, dmg: float, push: Vector2, knock: bool) -> void:
	if not is_host() or game == null:
		return
	var by: int = idx_of.get(multiplayer.get_remote_sender_id(), -1)
	var id := int(key.substr(2))
	for z in game.zombies.zs:
		if z.id == id:
			game.zombies.damage(z, dmg, by, push, knock)
			return

func send_zdied(key: String, pos: Vector2, lz: int, kind: int, by: int) -> void:
	if is_host():
		rpc("zdied", key, pos, lz, kind, by)

@rpc("authority", "reliable")
func zdied(key: String, pos: Vector2, lz: int, kind: int, by: int) -> void:
	if game == null:
		return
	if key.begins_with("h:"):
		var p: PackedStringArray = key.split(":")
		game.world.horde.set_alive(Vector2i(int(p[1]), int(p[2])), int(p[3]), false, true)
	elif key.begins_with("b:"):
		game.zombies.bkilled[key] = true
	game.world.add_decal(pos, lz, 10 + kind, randf() * TAU, game.zombies.KINDS[kind][4], game.zombies.KINDS[kind][6].darkened(0.45))
	game._blood(pos, lz, Vector2.from_angle(randf() * TAU) * 100.0, 1)
	if lz == game.player.lz:
		game.sfx.play_at("zdie", pos, -4.0)
	if by == my_idx:
		game.kills += 1
		game.combo += 1
		game.combo_t = 2.6
		if game.combo >= 2:
			game.hud.pop("COMBO x%d" % game.combo)

func send_hurt(i: int, dmg: float, from: Vector2) -> void:
	for id in idx_of:
		if idx_of[id] == i:
			rpc_id(id, "hurt", dmg, from)

@rpc("authority", "reliable")
func hurt(dmg: float, from: Vector2) -> void:
	if game:
		game.apply_hurt(dmg, from)

func send_noise(pos: Vector2, r: float, lz: int) -> void:
	if not is_host():
		rpc_id(1, "noise", pos, r, lz)

@rpc("any_peer", "unreliable")
func noise(pos: Vector2, r: float, lz: int) -> void:
	if is_host() and game:
		game.zombies.noise(pos, r, lz)

func send_shot_fx(origin: Vector2, aim: float, weapon: String) -> void:
	if is_host():
		rpc("shot_fx", my_idx, origin, aim, weapon)
	else:
		rpc_id(1, "shot_fx", my_idx, origin, aim, weapon)

@rpc("any_peer", "unreliable")
func shot_fx(i: int, origin: Vector2, aim: float, weapon: String) -> void:
	if game == null:
		return
	if is_host() and multiplayer.get_remote_sender_id() != 0:
		for other in multiplayer.get_peers():
			if other != multiplayer.get_remote_sender_id():
				rpc_id(other, "shot_fx", i, origin, aim, weapon)
	if i != my_idx and Items.W.has(weapon):
		var w: Dictionary = Items.W[weapon]
		game.sfx.play_at(w.snd, origin, -2.0)
		var far: float = game.world.ray(origin, origin + Vector2.from_angle(aim) * 1800.0, game.player.lz, false)
		game.tracers.append([origin, origin + Vector2.from_angle(aim) * far, 0.07])

## ------------------------------------------------------------------ world state
func send_door(dk: String, a: float, broken: bool) -> void:
	if is_host():
		rpc("door", dk, a, broken)
	else:
		rpc_id(1, "door", dk, a, broken)

@rpc("any_peer", "reliable")
func door(dk: String, a: float, broken: bool) -> void:
	if game == null:
		return
	if is_host() and multiplayer.get_remote_sender_id() != 0:
		for other in multiplayer.get_peers():
			if other != multiplayer.get_remote_sender_id():
				rpc_id(other, "door", dk, a, broken)
	game.world.level_for_key(dk)
	game.world.set_door(dk, a, broken)

func send_window(x: int, y: int, lz: int) -> void:
	if is_host():
		rpc("window", x, y, lz)
	else:
		rpc_id(1, "window", x, y, lz)

@rpc("any_peer", "reliable")
func window(x: int, y: int, lz: int) -> void:
	if game == null:
		return
	if is_host() and multiplayer.get_remote_sender_id() != 0:
		for other in multiplayer.get_peers():
			if other != multiplayer.get_remote_sender_id():
				rpc_id(other, "window", x, y, lz)
	game.world.broken_windows[Vector3i(x, y, lz)] = true
	game.world.redraw_at(Vector2(x, y) * 32.0, lz)

func send_looted(key: String) -> void:
	if is_host():
		rpc("looted", key)
	else:
		rpc_id(1, "looted", key)

@rpc("any_peer", "reliable")
func looted(key: String) -> void:
	if game == null:
		return
	if is_host() and multiplayer.get_remote_sender_id() != 0:
		for other in multiplayer.get_peers():
			if other != multiplayer.get_remote_sender_id():
				rpc_id(other, "looted", key)
	game.world.looted[key] = true
	for v in game.world.views.values():
		v.objs_changed()

func _drops_out() -> Array:
	var out := []
	for d in game.drops:
		out.append([d.id, d.pos.x, d.pos.y, d.z, d.mag])
	return out

func _drops_in(a: Array) -> void:
	game.drops = []
	for d in a:
		game.drops.append({"id": d[0], "pos": Vector2(d[1], d[2]), "z": int(d[3]), "mag": int(d[4]), "rot": randf() * TAU})
	game.drops_node.queue_redraw()

func send_drops() -> void:
	if is_host():
		rpc("drops", _drops_out())
	else:
		rpc_id(1, "drops", _drops_out())

@rpc("any_peer", "reliable")
func drops(a: Array) -> void:
	if game == null:
		return
	if is_host() and multiplayer.get_remote_sender_id() != 0:
		for other in multiplayer.get_peers():
			if other != multiplayer.get_remote_sender_id():
				rpc_id(other, "drops", a)
	_drops_in(a)
