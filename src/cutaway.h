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
    // Does the piece, height metres tall, cover floor that the eye sees right now? On screen it hides
    // the ground behind it, towards -X -Z, as far as lean metres per metre of height along each axis.
    // Samples that band at five places across the silhouette and three depths.
    bool hides(const World &world, ObjectId id, float height, float lean) const {
        const auto &o = world.get(id);
        Ground ring[4];
        o.corners(ring);
        // Silhouette ends: the corners furthest apart across the view, along (1, -1).
        Ground a = ring[0], b = ring[0];
        for (auto p : ring) {
            if (p.x - p.z < a.x - a.z)
                a = p;
            if (p.x - p.z > b.x - b.z)
                b = p;
        }
        for (float across : {.05f, .27f, .5f, .73f, .95f})
            for (float depth : {.25f, .55f, .95f}) {
                // Start at the rear edge on this screen column. Moving to the centre line
                // first projects long walls onto unrelated rooms beyond their shadow.
                float sx = a.x + (b.x - a.x) * across, sz = a.z + (b.z - a.z) * across;
                float exit = std::min(sx - o.box.x, sz - o.box.z);
                if (o.turned()) {
                    auto p = o.local(sx, sz);
                    auto distance = [](float v, float half, float dir) {
                        return fabsf(dir) < .00001f ? INFINITY : (v + copysignf(half, dir)) / dir;
                    };
                    exit = std::min(distance(p.x, o.halfW, o.c + o.s), distance(p.z, o.halfD, o.c - o.s));
                }
                float back = exit + height * lean * depth;
                float px = sx - back, pz = sz - back;
                if (px < world.limits.x || pz < world.limits.z || px > world.limits.right || pz > world.limits.front)
                    continue;
                if (contains(px, pz) && world.clearSight(x, z, px, pz))
                    return true;
            }
        return false;
    }
};
