#pragma once
#include "hold.h"
#include "regions.h"
#include <algorithm>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

struct Encoder; // src/bytes.h
struct Decoder;

// Items and where they are. No Raylib and no input, so a server can run it too.
enum Category : uint8_t { Food, Medical, Tool, Weapon, Ammo, Supply, Clothing, Bag, Categories };
// Places on the body, one item in each. Hands take any item, the others only items made for them.
// New places go at the end: the numbers are saved in orders and scenes. Paired armour is one place (a pair).
enum Slot : uint8_t {
    MainHand, Cap, Torso, Coat, Legs, Feet, Back, Shoulder, Belt, Pouch, HeadUnder, HeadGear, Eyes, Mask, Neck,
    TorsoUnder, Vest, VestGear, Gloves, GlovesUnder, LegsUnder, LegsOver, Socks, OverBelt,
    OffHand, Ears, Goggles, Face, NeckGuard, MagPouch, Shoulders, UpperArms, Elbows, Forearms, Wrist, Groin, Thighs,
    Knees, Shins, ChestBag, BeltLight, Holster, ThighBag, LegBag, BackWeapon, PouchBack, BackWeapon2, BladeRight,
    BladeLeft, HolsterLeft, Slots, NoSlot = Slots
};
constexpr bool inHand(int slot) { return slot == MainHand || slot == OffHand; }
// Twin places take the same items: both thigh bags, both pouches, the large weapons on the back and the chest,
// a blade and a holster on each side of the belt. Each twin answers the first of its family.
constexpr int slotKind(int slot) {
    return slot == LegBag ? ThighBag : slot == PouchBack ? Pouch : slot == BackWeapon || slot == BackWeapon2 ? Shoulder
         : slot == BladeLeft ? BladeRight : slot == HolsterLeft ? Holster : slot;
}
// A place that only exists while another one holds a piece with mounts: night vision on a helmet with a rail,
// pouches on the vest, the lamp, blades and holsters on the belt. Items::opened says if it shows.
Slot slotNeeds(int slot);
// Regions of src/regions.h that a rigid piece in this place protects, the same ones of the protection maps of the
// health page. Zero for places without that rule (clothes cover what their own line says).
uint32_t slotRegions(int slot);
// Places worn on the same part of the body. The window shows the first one that is in use.
struct WearGroup {
    static constexpr int most = 5;
    const char *name;
    Slot slots[most]; // The main one first. NoSlot fills the rest.
    int count() const { return int(std::find(slots, slots + most, NoSlot) - slots); }
    bool has(int slot) const { return slot != NoSlot && std::find(slots, slots + most, slot) != slots + most; }
};
constexpr int wearGroupCount = 16;
extern const WearGroup wearGroups[wearGroupCount];
// How a weapon hurts: breaks bones, opens the skin or goes deep.
enum Harm : uint8_t { Blunt, Cut, Pierce };
struct ItemType {
    const char *id, *name; // The id is used by scene files.
    Category category;
    float kg, litres; // Of one unit, empty.
    uint16_t length;  // Longest side in centimetres.
    Slot wear = NoSlot;
    // Containers only. An item fits when there is volume left and it is not longer than the opening.
    float capacity = 0;
    uint16_t opening = 0;
    float access = 0; // Seconds to reach inside.
    uint16_t treats = 0; // need::bit of each thing it helps with. Shown in the health page.
    // Clothes only: region::bit of what it covers, and the percent it stops of each thing in guard.
    uint32_t covers = 0;
    uint8_t guards[guard::Count] = {};
    Slot alt = NoSlot;       // A second way to wear it: a shemagh on the neck or over the face.
    bool twoHanded = false;  // Rifles, axes: both hands unless the other one holds something.
    uint8_t hold = FreeHands; // How the arms carry it (hold.h). FreeHands: it has no model yet, so nothing shows.
    uint8_t blows = ClubBlows; // In one hand: how it moves (Blows in hold.h).
    uint8_t harm = Blunt;    // What its blows do, and how hard, from 0 to 1. See wound() in combat.h.
    float force = 0;
    bool mounts = false;     // Has a rail or straps where the places of slotNeeds hang.
    bool stacks() const { return wear == NoSlot && !capacity && !hold; }
    bool fits(int slot) const {
        return slot != NoSlot && (inHand(slot) || slotKind(slot) == slotKind(wear) || slotKind(slot) == slotKind(alt));
    }
};
extern const ItemType itemTypes[];
extern const int itemTypeCount;
extern const char *const slotNames[Slots];
extern const char *const categoryNames[Categories];
int findItemType(const std::string &id); // -1 if unknown.

// Index and generation, so an old ID never points to a newer item. Zero means none.
using ItemId = uint32_t;
struct Place {
    // Body and Nearby are only for orders: "anywhere that fits", on the character or around it.
    enum Kind : uint8_t { None, Worn, Inside, Furniture, Floor, Body, Nearby };
    Kind kind = None;
    uint8_t slot = 0; // Worn. In an order to the Body, 1 tries the pockets before the bags.
    uint32_t id = 0;  // Worn: character number. Inside: ItemId. Furniture: ObjectId.
    float x = 0, z = 0; // Floor, in metres.
    static Place worn(Slot slot, uint32_t who = 0) { return {Worn, slot, who, 0, 0}; }
    static Place pockets() { return {Body, 1, 0, 0, 0}; }
    static Place inside(ItemId item) { return {Inside, 0, item, 0, 0}; }
    static Place furniture(uint32_t object) { return {Furniture, 0, object, 0, 0}; }
    static Place floor(float x, float z) { return {Floor, 0, 0, x, z}; }
    bool same(const Place &o) const {
        return kind == o.kind && slot == o.slot && id == o.id && x == o.x && z == o.z;
    }
};
struct Item {
    uint16_t type = 0, count = 0; // Count zero is a free entry.
    bool favorite = false;        // Bulk moves leave it alone.
    uint16_t generation = 0;
    Place place;
};
struct Storage { // Of a piece of furniture.
    float litres = 0;
    int opening = 0;
};
// One list for the whole world. The window caches what it shows and only asks again after a change.
struct Items {
    static constexpr float carryLimit = 45; // Kilograms, everything on the body.
    static constexpr int maxCount = 9999;

    ItemId add(int type, int count, Place place); // No rules: for scenes and tests.
    void absorb(const Items &other, uint32_t objects); // All of another list, whose furniture ids grow by that much.
    const Item *get(ItemId id) const; // Null if it no longer exists.
    const ItemType &type(ItemId id) const { return itemTypes[get(id)->type]; }
    void favorite(ItemId id, bool on);
    unsigned version() const { return revision; }
    template <class F> void each(F fn) const {
        for (size_t i = 0; i < list.size(); i++)
            if (list[i].count)
                fn(idAt(i), list[i]);
    }
    // Only what is directly in one bag or piece of furniture, on one body or on the floor, in the order of each. A
    // tall building has thousands of items: ask for a holder instead of looking at all of them.
    template <class F> void eachIn(Place::Kind kind, uint32_t holder, F fn) const {
        auto found = holders.find(holderKey(kind, holder));
        if (found != holders.end())
            for (uint32_t i : found->second)
                fn(idAt(i), list[i]);
    }
    float kg(ItemId id, int count = 0) const;     // With contents. Count zero is the whole stack.
    float litres(ItemId id, int count = 0) const; // Bags are soft: they take what they hold plus the fabric.
    float held(Place place) const;                // Litres inside.
    float heldKg(Place place) const;
    ItemId worn(Slot slot, uint32_t who = 0) const;
    // The place exists now: it needs nothing, or what it needs is worn and has mounts.
    bool opened(int slot, uint32_t who = 0) const;
    // Where wearing this goes: its own place, or the first free open twin. Its own place when all are taken.
    Slot spot(int type, uint32_t who = 0) const;
    // What the hands hold. A two-handed item alone takes both; with something in the other hand it is used
    // with one, and whoever creates combat reads oneHanded to make it slow, weak and imprecise.
    struct Grip {
        ItemId main = 0, off = 0;
        bool both = false;       // The main item takes both hands.
        bool oneHanded = false;  // A two-handed item held in one hand.
    };
    Grip grip(uint32_t who = 0) const;
    float carried(uint32_t who = 0) const { return heldKg({Place::Body, 0, who, 0, 0}); }
    Place root(Place place) const; // Outside every bag.
    bool onBody(Place place, uint32_t who = 0) const;
    // Why this cannot go there, in English, or null.
    const char *refuse(ItemId id, int count, Place to, Storage storage = {}) const;
    // Moves, splitting and joining stacks. Returns the item now in the new place.
    ItemId put(ItemId id, int count, Place to);
    std::string check() const; // Rules that must always hold. Empty text or what broke.

    // With friends (src/session.h) every computer has the same list: one of them changes it and tells how, and the others
    // do the same in the same order. The same changes always end in the same numbers.
    struct Change {
        enum Kind : uint8_t { Put, Add, Liked, Kinds } kind = Put;
        ItemId item = 0; // Of Add, the type.
        int count = 0;   // Of Liked, yes or no.
        Place to;
    };
    bool tells = false;
    std::vector<Change> changes; // Since somebody last took them, if it tells.
    // Of somebody else. Returns the item now in the new place, or zero when it is not possible here: the lists differ.
    ItemId follow(const Change &c);
    bool sound(const Change &c) const; // It makes sense, whoever sent it.
    uint32_t sum() const;              // Two equal lists have the same one.
    void write(Encoder &out, const Items &first) const; // What is different from an older list,
    bool read(Decoder &in);                            // and that on top of the older list. False: it made no sense.

  private:
    ItemId insert(int type, int count, Place place);
    std::vector<Item> list;
    std::vector<uint32_t> spare;
    std::unordered_map<uint64_t, std::vector<uint32_t>> holders; // Entries by where they are, in order.
    static uint64_t holderKey(Place::Kind kind, uint32_t id) { return uint64_t(kind) << 32 | (kind == Place::Floor ? 0 : id); }
    void hold(uint32_t entry, bool in);
    unsigned revision = 1;
    ItemId idAt(size_t i) const { return (ItemId(list[i].generation) << 20) | ItemId(i + 1); }
    Item *edit(ItemId id) { return const_cast<Item *>(get(id)); }
    void erase(ItemId id);
};
