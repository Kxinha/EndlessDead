## Weapons and items. Hotline style: every weapon kills a common zombie in one hit,
## guns are loud (the horde hears), melee is quiet, anything can be thrown.
class_name Items
extends RefCounted

# pose: Kenney character pose; spr: floor/held sprite; dmg vs zombie hp (walker 1)
const W := {
	"fists": {"name": "Fists", "melee": true, "dmg": 0.0, "rate": 0.32, "range": 58.0, "arc": 1.0, "noise": 60.0, "pose": "stand", "spr": "", "knock": true},
	"knife": {"name": "Knife", "melee": true, "dmg": 1.0, "rate": 0.26, "range": 62.0, "arc": 0.9, "noise": 50.0, "pose": "hold", "spr": "obj/knife", "len": 26.0},
	"bat": {"name": "Baseball Bat", "melee": true, "dmg": 1.5, "rate": 0.42, "range": 86.0, "arc": 1.3, "noise": 90.0, "pose": "hold", "spr": "obj/plank", "len": 52.0, "knock": true, "tint": Color(0.85, 0.7, 0.5)},
	"pipe": {"name": "Lead Pipe", "melee": true, "dmg": 1.5, "rate": 0.45, "range": 80.0, "arc": 1.2, "noise": 90.0, "pose": "hold", "spr": "obj/plank", "len": 50.0, "knock": true, "tint": Color(0.55, 0.58, 0.62)},
	"machete": {"name": "Machete", "melee": true, "dmg": 2.0, "rate": 0.36, "range": 78.0, "arc": 1.2, "noise": 60.0, "pose": "hold", "spr": "obj/knife", "len": 44.0, "scale": 1.7},
	"axe": {"name": "Fire Axe", "melee": true, "dmg": 3.0, "rate": 0.6, "range": 88.0, "arc": 1.2, "noise": 100.0, "pose": "hold", "spr": "obj/plank", "len": 56.0, "knock": true, "tint": Color(0.85, 0.25, 0.2)},
	"pistol": {"name": "Pistol", "melee": false, "dmg": 1.5, "rate": 0.17, "mag": 12, "ammo": "9mm", "spread": 0.03, "noise": 900.0, "pose": "gun", "spr": "obj/weapon_gun", "snd": "pistol"},
	"silenced": {"name": "Silenced Pistol", "melee": false, "dmg": 1.5, "rate": 0.22, "mag": 10, "ammo": "9mm", "spread": 0.03, "noise": 140.0, "pose": "silencer", "spr": "obj/weapon_silencer", "snd": "pistol", "quiet": true},
	"revolver": {"name": "Revolver", "melee": false, "dmg": 4.0, "rate": 0.45, "mag": 6, "ammo": ".357", "spread": 0.02, "noise": 1100.0, "pose": "gun", "spr": "obj/weapon_gun", "snd": "revolver", "pierce": 2},
	"shotgun": {"name": "Shotgun", "melee": false, "dmg": 1.2, "pellets": 8, "rate": 0.8, "mag": 6, "ammo": "12ga", "spread": 0.22, "noise": 1300.0, "pose": "machine", "spr": "obj/weapon_machine", "snd": "shotgun", "range": 700.0},
	"smg": {"name": "SMG", "melee": false, "dmg": 1.2, "rate": 0.075, "mag": 30, "ammo": "9mm", "spread": 0.08, "noise": 1000.0, "pose": "machine", "spr": "obj/weapon_machine", "snd": "smg", "auto": true},
	"rifle": {"name": "Assault Rifle", "melee": false, "dmg": 2.0, "rate": 0.1, "mag": 30, "ammo": "5.56", "spread": 0.04, "noise": 1400.0, "pose": "machine", "spr": "obj/weapon_machine", "snd": "rifle", "auto": true, "pierce": 2},
	"hunting": {"name": "Hunting Rifle", "melee": false, "dmg": 8.0, "rate": 1.1, "mag": 5, "ammo": ".308", "spread": 0.005, "noise": 1600.0, "pose": "machine", "spr": "obj/weapon_machine", "snd": "sniper", "pierce": 5},
}
const ITEMS := {
	"food": "Canned Food", "water": "Water Bottle", "bandage": "Bandage", "medkit": "First Aid Kit",
	"9mm": "9mm rounds", ".357": ".357 rounds", "12ga": "12ga shells", "5.56": "5.56 rounds", ".308": ".308 rounds",
	"battery": "Battery", "chips": "Chips", "soda": "Soda",
}
# what each container kind gives: [item, chance, min, max]
const LOOT := {
	"kitchen": [["food", 0.7, 1, 3], ["water", 0.6, 1, 2], ["knife", 0.25, 1, 1], ["soda", 0.3, 1, 2]],
	"counter": [["food", 0.5, 1, 2], ["chips", 0.4, 1, 2], ["water", 0.4, 1, 1], ["bandage", 0.2, 1, 1]],
	"sink": [["water", 0.5, 1, 1], ["bandage", 0.35, 1, 2], ["medkit", 0.08, 1, 1]],
	"stove": [["food", 0.4, 1, 1]],
	"bed": [["pistol", 0.12, 1, 1], ["9mm", 0.25, 6, 14], ["battery", 0.2, 1, 1], ["bandage", 0.2, 1, 1]],
	"tv": [["battery", 0.5, 1, 2]],
	"table": [["chips", 0.3, 1, 1], ["9mm", 0.12, 4, 10], ["revolver", 0.04, 1, 1]],
	"trash": [["chips", 0.25, 1, 1], ["food", 0.15, 1, 1], ["pipe", 0.12, 1, 1]],
	"crate": [["bat", 0.15, 1, 1], ["axe", 0.08, 1, 1], ["12ga", 0.2, 3, 8], ["food", 0.3, 1, 2], ["water", 0.3, 1, 2], ["shotgun", 0.05, 1, 1]],
	"crate_big": [["machete", 0.1, 1, 1], ["5.56", 0.15, 10, 30], ["rifle", 0.04, 1, 1], ["smg", 0.05, 1, 1], ["food", 0.3, 1, 3], ["medkit", 0.1, 1, 1], ["hunting", 0.03, 1, 1], [".308", 0.1, 3, 8]],
	"crate_small": [["9mm", 0.3, 6, 14], ["bandage", 0.3, 1, 2], ["silenced", 0.04, 1, 1], ["battery", 0.25, 1, 1]],
}

static func label(id: String) -> String:
	if W.has(id):
		return W[id].name
	return ITEMS.get(id, id)

## deterministic roll for a container
static func roll(kind: String, key: String) -> Array:
	var out := []
	var tab: Array = LOOT.get(kind, LOOT.crate)
	var h := key.hash()
	var rng := RandomNumberGenerator.new()
	rng.seed = h
	for e in tab:
		if rng.randf() < e[1]:
			out.append([e[0], rng.randi_range(e[2], e[3])])
	return out
