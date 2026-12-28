#pragma once
// Internal to the generator of tall buildings: tower.cpp (the plate, the core and the storeys people use),
// tower_base.cpp (street, garages and roof) and tower_site.cpp (a building under construction).
#include "towergen.h"
#include "unit.h"
#include <memory>

// How a building is made, in whole centimetres on the 10 cm grid, everything measured from the north west corner:
//  1. The plate: a rectangle of 34 to 38 by 22 to 24 m with a core in the middle and a corridor around it. The core
//     is the same on every storey: a stairwell at each end, as fire codes ask, four lifts that open on a hall 2.5 m
//     deep on the side of the street, and service rooms behind them.
//  2. What is left around the corridor is cut in slots: one long side whole, or two corners and a middle, and a
//     flank at each short side. Each slot takes a plan of src/units.h: it is laid, furnished and checked alone.
//  3. In a residential building the plan of a slot is the same on every storey, like the pipes of a real one, and
//     only the furniture changes. Offices belong to a different company on each storey.
//  4. Storeys share nothing while they are made, so each one is made on whichever core is free. The result only
//     depends on the kind and the seed.
//  5. Each storey is its own region of the map, two metres or more away from the others (World::levels).
namespace housegen {
struct Plate {
    int flank, north, south; // Depth of the units.
    int W, D;
    Rect core, ring; // ring: the outer edge of the corridor.
    explicit Plate(Rng &rng);
    int hall() const { return core.z1; }
    int lift(int k) const { return core.x0 + 400 + 200 * k; }
};
constexpr int ringWide = 150, hallDeep = 250, coreWide = 1400, coreDeep = 500, liftCount = 4, garages = 2;

// One storey being drawn, from the north west corner of the plate. Walls first and openings after them, whatever the
// order they are asked in. What is put by hand is checked against the rest.
struct Sheet {
    Rng rng;
    World world;
    Rect region;
    std::string title;
    int height = 0;
    std::vector<std::string> base, walls, cuts, things;
    std::vector<Rect> clear; // Ways that stay free.
    Sheet(unsigned seed, int storey, Rect where, const std::string &name);
    void add(const std::string &line);
    void floor(Rect r, const char *material) { base.push_back("floor " + box(r) + " " + material); }
    void paint(Rect r, const char *colour) { base.push_back("paint " + box(r) + " " + colour); }
    static std::string box(Rect r) { return House::four(r.x0, r.z0, r.w(), r.d()); }
    void wall(Kind kind, int x0, int z0, int x1, int z1, int thick = 0);
    // For the lines of the walls that several units share: drawn once, joined.
    void edge(int x0, int z0, int x1, int z1);
    void joinEdges();
    bool door(int x, int z, Side to, bool glass = false); // to: where the leaf opens.
    bool doorway(int x, int z, int width);
    bool window(int x, int z, int width, unsigned look = 0);
    // Furniture. False when the place is taken. loot: what its containers hold.
    bool put(Kind kind, int x, int z, int turn = 0, int width = 0, int depth = 0, int style = -1, Use loot = Storage);
    void well(int x, int z, unsigned lanes);
    bool lift(int x, int z, char side);
    bool ramp(bool down, int x, int z, int turn, int width, int depth);
    // Takes out what cannot be reached from a point, so that every container can be opened.
    void tidy(int x, int z);
    std::string text(int dx, int dz) const;

  private:
    struct Line {
        bool x;
        int at, from, to;
    };
    std::vector<Line> edges;
    struct Thing {
        ObjectId id;
        size_t from, to; // Lines of things.
    };
    std::vector<Thing> placed;
};

struct Slot {
    Rect at;
    Side door;
    int from, to;
    std::array<bool, 4> facade;
    Where where;
    bool mirror;
};
struct Tower {
    int kind;
    unsigned seed;
    Rng rng;
    Plate plate;
    int storeys; // Above the street, with it.
    int taste;
    const char *cladding;
    Tower(int k, unsigned s);
    unsigned seedOf(int storey, int part) const;
    // The places around the corridor. whole: the long side in one piece.
    std::vector<Slot> slots(bool northWhole, bool southWhole) const;
    // The floor, walls, stairs, lifts and service rooms every storey has.
    void addCore(Sheet &s, unsigned lanes, bool lifts, const std::vector<const UnitPlan *> &service);
    Rect lot() const { return {-700, -500, plate.W + 950, plate.D + 1000}; } // The region of the street.
    void addSigns(Sheet &s) const;
    void addCorridor(Sheet &s, const char *floor, const char *paint);
    void addShell(Sheet &s, const std::vector<Slot> &slots);
    // Takes the first plan that works for a slot. False when none did: the place stays empty, with its door.
    bool fill(Sheet &s, const Slot &slot, const std::vector<const UnitPlan *> &plans, bool glass, int colours, unsigned seed);
    // Homes: one shape for all storeys.
    std::vector<std::unique_ptr<Unit>> shapes;
    void designHomes();

    Sheet street();
    Sheet typical(int height);
    Sheet garage(int height);
    Sheet technical();
    Sheet roof();
    Sheet site(int height);
    std::string make(std::atomic<int> *done, std::atomic<int> *total);
};
} // namespace housegen
