## Lib: shared materials and settings (static, works in tools and threads).
class_name Lib
extends RefCounted

const TEX := "res://assets/tex/"
# name -> [texture, metres per tile u, metres per tile v, roughness]
const MATS := {
	"road": ["Road007", 10.0, 10.0, 0.9],
	"asphalt": ["Asphalt031", 6.0, 6.0, 0.9],
	"walk": ["PavingStones130", 3.0, 3.0, 0.9],
	"concrete": ["Concrete034", 4.0, 4.0, 0.9],
	"basement": ["Concrete031", 4.0, 4.0, 0.95],
	"grass": ["Grass004", 4.0, 4.0, 1.0],
	"forest": ["Ground037", 5.0, 5.0, 1.0],
	"dirt": ["Ground054", 5.0, 5.0, 1.0],
	"gravel": ["Gravel022", 3.0, 3.0, 1.0],
	"snow": ["Snow015", 5.0, 5.0, 0.8],
	"leaves": ["ScatteredLeaves009", 4.0, 4.0, 1.0],
	"facade0": ["Facade018A", 16.0, 16.0, 0.6],
	"facade1": ["Facade020A", 16.0, 16.0, 0.6],
	"facade2": ["Facade024A", 16.0, 16.0, 0.5],
	"facade3": ["Facade006", 14.0, 16.0, 0.3],
	"facade4": ["Facade013", 16.0, 16.0, 0.7],
	"brick": ["Bricks059", 2.5, 2.5, 0.9],
	"stone": ["Bricks075A", 3.0, 3.0, 0.9],
	"siding0": ["WoodSiding008", 3.0, 3.0, 0.9],
	"siding1": ["WoodSiding005", 3.0, 3.0, 0.9],
	"roof": ["RoofingTiles013A", 3.0, 3.0, 0.9],
	"plaster": ["Plaster001", 3.0, 3.0, 0.95],
	"paint": ["PaintedPlaster017", 3.0, 3.0, 0.9],
	"wallpaper0": ["Wallpaper001A", 2.0, 2.0, 0.9],
	"wallpaper1": ["Wallpaper002A", 2.0, 2.0, 0.9],
	"woodfloor": ["WoodFloor043", 3.0, 3.0, 0.7],
	"planks": ["Planks021", 3.0, 3.0, 0.8],
	"tiles": ["Tiles074", 2.0, 2.0, 0.4],
	"carpet": ["Carpet016", 3.0, 3.0, 1.0],
	"metal": ["Metal032", 2.0, 2.0, 0.5],
	"corrugated": ["CorrugatedSteel007A", 3.0, 3.0, 0.6],
	"rust": ["Rust009", 2.0, 2.0, 0.8],
	"bark": ["Bark012", 1.5, 3.0, 1.0],
}

const TINT := {"grass": Color(0.62, 0.66, 0.55), "walk": Color(0.62, 0.6, 0.58), "forest": Color(0.75, 0.75, 0.7),
	"concrete": Color(0.7, 0.7, 0.7), "plaster": Color(0.8, 0.79, 0.76), "wallpaper0": Color(0.78, 0.74, 0.66), "wallpaper1": Color(0.7, 0.72, 0.75)}

static var mats := {}           # name -> Material
static var scale := {}          # name -> Vector2 (1/metres)
static var cfg := ConfigFile.new()
const CFG_PATH := "user://settings.cfg"

# options with defaults
static var opt := {
	"view": 5,            # chunk radius with buildings
	"hview": 10,          # chunk radius with horde (zombie count)
	"preset": 2,
	"vsync": 1,
	"maxfps": 0,
	"ssao": 0,
	"density": 1.0,       # horde multiplier
	"shadows": 1,
	"normalmaps": 1,
	"render_scale": 1.0,
	"fov": 80.0,
	"sens": 0.25,
	"vol_master": 0.9,
	"vol_music": 0.6,
	"vol_sfx": 1.0,
	"fullscreen": 1,
	"name": "Survivor",
	"skin": 0,
	"top": 0,
	"legs": 0,
	"body": 0,
	"face": 0,
}

static var ready := false

static func init() -> void:
	if ready:
		return
	ready = true
	load_cfg()
	for k in MATS:
		_make(k)
	# window glass: no texture needed, a dark see-through pane (near) and an opaque one (far boxes)
	var gl := StandardMaterial3D.new()
	gl.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	gl.albedo_color = Color(0.32, 0.38, 0.4, 0.38)
	gl.roughness = 0.08
	gl.metallic = 0.4
	gl.cull_mode = BaseMaterial3D.CULL_DISABLED
	mats["glass"] = gl
	scale["glass"] = Vector2.ONE
	var wf := StandardMaterial3D.new()
	wf.albedo_color = Color(0.07, 0.08, 0.09)
	wf.roughness = 0.12
	wf.metallic = 0.5
	mats["winfar"] = wf
	scale["winfar"] = Vector2.ONE

static func load_cfg() -> void:
	if cfg.load(CFG_PATH) == OK:
		for k in opt:
			opt[k] = cfg.get_value("opt", k, opt[k])

static func save_cfg() -> void:
	for k in opt:
		cfg.set_value("opt", k, opt[k])
	cfg.save(CFG_PATH)

static func _make(k: String) -> void:
	var d: Array = MATS[k]
	var m := StandardMaterial3D.new()
	m.albedo_texture = load(TEX + d[0] + "_c.jpg")
	if int(opt.normalmaps) == 1 and ResourceLoader.exists(TEX + d[0] + "_n.jpg"):
		m.normal_enabled = true
		m.normal_texture = load(TEX + d[0] + "_n.jpg")
		m.normal_scale = 0.8
	m.roughness = d[3]
	if TINT.has(k):
		m.albedo_color = TINT[k]
	m.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS_ANISOTROPIC
	mats[k] = m
	scale[k] = Vector2(1.0 / d[1], 1.0 / d[2])

static func mat(k: String) -> Material:
	return mats[k]
