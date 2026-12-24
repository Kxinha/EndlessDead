#pragma once
#include <atomic>
#include <string>

// Procedural tall buildings, 30 to 40 storeys above the street, two of garage, one of machines and a roof: the same
// kind and seed always give the same building, as a scene text like the houses (src/housegen.h). The rules are at
// the top of src/tower.h.
enum BuildingKind { Commercial, Residential, Government, Construction, BuildingKinds };
extern const char *const buildingNames[BuildingKinds]; // "commercial"... as in "building:commercial:42".
// done: storeys finished so far out of total, for a progress bar. Both may be null.
std::string generateBuilding(int kind, unsigned seed, std::atomic<int> *done = nullptr, std::atomic<int> *total = nullptr);
// "building:KIND" or "building:KIND:SEED". Without a seed, one from the clock. False for other names.
bool buildingScene(const std::string &name, int &kind, unsigned &seed);
