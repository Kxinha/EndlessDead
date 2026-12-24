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
    Wardrobe4,
    Wardrobe6,
    Shelves,
    Couch2,
    Couch4,
    OvalCoffee,
    SquareSide,
    DoubleFridge,
    Stove6,
    Dishwasher,
    UpperSink,
    UpperCounter,
    UpperBasin,
    DoubleBasin,
    BathCounter,
    Pedestal,
    SquareBin,
    Shower,
    CounterCorner,
    UpperCorner,
    Rail,
    Arch,
    KindCount
};
constexpr bool applianceFinish(int kind) {
    return kind == Fridge || kind == DoubleFridge || kind == Stove || kind == Stove6 ||
           kind == Dishwasher || kind == Washer || kind == Boiler || kind == Bin || kind == SquareBin;
}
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
// Floor materials, in the order of their names in scene files (surfaceNames) and of their photos
// (src/decor.cpp). Tones below Lawn are plain greys.
enum Surface { Lawn = 241, Oak, Tile, Slate, Runner, Rug, Paving, Concrete, Mat, Parquet, Walnut, Rustic, WhiteTile,
               DarkTile, Carpet, Gravel, FittedCarpet, SurfaceEnd };
constexpr const char *surfaceNames[] = {"grass",  "wood",    "tile",   "slate",  "runner",     "rug",
                                        "stone",  "concrete", "mat",   "parquet", "walnut",    "rustic",
                                        "white_tile", "dark_tile", "carpet", "gravel", "fitted_carpet"};
static_assert(sizeof(surfaceNames) / sizeof(*surfaceNames) == SurfaceEnd - Lawn, "one name per surface");
inline bool outdoors(int tone) { return tone == Lawn || tone == Paving || tone == Gravel; }
constexpr unsigned high = Solid | Opaque | StopsShot | Cutaway, low = Solid;
// Units with a wall cabinet above: the counter is open to the eyes, so they cast no shadow on the walls beside.
constexpr unsigned hung = high & ~Opaque;
using grid::ceilingCm;
// Real measures, rounded to the 10 cm grid. Add new furniture here, in the order of Kind.
constexpr Piece catalog[KindCount] = {
    {"column", 100, 100, ceilingCm, high, false, 0x6b7577},
    {"wall", 100, grid::innerCm, ceilingCm, high, false, 0xd8d2c4},
    {"facade", 100, grid::outerCm, ceilingCm, high, false, 0xa86d52},
    {"jamb", grid::frameCm, grid::innerCm, ceilingCm, high, false, 0xe8e2d6},
    {"door", grid::leafCm, grid::innerCm, grid::doorCm, high, false, 0x8a5634},
    {"window", 120, grid::outerCm, ceilingCm, Solid | Glass | Cutaway, false, 0xe8e2d6},
    // Stairs are walked on: only their railings (Rail, added with them) are solid. See flight below.
    {"downstairs", 100, 300, 0, 0, false, 0x5a4a3c},
    {"upstairs", 100, 300, grid::storeyCm, Cutaway, false, 0x7a6450},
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
    {"stove", 60, 60, 90, low, false, 0xd0d2d0, "Oven", 50, 45},
    {"counter", 100, 60, 90, low, false, 0xd8d4cc, "Counter", 105, 65},
    {"bathtub", 170, 70, 55, low, false, 0xf0f0ec},
    {"basin", 60, 50, 85, low, false, 0xf0f0ec, "Bathroom cabinet", 38, 35},
    {"toilet", 40, 70, 80, low, false, 0xf0f0ec},
    {"washer", 60, 60, 90, low, false, 0xe8eaea, "Washing machine", 55, 35},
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
    {"bin", 30, 30, 50, low, false, 0x5a6266, "Trash bin", 22, 28},
    {"tool_cart", 70, 50, 100, low, false, 0xa83a32, "Tool cart", 96, 80},
    {"wardrobe4", 240, 60, 220, high, false, 0xa88a68, "Wardrobe", 480, 130},
    {"wardrobe6", 320, 60, 220, high, false, 0xa88a68, "Wardrobe", 640, 130},
    {"shelves", 120, 40, 180, high, false, 0xa88a68, "Shelves", 140, 80},
    {"sofa2", 150, 90, 85, low},
    {"sofa4", 270, 90, 85, low},
    {"oval_coffee", 120, 60, 42, low},
    {"square_side", 50, 50, 55, low},
    {"fridge2", 100, 70, 190, high, false, 0xa88a68, "Refrigerator", 450, 70},
    {"stove6", 90, 60, 90, low, false, 0xd0d2d0, "Large oven", 80, 65},
    {"dishwasher", 60, 60, 90, low, false, 0xa88a68, "Dishwasher", 55, 50},
    {"sink_upper", 120, 60, 215, hung, false, 0xa88a68, "Sink cabinet", 165, 50},
    {"counter_upper", 100, 60, 215, hung, false, 0xa88a68, "Counter", 180, 65},
    {"basin_upper", 60, 50, 215, hung, false, 0xa88a68, "Bathroom cabinet", 62, 35},
    {"double_basin", 140, 50, 85, low, false, 0xf0f0ec, "Double vanity", 90, 45},
    {"bath_counter", 90, 50, 85, low, false, 0xf0f0ec, "Bathroom cabinet", 60, 40},
    {"pedestal_sink", 60, 50, 85, low, false, 0xf0f0ec},
    {"square_bin", 30, 30, 50, low, false, 0x5a6266, "Trash bin", 22, 28},
    {"shower", 90, 90, 210, Solid | Cutaway, false, 0xfafaf8},
    {"counter_corner", 60, 60, 90, low, false, 0xa88a68},
    {"corner_upper", 60, 60, 215, hung, false, 0xa88a68},
    {"railing", 10, 100, 100, low, false, 0x5a4636},
    // The lintel over a doorway without a leaf (addDoorway). The body walks under it, so it is not solid.
    {"archway", 100, grid::innerCm, ceilingCm, Cutaway, false, 0xe8e2d6},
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
inline bool isStairs(int piece) { return piece == Stairs + 1 || piece == Steps + 1; }
inline bool isFree(const World &world, const Fixture &item) {
    // Touching sides are allowed, overlapping ones are not. Stairs are walked on, but nothing stands on them.
    constexpr float gap = .001f;
    bool free = true;
    world.visit(item.box, [&](ObjectId, const Fixture &o) {
        free = free && !((o.flags & Solid || isStairs(o.piece) || o.piece == Arch + 1) && overlap(item, o, gap));
    });
    return free;
}
// Stairs: one flight seen from both floors. The piece of the upper one (downstairs) goes down from its entry, the
// front edge along local +Z, towards the back. The piece of the lower one (upstairs) goes up from its own entry. Placed
// half a turn apart, they are the same flight: a point on one is the point of the other moved by the
// difference of their centres. Walking past the middle of the flight changes the floor (Simulation::climb).
constexpr float flightRise = grid::storeyCm * .01f;
constexpr float railCm = 10; // Railings take this much of each side and of the back of the flight.
// Fractions of the piece: u across its width, v from the back (0) to the entry (1). Outside is below 0 or above 1.
inline Ground stairLocal(const Fixture &s, float x, float z) {
    float fx = (x - s.box.x) / (s.box.right - s.box.x), fz = (z - s.box.z) / (s.box.front - s.box.z);
    switch (s.turn & 3) {
    case 1: return {fz, 1 - fx};
    case 2: return {1 - fx, 1 - fz};
    case 3: return {1 - fz, fx};
    }
    return {fx, fz};
}
// The inverse: a rectangle of the piece in those fractions, as world bounds.
inline Box stairPart(const Fixture &s, float u0, float v0, float u1, float v1) {
    auto at = [&](float u, float v) {
        float fx = u, fz = v;
        switch (s.turn & 3) {
        case 1: fx = 1 - v, fz = u; break;
        case 2: fx = 1 - u, fz = 1 - v; break;
        case 3: fx = v, fz = 1 - u; break;
        }
        return Ground{s.box.x + (s.box.right - s.box.x) * fx, s.box.z + (s.box.front - s.box.z) * fz};
    };
    Ground a = at(u0, v0), b = at(u1, v1);
    return {std::min(a.x, b.x), std::min(a.z, b.z), std::max(a.x, b.x), std::max(a.z, b.z)};
}
// Share of the way down, from 0 at the entry of the upper floor to 1 at the entry of the lower one. Negative when off it.
inline float flightDepth(const Fixture &s, float x, float z) {
    Ground l = stairLocal(s, x, z);
    if (l.x < 0 || l.x > 1 || l.z < 0 || l.z > 1)
        return -1;
    return s.piece == Steps + 1 ? l.z : 1 - l.z;
}
// Solid railings on both sides and at the back of the flight, inside its footprint. tag goes to the high byte
// of the railing's visual (see stackFlights).
inline void addRails(World &world, ObjectId stairs, bool back = true, uint16_t tag = 0) {
    const Fixture s = world.get(stairs);
    float wide = s.turn & 1 ? s.box.front - s.box.z : s.box.right - s.box.x;
    float deep = s.turn & 1 ? s.box.right - s.box.x : s.box.front - s.box.z;
    float side = railCm * .01f / wide, depth = railCm * .01f / deep;
    const Box parts[] = {stairPart(s, 0, 0, side, 1), stairPart(s, 1 - side, 0, 1, 1), stairPart(s, side, 0, 1 - side, depth)};
    for (int i = 0; i < (back ? 3 : 2); ++i) {
        Fixture rail{parts[i], catalog[Rail].height * .01f, catalog[Rail].flags};
        rail.piece = Rail + 1;
        rail.turn = s.turn;
        rail.visual = uint16_t(s.piece | tag << 8); // The flight it belongs to, for the drawing.
        world.add(rail);
    }
}
// Stacked flights: on the ground floor the basement flight runs under the one going up, in the same footprint
// and half a turn from it. The one going up is entered from the street side, the one going down from behind
// (Simulation::climb picks by where the body came in). Neither keeps its back railing, which would close the
// entry of the other. Both keep their side railings; those of the basement flight (tag 1) draw only the shaft.
inline bool stacked(const Fixture &s) { return isStairs(s.piece) && (s.visual & 1); }
inline ObjectId stackPartner(const World &world, const Fixture &item) {
    ObjectId found = 0;
    constexpr float e = .001f;
    world.visit(item.box, [&](ObjectId id, const Fixture &o) {
        if (isStairs(o.piece) && o.piece != item.piece && o.turn == ((item.turn + 2) & 3) && fabsf(o.box.x - item.box.x) < e &&
            fabsf(o.box.z - item.box.z) < e && fabsf(o.box.right - item.box.right) < e && fabsf(o.box.front - item.box.front) < e)
            found = id;
    });
    return found;
}
inline void stackFlights(World &world, ObjectId a, ObjectId b) {
    std::vector<ObjectId> rails;
    world.visit(world.get(a).box, [&](ObjectId id, const Fixture &o) {
        if (o.piece == Rail + 1 && (o.visual & 255) == world.get(a).piece)
            rails.push_back(id);
    });
    for (ObjectId id : rails)
        world.remove(id);
    for (ObjectId id : {a, b}) {
        world.setVisual(id, 1);
        addRails(world, id, false, world.get(id).piece == Stairs + 1);
    }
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
    if (kind == Door || kind == Pane || kind == Jamb || kind == Rail || kind == Arch)
        return 0; // Openings are cut into walls, see addDoor and addWindow. Railings come with stairs.
    auto item = makePiece(kind, x, z, turn, width, depth);
    const ObjectId partner = kind == Stairs || kind == Steps ? stackPartner(world, item) : 0;
    if (!partner && !isFree(world, item))
        return 0;
    ObjectId id = world.add(item);
    if (partner)
        stackFlights(world, partner, id);
    else if (kind == Stairs || kind == Steps)
        addRails(world, id);
    return id;
}
// x and z are the centre in centimetres. Pieces without anyAngle accept right angles only.
inline ObjectId placeAngled(World &world, Kind kind, int x, int z, float degrees, int width = 0,
                            int depth = 0) {
    const Piece &p = catalog[kind];
    if (kind <= Steps || kind >= Rail)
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
        free = free && (isWall(o.piece) || (!(o.flags & Solid) && !isStairs(o.piece) && o.piece != Arch + 1) || !overlap(item, o, .001f));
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
// An opening without a leaf, width centimetres centred on (x, z): a 10 cm jamb on each side and a lintel at
// the height of the doors, for open plans between rooms. Returns false when no single wall spans it.
inline bool addDoorway(World &world, int x, int z, int width) {
    Kind kind;
    bool turned;
    Box g = cutWall(world, x, z, width, kind, turned);
    if (g.right <= g.x)
        return false;
    float f = grid::frameCm * .01f;
    Box a = g, b = g, over = g;
    if (turned) {
        a.front = over.z = g.z + f;
        b.z = over.front = g.front - f;
    } else {
        a.right = over.x = g.x + f;
        b.x = over.right = g.right - f;
    }
    world.add(openingPiece(Jamb, a, turned, kind));
    world.add(openingPiece(Jamb, b, turned, kind));
    world.add(openingPiece(Arch, over, turned, kind));
    world.passages.push_back(g);
    return true;
}
constexpr uint16_t sashWindow = 4; // Pane visual bit above the wall kind.
// A fixed window starts with open curtains. Closing them adds Opaque without changing collision.
inline ObjectId addWindow(World &world, int x, int z, int width = 0, bool sash = false) {
    Kind kind;
    bool turned;
    Box g = cutWall(world, x, z, width > 0 ? width : catalog[Pane].width, kind, turned);
    if (g.right <= g.x)
        return 0;
    auto pane = openingPiece(Pane, g, turned, kind);
    if (sash)
        pane.visual |= sashWindow;
    return world.add(pane);
}

// The generator tests curtain access with the same selection rule used by the interaction prompt.
inline ObjectId nearbyOpening(const World &world, float x, float z, bool indoors) {
    // Allow reaching a curtain across a sofa. Doors keep their original reach.
    float best = 1.8f;
    ObjectId found = 0;
    world.visit({x - best, z - best, x + best, z + best}, [&](ObjectId id, const Fixture &o) {
        if (o.piece != Door + 1 && !(indoors && o.piece == Pane + 1))
            return;
        auto p = o.nearest(x, z);
        if (o.piece == Pane + 1) {
            // Aim inside the frame so the adjoining wall does not block a sideways reach.
            if (o.turn)
                p.z += (o.center().z - p.z) * .1f;
            else
                p.x += (o.center().x - p.x) * .1f;
        }
        float distance = hypotf(p.x - x, p.z - z);
        if (o.piece == Door + 1 && distance >= 1.25f)
            return;
        if (distance < best && world.clearReach(x, z, p.x, p.z, id))
            found = id, best = distance;
    });
    return found;
}
