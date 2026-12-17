## Blood splat textures (drawn once at start) and decal kinds.
## kinds 0..5 splats, 10..17 zombie bodies (by zombie kind), 20 survivor body
class_name Blood
extends RefCounted

static var cache := {}

static func tex(kind: int) -> Texture2D:
	if cache.has(kind):
		return cache[kind]
	var t: Texture2D
	if kind >= 20:
		t = Lib.sprite("chars/survivor1_stand")
	elif kind >= 10:
		t = Lib.sprite("chars/zombie1_hold")
	else:
		t = _splat(kind)
	cache[kind] = t
	return t

static func _splat(seed_i: int) -> Texture2D:
	var rng := RandomNumberGenerator.new()
	rng.seed = 9137 + seed_i * 31
	var s := 128 if seed_i < 4 else 64
	var img := Image.create(s, s, false, Image.FORMAT_RGBA8)
	img.fill(Color(0, 0, 0, 0))
	var blobs := []
	var n := 6 + rng.randi() % 6
	for i in n:
		var a := rng.randf() * TAU
		var d := rng.randf() * s * 0.22
		blobs.append([Vector2(s * 0.5, s * 0.5) + Vector2(cos(a), sin(a)) * d, rng.randf_range(s * 0.08, s * 0.2)])
	# spatter
	for i in 14:
		var a := rng.randf() * TAU
		var d := rng.randf_range(s * 0.25, s * 0.47)
		blobs.append([Vector2(s * 0.5, s * 0.5) + Vector2(cos(a), sin(a)) * d, rng.randf_range(1.5, s * 0.04)])
	for y in s:
		for x in s:
			var v := 0.0
			for b in blobs:
				var dd: float = Vector2(x, y).distance_to(b[0])
				v = max(v, 1.0 - dd / b[1])
			if v > 0.0:
				var a := clampf(v * 3.0, 0.0, 1.0)
				var dark := 0.35 + 0.25 * v
				img.set_pixel(x, y, Color(dark, 0.02, 0.02, a * 0.92))
	return ImageTexture.create_from_image(img)
