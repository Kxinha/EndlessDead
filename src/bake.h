#pragma once
#include "build.h"
#include "raylib.h"

// The still pictures of a storey: its floor, the paint of its walls and the daylight in it. Made once, on any
// thread and on every core, from a world that does not change meanwhile. Only pixels: Room sends them to the card.
struct Baked {
    Image floor{}, paint{}, light{};
};
// packed: the floor in the compressed format of the card, eight times smaller, with its own reduced copies.
Baked bakeStorey(const World &world, int level, bool lit, bool packed = false);
