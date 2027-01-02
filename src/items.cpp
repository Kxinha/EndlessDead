#include "items.h"
#include "bytes.h"
#include "condition.h"
#include <algorithm>
#include <cmath>

static constexpr ItemType treating(ItemType type, uint16_t needs) {
    type.treats = needs;
    return type;
}
// Percent stopped of cold, wind, water, bullets and cuts, in every region it covers.
static constexpr ItemType covering(ItemType type, uint32_t regions, uint8_t cold, uint8_t wind, uint8_t water,
                                   uint8_t bullets, uint8_t cuts) {
    type.covers = regions;
    type.guards[guard::Cold] = cold, type.guards[guard::Wind] = wind, type.guards[guard::Water] = water;
    type.guards[guard::Bullets] = bullets, type.guards[guard::Cuts] = cuts;
    return type;
}
static constexpr ItemType alsoOn(ItemType type, Slot slot) {
    type.alt = slot;
    return type;
}
static constexpr ItemType withMounts(ItemType type) {
    type.mounts = true;
    return type;
}
static constexpr ItemType bothHands(ItemType type) {
    type.twoHanded = true;
    return type;
}
// With a model in src/weapons.cpp, for the animations of a weapon in both hands.
static constexpr ItemType swung(ItemType type) {
    type.hold = BothHands;
    return bothHands(type);
}
// Held as a long gun. It cannot fire yet.
static constexpr ItemType aimed(ItemType type) {
    type.hold = LongGun;
    return bothHands(type);
}
// The same for a weapon in one hand. The other one may have its own.
static constexpr ItemType oneHand(ItemType type) {
    type.hold = OneHand;
    return type;
}
static constexpr ItemType bladed(ItemType type) {
    type.blows = KnifeBlows;
    return oneHand(type);
}
// A point and no edge: it never cuts.
static constexpr ItemType spiked(ItemType type) {
    type.blows = SpikeBlows;
    return oneHand(type);
}
// What a blow with it does: the kind of harm and its force, from 0 to 1.
static constexpr ItemType hits(ItemType type, Harm harm, float force) {
    type.harm = harm;
    type.force = force;
    return type;
}
static constexpr uint32_t trunk = region::bit(region::Chest) | region::bit(region::Belly),
                          shortSleeves = trunk | region::both(region::Shoulder) | region::both(region::UpperArm),
                          longSleeves = shortSleeves | region::both(region::Elbow) | region::both(region::Forearm),
                          trousers = region::bit(region::Groin) | region::both(region::Thigh) | region::both(region::Knee) | region::both(region::Shin);
// Add new items here. Weights and sizes are rounded from real products.
const ItemType itemTypes[] = {
    // id, name, category, kg, litres, length cm, worn on, capacity L, opening cm, access s
    covering({"tshirt", "T-shirt", Clothing, .2f, 1, 30, Torso}, shortSleeves, 10, 5, 2, 0, 2),
    covering({"jacket", "Jacket", Clothing, 1.1f, 6, 50, Coat, 3, 22, .15f}, longSleeves, 45, 60, 50, 0, 25),
    covering({"pants", "Jeans", Clothing, .7f, 3, 40, Legs, 2.5f, 18, .1f}, trousers, 15, 20, 5, 0, 12),
    covering({"boots", "Boots", Clothing, 1.4f, 7, 32, Feet}, region::both(region::Foot), 40, 70, 85, 0, 40),
    covering({"cap", "Cap", Clothing, .1f, 1.5f, 26, Cap}, region::bit(region::Head), 10, 10, 10, 0, 3),
    covering(withMounts({"helmet", "Ballistic helmet", Clothing, 1.5f, 6, 28, Cap}), region::bit(region::Head), 15, 40, 90, 45, 70),
    covering({"balaclava", "Balaclava", Clothing, .08f, .4f, 22, Face},
             region::bit(region::Head) | region::bit(region::Face) | region::bit(region::Neck), 35, 25, 5, 0, 4),
    covering({"scarf", "Scarf", Clothing, .2f, 1.2f, 25, Neck}, region::bit(region::Neck), 40, 35, 8, 0, 8),
    covering(withMounts({"vest", "Ballistic vest", Clothing, 2.8f, 7, 48, Vest}), trunk, 20, 30, 40, 60, 50),
    covering({"gloves", "Leather gloves", Clothing, .15f, .5f, 24, Gloves}, region::both(region::Hand), 30, 55, 45, 0, 30),
    covering(alsoOn({"shemagh", "Shemagh", Clothing, .25f, 1, 30, Neck}, Face),
             region::bit(region::Neck) | region::bit(region::Face), 30, 40, 10, 0, 6),
    covering({"safety_glasses", "Safety glasses", Clothing, .1f, .5f, 18, Goggles}, region::bit(region::Face), 0, 40, 30, 5, 30),
    covering({"neck_guard", "Ballistic neck guard", Clothing, .6f, 1.5f, 30, NeckGuard},
             region::bit(region::Neck), 10, 20, 10, 40, 60),
    covering({"shoulder_pads", "Riot shoulder pads", Clothing, .6f, 3, 28, Shoulders}, region::both(region::Shoulder), 5, 10, 0, 5, 60),
    covering({"elbow_pads", "Elbow pads", Clothing, .3f, 1.2f, 22, Elbows}, region::both(region::Elbow), 5, 5, 0, 0, 50),
    covering({"magazine_guard", "Magazine forearm guard", Clothing, .4f, 1, 26, Forearms},
             region::both(region::Forearm), 5, 10, 0, 0, 45),
    covering({"knee_pads", "Tactical knee pads", Clothing, .4f, 1.5f, 24, Knees}, region::both(region::Knee), 5, 5, 0, 0, 55),
    covering({"shin_guards", "Shin guards", Clothing, .5f, 2, 38, Shins}, region::both(region::Shin), 5, 10, 0, 0, 60),
    {"magazine_pouch", "Magazine pouch", Bag, .2f, .6f, 20, MagPouch, 1.2f, 20, .05f},
    {"leg_pouch", "Leg pouch", Bag, .4f, 1, 30, ThighBag, 2.5f, 24, .1f},
    withMounts({"belt", "Tool belt", Bag, .5f, 1.2f, 30, Belt, 4, 45, .05f}),
    {"waist_pack", "Waist pack", Bag, .3f, 1, 28, Pouch, 3, 24, .1f},
    {"backpack", "Hiking backpack", Bag, 1.4f, 8, 60, Back, 35, 60, .35f},
    {"school_backpack", "School backpack", Bag, .7f, 4, 45, Back, 18, 42, .3f},
    treating({"water", "Water bottle", Food, 1.05f, 1.1f, 28}, need::bit(need::Water)),
    treating({"beans", "Canned beans", Food, .46f, .45f, 11}, need::bit(need::Food)),
    treating({"bar", "Cereal bar", Food, .03f, .05f, 12}, need::bit(need::Food)),
    treating({"rice", "Bag of rice", Food, 5, 6, 38}, need::bit(need::Food)),
    treating({"bandage", "Bandage", Medical, .04f, .15f, 8}, need::bit(need::Wounds)),
    treating({"gauze", "Gauze", Medical, .02f, .08f, 10}, need::bit(need::Wounds)),
    treating({"wrap", "Wrap", Medical, .05f, .2f, 12}, need::bit(need::Wounds)),
    treating({"tourniquet", "Tourniquet", Medical, .08f, .2f, 17}, need::bit(need::Wounds)),
    treating({"splint", "Splint", Medical, .12f, .5f, 23}, need::bit(need::Wounds)),
    treating({"antiseptic", "Antiseptic", Medical, .25f, .3f, 15}, need::bit(need::Wounds)),
    treating({"painkiller", "Painkiller", Medical, .03f, .1f, 11}, need::bit(need::Painless) | need::bit(need::Feverless)),
    treating({"beta_blocker", "Beta blocker", Medical, .03f, .1f, 11}, need::bit(need::Courage)),
    treating({"sleeping_pill", "Sleeping pills", Medical, .03f, .1f, 11}, need::bit(need::Sleep) | need::bit(need::Breath)),
    treating({"sedative", "Sedative", Medical, .05f, .1f, 10}, need::bit(need::Calm)),
    treating({"antidepressant", "Antidepressant", Medical, .03f, .1f, 11}, need::bit(need::Mood)),
    treating({"antibiotic", "Antibiotic", Medical, .03f, .1f, 11}, need::bit(need::Immunity)),
    treating({"antiemetic", "Anti-nausea pills", Medical, .03f, .1f, 11}, need::bit(need::Stomach)),
    treating({"blanket", "Thermal blanket", Medical, .06f, .3f, 12}, need::bit(need::Warmth)),
    treating({"towel", "Towel", Supply, .4f, 2, 30}, need::bit(need::Dryness)),
    hits(oneHand({"hammer", "Hammer", Tool, .9f, 1.2f, 33}), Blunt, .42f),
    {"saw", "Hand saw", Tool, .5f, 1.5f, 50},
    hits(spiked({"screwdriver", "Screwdriver", Tool, .15f, .2f, 22}), Pierce, .24f),
    {"flashlight", "Flashlight", Tool, .3f, .4f, 18, BeltLight},
    hits(swung({"crowbar", "Crowbar", Weapon, 2, 1.5f, 70, BladeRight}), Blunt, .48f),
    hits(swung({"axe", "Felling axe", Weapon, 1.8f, 3, 80, BladeRight}), Cut, .62f),
    hits(bladed({"knife", "Knife", Weapon, .25f, .4f, 28, BladeRight}), Cut, .32f),
    hits(swung({"bat", "Wooden baseball bat", Weapon, .95f, 2.5f, 84, BackWeapon}), Blunt, .40f),
    hits(swung({"aluminum_bat", "Aluminum baseball bat", Weapon, .85f, 2.6f, 84, BackWeapon}), Blunt, .38f),
    hits(swung({"fire_axe", "Fire axe", Weapon, 2.7f, 4, 90, BackWeapon}), Cut, .68f),
    hits(swung({"pickaxe", "Pickaxe", Weapon, 3.2f, 5, 93, BackWeapon}), Pierce, .66f),
    hits(swung({"halligan", "Halligan bar", Weapon, 3.9f, 3, 77, BladeRight}), Blunt, .58f),
    hits(swung({"golf_club", "Golf club", Weapon, .42f, 1.5f, 95, BackWeapon}), Blunt, .30f),
    hits(swung({"pointed_shovel", "Round point shovel", Weapon, 2.1f, 6, 128, BackWeapon}), Blunt, .46f),
    hits(swung({"square_shovel", "Square shovel", Weapon, 2.4f, 7, 118, BackWeapon}), Blunt, .45f),
    hits(swung({"iron_bar", "Iron bar", Weapon, 3.4f, 1, 80, BladeRight}), Blunt, .55f),
    hits(swung({"timber", "Timber", Weapon, 1.1f, 2.4f, 90, BackWeapon}), Blunt, .38f),
    hits(swung({"sledgehammer", "Sledgehammer", Weapon, 5.2f, 4, 90, BackWeapon}), Blunt, .90f),
    hits(swung({"branch", "Tree branch", Weapon, .8f, 2, 95, BackWeapon}), Blunt, .30f),
    hits(swung({"katana", "Katana", Weapon, 1.2f, 1.5f, 102, BladeRight}), Cut, .66f),
    hits(swung({"longsword", "Longsword", Weapon, 1.6f, 2, 122, BladeRight}), Cut, .64f),
    hits(swung({"hockey_stick", "Hockey stick", Weapon, .5f, 3, 160, BackWeapon}), Blunt, .26f),
    hits(swung({"canoe_paddle", "Canoe paddle", Weapon, .8f, 5, 145, BackWeapon}), Blunt, .28f),
    hits(swung({"kayak_paddle", "Kayak paddle", Weapon, 1, 7, 210, BackWeapon}), Blunt, .28f),
    hits(swung({"crutch", "Crutch", Weapon, .9f, 5, 125, BackWeapon}), Blunt, .24f),
    hits(swung({"cane", "Walking cane", Weapon, .45f, 1.2f, 92, BladeRight}), Blunt, .22f),
    hits(swung({"broom", "Straw broom", Weapon, .9f, 6, 140, BackWeapon}), Blunt, .20f),
    hits(swung({"mop", "Mop", Weapon, 1.1f, 6, 140, BackWeapon}), Blunt, .20f),
    hits(swung({"long_wrench", "Long wrench", Weapon, 6.5f, 3, 80, BackWeapon}), Blunt, .85f),
    hits(swung({"rake", "Bow rake", Weapon, 1.6f, 7, 155, BackWeapon}), Blunt, .32f),
    hits(swung({"hoe", "Garden hoe", Weapon, 1.4f, 5, 145, BackWeapon}), Cut, .36f),
    hits(bladed({"hunting_knife", "Hunting knife", Weapon, .3f, .4f, 30, BladeRight}), Cut, .36f),
    hits(oneHand({"machete", "Machete", Weapon, .6f, 1.2f, 60, BladeRight}), Cut, .50f),
    hits(spiked({"ice_pick", "Ice pick", Weapon, .12f, .2f, 22, BladeRight}), Pierce, .28f),
    hits(oneHand({"club", "Short club", Weapon, .6f, 1, 46, BladeRight}), Blunt, .36f),
    aimed({"shotgun", "Shotgun", Weapon, 3.4f, 6, 115, BackWeapon}),
    {"pistol", "Pistol", Weapon, .9f, .6f, 20, Holster},
    {"shell", "12-gauge shell", Ammo, .045f, .03f, 7},
    {"nail", "Nail", Supply, .004f, .002f, 7},
    {"plank", "Plank", Supply, 3, 6, 120},
    {"tape", "Duct tape", Supply, .2f, .4f, 11},
    {"battery", "Battery", Supply, .024f, .008f, 5},
    {"rope", "Rope", Supply, 1.2f, 3, 30},
    {"gas_can", "Gas can", Supply, 4.6f, 6.5f, 32},
};
const int itemTypeCount = sizeof(itemTypes) / sizeof(*itemTypes);
const char *const slotNames[Slots] = {
    "Main hand", "Head", "Shirt", "Coat", "Pants", "Footwear", "Back", "Chest weapon", "Belt", "Front waist pack",
    "Beanie", "Night vision", "Glasses", "Mask", "Neck", "Undershirt", "Vest", "Vest attachment", "Gloves",
    "Glove liners", "Underpants", "Overpants", "Socks", "Outer belt", "Off hand", "Ears",
    "Safety glasses", "Face", "Neck guard", "Magazine pouch", "Shoulder pads", "Bracers", "Elbow pads",
    "Forearms", "Wrist", "Groin", "Thigh guards", "Knee pads", "Shin guards", "Chest pouch", "Belt flashlight",
    "Right holster", "Right pouch", "Left pouch", "Back weapon 1", "Rear waist pack", "Back weapon 2",
    "Right melee weapon", "Left melee weapon", "Left holster"};
Slot slotNeeds(int slot) {
    switch (slot) {
    case HeadGear: return Cap;
    case VestGear:
    case MagPouch: return Vest;
    case BeltLight:
    case OverBelt:
    case BladeRight:
    case BladeLeft:
    case Holster:
    case HolsterLeft: return Belt;
    default: return NoSlot;
    }
}
uint32_t slotRegions(int slot) {
    namespace r = region;
    switch (slot) {
    case NeckGuard: return r::bit(r::Neck);
    case Shoulders: return r::both(r::Shoulder);
    case UpperArms: return r::both(r::UpperArm);
    case Elbows: return r::both(r::Elbow);
    case Forearms: return r::both(r::Forearm);
    case Groin: return r::bit(r::Groin);
    case Thighs: return r::both(r::Thigh);
    case Knees: return r::both(r::Knee);
    case Shins: return r::both(r::Shin);
    default: return 0;
    }
}
// The window draws them in this order: the head on top, six on the left, six on the right, then the main hand,
// the feet and the other hand at the bottom. The right of the character is the left of the screen.
const WearGroup wearGroups[wearGroupCount] = {
    {"Head", {Cap, HeadGear, HeadUnder, Ears, NoSlot}},
    {"Face", {Mask, Eyes, Goggles, Face, NoSlot}},
    {"Neck", {Neck, NeckGuard, NoSlot, NoSlot, NoSlot}},
    {"Torso", {Torso, Coat, TorsoUnder, NoSlot, NoSlot}},
    {"Vest and chest", {Vest, MagPouch, VestGear, ChestBag, Shoulder}},
    {"Arms", {Elbows, Forearms, Shoulders, UpperArms, Wrist}},
    {"Gloves", {Gloves, GlovesUnder, NoSlot, NoSlot, NoSlot}},
    {"Back", {Back, BackWeapon, BackWeapon2, NoSlot, NoSlot}},
    {"Waist", {Belt, OverBelt, Pouch, PouchBack, BeltLight}},
    {"Belt weapons", {BladeRight, BladeLeft, Holster, HolsterLeft, NoSlot}},
    {"Legs", {Legs, LegsOver, LegsUnder, NoSlot, NoSlot}},
    {"Leg armor", {Knees, Shins, Thighs, Groin, NoSlot}},
    {"Pouches", {ThighBag, LegBag, NoSlot, NoSlot, NoSlot}},
    {"Main hand", {MainHand, NoSlot, NoSlot, NoSlot, NoSlot}},
    {"Feet", {Feet, Socks, NoSlot, NoSlot, NoSlot}},
    {"Off hand", {OffHand, NoSlot, NoSlot, NoSlot, NoSlot}},
};
const char *const categoryNames[Categories] = {"Food", "Health", "Tool", "Weapon", "Ammo", "Material", "Clothing", "Container"};
static constexpr float slack = .001f; // Litres and kilograms lost to rounding.

int findItemType(const std::string &id) {
    for (int i = 0; i < itemTypeCount; i++)
        if (id == itemTypes[i].id)
            return i;
    return -1;
}
void Items::hold(uint32_t entry, bool in) {
    const Place &p = list[entry].place;
    auto &all = holders[holderKey(p.kind, p.id)];
    auto at = std::lower_bound(all.begin(), all.end(), entry);
    if (in)
        all.insert(at, entry);
    else if (all.size() == 1)
        holders.erase(holderKey(p.kind, p.id));
    else
        all.erase(at);
}
void Items::absorb(const Items &other, uint32_t objects) {
    std::vector<ItemId> now(other.list.size());
    for (size_t i = 0; i < other.list.size(); i++)
        if (const Item &o = other.list[i]; o.count) {
            now[i] = add(o.type, o.count, o.place);
            edit(now[i])->favorite = o.favorite;
        }
    for (size_t i = 0; i < now.size(); i++)
        if (Item *item = edit(now[i]); item && (item->place.kind == Place::Furniture || item->place.kind == Place::Inside)) {
            const uint32_t entry = (now[i] & 0xfffff) - 1;
            hold(entry, false);
            item->place.id = item->place.kind == Place::Furniture ? item->place.id + objects : now[(item->place.id & 0xfffff) - 1];
            hold(entry, true);
        }
}
ItemId Items::add(int type, int count, Place place) {
    if (tells)
        changes.push_back({Change::Add, ItemId(type), count, place});
    return insert(type, count, place);
}
ItemId Items::insert(int type, int count, Place place) {
    size_t i = list.size();
    if (spare.empty())
        list.emplace_back();
    else {
        i = spare.back();
        spare.pop_back();
    }
    Item &item = list[i];
    item.type = uint16_t(type);
    item.count = uint16_t(std::clamp(count, 1, itemTypes[type].stacks() ? maxCount : 1));
    item.favorite = false;
    item.place = place;
    hold(uint32_t(i), true);
    revision++;
    return idAt(i);
}
const Item *Items::get(ItemId id) const {
    size_t i = (id & 0xfffff) - size_t(1);
    return id && i < list.size() && list[i].count && idAt(i) == id ? &list[i] : nullptr;
}
void Items::erase(ItemId id) {
    size_t i = (id & 0xfffff) - 1;
    hold(uint32_t(i), false);
    list[i].count = 0;
    list[i].generation = (list[i].generation + 1) & 0xfff;
    spare.push_back(uint32_t(i));
}
void Items::favorite(ItemId id, bool on) {
    if (Item *item = edit(id)) {
        if (tells)
            changes.push_back({Change::Liked, id, on, {}});
        item->favorite = on;
        revision++;
    }
}
float Items::kg(ItemId id, int count) const {
    const Item &item = *get(id);
    const ItemType &t = itemTypes[item.type];
    return t.kg * (count ? count : item.count) + (t.capacity ? heldKg(Place::inside(id)) : 0);
}
float Items::litres(ItemId id, int count) const {
    const Item &item = *get(id);
    const ItemType &t = itemTypes[item.type];
    return t.litres * (count ? count : item.count) + (t.capacity ? held(Place::inside(id)) : 0);
}
float Items::held(Place place) const {
    float sum = 0;
    eachIn(place.kind, place.id, [&](ItemId id, const Item &item) {
        if (item.place.same(place))
            sum += litres(id);
    });
    return sum;
}
float Items::heldKg(Place place) const {
    float sum = 0;
    eachIn(place.kind == Place::Body ? Place::Worn : place.kind, place.id, [&](ItemId id, const Item &item) {
        if (place.kind == Place::Body ? item.place.kind == Place::Worn && item.place.id == place.id
                                      : item.place.same(place))
            sum += kg(id);
    });
    return sum;
}
ItemId Items::worn(Slot slot, uint32_t who) const {
    ItemId found = 0;
    eachIn(Place::Worn, who, [&](ItemId id, const Item &item) {
        if (item.place.same(Place::worn(slot, who)))
            found = id;
    });
    return found;
}
bool Items::opened(int slot, uint32_t who) const {
    const Slot host = slotNeeds(slot);
    if (host == NoSlot)
        return true;
    const ItemId id = worn(host, who);
    return id && type(id).mounts;
}
Slot Items::spot(int type, uint32_t who) const {
    const ItemType &t = itemTypes[type];
    if (t.wear == NoSlot || (opened(t.wear, who) && !worn(t.wear, who)))
        return t.wear;
    for (int slot = 0; slot < Slots; slot++)
        if (!inHand(slot) && slotKind(slot) == slotKind(t.wear) && opened(slot, who) && !worn(Slot(slot), who))
            return Slot(slot);
    return t.wear;
}
Items::Grip Items::grip(uint32_t who) const {
    Grip g{worn(MainHand, who), worn(OffHand, who)};
    const bool heavy = g.main && type(g.main).twoHanded;
    g.both = heavy && !g.off;
    g.oneHanded = (heavy && g.off) || (g.off && type(g.off).twoHanded);
    return g;
}
Place Items::root(Place place) const {
    while (place.kind == Place::Inside) {
        const Item *bag = get(place.id);
        place = bag ? bag->place : Place{};
    }
    return place;
}
bool Items::onBody(Place place, uint32_t who) const {
    place = root(place);
    return place.kind == Place::Worn && place.id == who;
}
const char *Items::refuse(ItemId id, int count, Place to, Storage storage) const {
    const Item *item = get(id);
    if (!item || to.kind == Place::None)
        return "no longer there";
    const ItemType &t = itemTypes[item->type];
    // From outside in: every bag around the target must also have room for the new volume.
    float extra = litres(id, count);
    for (Place p = to; p.kind == Place::Inside;) {
        const Item *bag = get(p.id);
        if (!bag)
            return "no longer there";
        if (p.id == id)
            return "cannot go inside itself";
        p = bag->place;
    }
    auto holds = [&](Place place) { // The item is already somewhere inside.
        for (Place p = item->place;; p = get(p.id)->place) {
            if (p.same(place))
                return true;
            if (p.kind != Place::Inside)
                return false;
        }
    };
    for (Place p = to; p.kind == Place::Inside || p.kind == Place::Furniture;) {
        bool bag = p.kind == Place::Inside;
        const ItemType *c = bag ? &type(p.id) : nullptr;
        if (p.same(to) && t.length > (bag ? c->opening : storage.opening))
            return "too long";
        float room = bag ? c->capacity : storage.litres;
        if (!holds(p) && held(p) + extra > room + slack)
            return "no space";
        if (!bag)
            break;
        p = get(p.id)->place;
    }
    if (item->place.kind == Place::Worn && !item->place.same(to))
        for (int slot = 0; slot < Slots; slot++)
            if (slotNeeds(slot) == item->place.slot && worn(Slot(slot), item->place.id))
                return "remove attachments first";
    if (to.kind == Place::Worn) {
        if (!t.fits(to.slot))
            return "cannot equip there";
        if (!opened(to.slot, to.id)) {
            const Slot host = slotNeeds(to.slot);
            return host == Cap ? "requires a helmet mount" : host == Vest ? "requires a vest mount"
                                                                                   : "requires a belt mount";
        }
        ItemId other = worn(Slot(to.slot), to.id);
        if (other && other != id)
            return "slot occupied";
    }
    Place end = root(to);
    if (end.kind == Place::Worn && !onBody(item->place, end.id) && carried(end.id) + kg(id, count) > carryLimit + slack)
        return "too heavy to carry";
    return nullptr;
}
ItemId Items::put(ItemId id, int count, Place to) {
    Item item = *get(id);
    count = count <= 0 ? item.count : std::min<int>(count, item.count);
    if (tells)
        changes.push_back({Change::Put, id, count, to});
    ItemId twin = 0;
    if (itemTypes[item.type].stacks() && (to.kind == Place::Inside || to.kind == Place::Furniture))
        eachIn(to.kind, to.id, [&](ItemId other, const Item &o) {
            if (!twin && other != id && o.type == item.type && o.favorite == item.favorite && o.place.same(to) &&
                o.count + count <= maxCount)
                twin = other;
        });
    revision++;
    if (twin) {
        edit(twin)->count += count;
        if (count == item.count)
            erase(id);
        else
            edit(id)->count -= count;
        return twin;
    }
    if (count == item.count) {
        const uint32_t entry = (id & 0xfffff) - 1;
        hold(entry, false);
        edit(id)->place = to;
        hold(entry, true);
        return id;
    }
    edit(id)->count -= count;
    ItemId part = insert(item.type, count, to);
    edit(part)->favorite = item.favorite;
    return part;
}
std::string Items::check() const {
    std::string error;
    int used[Slots] = {};
    each([&](ItemId id, const Item &item) {
        const ItemType &t = itemTypes[item.type];
        const Place &p = item.place;
        if (!t.stacks() && item.count != 1)
            error = std::string("stack of ") + t.id;
        if (p.kind == Place::None || p.kind >= Place::Body)
            error = std::string("no location: ") + t.id;
        if (p.kind == Place::Worn && p.id == 0 && (++used[p.slot] > 1 || !t.fits(p.slot) ||
                                                    !opened(p.slot)))
            error = std::string("invalid equipment: ") + t.id;
        if (p.kind == Place::Inside) {
            const Item *bag = get(p.id);
            if (!bag || itemTypes[bag->type].opening < t.length)
                error = std::string("invalid container: ") + t.id;
        }
        if (t.capacity && held(Place::inside(id)) > t.capacity + .01f)
            error = std::string("overfilled: ") + t.id;
    });
    return error.empty() && carried() > carryLimit + .01f ? "too heavy" : error;
}
// With friends.
namespace {
template <class S> void exchange(S &s, Place &p) {
    uint8_t kind = p.kind;
    s.u8(kind), s.u8(p.slot), s.number(p.id);
    p.kind = kind < Place::Body ? Place::Kind(kind) : Place::None;
    if (p.kind == Place::Floor) // Exact: two places are the same one or they are not.
        s.real(p.x), s.real(p.z);
}
bool real(const Place &p) { return p.kind > Place::None && p.kind < Place::Body && (p.kind != Place::Worn || p.slot < Slots); }
}
bool Items::sound(const Change &c) const {
    if (c.kind == Change::Add)
        return c.item < ItemId(itemTypeCount) && real(c.to) && (c.to.kind != Place::Inside || get(c.to.id));
    if (c.kind == Change::Liked)
        return get(c.item);
    if (c.kind != Change::Put || !get(c.item) || !real(c.to))
        return false;
    Place p = c.to;
    for (int deep = 0; p.kind == Place::Inside; deep++) { // Never inside itself.
        const Item *bag = get(p.id);
        if (!bag || p.id == c.item || deep > 20)
            return false;
        p = bag->place;
    }
    return true;
}
ItemId Items::follow(const Change &c) {
    if (!sound(c))
        return 0;
    if (c.kind == Change::Add)
        return insert(int(c.item), c.count, c.to);
    if (c.kind == Change::Put)
        return put(c.item, c.count, c.to);
    favorite(c.item, c.count);
    return c.item;
}
uint32_t Items::sum() const {
    uint32_t n = 2166136261u;
    auto add = [&](uint32_t v) { n = (n ^ v) * 16777619u, n ^= n >> 15; };
    for (const Item &i : list) {
        add(i.type | uint32_t(i.count) << 16), add(i.generation | uint32_t(i.favorite) << 16);
        if (i.count)
            add(i.place.kind | uint32_t(i.place.slot) << 8), add(i.place.id), add(uint32_t(int(i.place.x * 64))), add(uint32_t(int(i.place.z * 64)));
    }
    for (uint32_t i : spare)
        add(i);
    return n;
}
void Items::write(Encoder &out, const Items &first) const {
    uint32_t size = uint32_t(list.size()), gone = uint32_t(spare.size()), last = 0;
    out.number(size);
    for (uint32_t i = 0; i < size; i++) {
        Item now = list[i];
        if (i < first.list.size()) {
            const Item &was = first.list[i];
            if (was.type == now.type && was.count == now.count && was.favorite == now.favorite && was.generation == now.generation && (!now.count || was.place.same(now.place)))
                continue;
        }
        uint32_t step = i + 1 - last; // Zero ends the list.
        last = i + 1;
        out.number(step), out.number(now.type), out.number(now.count), out.flag(now.favorite), out.u16(now.generation);
        if (now.count)
            exchange(out, now.place);
    }
    uint32_t end = 0;
    out.number(end), out.number(gone);
    for (uint32_t i : spare)
        out.number(i);
}
bool Items::read(Decoder &in) {
    uint32_t size = 0, gone = 0, step = 0, at = 0;
    in.number(size, 0xffffe);
    if (in.bad || size < list.size())
        return false;
    list.resize(size);
    for (in.number(step); step && !in.bad; in.number(step)) {
        at += step;
        if (at > size || step > size)
            return false;
        Item &i = list[at - 1];
        in.number(i.type, uint32_t(itemTypeCount) - 1), in.number(i.count, maxCount), in.flag(i.favorite), in.u16(i.generation);
        i.place = {};
        if (i.count)
            exchange(in, i.place);
        if (i.generation > 0xfff || (i.count && !real(i.place)))
            return false;
    }
    in.number(gone, size);
    spare.assign(in.bad ? 0 : gone, 0);
    for (uint32_t &i : spare)
        in.number(i, size - 1);
    if (in.bad)
        return false;
    holders.clear();
    for (uint32_t i = 0; i < size; i++)
        if (list[i].count)
            hold(i, true);
    for (const Item &i : list) { // Every bag is there, and none is inside itself.
        Place p = i.count ? i.place : Place{};
        for (int deep = 0; p.kind == Place::Inside; deep++) {
            const Item *bag = get(p.id);
            if (!bag || deep > 20)
                return false;
            p = bag->place;
        }
    }
    for (uint32_t i : spare)
        if (list[i].count)
            return false;
    revision++;
    return true;
}
