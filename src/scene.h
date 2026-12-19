#pragma once
#include "build.h"
#include "items.h"
#include <string>

// Reads a scene text into an empty world. The format is described in assets/debug.txt.
// Returns an empty text or the first error, with its line.
struct Start {
    float x = 0, z = 0, aim = 0; // Metres and degrees.
};
std::string readScene(const std::string &text, World &world, Start &start, Items *items = nullptr);
