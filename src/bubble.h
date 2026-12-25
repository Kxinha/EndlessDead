#pragma once
#include "look.h"
#include "world.h"
#include <cmath>

// Cutaway for the diagonal camera, which sits at +X +Z above the ground. Tall pieces whose nearest
// point lies between the character and the camera, within reach, are lowered so they never hide
// the character. The margin beside the body does not grow with the radius: a wall next to it hides nothing.
// The current room can open a wider strip independently of the gaze.
struct Bubble {
    float x, z, reach, low, margin, roomRadius;
    Bubble(float px, float pz, float scale = 1, const Look &look = {})
        : x(px), z(pz), reach(look.cutReach * scale), low(look.cutLow), margin(.45f),
          roomRadius(std::min(look.cutRoom, reach)) {}
    bool covers(const Fixture &o) const {
        if (!(o.flags & Cutaway) || o.rise < low)
            return false;
        auto n = o.nearest(x, z);
        // Camera axis: (1, 1). A small margin keeps the wall the character leans on whole.
        if (n.x + n.z <= x + z + .05f || hypotf(n.x - x, n.z - z) >= reach)
            return false;
        // A wall beside the player can be closer to the camera without covering the body.
        // Project the footprint onto the horizontal screen axis (X - Z) / sqrt(2).
        auto m = o.center();
        float half = o.turned() ? fabsf(o.c - o.s) * o.halfW + fabsf(o.c + o.s) * o.halfD
                                : (o.box.right - o.box.x + o.box.front - o.box.z) * .5f;
        return fabsf((m.x - x) - (m.z - z)) <= half + margin * 1.414214f;
    }
};
