#pragma once
#include "vision.h"
#include <cmath>

// Leaning over an item can put the projected eyes inside a wall or beyond a thin door.
// Keep both the visibility mask and the cutaway on the player's side, two mask texels clear.
inline Ground sightOrigin(const World &world, float x, float z, float fx, float fz, float reach) {
    constexpr float margin = .065f;
    auto hit = world.trace(x, z, x + fx * (reach + margin), z + fz * (reach + margin), Opaque);
    if (hit.id)
        reach = std::max(0.f, hit.distance - margin);
    return {x + fx * reach, z + fz * reach};
}

// Coordinates are in ground metres. The camera looks from the corner at +X +Z (Vision::pitch).
struct GroundView {
    float x, z, fx, fz;
    float edge = cosf(Look().sight / 2 * DEG2RAD); // Cosine of half the field of view.
    bool contains(float px, float pz) const {
        float u = px - x, v = pz - z;
        return u * fx + v * fz >= edge * hypotf(u, v);
    }
    bool sees(const World &world, ObjectId id) const {
        const auto &o = world.get(id);
        auto test = [&](float a, float c) { return contains(a, c) && world.clearSight(x, z, a, c, id); };
        auto close = o.nearest(x, z);
        if (test(close.x, close.z))
            return true;
        Ground corners[4];
        o.corners(corners);
        for (auto p : corners)
            if (test(p.x, p.z))
                return true;
        // At a flush joint both corners can belong to the neighbouring wall.
        // A ray to the middle of the near face still sees a narrow jamb.
        if (world.house && !o.turned()) {
            Ground m = o.center();
            if ((z < o.box.z || z > o.box.front) && test(m.x, close.z))
                return true;
            if ((x < o.box.x || x > o.box.right) && test(close.x, m.z))
                return true;
        }
        return false;
    }
};
