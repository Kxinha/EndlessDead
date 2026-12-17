## LAN co-op, up to 10 players. Host is authoritative for active zombies;
## the horde itself never travels on the wire (same seed + clock everywhere).
extends Node

const PORT := 47900
const DISC_PORT := 47901
const MAX_PLAYERS := 10
const VERSION := 1

var game
var peer: ENetMultiplayerPeer
var my_idx := 0
var idx_of := {}          # peer id -> player idx (host side)
var names := {}           # idx -> [name, look]
var disc_out: PacketPeerUDP
var disc_in: PacketPeerUDP
var disc_t := 0.0
var found := {}           # addr -> [name, players, time]
var state_t := 0.0
var snap_t := 0.0
var time_t := 0.0
signal joined(seed_i: int)
signal failed(msg: String)

func is_host() -> bool:
	return multiplayer.has_multiplayer_peer() and multiplayer.is_server()

func online() -> bool:
	return peer != null and peer.get_connection_status() == MultiplayerPeer.CONNECTION_CONNECTED

func host() -> bool:
	peer = ENetMultiplayerPeer.new()
	var err := peer.create_server(PORT, MAX_PLAYERS - 1)
	if err != OK:
		failed.emit("Could not open UDP port %d (error %d)" % [PORT, err])
		peer = null
		return false
	multiplayer.multiplayer_peer = peer
	multiplayer.peer_connected.connect(_on_peer)
	multiplayer.peer_disconnected.connect(_on_gone)
	my_idx = 0
	names[0] = [str(Lib.opt.name), _look()]
	disc_out = PacketPeerUDP.new()
	disc_out.set_broadcast_enabled(true)
	return true

func join(addr: String) -> void:
	peer = ENetMultiplayerPeer.new()
	var err := peer.create_client(addr, PORT)
	if err != OK:
		failed.emit("Could not start the connection (%d)" % err)
		return
	multiplayer.multiplayer_peer = peer
	multiplayer.connected_to_server.connect(func(): rpc_id(1, "hello", str(Lib.opt.name), _look(), VERSION))
	multiplayer.connection_failed.connect(func(): failed.emit("Could not reach %s" % addr))
	multiplayer.server_disconnected.connect(func(): failed.emit("The host closed the game"))

func leave() -> void:
	if peer:
		peer.close()
	multiplayer.multiplayer_peer = null
	peer = null
	if disc_out:
		disc_out.close()
		disc_out = null

func _look() -> Array:
	return [int(Lib.opt.body), int(Lib.opt.face), int(Lib.opt.top), int(Lib.opt.legs)]

# ---------------------------------------------------------------- discovery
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
			if d is Dictionary and d.get("g") == "endless-dead":
				found[ip] = [str(d.get("n", "?")), int(d.get("p", 1)), Time.get_ticks_msec()]
		for k in found.keys():
			if Time.get_ticks_msec() - found[k][2] > 4000:
				found.erase(k)
	if disc_out and is_host():
		disc_t -= dt
		if disc_t <= 0.0:
			disc_t = 1.0
			var msg := JSON.stringify({"g": "endless-dead", "n": "%s's game" % Lib.opt.name, "p": names.size(), "v": VERSION})
			disc_out.set_dest_address("255.255.255.255", DISC_PORT)
			disc_out.put_packet(msg.to_utf8_buffer())
	if game == null or not is_instance_valid(game) or game.attract or peer == null:
		return
	if not online() and not is_host():
		return
	state_t -= dt
	if state_t <= 0.0:
		state_t = 0.05
		_send_state()
	if is_host():
		snap_t -= dt
		if snap_t <= 0.0:
			snap_t = 0.08
			if multiplayer.get_peers().size() > 0:
				rpc("zsnap", game.zombies.snapshot())
		time_t -= dt
		if time_t <= 0.0:
			time_t = 5.0
			rpc("time_sync", game.zombies.clock, game.tod, game.day)

# ---------------------------------------------------------------- host side
func _on_peer(_id: int) -> void:
	pass

func _on_gone(id: int) -> void:
	if idx_of.has(id):
		var i: int = idx_of[id]
		idx_of.erase(id)
		names.erase(i)
		rpc("player_left", i)
		game.remove_remote(i)

@rpc("any_peer", "reliable")
func hello(nm: String, look: Array, ver: int) -> void:
	if not is_host():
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
	names[i] = [nm, look]
	var z = game.zombies
	var killed := []
	for k in z.killed:
		for j in z.killed[k]:
			killed.append(Vector3i(k.x, k.y, j))
	rpc_id(id, "welcome", i, game.seed_i, z.clock, game.tod, game.day, killed, z.bkilled.keys(), game.loot.taken.keys(), names)
	rpc("player_joined", i, nm, look)
	for ck in game.cars:
		var c = game.cars[ck]
		rpc_id(id, "car_park", ck, c.model, c.global_position, c.rotation.y, c.driver, c.hp)
	game.hud.say("%s joined" % nm, 3.0)

@rpc("any_peer", "unreliable_ordered")
func pstate(i: int, pos: Vector3, yaw: float, pitch: float, flags: int, wid: String) -> void:
	if game == null or not is_instance_valid(game):
		return
	var id := multiplayer.get_remote_sender_id()
	if OS.get_environment("ED_NETDBG") == "1" and Engine.get_process_frames() % 60 == 0: print("pstate from ", id, " i ", i, " idx_of ", idx_of, " host ", is_host())
	if is_host():
		if idx_of.get(id, -1) != i:
			return
		for other in multiplayer.get_peers():
			if other != id:
				rpc_id(other, "pstate", i, pos, yaw, pitch, flags, wid)
	if i == my_idx:
		return
	game.remote_state(i, pos, yaw, pitch, flags, wid)

@rpc("any_peer", "reliable")
func shot(origin: Vector3, dir: Vector3, wid: String, s: int) -> void:
	if game == null or not is_instance_valid(game):
		return
	if not is_host():
		return
	var i: int = idx_of.get(multiplayer.get_remote_sender_id(), -1)
	if i < 0:
		return
	game.fire_hits(i, origin, dir, wid, s)
	rpc("shot_fx", i, origin, wid)
	game.remote_shot_fx(i, origin, wid)

@rpc("any_peer", "reliable")
func melee(origin: Vector3, dir: Vector3, wid: String) -> void:
	if game == null or not is_instance_valid(game):
		return
	if not is_host():
		return
	var i: int = idx_of.get(multiplayer.get_remote_sender_id(), -1)
	if i >= 0:
		game.melee_hits(i, origin, dir, wid)

@rpc("any_peer", "reliable")
func take(key: String) -> void:
	if game == null or not is_instance_valid(game):
		return
	if is_host():
		if game.loot.taken.has(key):
			return
		game.loot.taken[key] = true
		rpc("taken", key)
		game.loot.forget(key)

# ---------------------------------------------------------------- client side
@rpc("authority", "reliable")
func welcome(i: int, seed_i: int, clock: float, tod: float, day: int, killed: Array, bkilled: Array, taken_l: Array, all: Dictionary) -> void:
	my_idx = i
	names = all
	pending = [i, seed_i, clock, tod, day, killed, bkilled, taken_l, all]
	joined.emit(seed_i)

var pending := []
var pending_cars := []   # car states that arrived before the guest game existed

## called by main once the client game exists with the host's seed
func apply_pending() -> void:
	if pending.is_empty() or game == null:
		return
	var i: int = pending[0]
	var clock: float = pending[2]
	var tod: float = pending[3]
	var day: int = pending[4]
	var killed: Array = pending[5]
	var bkilled: Array = pending[6]
	var taken_l: Array = pending[7]
	var all: Dictionary = pending[8]
	pending = []
	game.my_index = i
	game.zombies.clock = clock
	game.tod = tod
	game.day = day
	for v in killed:
		game.zombies.killed.get_or_add(Vector2i(v.x, v.y), {})[v.z] = true
	for k in bkilled:
		game.zombies.bkilled[k] = true
	for k in taken_l:
		game.loot.taken[k] = true
	for c in pending_cars:
		game.remote_car(c[0], c[1], c[2], c[3], c[4], c[5])
	pending_cars = []
	for j in all:
		if j != i:
			game.add_remote(j, all[j][0], all[j][1])

@rpc("authority", "reliable")
func player_joined(i: int, nm: String, look: Array) -> void:
	if game == null or not is_instance_valid(game):
		return
	if i == my_idx or is_host():
		if is_host():
			game.add_remote(i, nm, look)
		return
	names[i] = [nm, look]
	game.add_remote(i, nm, look)
	game.hud.say("%s joined" % nm, 3.0)

@rpc("authority", "reliable")
func player_left(i: int) -> void:
	if game == null or not is_instance_valid(game):
		return
	names.erase(i)
	game.remove_remote(i)

@rpc("authority", "unreliable_ordered")
func zsnap(data: PackedByteArray) -> void:
	if game == null or not is_instance_valid(game):
		return
	game.zombies.apply_snapshot(data)

@rpc("authority", "reliable")
func hkill(kx: int, kz: int, i: int) -> void:
	if game == null or not is_instance_valid(game):
		return
	game.zombies.horde_gone(Vector2i(kx, kz), i)

@rpc("authority", "reliable")
func bkill(key: String) -> void:
	if game == null or not is_instance_valid(game):
		return
	game.zombies.bkilled[key] = true

@rpc("authority", "reliable")
func hurt(dmg: float, from: Vector3) -> void:
	if game == null or not is_instance_valid(game):
		return
	game.apply_hurt(dmg, from)

@rpc("authority", "unreliable")
func zsound(kind: String, pos: Vector3) -> void:
	if game == null or not is_instance_valid(game):
		return
	game._on_zsound(kind, pos)

@rpc("authority", "reliable")
func shot_fx(i: int, origin: Vector3, wid: String) -> void:
	if game == null or not is_instance_valid(game):
		return
	if i != my_idx:
		game.remote_shot_fx(i, origin, wid)

@rpc("authority", "reliable")
func taken(key: String) -> void:
	if game == null or not is_instance_valid(game):
		return
	game.loot.taken[key] = true
	game.loot.forget(key)

@rpc("authority", "unreliable")
func time_sync(clock: float, tod: float, day: int) -> void:
	if game == null or not is_instance_valid(game):
		return
	# soft correction keeps the horde shader in step with the host
	var z = game.zombies
	if abs(z.clock - clock) > 0.5:
		z.clock = clock
	else:
		z.clock = lerp(z.clock, clock, 0.3)
	game.tod = tod
	game.day = day

@rpc("any_peer", "unreliable_ordered")
func car_drive(k: String, m: int, pos: Vector3, yaw: float, drv: int, hp: float) -> void:
	_car_in(k, m, pos, yaw, drv, hp, false)

@rpc("any_peer", "reliable")
func car_park(k: String, m: int, pos: Vector3, yaw: float, drv: int, hp: float) -> void:
	_car_in(k, m, pos, yaw, drv, hp, true)

func _car_in(k: String, m: int, pos: Vector3, yaw: float, drv: int, hp: float, reliable: bool) -> void:
	if m < 0 or m > 7:
		return
	if game == null or not is_instance_valid(game) or game.attract or not pending.is_empty():
		if reliable and not is_host():
			pending_cars.append([k, m, pos, yaw, drv, hp])
		return
	var id := multiplayer.get_remote_sender_id()
	if is_host() and id != 1:
		if drv >= 0 and idx_of.get(id, -1) != drv:
			return
		for other in multiplayer.get_peers():
			if other != id:
				rpc_id(other, "car_park" if reliable else "car_drive", k, m, pos, yaw, drv, hp)
	game.remote_car(k, m, pos, yaw, drv, hp)

# ---------------------------------------------------------------- senders used by game
func send_car(k: String, m: int, pos: Vector3, yaw: float, drv: int, hp: float, reliable: bool) -> void:
	var fn := "car_park" if reliable else "car_drive"
	if is_host():
		rpc(fn, k, m, pos, yaw, drv, hp)
	else:
		rpc_id(1, fn, k, m, pos, yaw, drv, hp)

func _send_state() -> void:
	if OS.get_environment("ED_NETDBG") == "1" and Engine.get_process_frames() % 120 == 0: print("send state idx ", my_idx, " host ", is_host(), " peers ", multiplayer.get_peers())
	var p = game.player
	var flags := (1 if p.crouch else 0) | (2 if p.flash.visible else 0) | (4 if game.dead else 0) | (8 if p.velocity.length() > 5.0 else 0) | (16 if p.velocity.length() > 0.5 else 0) | (32 if game.driving else 0)
	var w: String = game.weapons.wid()
	if is_host():
		rpc("pstate", my_idx, p.global_position, p.yaw, p.pitch, flags, w)
	else:
		rpc_id(1, "pstate", my_idx, p.global_position, p.yaw, p.pitch, flags, w)

func send_shot(origin: Vector3, dir: Vector3, wid: String, s: int) -> void:
	rpc_id(1, "shot", origin, dir, wid, s)

func send_melee(origin: Vector3, dir: Vector3, wid: String) -> void:
	rpc_id(1, "melee", origin, dir, wid)

func send_take(key: String) -> void:
	if is_host():
		rpc("taken", key)
	else:
		rpc_id(1, "take", key)

func send_hurt(i: int, dmg: float, from: Vector3) -> void:
	for id in idx_of:
		if idx_of[id] == i:
			rpc_id(id, "hurt", dmg, from)

func send_hkill(k: Vector2i, i: int) -> void:
	rpc("hkill", k.x, k.y, i)

func send_bkill(key: String) -> void:
	rpc("bkill", key)

func send_zsound(kind: String, pos: Vector3) -> void:
	rpc("zsound", kind, pos)
