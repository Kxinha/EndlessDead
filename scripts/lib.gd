## Shared settings (user://settings.cfg) and texture cache. Static, used everywhere.
class_name Lib
extends RefCounted

const TEX := "res://assets/tex/"
const CFG_PATH := "user://settings2d.cfg"
# floor material -> [ambientCG texture, metres per texture tile, tint]
const FLOORS := {
	1: ["Grass004", 3.0, Color(0.75, 0.82, 0.68)], 2: ["Asphalt031", 4.0, Color(0.62, 0.62, 0.64)],
	3: ["PavingStones130", 2.0, Color(0.8, 0.78, 0.76)], 4: ["WoodFloor043", 2.0, Color(0.95, 0.9, 0.85)],
	5: ["Tiles074", 1.5, Color(0.92, 0.92, 0.95)], 6: ["Carpet016", 2.0, Color(0.85, 0.72, 0.7)],
	7: ["Concrete034", 3.0, Color(0.8, 0.8, 0.8)], 8: ["Concrete031", 3.0, Color(0.6, 0.6, 0.62)],
	9: ["Ground054", 3.0, Color(0.85, 0.8, 0.72)], 10: ["Gravel022", 2.0, Color(0.8, 0.8, 0.8)],
	11: ["Ground037", 3.0, Color(0.75, 0.8, 0.7)], 12: ["Planks021", 2.0, Color(0.9, 0.85, 0.8)],
	13: ["Metal032", 2.0, Color(0.7, 0.7, 0.72)], 14: ["ScatteredLeaves009", 2.0, Color(0.8, 0.85, 0.7)],
	15: ["Planks021", 1.0, Color(0.7, 0.6, 0.5)],
}
const ROOF := ["RoofingTiles013A", 2.5]
const ROOF_FLAT := ["Concrete034", 3.0]
const ROOF_METAL := ["CorrugatedSteel007A", 2.0]

static var tex := {}
static var cfg := ConfigFile.new()
static var ready := false

static var opt := {
	"vol_master": 0.9,
	"vol_sfx": 1.0,
	"vol_amb": 0.75,
	"mute": false,
	"fullscreen": 1,
	"vsync": 1,
	"maxfps": 0,
	"scale": 1.0,          # 3D-less render scale is not needed in 2D, this is UI scale
	"shadows": 1,          # vision shadows (walls block sight)
	"zoom": 1.35,
	"density": 1.0,        # horde multiplier
	"hview": 6,            # chunks of horde kept around you (Ultra = 1M)
	"difficulty": 1,       # 0 easy, 1 normal, 2 hotline (one bite kills)
	"shake": 1,
	"blood": 1,
	"name": "Survivor",
	"skin": 6,
	"preset": -1,
}

static func init() -> void:
	if ready:
		return
	ready = true
	load_cfg()

static func load_cfg() -> void:
	if cfg.load(CFG_PATH) == OK:
		for k in opt:
			opt[k] = cfg.get_value("opt", k, opt[k])

static func save_cfg() -> void:
	for k in opt:
		cfg.set_value("opt", k, opt[k])
	cfg.save(CFG_PATH)

static func t(name: String) -> Texture2D:
	if not tex.has(name):
		tex[name] = load(TEX + name + "_c.jpg")
	return tex[name]

static func sprite(path: String) -> Texture2D:
	if not tex.has(path):
		tex[path] = load("res://assets/tds/" + path + ".png")
	return tex[path]

## audio buses (Master, SFX, Ambience) with the saved volumes
static func apply_audio() -> void:
	for n in ["SFX", "Ambience"]:
		if AudioServer.get_bus_index(n) == -1:
			AudioServer.add_bus()
			var i := AudioServer.bus_count - 1
			AudioServer.set_bus_name(i, n)
			AudioServer.set_bus_send(i, "Master")
	var sfx := AudioServer.get_bus_index("SFX")
	if AudioServer.get_bus_effect_count(sfx) == 0:
		var rv := AudioEffectReverb.new()
		rv.room_size = 0.5
		rv.wet = 0.0
		rv.dry = 1.0
		AudioServer.add_bus_effect(sfx, rv)
	AudioServer.set_bus_volume_db(0, linear_to_db(max(0.0001, float(opt.vol_master))))
	AudioServer.set_bus_mute(0, bool(opt.mute))
	AudioServer.set_bus_volume_db(sfx, linear_to_db(max(0.0001, float(opt.vol_sfx))))
	AudioServer.set_bus_volume_db(AudioServer.get_bus_index("Ambience"), linear_to_db(max(0.0001, float(opt.vol_amb))))

static func apply_display(win: Window) -> void:
	if DisplayServer.get_name() == "headless":
		return
	if OS.get_environment("ED_WINDOWED") == "1":
		DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED)
	else:
		DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_FULLSCREEN if int(opt.fullscreen) == 1 else DisplayServer.WINDOW_MODE_WINDOWED)
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_ENABLED if int(opt.vsync) == 1 else DisplayServer.VSYNC_DISABLED)
	Engine.max_fps = int(opt.maxfps)
