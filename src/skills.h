#pragma once
#include "regions.h"
#include <algorithm>

// What the character learns by doing, with the numbers of Project Zomboid: ten levels, each one asking for more XP,
// and multipliers for talent, books and the world. Efficiency follows
// the mod Efficiency Skill 2 instead. Levels change nothing in the game yet.
namespace skill {
enum { Fitness, Strength, Efficiency, Running, Lightfoot, Nimble, Sneaking, Axe, LongBlunt, ShortBlunt, LongBlade, ShortBlade, Spear, Maintenance,
       Farming, Animals, Carpentry, Carving, Cooking, Electrical, FirstAid, Knapping, Masonry, Metalworking, Mechanics, Pottery,
       Tailoring, Welding, Aiming, Reloading, Fishing, Foraging, Tracking, Trapping, Count };
enum Group { Passive, Agility, Combat, Crafting, Firearm, Survival, Groups };
}
constexpr const char *skillGroups[skill::Groups] = {"PASSIVE", "AGILITY", "COMBAT", "CRAFTING", "FIREARMS", "SURVIVAL"};
struct SkillInfo {
    const char *name;
    skill::Group group; // Skills of a group are together in the table.
    const char *about;
};
constexpr SkillInfo skillTable[skill::Count] = { // Same order as above.
    {"Fitness", skill::Passive, "Stamina and recovery. Train by running."},
    {"Strength", skill::Passive, "Carry weight and strike power. Walk with over half your carrying capacity to train."},
    {"Efficiency", skill::Passive, "Speed of timed actions such as moving items and crafting."},
    {"Running", skill::Agility, "Running speed. Train by running."},
    {"Lightfooted", skill::Agility, "Move quietly. Train by walking while crouched."},
    {"Nimble", skill::Agility, "Move in combat stance. Train by walking in this stance."},
    {"Sneaking", skill::Agility, "Avoid detection."},
    {"Axes", skill::Combat, "Attack with axes."},
    {"Long blunt", skill::Combat, "Attack with bats, crowbars and sledgehammers."},
    {"Short blunt", skill::Combat, "Attack with hammers, pipes and batons."},
    {"Long blades", skill::Combat, "Attack with machetes and swords."},
    {"Short blades", skill::Combat, "Attack with knives."},
    {"Spears", skill::Combat, "Attack with spears."},
    {"Maintenance", skill::Combat, "Keep weapons in working order longer."},
    {"Farming", skill::Crafting, "Plant, tend and harvest crops."},
    {"Animal care", skill::Crafting, "Raise and care for animals."},
    {"Carpentry", skill::Crafting, "Build with wood."},
    {"Carving", skill::Crafting, "Carve wood and bone."},
    {"Cooking", skill::Crafting, "Prepare better meals."},
    {"Electrical", skill::Crafting, "Work with appliances, wiring and generators."},
    {"First aid", skill::Crafting, "Treat wounds."},
    {"Knapping", skill::Crafting, "Make stone tools."},
    {"Masonry", skill::Crafting, "Build with brick and stone."},
    {"Metalworking", skill::Crafting, "Forge metal parts."},
    {"Mechanics", skill::Crafting, "Repair vehicles."},
    {"Pottery", skill::Crafting, "Shape and fire clay."},
    {"Tailoring", skill::Crafting, "Mend and reinforce clothes."},
    {"Welding", skill::Crafting, "Join metal with a torch."},
    {"Aiming", skill::Firearm, "Shoot accurately."},
    {"Reloading", skill::Firearm, "Reload faster."},
    {"Fishing", skill::Survival, "Catch fish."},
    {"Foraging", skill::Survival, "Find food and materials in the wild."},
    {"Tracking", skill::Survival, "Follow animal tracks."},
    {"Trapping", skill::Survival, "Catch small animals."}};
inline int findSkill(const char *name) { // -1 if unknown.
    for (int i = 0; i < skill::Count; i++)
        if (!strcmp(name, skillTable[i].name))
            return i;
    return -1;
}

struct Skills {
    static constexpr int levels = 10;
    struct Study { // Multiplies the XP only while the level being learned is one of these.
        float times = 1;
        uint8_t from = 0, to = 0;
        bool helps(int learning) const { return times != 1 && learning >= from && learning <= to; }
    };
    uint8_t level[skill::Count] = {};
    float xp[skill::Count] = {}; // Of the level being learned.
    uint8_t talent[skill::Count] = {}; // From 0 to 3, given by the profession and traits.
    Study books[skill::Count], magazines[skill::Count];
    float world = 1; // Chosen for the whole game.

    Skills() { level[skill::Fitness] = level[skill::Strength] = 5, level[skill::Efficiency] = 3; }

    // XP from a level to the next one.
    static float needed(int i, int level) {
        constexpr float common[levels] = {75, 150, 300, 750, 1500, 3000, 4500, 6000, 7500, 9000},
                        passive[levels] = {1500, 3000, 6000, 9000, 18000, 30000, 60000, 90000, 120000, 150000},
                        efficiency[levels] = {1000, 2000, 4000, 6000, 12000, 20000, 40000, 60000, 80000, 100000};
        const int at = std::clamp(level, 0, levels - 1); // Named: g++ 12 loses a temporary used as index here.
        return (i == skill::Efficiency ? efficiency : skillTable[i].group == skill::Passive ? passive : common)[at];
    }
    bool full(int i) const { return level[i] >= levels; }
    // Without talent almost everything is learned at a quarter of the pace.
    float natural(int i) const {
        if (i == skill::Fitness || i == skill::Strength)
            return 1;
        constexpr float pace[] = {.25f, 1, 1.33f, 1.66f}, running[] = {1, 1.25f, 1.33f, 1.66f};
        const int at = std::min<int>(talent[i], 3);
        return (i == skill::Running ? running : pace)[at];
    }
    float multiplier(int i) const {
        const int learning = level[i] + 1;
        const float book = books[i].helps(learning) ? books[i].times : 1,
                    magazine = magazines[i].helps(learning) ? magazines[i].times : 1;
        return natural(i) * book * magazine * world;
    }
    // XP of one action, before the multipliers.
    void earn(int i, float amount) {
        if (full(i))
            return;
        xp[i] += amount * multiplier(i);
        while (!full(i) && xp[i] >= needed(i, level[i]))
            xp[i] -= needed(i, level[i]++);
        if (full(i))
            xp[i] = 0;
    }
};
