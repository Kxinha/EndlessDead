#pragma once
#include <string>

// Procedural houses: the same seed always gives the same house, as a scene text in the format of
// assets/debug.txt, which readScene loads like the handmade ones. Plan, rooms, doors, windows, floors, paint,
// furniture with clearances taken from real layouts, items, the yard and, sometimes, a basement.
// The rules are described at the top of src/housegen.cpp.
std::string generateHouse(unsigned seed);
// "random" or "random:SEED" as a scene name: the seed, or a new one from the clock. False for other names.
bool randomScene(const std::string &name, unsigned &seed);
