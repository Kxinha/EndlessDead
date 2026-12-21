#pragma once
#include "build.h"
#include "look.h"

// All positions are in metres. Y is relative to the floor, yaw is in radians.
// Each observer supplies its own direction. A sees B says nothing about B seeing A.
struct ActorEyes {
    float x, y, z, yaw;
};

inline bool seesActor(const World &world, ActorEyes from, ActorEyes to, float degrees = Look().sight) {
    float dx = to.x - from.x, dz = to.z - from.z, distance = hypotf(dx, dz);
    if (distance > World::range ||
        dx * sinf(from.yaw) + dz * cosf(from.yaw) < distance * cosf(degrees * .00872664626f))
        return false;
    // The ray can enter above a cabinet and leave below its top, or cross a window sill.
    auto blocks = [&](const Fixture &o, float enter, float leave) {
        float a = from.y + (to.y - from.y) * enter;
        float b = from.y + (to.y - from.y) * leave;
        if (o.piece == Pane + 1)
            return (o.flags & Opaque) || std::min(a, b) <= grid::sillCm * .01f ||
                   std::max(a, b) >= grid::windowTopCm * .01f;
        if (o.piece == Door + 1)
            return (o.flags & Opaque) || std::max(a, b) >= grid::doorCm * .01f;
        return (o.flags & (Opaque | Solid)) && !(o.flags & Glass) && std::min(a, b) <= o.rise;
    };
    return !world.traceFiltered(from.x, from.z, to.x, to.z, Opaque | Solid | Glass | Cutaway, 0, blocks).id;
}
