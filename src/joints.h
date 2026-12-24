#pragma once
#include "world.h"
#include <vector>

// Stretch of the visible long face (+X or +Z) of a wall or opening whose ground in front is inside something
// that casts a shadow: the end of another wall, or tall furniture against it. Sampling the view there gives
// a black strip once the cutaway lowers what covered it, so the face borrows the light from beside it.
struct Joint {
    float lo, hi;       // Along the wall, in metres of the world.
    Ground left, right; // Where the view is sampled instead.
    float margin;       // Metres beside it that borrow the same light.
    bool wall;          // Each half keeps the light and paint of its own side. Furniture blends both.
};
struct Joints {
    struct Span {
        int first = 0, count = 0;
    };
    std::vector<Span> spans; // By object.
    std::vector<Joint> all;
    void build(const World &world); // Once per map: nothing here moves.
    Span of(ObjectId id) const { return id < spans.size() ? spans[id] : Span{}; }
};
