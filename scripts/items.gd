## Item and weapon table.
extends RefCounted

const W := {
	"knife": {"name": "Pocket Knife", "melee": true, "model": "Pocket_Knife", "dmg": 45.0, "rate": 0.42, "range": 1.9, "len": 0.22, "noise": 4.0},
	"bat": {"name": "Baseball Bat", "melee": true, "model": "Baseball_Bat", "dmg": 70.0, "rate": 0.75, "range": 2.3, "len": 0.8, "noise": 6.0, "push": 2.5},
	"machete": {"name": "Machete", "melee": true, "model": "Machete", "dmg": 85.0, "rate": 0.6, "range": 2.1, "len": 0.6, "noise": 5.0},
	"axe": {"name": "Fire Axe", "melee": true, "model": "Fire_Axe", "dmg": 120.0, "rate": 0.95, "range": 2.3, "len": 0.85, "noise": 6.0, "push": 3.0},
	"crowbar": {"name": "Crowbar", "melee": true, "model": "Crowbar", "dmg": 60.0, "rate": 0.65, "range": 2.0, "len": 0.6, "noise": 6.0},
	"pistol": {"name": "Pistol", "melee": false, "model": "Pistol_1", "ammo": "9mm", "dmg": 34.0, "rate": 0.16, "mag": 15, "auto": false, "spread": 0.012, "noise": 70.0, "snd": "pistol", "reload": 1.5, "len": 0.22, "kick": 0.035},
	"revolver": {"name": "Revolver", "melee": false, "model": "Revolver_1", "ammo": ".357", "dmg": 85.0, "rate": 0.42, "mag": 6, "auto": false, "spread": 0.008, "noise": 95.0, "snd": "revolver", "reload": 2.4, "len": 0.3, "kick": 0.08},
	"smg": {"name": "SMG", "melee": false, "model": "SubmachineGun_2", "ammo": "9mm", "dmg": 24.0, "rate": 0.07, "mag": 30, "auto": true, "spread": 0.03, "noise": 80.0, "snd": "smg", "reload": 1.9, "len": 0.45, "kick": 0.02},
	"shotgun": {"name": "Shotgun", "melee": false, "model": "Shotgun_1", "ammo": "12ga", "dmg": 19.0, "pellets": 9, "rate": 0.85, "mag": 6, "auto": false, "spread": 0.075, "noise": 115.0, "snd": "shotgun", "reload": 3.0, "len": 0.85, "kick": 0.11},
	"rifle": {"name": "Assault Rifle", "melee": false, "model": "AssaultRifle_1", "ammo": "5.56", "dmg": 42.0, "rate": 0.1, "mag": 30, "auto": true, "spread": 0.016, "noise": 125.0, "snd": "rifle", "reload": 2.2, "len": 0.8, "kick": 0.03},
	"car": {"name": "Car", "melee": true, "model": "", "dmg": 150.0, "rate": 0.2, "range": 3.4, "len": 0.0, "noise": 30.0, "push": 6.0},
	"sniper": {"name": "Hunting Rifle", "melee": false, "model": "SniperRifle_1", "ammo": ".308", "dmg": 220.0, "pierce": 4, "rate": 1.25, "mag": 5, "auto": false, "spread": 0.002, "noise": 160.0, "snd": "sniper", "reload": 2.8, "len": 1.0, "kick": 0.14},
}
const SLOT := {"knife": 0, "bat": 0, "machete": 0, "axe": 0, "crowbar": 0, "pistol": 1, "revolver": 1, "smg": 2, "shotgun": 2, "rifle": 2, "sniper": 2}

const LOOT := {
	"9mm": {"name": "9mm ammo", "n": [10, 24]},
	".357": {"name": ".357 rounds", "n": [6, 12]},
	"12ga": {"name": "12ga shells", "n": [4, 10]},
	"5.56": {"name": "5.56 rounds", "n": [15, 30]},
	".308": {"name": ".308 rounds", "n": [3, 8]},
	"bandage": {"name": "Bandage", "n": [1, 2]},
	"medkit": {"name": "First Aid Kit", "n": [1, 1]},
	"food": {"name": "Canned Food", "n": [1, 2]},
	"water": {"name": "Water Bottle", "n": [1, 2]},
	"battery": {"name": "Battery", "n": [1, 2]},
}
# loot table by building kind: [item, weight]
const TABLE := {
	"house": [["9mm", 6], ["12ga", 4], ["bandage", 8], ["food", 10], ["water", 10], ["battery", 5], ["medkit", 2], ["W:bat", 2], ["W:knife", 2], ["W:revolver", 1], ["W:shotgun", 1], ["W:axe", 1]],
	"apart": [["9mm", 8], ["bandage", 8], ["food", 9], ["water", 9], ["battery", 4], ["medkit", 3], ["W:pistol", 2], ["W:machete", 1], ["W:crowbar", 2], ["W:smg", 1], [".357", 2]],
	"tower": [["9mm", 7], ["5.56", 4], ["bandage", 6], ["food", 6], ["water", 8], ["medkit", 3], ["battery", 4], ["W:smg", 1], ["W:rifle", 1], ["W:pistol", 1], ["W:crowbar", 1]],
	"warehouse": [["12ga", 6], ["5.56", 5], [".308", 3], ["battery", 5], ["food", 5], ["water", 5], ["W:axe", 2], ["W:crowbar", 2], ["W:sniper", 1], ["W:rifle", 1], ["W:shotgun", 1]],
}

static func pick(kind: String, r: float) -> String:
	var t: Array = TABLE.get(kind, TABLE["house"])
	var tot := 0.0
	for e in t:
		tot += e[1]
	var a := r * tot
	for e in t:
		a -= e[1]
		if a <= 0.0:
			return e[0]
	return t[0][0]

static func label(id: String) -> String:
	if id.begins_with("W:"):
		return W[id.substr(2)].name
	return LOOT[id].name
