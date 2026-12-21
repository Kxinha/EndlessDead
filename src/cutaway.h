#pragma once
#include "vision.h"
#include <cmath>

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
        auto m = o.center();
        for (float across : {.05f, .27f, .5f, .73f, .95f})
            for (float depth : {.25f, .55f, .95f}) {
                // From the silhouette line through the centre, then back behind the piece.
                float sx = a.x + (b.x - a.x) * across, sz = a.z + (b.z - a.z) * across;
                float lift = (m.x + m.z - sx - sz) / 2; // Moves the point onto the centre line.
                float back = height * lean * depth + std::max(o.box.right - o.box.x, o.box.front - o.box.z) / 2;
                float px = sx + lift - back, pz = sz + lift - back;
                if (px < world.limits.x || pz < world.limits.z || px > world.limits.right || pz > world.limits.front)
                    continue;
                if (contains(px, pz) && world.clearSight(x, z, px, pz))
                    return true;
            }
        return false;
    }
};
