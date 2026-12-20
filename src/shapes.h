#pragma once
#include "health.h"
#include "raylib.h"

// One drawn piece of the human figure. A place of the body may have several.
struct Shape {
    Layer layer;
    uint8_t place;
    uint8_t cell;  // Picture it belongs to: 0 silhouette, 1 behind, 2 in front.
    bool detail;   // Only decoration: not outlined nor pointed at.
    float width;   // Of an open line. Zero is a filled outline.
    Color color;
    std::vector<Vector2> points;
    std::vector<uint16_t> triangles; // Of a filled outline.
    Rectangle box;
};
const std::vector<Shape> &shapes(); // In painting order.
