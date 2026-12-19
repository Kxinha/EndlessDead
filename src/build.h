#pragma once
#include "world.h"

// Universal placement for furniture and buildings. Positions and sizes are whole
// centimetres, independent of floor tiles, so map data stays integer and exact.
enum Kind : uint8_t { Column, Wall, Table, Cabinet, KindCount };
struct Piece {
    const char *name;      // Used by scene files.
    uint16_t width, depth; // Centimetres before rotation.
    float rise;            // Metres.
    unsigned flags;
    bool anyAngle = false; // Buildings stay on right angles.
    uint16_t visual = 0;
    // Furniture that stores items. Empty it before removing it from the world.
    const char *title = "";
    float litres = 0;
    uint16_t opening = 0; // Longest item in centimetres.
};
// Add new furniture here. Collision, sight, shots and cutaway follow from the flags.
constexpr Piece catalog[KindCount] = {
    {"coluna", 100, 100, 1.65f, Solid | Opaque | StopsShot | Cutaway}, // Column
    {"parede", 100, 10, 1.65f, Solid | Opaque | StopsShot | Cutaway},  // Wall
    {"mesa", 150, 75, .6f, Solid | Cutaway, true},                   // Table
    {"armario", 100, 50, 1.5f, Solid | Opaque | StopsShot | Cutaway, true, 0, "Armário", 250, 130}, // Cabinet
};
// Optional alignment for editors: nearest multiple of step, also for negative values.
inline int snap(int cm, int step) { return int(std::floor(float(cm) / step + .5f)) * step; }
// x and z are the minimum corner. Odd turns swap width and depth. A positive width or
// depth replaces the catalog size: one long wall is cheaper than many segments.
inline Fixture makePiece(Kind kind, int x, int z, int turn = 0, int width = 0, int depth = 0) {
    const Piece &p = catalog[kind];
    int w = width > 0 ? width : p.width, d = depth > 0 ? depth : p.depth;
    if (turn & 1)
        std::swap(w, d);
    Fixture item{{x * .01f, z * .01f, (x + w) * .01f, (z + d) * .01f}, p.rise, p.flags, p.visual};
    item.piece = uint8_t(kind + 1);
    return item;
}
inline bool isFree(const World &world, const Fixture &item) {
    // Touching sides are allowed, overlapping ones are not.
    constexpr float gap = .001f;
    bool free = true;
    world.visit(item.box, [&](ObjectId, const Fixture &o) {
        free = free && !((o.flags & Solid) && overlap(item, o, gap));
    });
    return free;
}
// Returns zero when another solid object occupies the space.
inline ObjectId place(World &world, Kind kind, int x, int z, int turn = 0, int width = 0,
                      int depth = 0) {
    auto item = makePiece(kind, x, z, turn, width, depth);
    return isFree(world, item) ? world.add(item) : 0;
}
// x and z are the centre in centimetres. Pieces without anyAngle accept right angles only.
inline ObjectId placeAngled(World &world, Kind kind, int x, int z, float degrees, int width = 0,
                            int depth = 0) {
    const Piece &p = catalog[kind];
    auto item = turnedBox(x * .01f, z * .01f, (width > 0 ? width : p.width) * .01f,
                          (depth > 0 ? depth : p.depth) * .01f, degrees, p.rise, p.flags, p.visual);
    item.piece = uint8_t(kind + 1);
    return (p.anyAngle || !item.turned()) && isFree(world, item) ? world.add(item) : 0;
}
