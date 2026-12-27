#pragma once
#include "world.h"
#include <vector>

// Stretch of the visible long face (+X or +Z) of a wall or opening whose ground in front is inside the end
// of another wall. Sampling the view there gives a black strip once the cutaway lowers what covered it, so
// the face borrows the light from beside it.
struct Joint {
    float lo, hi;       // Along the wall, in metres of the world.
    Ground left, right; // Where each half samples the view, and the paint, instead.
    float margin;       // Metres beside it that borrow the same light.
};
// Stretch of the same long face with one kind of skirting: a wall is one object and may pass several rooms.
struct Skirt {
    float lo, hi; // Along the wall, in metres of the world.
    bool white;   // Smooth white PVC instead of wood.
};
struct Joints {
    struct Span {
        int first = 0, count = 0;           // In all.
        int skirtFirst = 0, skirtCount = 0; // In skirts.
    };
    std::vector<Span> spans; // By object.
    std::vector<Joint> all;
    std::vector<Skirt> skirts;
    void build(const World &world); // Once per map: nothing here moves.
    void addSkirts(const World &world);
    Span of(ObjectId id) const { return id < spans.size() ? spans[id] : Span{}; }
};
