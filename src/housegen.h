#pragma once
#include <string>
#include <vector>

// Procedural houses: the same seed always gives the same house, as a scene text in the format of
// assets/debug.txt, which readScene loads like the handmade ones. Plan, rooms, doors, windows, floors, paint,
// furniture with clearances taken from real layouts, items, the yard and, sometimes, an upper floor and a
// basement. The plans are in src/plans.h and the rules are described at the top of src/housegen.cpp.
struct HouseInfo { // What was built, for the tests.
    struct Room {
        char letter;    // Of src/plans.h, as a capital.
        int storey;     // World::levels.
        float area;     // Between wall axes, in square metres, without the stairs.
        int windows, passages;
    };
    struct Way { // The middle of a floor tile that is a hall or the way through a room.
        float x, z;
        int storey;
        bool hall;
    };
    std::string plan;
    std::vector<Room> rooms;
    std::vector<Way> ways;
};
// plan: an index of src/plans.h, or negative to let the seed choose. basement: 0 without, 1 with, negative as well.
std::string generateHouse(unsigned seed, HouseInfo *info = nullptr, int plan = -1, int basement = -1);
int housePlans();
bool planHasBasement(int plan), planHasUpper(int plan);
// "random" or "random:SEED" as a scene name: the seed, or a new one from the clock. False for other names.
bool randomScene(const std::string &name, unsigned &seed);
