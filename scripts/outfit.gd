## Builds a survivor skin texture from parts of the Kenney skins (same UV layout).
extends RefCounted

const SKINS := ["human-masculine", "human-feminine", "survivorMaleB", "survivorFemaleA", "adventurer",
	"criminal-masculine", "skater-masculine", "skater-feminine", "cyborg-feminine"]
const BODIES := ["character-medium", "character-feminine", "character-large", "character-small"]
const BODY_NAMES := ["Medium", "Slim", "Large", "Small"]
const SKIN_NAMES := ["Joe", "Ann", "Mike", "Rosa", "Explorer", "Tony", "Skater", "Skater girl", "Cyborg"]
# uv regions (fractions): head, torso+arms, legs, feet
const R_HEAD := Rect2(0.0, 0.0, 0.6, 0.43)
const R_TOP := Rect2(0.0, 0.43, 0.6, 0.57)
const R_LEGS := Rect2(0.6, 0.5, 0.4, 0.5)
const R_FEET := Rect2(0.6, 0.0, 0.4, 0.5)
const S := 512

static var cache := {}

static func _img(i: int) -> Image:
	var k := "img%d" % i
	if not cache.has(k):
		var t: Texture2D = load("res://assets/skins/%s.png" % SKINS[i % SKINS.size()])
		var im := t.get_image()
		if im.is_compressed():
			im.decompress()
		im.convert(Image.FORMAT_RGBA8)
		im.resize(S, S, Image.INTERPOLATE_BILINEAR)
		cache[k] = im
	return cache[k]

static func _blit(dst: Image, src: Image, r: Rect2) -> void:
	var ri := Rect2i(int(r.position.x * S), int(r.position.y * S), int(r.size.x * S), int(r.size.y * S))
	dst.blit_rect(src, ri, ri.position)

static func texture(face: int, top: int, legs: int) -> Texture2D:
	var key := "t%d_%d_%d" % [face, top, legs]
	if cache.has(key):
		return cache[key]
	var im := _img(top).duplicate()
	_blit(im, _img(face), R_HEAD)
	_blit(im, _img(legs), R_LEGS)
	_blit(im, _img(legs), R_FEET)
	im.generate_mipmaps()
	var tex := ImageTexture.create_from_image(im)
	cache[key] = tex
	return tex

static func material(face: int, top: int, legs: int) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.albedo_texture = texture(face, top, legs)
	m.roughness = 0.9
	return m
