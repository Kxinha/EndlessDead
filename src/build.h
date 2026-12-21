#pragma once
#include "grid.h"
#include "world.h"

// Universal placement for walls, doors, windows and furniture. Positions and sizes are whole
// centimetres on the 10 cm grid (src/grid.h), so map data stays integer and exact. Heights are real.
enum Kind : uint8_t {
    Column,
    Wall,
    Facade,
    Jamb,
    Door,
    Pane,
    Stairs,
    Steps,
    Table,
    Cabinet,
    Couch,
    Armchair,
    Coffee,
    Television,
    Shelf,
    Fern,
    Bed,
    Single,
    Wardrobe,
    Nightstand,
    Desk,
    Chair,
    Dining,
    Fridge,
    Sink,
    Stove,
    Counter,
    Tub,
    Basin,
    Toilet,
    Washer,
    Bench,
    Rack,
    Crate,
    Boiler,
    Hedge,
    Flowers,
    FloorLamp,
    Console,
    Island,
    Stool,
    SideTable,
    Laundry,
    Dresser,
    Bin,
    ToolChest,
    KindCount
};
struct Piece {
    const char *name;              // Used by scene files.
    uint16_t width, depth, height; // Centimetres before rotation.
    unsigned flags;
    bool anyAngle = false; // Buildings stay on right angles.
    unsigned color = 0x8a8f8c; // Main material, 0xRRGGBB.
    // Furniture that stores items. Empty it before removing it from the world.
    const char *title = "";
    float litres = 0;
    uint16_t opening = 0; // Longest item in centimetres.
};
// Floor materials. Tones below Lawn are plain greys.
enum Surface { Lawn = 241, Oak, Tile, Slate, Runner, Rug, Paving, Concrete, Mat };
constexpr unsigned high = Solid | Opaque | StopsShot | Cutaway, low = Solid;
using grid::ceilingCm;
// Real measures, rounded to the 10 cm grid. Add new furniture here, in the order of Kind.
constexpr Piece catalog[KindCount] = {
    {"column", 100, 100, ceilingCm, high, false, 0x6b7577},
    {"wall", 100, grid::innerCm, ceilingCm, high, false, 0xd8d2c4},
    {"facade", 100, grid::outerCm, ceilingCm, high, false, 0xa86d52},
    {"jamb", grid::frameCm, grid::innerCm, ceilingCm, high, false, 0xe8e2d6},
    {"door", grid::leafCm, grid::innerCm, grid::doorCm, high, false, 0x8a5634},
    {"window", 120, grid::outerCm, ceilingCm, Solid | Glass | Cutaway, false, 0xe8e2d6},
    {"downstairs", 100, 300, 0, low, false, 0x5a4a3c},
    {"upstairs", 100, 300, ceilingCm, low | Cutaway, false, 0x7a6450},
    {"table", 160, 90, 75, Solid | Cutaway, true, 0x9a6a44},
    {"cabinet", 100, 50, 190, high, true, 0x7c6a58, "Cabinet", 250, 130},
    {"sofa", 200, 90, 85, low, false, 0x5d6f7c},
    {"armchair", 80, 80, 85, low, false, 0x7c5d4e},
    {"coffee_table", 100, 50, 45, low, false, 0x7a5236},
    {"tv", 160, 40, 120, low, false, 0x3a3532, "TV stand", 55, 50},
    {"bookcase", 100, 40, 200, high, false, 0x8a6a4a, "Bookcase", 120, 50},
    {"plant", 50, 50, 110, low, false, 0x4f7a43},
    {"bed", 140, 200, 100, low, false, 0xd9d4c8},
    {"single_bed", 90, 200, 100, low, false, 0xc8d0d8},
    {"wardrobe", 160, 60, 220, high, false, 0xa88a68, "Wardrobe", 320, 130},
    {"nightstand", 50, 40, 55, low, false, 0x9a7656, "Nightstand", 15, 32},
    {"desk", 120, 60, 75, low, false, 0xb08c64, "Desk", 45, 38},
    {"chair", 50, 50, 90, low, true, 0x8a6446},
    {"dining_table", 160, 90, 75, low, false, 0x8a5c3a},
    {"fridge", 70, 70, 180, high, false, 0xe4e6e4, "Refrigerator", 280, 60},
    {"sink", 120, 60, 90, low, false, 0xd8d4cc, "Sink cabinet", 80, 50},
    {"stove", 60, 60, 90, low, false, 0xd0d2d0},
    {"counter", 100, 60, 90, low, false, 0xd8d4cc, "Counter", 105, 65},
    {"bathtub", 170, 70, 55, low, false, 0xf0f0ec},
    {"basin", 60, 50, 85, low, false, 0xf0f0ec, "Bathroom cabinet", 38, 35},
    {"toilet", 40, 70, 80, low, false, 0xf0f0ec},
    {"washer", 60, 60, 90, low, false, 0xe8eaea},
    {"workbench", 200, 60, 90, low, false, 0x8a6a48, "Workbench", 185, 110},
    {"shelf", 120, 50, 200, high, false, 0x6a7072, "Shelf", 360, 125},
    {"crate", 100, 60, 60, low, false, 0x9a7a52, "Crate", 150, 115},
    {"boiler", 80, 70, 180, high, false, 0xb8bcbc},
    {"hedge", 100, 50, 100, low, false, 0x3f6a36},
    {"flowerbed", 100, 50, 40, low, false, 0x6a4a34},
    {"lamp", 40, 40, 160, low, false, 0x3a3836},
    {"sideboard", 120, 40, 80, low, false, 0x7a5236, "Sideboard", 75, 70},
    {"island", 160, 90, 90, low, false, 0xd8d4cc, "Island", 120, 70},
    {"stool", 40, 40, 70, low, true, 0x6a4a34},
    {"side_table", 50, 50, 50, low, false, 0x7a5236},
    {"hamper", 50, 40, 60, low, false, 0xb8a078, "Laundry hamper", 52, 65},
    {"dresser", 100, 50, 90, low, false, 0x9a7656, "Dresser", 145, 80},
    {"bin", 30, 30, 50, low, false, 0x5a6266},
    {"tool_cart", 70, 50, 100, low, false, 0xa83a32, "Tool cart", 96, 80},
};
// Optional alignment for editors: nearest multiple of step, also for negative values.
inline int snap(int cm, int step) {
    return int(std::floor(float(cm) / step + .5f)) * step;
}
inline bool isWall(int piece) { return piece == Wall + 1 || piece == Facade + 1; }
// x and z are the minimum corner. Odd turns swap width and depth. A positive width or
// depth replaces the catalog size.
inline Fixture makePiece(Kind kind, int x, int z, int turn = 0, int width = 0, int depth = 0) {
    const Piece &p = catalog[kind];
    int w = width > 0 ? width : p.width, d = depth > 0 ? depth : p.depth;
    if (turn & 1)
        std::swap(w, d);
    Fixture item{{x * .01f, z * .01f, (x + w) * .01f, (z + d) * .01f}, p.height * .01f, p.flags};
    item.piece = uint8_t(kind + 1);
    item.turn = turn & 3;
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
// The landing is outside the lowest tread, along the furniture's local +Z axis.
inline Ground landing(const Fixture &stairs) {
    Ground p = stairs.center();
    if (stairs.turn == 0)
        p.z = stairs.box.front + .67f;
    else if (stairs.turn == 1)
        p.x = stairs.box.x - .67f;
    else if (stairs.turn == 2)
        p.z = stairs.box.z - .67f;
    else
        p.x = stairs.box.right + .67f;
    return p;
}
// Furniture and columns. Returns zero when another solid object occupies the space.
inline ObjectId place(World &world, Kind kind, int x, int z, int turn = 0, int width = 0,
                      int depth = 0) {
    if (kind == Door || kind == Pane || kind == Jamb)
        return 0; // Openings are cut into walls, see addDoor and addWindow.
    auto item = makePiece(kind, x, z, turn, width, depth);
    return isFree(world, item) ? world.add(item) : 0;
}
// x and z are the centre in centimetres. Pieces without anyAngle accept right angles only.
inline ObjectId placeAngled(World &world, Kind kind, int x, int z, float degrees, int width = 0,
                            int depth = 0) {
    const Piece &p = catalog[kind];
    if (kind <= Steps)
        return 0;
    auto item = turnedBox(x * .01f, z * .01f, (width > 0 ? width : p.width) * .01f,
                          (depth > 0 ? depth : p.depth) * .01f, degrees, p.height * .01f, p.flags);
    item.piece = uint8_t(kind + 1);
    item.turn = int(std::round(degrees / 90)) & 3;
    return (p.anyAngle || !item.turned()) && isFree(world, item) ? world.add(item) : 0;
}
// A wall lies centred on a grid line from (x0, z0) to (x1, z1), both ends extended by half its
// thickness, so corners close and crossing walls overlap. Walls may overlap each other, never
// furniture. Returns zero for a slanted or empty line.
inline ObjectId addWall(World &world, Kind kind, int x0, int z0, int x1, int z1, int thick = 0) {
    if (!isWall(kind + 1) || (x0 != x1 && z0 != z1) || (x0 == x1 && z0 == z1))
        return 0;
    float t = (thick > 0 ? thick : catalog[kind].depth) * .005f;
    Fixture item{{std::min(x0, x1) * .01f - t, std::min(z0, z1) * .01f - t, std::max(x0, x1) * .01f + t,
                  std::max(z0, z1) * .01f + t},
                 catalog[kind].height * .01f, catalog[kind].flags};
    item.piece = uint8_t(kind + 1);
    item.turn = x0 == x1;
    bool free = true;
    world.visit(item.box, [&](ObjectId, const Fixture &o) {
        free = free && (isWall(o.piece) || !(o.flags & Solid) || !overlap(item, o, .001f));
    });
    return free ? world.add(item) : 0;
}
// Removes width centimetres of the wall that runs through the point (x, z), centred on it, and
// returns the bounds of the gap. Fails (empty box) when no single wall crosses the whole gap.
inline Box cutWall(World &world, int x, int z, int width, Kind &kind, bool &turned) {
    float px = x * .01f, pz = z * .01f, half = width * .005f;
    ObjectId found = 0;
    world.visit({px, pz, px, pz}, [&](ObjectId id, const Fixture &o) {
        bool along = o.turn ? o.box.z <= pz - half && o.box.front >= pz + half
                            : o.box.x <= px - half && o.box.right >= px + half;
        if (isWall(o.piece) && along)
            found = id;
    });
    if (!found)
        return {};
    Fixture wall = world.get(found);
    kind = Kind(wall.piece - 1);
    turned = wall.turn;
    world.remove(found);
    Box gap = wall.box, before = wall.box, after = wall.box;
    if (wall.turn) {
        gap.z = before.front = pz - half;
        gap.front = after.z = pz + half;
    } else {
        gap.x = before.right = px - half;
        gap.right = after.x = px + half;
    }
    for (Box b : {before, after})
        if (b.right - b.x > .001f && b.front - b.z > .001f) {
            wall.box = b;
            world.add(wall);
        }
    return gap;
}
// visual keeps the kind of the wall around the opening, for its lintel and sill.
inline Fixture openingPiece(Kind kind, Box b, bool turned, Kind wall) {
    Fixture item{b, catalog[kind].height * .01f, catalog[kind].flags};
    item.piece = uint8_t(kind + 1);
    item.visual = uint16_t(wall + 1);
    item.turn = turned;
    return item;
}
// A door centred on (x, z) inside a wall: a 100 cm opening with two fixed 10 cm jambs and the
// 80 x 210 cm leaf, all as thick as the wall. Only the leaf opens. Returns the leaf.
inline ObjectId addDoor(World &world, int x, int z) {
    Kind kind;
    bool turned;
    Box g = cutWall(world, x, z, grid::doorWidthCm, kind, turned);
    if (g.right <= g.x)
        return 0;
    float f = grid::frameCm * .01f;
    Box a = g, b = g, leaf = g;
    if (turned) {
        a.front = leaf.z = g.z + f;
        b.z = leaf.front = g.front - f;
    } else {
        a.right = leaf.x = g.x + f;
        b.x = leaf.right = g.right - f;
    }
    world.add(openingPiece(Jamb, a, turned, kind));
    world.add(openingPiece(Jamb, b, turned, kind));
    return world.add(openingPiece(Door, leaf, turned, kind));
}
// A fixed window centred on (x, z) inside a wall. Sight passes, reach and motion do not.
inline ObjectId addWindow(World &world, int x, int z, int width = 0) {
    Kind kind;
    bool turned;
    Box g = cutWall(world, x, z, width > 0 ? width : catalog[Pane].width, kind, turned);
    return g.right > g.x ? world.add(openingPiece(Pane, g, turned, kind)) : 0;
}
