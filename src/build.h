#pragma once
#include "world.h"

// Universal placement for furniture and buildings. Positions and sizes are whole
// centimetres, independent of floor tiles, so map data stays integer and exact.
enum Kind : uint8_t { Column, Wall, Table, Cabinet, Plaster, Gallery, Brick, Pane, Door, Stairs, Steps, Couch, Armchair,
                     Coffee, Television, Shelf, Fern, Bed, Wardrobe, Nightstand, Desk, Chair, Dining,
                     Fridge, Sink, Stove, Counter, Tub, Basin, Toilet, Washer, Bench, Rack, Crate, Boiler,
                     Hedge, Flowers, KindCount };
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
enum Surface { Lawn = 241, Oak, Tile, Slate, Runner, Rug, Paving, Concrete, Mat };
constexpr unsigned high = Solid | Opaque | StopsShot | Cutaway;
constexpr Piece catalog[KindCount] = {
    {"coluna", 100, 100, 1.65f, Solid | Opaque | StopsShot | Cutaway}, // Column
    {"parede", 100, 10, 1.65f, Solid | Opaque | StopsShot | Cutaway},  // Wall
    {"mesa", 150, 75, .6f, Solid | Cutaway, true},                   // Table
    {"armario", 100, 50, 1.5f, Solid | Opaque | StopsShot | Cutaway, true, 0, "Armário", 250, 130}, // Cabinet
    {"reboco", 100, 18, 1.95f, high},
    {"galeria", 100, 18, 1.95f, high},
    {"tijolo", 100, 18, 1.95f, high},
    {"janela", 180, 18, 1.95f, Solid | Glass | Cutaway},
    {"porta", 115, 18, 1.95f, high},
    {"descer", 135, 255, 0, Solid},
    {"subir", 135, 255, 1.1f, Solid | Cutaway},
    {"sofa", 246, 94, .77f, Solid},
    {"poltrona", 95, 87, .74f, Solid},
    {"centro", 130, 62, .35f, Solid},
    {"tv", 165, 48, 1.08f, Solid, false, 0, "Rack da TV", 55, 50},
    {"estante", 122, 40, 1.56f, high, false, 0, "Estante", 120, 50},
    {"planta", 58, 58, .76f, Solid},
    {"cama", 192, 215, .47f, Solid},
    {"roupeiro", 155, 58, 1.66f, high, false, 0, "Guarda-roupa", 320, 130},
    {"criado", 52, 48, .54f, Solid, false, 0, "Mesa de cabeceira", 15, 32},
    {"escrivaninha", 150, 65, .82f, Solid, false, 0, "Escrivaninha", 45, 38},
    {"cadeira", 48, 49, .52f, Solid},
    {"jantar", 164, 92, .59f, Solid},
    {"geladeira", 84, 75, 1.54f, high, false, 0, "Geladeira", 280, 60},
    {"pia", 130, 68, .79f, Solid, false, 0, "Gabinete da pia", 80, 50},
    {"fogao", 80, 68, .79f, Solid},
    {"balcao", 98, 68, .79f, Solid, false, 0, "Balcão", 105, 65},
    {"banheira", 182, 85, .56f, Solid},
    {"lavatorio", 87, 60, .72f, Solid, false, 0, "Armário do banheiro", 38, 35},
    {"vaso", 54, 73, .58f, Solid},
    {"lavadora", 75, 70, .78f, Solid},
    {"bancada", 215, 70, 1.45f, Solid, false, 0, "Bancada de ferramentas", 185, 110},
    {"prateleira", 165, 54, 1.56f, high, false, 0, "Prateleira", 360, 125},
    {"caixa", 80, 70, .59f, Solid, false, 0, "Caixote", 150, 115},
    {"caldeira", 98, 86, 1.65f, high},
    {"cerca_viva", 200, 55, .54f, Solid},
    {"canteiro", 180, 48, .25f, Solid},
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
