#pragma once
#include "look.h"
#include "world.h"

// Round opening on screen, centred on the body. Objects between it and the camera turn
// clear inside, so the character is never hidden and the rest of each object stays whole.
struct Bubble {
    float x, z, feet; // Centre in projected ground metres, then the ground line of the feet.
    float reach;      // Clear radius after the player's size setting.

    Bubble(float px, float pz, float tilt, float scale = 1, const Look &look = {})
        : x(px), z(pz - look.bubbleMiddle / tilt), feet(pz), reach(look.bubbleClear * scale) {}
    // Is the object in front of the body and drawn over the bubble?
    bool covers(const Fixture &o) const {
        if (!(o.flags & Cutaway) || o.box.x > x + reach || o.box.right < x - reach ||
            o.box.z - o.rise > feet)
            return false;
        return o.nearest(x, feet).z > feet + .02f;
    }
};
