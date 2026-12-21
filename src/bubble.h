#pragma once
#include "look.h"
#include "world.h"
#include <cmath>

// Cutaway for the diagonal camera, which sits at +X +Z above the ground. Tall pieces whose nearest
// point lies between the character and the camera, within reach, are lowered so they never hide
// the character or the floor it sees. The ones behind it stay whole and show the faces it sees.
struct Bubble {
    float x, z, reach, low;
    Bubble(float px, float pz, float scale = 1, const Look &look = {})
        : x(px), z(pz), reach(look.cutReach * scale), low(look.cutLow) {}
    bool covers(const Fixture &o) const {
        if (!(o.flags & Cutaway) || o.rise < low)
            return false;
        auto n = o.nearest(x, z);
        // Camera axis: (1, 1). A small margin keeps the wall the character leans on whole.
        return n.x + n.z > x + z + .05f && hypotf(n.x - x, n.z - z) < reach;
    }
};
