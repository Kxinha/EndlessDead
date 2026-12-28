#pragma once
#include "build.h"
#include "items.h"

// Every short sound of the game, by the name it has in scripts/sons.txt. Each one has several recordings, and the
// player never hears the same twice in a row (src/listener.cpp). No Raylib and no sound card here: the simulation only
// says what made a noise and where, so a server runs the same.
#define SOUND_LIST(X) \
    X(StepWood, "step_wood") X(StepTile, "step_tile") X(StepConcrete, "step_concrete") X(StepCarpet, "step_carpet") \
    X(StepGrass, "step_grass") X(StepDirt, "step_dirt") X(StepGravel, "step_gravel") X(StepMetal, "step_metal") \
    X(RunWood, "run_wood") X(RunTile, "run_tile") X(RunConcrete, "run_concrete") X(RunCarpet, "run_carpet") \
    X(RunGrass, "run_grass") X(RunDirt, "run_dirt") X(RunGravel, "run_gravel") X(RunMetal, "run_metal") \
    X(StairCreak, "stair_creak") X(Cloth, "cloth") X(Gear, "gear") X(Heart, "heart") X(BreathMan, "breath_man") X(BreathWoman, "breath_woman") \
    X(EffortMan, "effort_man") X(EffortWoman, "effort_woman") X(SwingLight, "swing_light") \
    X(SwingHeavy, "swing_heavy") X(SwingBlade, "swing_blade") X(HitBlunt, "hit_blunt") X(HitSkull, "hit_skull") \
    X(HitCut, "hit_cut") X(HitStab, "hit_stab") X(HitWall, "hit_wall") X(HitWood, "hit_wood") X(HitMetal, "hit_metal") \
    X(HitGlass, "hit_glass") X(Bone, "bone") X(GutStab, "gut_stab") X(GutDig, "gut_dig") \
    X(GutPull, "gut_pull") X(GutSplat, "gut_splat") X(NeckCrack, "neck_crack") X(NeckSnap, "neck_snap") X(Fall, "fall") X(DoorOpen, "door_open") \
    X(DoorClose, "door_close") X(DoorCreak, "door_creak") X(MetalOpen, "metal_open") X(MetalClose, "metal_close") \
    X(GlassOpen, "glass_open") X(GlassClose, "glass_close") X(Curtain, "curtain") X(SwitchOn, "switch_on") \
    X(SwitchOff, "switch_off") X(LiftOpen, "lift_open") X(LiftClose, "lift_close") X(LiftBell, "lift_bell") \
    X(LiftStart, "lift_start") X(LiftStop, "lift_stop") X(CupboardOpen, "cupboard_open") \
    X(CupboardClose, "cupboard_close") X(DrawerOpen, "drawer_open") X(DrawerClose, "drawer_close") \
    X(SteelOpen, "steel_open") X(SteelClose, "steel_close") X(LockerOpen, "locker_open") \
    X(LockerClose, "locker_close") X(FridgeOpen, "fridge_open") X(FridgeClose, "fridge_close") \
    X(OvenOpen, "oven_open") X(OvenClose, "oven_close") X(Bin, "bin") X(CarOpen, "car_open") X(Crate, "crate") \
    X(Rummage, "rummage") X(Zip, "zip") X(ItemCloth, "item_cloth") X(ItemBag, "item_bag") X(ItemMetal, "item_metal") \
    X(ItemWood, "item_wood") X(ItemBlade, "item_blade") X(ItemCan, "item_can") X(ItemGlass, "item_glass") \
    X(ItemPlastic, "item_plastic") X(ItemPaper, "item_paper") X(ItemPills, "item_pills") X(ItemAmmo, "item_ammo") \
    X(ItemTape, "item_tape") X(ItemSmall, "item_small") X(ItemFloor, "item_floor") X(UiMove, "ui_move") \
    X(UiClick, "ui_click") X(UiPage, "ui_page") X(FarCreak, "far_creak") X(FarDoor, "far_door") \
    X(FarKnock, "far_knock") X(FarSteps, "far_steps") X(FarDrag, "far_drag") X(FarMetal, "far_metal") \
    X(FarChain, "far_chain") X(FarGroan, "far_groan") X(FarBreath, "far_breath") X(FarScream, "far_scream") \
    X(FarDog, "far_dog") X(FarWolf, "far_wolf") X(FarOwl, "far_owl") X(FarCrow, "far_crow") X(FarGate, "far_gate") \
    X(FarChime, "far_chime") X(FarThunder, "far_thunder") X(FarShot, "far_shot") X(FarGlass, "far_glass") X(Fridge, "fridge") X(Clock, "clock") X(GrandfatherClock, "grandfather_clock") \
    X(Vending, "vending") X(Server, "server") X(Generator, "generator") X(Pump, "pump") X(Heating, "heating") \
    X(AirUnit, "air_unit") X(Drip, "drip") X(LiftRide, "lift_ride")

namespace sound {
enum Id : uint8_t {
#define X(name, text) name,
    SOUND_LIST(X)
#undef X
    Count,
    None = Count
};
constexpr const char *names[Count] = {
#define X(name, text) text,
    SOUND_LIST(X)
#undef X
};
}
struct Noise {
    sound::Id id;
    float x, z;  // In metres, on the storey of the player.
    float power; // From 0 to 1: how hard.
};

// What the foot lands on.
constexpr sound::Id stepSound(int tone, bool running) {
    sound::Id walk = sound::StepConcrete;
    switch (tone) {
    case Lawn: walk = sound::StepGrass; break;
    case Oak: case Parquet: case Walnut: case Rustic: walk = sound::StepWood; break;
    case Tile: case Slate: case WhiteTile: case DarkTile: case Marble: case Terrazzo: walk = sound::StepTile; break;
    case Runner: case Rug: case Mat: case Carpet: case FittedCarpet: case OfficeCarpet: walk = sound::StepCarpet; break;
    case Gravel: walk = sound::StepGravel; break;
    case SteelPlate: walk = sound::StepMetal; break;
    case Dirt: walk = sound::StepDirt; break;
    default: break; // Concrete, paving, asphalt, roofing, epoxy and the plain greys.
    }
    return sound::Id(walk + (running ? sound::RunWood - sound::StepWood : 0));
}
static_assert(sound::RunMetal - sound::RunWood == sound::StepMetal - sound::StepWood, "The same floors, in the same order, walking and running");

// What an item sounds like when it is taken, put away or worn. By what it is made of: new items need no line here
// unless their category is wrong for them.
inline sound::Id itemSound(const ItemType &type) {
    struct Special {
        const char *ids; // Between spaces.
        sound::Id made;
    };
    static constexpr Special specials[] = {
        {" helmet safety_glasses neck_guard shoulder_pads elbow_pads magazine_guard knee_pads shin_guards water bar rice ", sound::ItemPlastic},
        {" beans gas_can ", sound::ItemCan},
        {" bandage gauze wrap blanket towel rope ", sound::ItemCloth},
        {" tourniquet tape ", sound::ItemTape},
        {" antiseptic ", sound::ItemGlass},
        {" splint plank bat timber branch hockey_stick canoe_paddle kayak_paddle crutch cane broom mop club ", sound::ItemWood},
        {" nail ", sound::ItemAmmo},
        {" battery flashlight ", sound::ItemSmall},
        {" knife katana longsword hunting_knife machete ice_pick ", sound::ItemBlade}};
    const std::string id = " " + std::string(type.id) + " ";
    for (const Special &s : specials)
        if (std::string(s.ids).find(id) != std::string::npos)
            return s.made;
    switch (type.category) {
    case Clothing: return sound::ItemCloth;
    case Bag: return sound::ItemBag;
    case Medical: return sound::ItemPills;
    case Tool: case Weapon: return sound::ItemMetal;
    case Ammo: return sound::ItemAmmo;
    default: return sound::ItemSmall;
    }
}
// Opening a piece of furniture that stores items, and closing it. None: nothing to close.
struct LidSounds {
    sound::Id open, close;
};
constexpr LidSounds lidSounds(int kind) {
    switch (kind) {
    case Nightstand: case Desk: case Dresser: case Workstation: case Reception: case Teller: case Dais: case Vanity:
    case BarCounter: case Television:
        return {sound::DrawerOpen, sound::DrawerClose};
    case FileCabinet: case Bench: case ToolChest:
        return {sound::SteelOpen, sound::SteelClose};
    case Lockers: case Switchgear: case Mailboxes: case Safe: case FirstAidBox: case Vending: case Drum:
        return {sound::LockerOpen, sound::LockerClose};
    case Fridge: case DoubleFridge: case ChestFreezer: case WaterCooler:
        return {sound::FridgeOpen, sound::FridgeClose};
    case Stove: case Stove6: case Dishwasher: case Microwave: case Washer: case Dryer: case Copier:
        return {sound::OvenOpen, sound::OvenClose};
    case Bin: case SquareBin: case Dumpster: case CleaningCart:
        return {sound::Bin, sound::None};
    case Car:
        return {sound::CarOpen, sound::CarOpen};
    case Crate:
        return {sound::Crate, sound::None};
    case Shelf: case Rack: case Shelves: case WallShelf: case KitchenShelf: case DisplayCase:
        return {sound::Rummage, sound::None};
    case Archive:
        return {sound::ItemPaper, sound::None};
    case ClothesRack: case Laundry:
        return {sound::ItemCloth, sound::None};
    default:
        return {sound::CupboardOpen, sound::CupboardClose};
    }
}
// What a weapon hits when nobody is in its way: walls, openings and furniture.
inline sound::Id struckSound(const Fixture &o) {
    const int kind = o.piece - 1;
    switch (kind) {
    case Column: case Wall: case Facade: case Fireplace: case Bricks: case CementBags: case Parapet: case Barrier: case BirdBath:
    case Tub: case Toilet: case Pedestal: case Urinal: case Shower:
        return sound::HitWall;
    case Pane:
        return sound::HitGlass;
    case Door:
        return o.visual & glassDoor ? sound::HitGlass : o.visual & fireDoor ? sound::HitMetal : sound::HitWood;
    case Bed: case Single: case Couch: case Couch2: case Couch4: case Armchair: case Ottoman: case Lounger: case Hedge: case Gurney:
    case Laundry: case ClothesRack: case SandPile: case Fern: case Ficus: case Flowers:
        return sound::ItemBag;
    case LiftDoor: case Cabin: case Rail: case Boiler: case Washer: case Dryer: case Dishwasher: case Stove: case Stove6:
    case ServerRack: case Turnstile: case Detector: case Treadmill: case Weights: case BikeRack: case Grill: case Motorcycle: case Bollard:
    case Shutter: case Transformer: case Generator: case Pump: case Tank: case Pipes: case AirUnit: case Scaffold: case Rebar: case Mixer:
    case Barrow: case SafetyRail: case Prop: case PipeStack: case Mast: case RebarColumn: case WoodStove: case Rack: case Dumpster:
    case Car: case Copier:
        return sound::HitMetal;
    default: { // Furniture with a metal lid is metal.
        const sound::Id lid = lidSounds(kind).open;
        return lid == sound::SteelOpen || lid == sound::LockerOpen || lid == sound::FridgeOpen ? sound::HitMetal : sound::HitWood;
    }
    }
}
