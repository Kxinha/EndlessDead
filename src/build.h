#pragma once
#include "world.h"

// Universal placement for furniture and buildings. Positions and sizes are whole
// centimetres, independent of floor tiles, so map data stays integer and exact.
enum Kind : uint8_t {
    Column,
    Wall,
    Table,
    Cabinet,
    Plaster,
    Gallery,
    Brick,
    Pane,
    Door,
    Stairs,
    Steps,
    Couch,
    Armchair,
    Coffee,
    Television,
    Shelf,
    Fern,
    Bed,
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
    Jamb,
    FloorLamp,
    Console,
    Island,
    Stool,
    SideTable,
    Laundry,
    Dresser,
    RecordPlayer,
    CoatRack,
    Radiator,
    Planter,
    Bin,
    ToolChest,
    Porch,
    Hooks,
    PrepCounter,
    KindCount
};
struct Piece {
    const char *name;      // Used by scene files.
    uint16_t width, depth; // Centimetres before rotation.
    float rise;            // Projected metres along the floor, used by the obstacle shader.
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
// The orthographic camera sees one metre of depth as tilt, and one metre of height as back.
// The first two debug pieces retain the original material and projection.
constexpr float groundTilt = .59f;
constexpr float cameraBack = .807403244977f; // sqrt(1 - tilt * tilt)
constexpr int ceilingCm = 260, doorCm = 210, jambCm = 10;
constexpr float riseCm(int cm) {
    return cm * .01f * cameraBack / groundTilt;
}
constexpr Piece catalog[KindCount] = {
    {"coluna", 100, 100, 1.65f, Solid | Opaque | StopsShot | Cutaway}, // Column
    {"parede", 100, 10, 1.65f, Solid | Opaque | StopsShot | Cutaway},  // Wall
    {"mesa", 150, 75, riseCm(75), Solid | Cutaway, true},              // Table
    {"armario", 100, 50, riseCm(190), Solid | Opaque | StopsShot | Cutaway, true, 0, "Armário", 250,
     130}, // Cabinet
    {"reboco", 100, 18, riseCm(ceilingCm), high},
    {"galeria", 100, 18, riseCm(ceilingCm), high},
    {"tijolo", 100, 18, riseCm(ceilingCm), high},
    {"janela", 180, 18, riseCm(ceilingCm), Solid | Glass | Cutaway},
    {"porta", 80, 18, riseCm(doorCm), high},
    {"descer", 135, 355, riseCm(0), Solid},
    {"subir", 135, 355, riseCm(ceilingCm), Solid},
    {"sofa", 246, 94, riseCm(85), Solid},
    {"poltrona", 95, 87, riseCm(89), Solid},
    {"centro", 130, 62, riseCm(66), Solid},
    {"tv", 165, 48, riseCm(156), Solid, false, 0, "Rack da TV", 55, 50},
    {"estante", 122, 40, riseCm(205), high, false, 0, "Estante", 120, 50},
    {"planta", 58, 58, riseCm(142), Solid},
    {"cama", 175, 205, riseCm(105), Solid},
    {"roupeiro", 155, 58, riseCm(228), high, false, 0, "Guarda-roupa", 320, 130},
    {"criado", 52, 48, riseCm(108), Solid, false, 0, "Mesa de cabeceira", 15, 32},
    {"escrivaninha", 150, 65, riseCm(130), Solid, false, 0, "Escrivaninha", 45, 38},
    {"cadeira", 48, 49, riseCm(91), Solid},
    {"jantar", 164, 92, riseCm(111), Solid},
    {"geladeira", 84, 75, riseCm(186), high, false, 0, "Geladeira", 280, 60},
    {"pia", 130, 68, riseCm(126), Solid, false, 0, "Gabinete da pia", 80, 50},
    {"fogao", 80, 68, riseCm(178), Solid},
    {"balcao", 98, 68, riseCm(144), Solid, false, 0, "Balcão", 105, 65},
    {"banheira", 182, 85, riseCm(92), Solid},
    {"lavatorio", 87, 60, riseCm(201), Solid, false, 0, "Armário do banheiro", 38, 35},
    {"vaso", 54, 73, riseCm(82), Solid},
    {"lavadora", 75, 70, riseCm(116), Solid},
    {"bancada", 215, 70, riseCm(186), Solid, false, 0, "Bancada de ferramentas", 185, 110},
    {"prateleira", 165, 54, riseCm(195), high, false, 0, "Prateleira", 360, 125},
    {"caixa", 80, 70, riseCm(68), Solid, false, 0, "Caixote", 150, 115},
    {"caldeira", 98, 86, riseCm(225), high},
    {"cerca_viva", 200, 55, riseCm(90), Solid},
    {"canteiro", 180, 48, riseCm(56), Solid},
    {"batente", jambCm, 18, riseCm(ceilingCm), high},
    {"luminaria", 45, 45, riseCm(164), Solid},
    {"aparador", 145, 42, riseCm(157), Solid, false, 0, "Aparador", 75, 70},
    {"ilha", 172, 80, riseCm(122), Solid, false, 0, "Ilha", 120, 70},
    {"banqueta", 40, 40, riseCm(64), Solid},
    {"lateral", 55, 55, riseCm(86), Solid},
    {"cesto", 50, 50, riseCm(73), Solid, false, 0, "Cesto de roupa", 52, 65},
    {"comoda", 110, 49, riseCm(122), Solid, false, 0, "Cômoda", 145, 80},
    {"vitrola", 142, 48, riseCm(133), Solid, false, 0, "Móvel de som", 62, 48},
    {"cabideiro", 63, 52, riseCm(185), Solid},
    {"radiador", 108, 24, riseCm(78), Solid},
    {"floreira", 105, 43, riseCm(98), Solid},
    {"lixeira", 38, 38, riseCm(64), Solid},
    {"ferramentas", 88, 52, riseCm(117), Solid, false, 0, "Carrinho de ferramentas", 96, 80},
    {"fachada", 320, 18, riseCm(ceilingCm), high},
    {"chaves", 100, 18, riseCm(ceilingCm), high},
    {"preparo", 98, 68, riseCm(130), Solid, false, 0, "Balcão", 105, 65},
};
// Optional alignment for editors: nearest multiple of step, also for negative values.
inline int snap(int cm, int step) {
    return int(std::floor(float(cm) / step + .5f)) * step;
}
// x and z are the minimum corner. Odd turns swap width and depth. A positive width or
// depth replaces the catalog size: one long wall is cheaper than many segments.
inline Fixture makePiece(Kind kind, int x, int z, int turn = 0, int width = 0, int depth = 0) {
    const Piece &p = catalog[kind];
    int w = width > 0 ? width : p.width, d = depth > 0 ? depth : p.depth;
    if (turn & 1)
        std::swap(w, d);
    Fixture item{{x * .01f, z * .01f, (x + w) * .01f, (z + d) * .01f}, p.rise, p.flags, p.visual};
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
// Returns zero when another solid object occupies the space.
inline ObjectId place(World &world, Kind kind, int x, int z, int turn = 0, int width = 0,
                      int depth = 0) {
    auto item = makePiece(kind, x, z, turn, width, depth);
    if (kind == Door) {
        // A door's scene coordinate is the start of the two-tile module.
        // Only the leaf moves. Both posts still block motion, sight and reach when open.
        constexpr int leaf = catalog[Door].width;
        int d = catalog[Door].depth;
        if ((width && width != leaf + 2 * jambCm) || (depth && depth != d) ||
            !isFree(world, makePiece(Door, x, z, turn, leaf + 2 * jambCm)))
            return 0;
        int dx = turn & 1 ? 0 : 1, dz = turn & 1 ? 1 : 0;
        world.add(makePiece(Jamb, x, z, turn));
        world.add(makePiece(Jamb, x + (leaf + jambCm) * dx, z + (leaf + jambCm) * dz, turn));
        return world.add(makePiece(Door, x + jambCm * dx, z + jambCm * dz, turn));
    }
    return isFree(world, item) ? world.add(item) : 0;
}
// x and z are the centre in centimetres. Pieces without anyAngle accept right angles only.
inline ObjectId placeAngled(World &world, Kind kind, int x, int z, float degrees, int width = 0,
                            int depth = 0) {
    const Piece &p = catalog[kind];
    auto item = turnedBox(x * .01f, z * .01f, (width > 0 ? width : p.width) * .01f,
                          (depth > 0 ? depth : p.depth) * .01f, degrees, p.rise, p.flags, p.visual);
    item.piece = uint8_t(kind + 1);
    if (kind == Door)
        return 0; // Use the complete framed module via place().
    item.turn = int(std::round(degrees / 90)) & 3;
    return (p.anyAngle || !item.turned()) && isFree(world, item) ? world.add(item) : 0;
}
