## Sound: 3D one shots from recorded samples, ambience beds that follow the
## place (street day/night, indoors, basements), tension layers.
extends Node3D

const DIR := "res://assets/sfx/"
var cat := {}
var cache := {}
var pool: Array[AudioStreamPlayer3D] = []
var pool2d: Array[AudioStreamPlayer] = []
var beds := {}            # name -> [player, target_db]
var rng := RandomNumberGenerator.new()
var t_drip := 3.0
var t_distant := 30.0
var t_breath := 5.0
var listener_pos := Vector3.ZERO

const BEDS := ["amb_birds", "amb_crickets", "amb_rain", "amb_eerie", "amb_dark", "amb_drips", "amb_crows", "heart_slow", "heart_fast"]

func _ready() -> void:
	_buses()
	var f := FileAccess.open(DIR + "catalog.json", FileAccess.READ)
	if f:
		cat = JSON.parse_string(f.get_as_text())
	for i in 40:
		var p := AudioStreamPlayer3D.new()
		p.bus = "SFX"
		p.unit_size = 6.0
		p.max_distance = 180.0
		p.attenuation_model = AudioStreamPlayer3D.ATTENUATION_INVERSE_DISTANCE
		p.attenuation_filter_cutoff_hz = 3500.0
		p.attenuation_filter_db = -18.0
		add_child(p)
		pool.append(p)
	for i in 10:
		var p := AudioStreamPlayer.new()
		p.bus = "SFX"
		add_child(p)
		pool2d.append(p)
	for b in BEDS:
		var p := AudioStreamPlayer.new()
		p.bus = "Ambience"
		p.volume_db = -80.0
		add_child(p)
		beds[b] = [p, -80.0, 0]
	apply_volumes()

func _buses() -> void:
	if AudioServer.get_bus_index("SFX") != -1:
		return
	for n in ["SFX", "Ambience", "Music"]:
		AudioServer.add_bus()
		var i := AudioServer.bus_count - 1
		AudioServer.set_bus_name(i, n)
		AudioServer.set_bus_send(i, "Master")
	var rv := AudioEffectReverb.new()
	rv.room_size = 0.6
	rv.damping = 0.5
	rv.wet = 0.0
	rv.dry = 1.0
	AudioServer.add_bus_effect(AudioServer.get_bus_index("SFX"), rv)

func apply_volumes() -> void:
	AudioServer.set_bus_volume_db(0, linear_to_db(max(0.0001, float(Lib.opt.vol_master))))
	AudioServer.set_bus_volume_db(AudioServer.get_bus_index("SFX"), linear_to_db(max(0.0001, float(Lib.opt.vol_sfx))))
	AudioServer.set_bus_volume_db(AudioServer.get_bus_index("Ambience"), linear_to_db(max(0.0001, float(Lib.opt.vol_music))))
	AudioServer.set_bus_volume_db(AudioServer.get_bus_index("Music"), linear_to_db(max(0.0001, float(Lib.opt.vol_music))))

func stream(c: String, idx: int = -1) -> AudioStream:
	var n: int = int(cat.get(c, 0))
	if n == 0:
		return null
	var i := idx if idx >= 0 else rng.randi() % n
	var path := DIR + "%s_%d.ogg" % [c, i]
	if not cache.has(path):
		cache[path] = load(path)
	return cache[path]

func play3d(c: String, pos: Vector3, db: float = 0.0, pitch: float = 1.0, var_p: float = 0.08, dist: float = 180.0) -> void:
	var s := stream(c)
	if s == null or pos.distance_to(listener_pos) > dist:
		return
	var best: AudioStreamPlayer3D = null
	for p in pool:
		if not p.playing:
			best = p
			break
	if best == null:
		# steal the farthest one
		var far := -1.0
		for p in pool:
			var d := p.global_position.distance_to(listener_pos)
			if d > far:
				far = d
				best = p
	best.stream = s
	best.global_position = pos
	best.volume_db = db
	best.max_distance = dist
	best.pitch_scale = pitch * rng.randf_range(1.0 - var_p, 1.0 + var_p)
	best.play()

func play2d(c: String, db: float = 0.0, pitch: float = 1.0, var_p: float = 0.06) -> void:
	var s := stream(c)
	if s == null:
		return
	for p in pool2d:
		if not p.playing:
			p.stream = s
			p.volume_db = db
			p.pitch_scale = pitch * rng.randf_range(1.0 - var_p, 1.0 + var_p)
			p.play()
			return

func _bed(name: String, db: float) -> void:
	var b: Array = beds[name]
	b[1] = db
	var p: AudioStreamPlayer = b[0]
	if db > -60.0 and not p.playing:
		var s := stream(name)
		if s:
			if s is AudioStreamOggVorbis:
				s.loop = true
			p.stream = s
			p.play()

## place: 0 street, 1 indoors, 2 basement. night 0..1, tension 0..1, rain 0..1
func ambience(dt: float, place: int, night: float, tension: float, rain: float, hp: float, ears: Vector3) -> void:
	listener_pos = ears
	var out := place == 0
	_bed("amb_birds", lerp(-8.0, -80.0, night) if out else (-28.0 if place == 1 else -80.0))
	_bed("amb_crickets", lerp(-80.0, -6.0, night) if out else (-26.0 if place == 1 and night > 0.5 else -80.0))
	_bed("amb_rain", lerp(-80.0, -4.0, rain) if out else lerp(-80.0, -20.0, rain))
	_bed("amb_crows", -20.0 if out and night > 0.2 and night < 0.8 else -80.0)
	_bed("amb_eerie", (-10.0 if place == 1 else -80.0) if place != 2 else -14.0)
	_bed("amb_dark", -6.0 if place == 2 else (lerp(-80.0, -16.0, night) if out else -80.0))
	_bed("amb_drips", -12.0 if place == 2 else -80.0)
	_bed("heart_slow", -6.0 if tension > 0.35 and tension <= 0.75 else -80.0)
	_bed("heart_fast", -3.0 if tension > 0.75 or hp < 25.0 else -80.0)
	for k in beds:
		var b: Array = beds[k]
		var p: AudioStreamPlayer = b[0]
		p.volume_db = move_toward(p.volume_db, b[1], dt * 18.0)
		if p.volume_db <= -79.0 and p.playing and b[1] <= -79.0:
			p.stop()
	# indoor reverb
	var rv: AudioEffectReverb = AudioServer.get_bus_effect(AudioServer.get_bus_index("SFX"), 0)
	rv.wet = move_toward(rv.wet, [0.0, 0.18, 0.42][place], dt)
	rv.room_size = [0.4, 0.55, 0.85][place]
	# random scares
	if place == 2:
		t_drip -= dt
		if t_drip <= 0.0:
			t_drip = rng.randf_range(2.0, 7.0)
			play3d("drip", ears + Vector3(rng.randf_range(-6, 6), rng.randf_range(0, 2), rng.randf_range(-6, 6)), -6.0)
	t_distant -= dt * (0.4 + night + (1.0 if place == 2 else 0.0))
	if t_distant <= 0.0:
		t_distant = rng.randf_range(35.0, 110.0)
		var a := rng.randf() * TAU
		play3d("distant", ears + Vector3(cos(a), 0.3, sin(a)) * rng.randf_range(35.0, 70.0), -2.0, rng.randf_range(0.7, 0.95), 0.05, 200.0)
	if hp < 35.0:
		t_breath -= dt
		if t_breath <= 0.0:
			t_breath = rng.randf_range(3.0, 6.0)
			play2d("breath", -10.0)
