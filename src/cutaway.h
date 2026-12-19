#pragma once
#include "vision.h"
#include <cmath>

// Coordinates are in ground metres, with the camera on the positive Z side.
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
        return false;
    }
};
