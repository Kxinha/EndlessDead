#pragma once
// Internal to the house generator: shared by housegen.cpp, house_place.cpp and house_rooms.cpp.
#include "build.h"
#include "items.h"
#include "plans.h"
#include "scene.h"
#include "simulation.h"
#include "stance.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cmath>
#include <functional>
#include <random>
#include <vector>
#include "housegen.h"


// How a house is made, all in whole centimetres on the 10 cm grid (rooms on the 50 cm floor grid):
//  1. A plan of src/plans.h: one or two storeys, some with a basement. Sizes are drawn inside the ranges of the
//     plan, then the drawing is mirrored and turned. The street side is always +Z or +X, in view of the camera,
//     and stairs always climb away from it. Every storey uses the same grid, so the flights line up.
//  2. Walls between different rooms, facades around them, and the openings listed by the plan: doors near a
//     corner, so that the walls stay free for furniture, and framed openings 3 to 5 doors wide between the
//     living room and the kitchen or dining room.
//  3. Windows on outside walls, with a budget per room by its use and area: none in closets, one in small rooms.
//  4. Furniture by room, by cost: every spot of every wall gets a price for the things people avoid (a bed under
//     a window or on the wall of the door, a sofa across the way through) and the cheapest that fits stays.
//     Each piece keeps the floor in front of it clear: NKBA kitchen guidelines ask 107 cm for a work aisle and
//     91 cm for walkways, designers 61 to 91 cm around beds and 91 cm around dining tables. Halls keep 120 cm
//     beside any piece. After each group a flood fill checks that a lane 76 cm wide joins every door and stair
//     landing of the floor, and that the body reaches every container and curtain. A group that breaks it is
//     taken out.
//  5. Colours: paint and floors by room, furniture variants (props.cpp) from the scene text. Items by
//     container: food in the kitchen, medicine in the bathroom, clothes in bedrooms, tools in the basement.
// The text then goes through readScene. Invalid layouts are retried with a deterministic seed.
namespace housegen {
struct Rng {
    uint32_t s;
    explicit Rng(unsigned seed) : s(seed * 2654435761u ^ 0x9e3779b9u) {
        if (!s)
            s = 1;
        for (int i = 0; i < 8; i++)
            next();
    }
    uint32_t next() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
    int below(int n) { return n > 0 ? int(next() % unsigned(n)) : 0; }
    int range(int lo, int hi, int step) { return hi <= lo ? lo : lo + below((hi - lo) / step + 1) * step; }
    bool chance(int percent) { return below(100) < percent; }
    template <class T, size_t N> T pick(const T (&list)[N]) { return list[below(int(N))]; }
};
struct Rect {
    int x0, z0, x1, z1;
    int w() const { return x1 - x0; }
    int d() const { return z1 - z0; }
    bool overlaps(const Rect &o) const { return x0 < o.x1 && o.x0 < x1 && z0 < o.z1 && o.z0 < z1; }
    Rect grow(int a) const { return {x0 - a, z0 - a, x1 + a, z1 + a}; }
    int gap(const Rect &o) const { // Distance along the axis that separates them the most.
        return std::max({o.x0 - x1, x0 - o.x1, o.z0 - z1, z0 - o.z1, 0});
    }
};
// Room uses. DiningRoom and LaundryRoom: Dining and Laundry are pieces of furniture (build.h).
// From OpenOffice on, only in tall buildings (src/unit.h).
enum Use { Living, DiningRoom, Kitchen, Bedroom, Master, Office, Bath, Powder, LaundryRoom, Closet, Hall, Workshop, Storage,
           OpenOffice, Meeting, Boss, Duo, Break, Servers, CopyRoom, Front, Files, Passage, Men, Women, Janitor, Electrical,
           Waste, Gym, Party, Washers, Cafeteria, Hearing, Tellers, Lobby, Shop, MailRoom, Cell, Security, Classroom, FirstAid,
           Substation, Generators, Pumps, Maintenance, Machines, UseCount };
enum Side { North, East, South, West }; // -Z, +X, +Z, -X of a room.
constexpr Side opposite(Side s) { return Side((s + 2) % 4); }
constexpr bool alongX(Side s) { return s == North || s == South; }
struct Opening {
    Side side;
    int line, at, width; // Wall axis, centre along the wall and width.
    bool passage;        // Door or doorway, else window.
    ObjectId pane = 0;
};
// A straight stretch of wall of a room seen from inside: t runs along it (x or z), n goes into the room, from
// 10 cm off the axis. Pieces with their back on it turn to face the room (quarter turns of build.h: 0 faces +Z).
struct Frame {
    Side side;
    int line, a, b;
    int other = -1; // The room behind it, or -1 outdoors.
    int start() const { return a + 10; }
    int end() const { return b - 10; }
    int length() const { return b - a - 20; }
    int turn() const { return side == North ? 0 : side == South ? 2 : side == West ? 3 : 1; }
    // The quarter turn, relative to turn(), that faces towards +t or -t.
    int facing(int way) const {
        int absolute = alongX(side) ? (way > 0 ? 3 : 1) : (way > 0 ? 0 : 2);
        return (absolute - turn()) & 3;
    }
    Rect map(int t0, int n0, int t1, int n1) const {
        switch (side) {
        case North: return {t0, line + 10 + n0, t1, line + 10 + n1};
        case South: return {t0, line - 10 - n1, t1, line - 10 - n0};
        case West: return {line + 10 + n0, t0, line + 10 + n1, t1};
        default: return {line - 10 - n1, t0, line - 10 - n0, t1};
        }
    }
};
struct Space {
    Use use;
    char letter;
    int tiles = 0; // Of 50 cm, without the stairs.
    Rect box{};    // Bounds of the wall axes.
    std::vector<Opening> openings;
    std::vector<std::array<int, 2>> spots; // Stair landings, that must stay reachable.
    float area() const { return tiles * .25f; }
};
constexpr int storeys = houseStoreys;
enum Way : char { Free, Through, Flight }; // Of a tile: furniture may stand on it, way through, stairs.
// One storey: a grid of 50 cm tiles from (x0, z0), with the room of each one.
struct Floor {
    int x0 = 0, z0 = 0, w = 0, d = 0;
    std::vector<int> room;
    std::vector<char> way;
    std::vector<char> stack; // Tiles of a % cell: the basement flight under the one going up.
    std::vector<Space> spaces;
    std::vector<std::string> text;
    Rect region{};
    std::vector<Rect> clear, bodies; // Floor that stays walkable, and what stands on it.
    int at(int i, int j) const { return i < 0 || j < 0 || i >= w || j >= d ? -1 : room[j * w + i]; }
    char wayAt(int i, int j) const { return i < 0 || j < 0 || i >= w || j >= d ? char(Free) : way[j * w + i]; }
};
inline Rect frontZone(Rect f, int turn, int c) {
    switch (turn & 3) {
    case 0: return {f.x0, f.z1, f.x1, f.z1 + c};
    case 1: return {f.x0 - c, f.z0, f.x0, f.z1};
    case 2: return {f.x0, f.z0 - c, f.x1, f.z0};
    default: return {f.x1, f.z0, f.x1 + c, f.z1};
    }
}
struct Placed {
    ObjectId id;
    int storey;
    size_t line, body, zones; // Sizes before it, to take it out again.
    bool container;
};
// Loot: item, most units, chance in percent. One roll per line.
struct Loot {
    const char *item;
    int most, chance;
};
inline std::vector<std::string> split(const char *text) {
    std::vector<std::string> list(1);
    for (const char *c = text; *c; ++c)
        if (*c == ' ')
            list.emplace_back();
        else
            list.back() += *c;
    if (list.back().empty())
        list.pop_back();
    return list;
}

struct House {
    Rng rng;
    const Plan &plan;
    bool basement;
    World world;
    Floor floors[storeys];
    std::vector<Placed> placed;
    Rect lot{}, home{};
    Side street = South;
    Opening frontDoor{};
    bool entrance = false, complete = true;
    bool wide; // Larger kitchen appliances.
    // For the units of tall buildings: outer sides without windows, glass doors, and the colours of a kind of
    // furniture when all of it matches (minus one leaves them to the scene).
    bool blind[4] = {}, glassy = false, tight = false; // tight: no free floor beside a toilet, in stalls.
    bool working = false; // Not a home: bare windows in its store and machine rooms, and furniture along its corridors.
    std::array<int16_t, KindCount> tones;
    std::vector<std::array<int, 2>> gates; // Doors to the corridor: what is reached from any of them is reached.
    House(unsigned seed, const Plan &p, bool under) : rng(seed), plan(p), basement(under && p.cellar) {
        tones.fill(-1);
        rng.next(); // Keep the 0.5 layout sequence after retiring the cabinet lottery.
        wide = rng.chance(35);
    }

    Floor &here() { return floors[world.level]; }
    const Floor &here() const { return floors[world.level]; }
    void line(const std::string &text) { here().text.push_back(text); }
    static std::string num(int v) { return std::to_string(v); }
    static std::string four(int a, int b, int c, int d) { return num(a) + " " + num(b) + " " + num(c) + " " + num(d); }
    void floor(Rect r, const char *material) { line("floor " + four(r.x0, r.z0, r.w(), r.d()) + " " + material); }

    // ---- Plan ----
    static Use useOf(char c);
    std::vector<int> sizes(const char *text);
    void lay();
    void enter(int n) { world.selectLevel(n); }

    // ---- Walls and openings ----
    // Every stretch of the walls of a room, cut where the room behind changes if apart. Stairs have none.
    std::vector<Frame> frames(int room, bool apart = false) const;
    void addWalls();
    // Whether the flight on a tile goes up from this storey. A basement and an upper flight can stand side by side.
    bool climbs(int i, int j) const;
    struct Step {
        int storey;
        Rect cell;
        bool up;
        int host;
        bool stacked = false; // Shares its cell with the other flight of the ground floor (stackFlights).
    };
    std::vector<Step> steps;
    // Finds the flights of every storey. The two letters may touch, so each one is a block of 3 x 7 tiles.
    void findSteps();
    void addSteps();
    void addCellarDoor();
    Space *spaceOf(char letter);
    static int doorDepth(const Space &s) { return s.use == Closet ? 80 : s.use == Bath || s.use == Powder ? 90 : 110; }
    // Records an opening on both sides and keeps the floor in front of it free.
    void open(int room, const Frame &f, int at, int width, bool leaf);
    // Whether an opening on a wall stays clear of the ones already there.
    bool apart(int room, const Frame &f, int at, int width);
    std::vector<std::string> openings;
    void link(char a, char b, char type);
    static int tile(int cm) { return cm < 0 ? (cm - 49) / 50 : cm / 50; }
    static std::string point(const Frame &f, int at) {
        return alongX(f.side) ? num(at) + " " + num(f.line) : num(f.line) + " " + num(at);
    }
    static char letterOf(Side s) { return "nesw"[s]; }
    // here: the leaf opens into the room of the frame, not into the one behind.
    bool cutDoor(const Frame &f, int at, bool here = true);
    // Whether a door between two rooms opens into the first: into the more private one, never into a passage.
    static bool opensInto(const Space &a, const Space &b);
    // A door never opens against the stairs.
    bool blocked(const Frame &f, int at);
    void outsideDoor(char letter, bool front);
    void addLinks(const char *links);
    // One window in a small room, none in a closet. Larger rooms get more, on different walls first.
    int windowBudget(const Space &s) const;
    // The same facade can span several rooms. Measure between opening edges, not centres.
    bool windowFits(const Frame &f, int at, int width) const;
    void addWindows();
    void build(int n);

    // ---- Furniture ----
    // Whether a footprint, 10 cm away from every wall axis, lies in the room. Furniture also avoids the ways through.
    bool holds(int room, const Rect &r, bool body) const;
    int indexOf(const Space &s) const { return int(&s - here().spaces.data()); }
    static bool any(const std::vector<Rect> &list, const Rect &r) {
        return std::any_of(list.begin(), list.end(), [&](const Rect &o) { return o.overlaps(r); });
    }
    bool atWindow(const Space &room, const Rect &r, int depth = 40) const;
    int doorGap(const Space &room, const Rect &r) const;
    // One piece by its corner and quarter turn, with clearance centimetres of free floor in front.
    ObjectId putAt(Kind kind, const Space &room, int x, int z, int turn, int clearance, int width = 0, int depth = 0);
    // The same against a wall: t along it, n away from it, relative quarter turns from facing the room.
    ObjectId put(Kind kind, const Space &room, const Frame &f, int t, int n, int relative, int clearance, int width = 0, int depth = 0) {
        const int w = width ? width : catalog[kind].width, d = depth ? depth : catalog[kind].depth;
        Rect r = relative & 1 ? f.map(t, n, t + d, n + w) : f.map(t, n, t + w, n + d);
        return putAt(kind, room, r.x0, r.z0, f.turn() + relative, clearance, width, depth);
    }
    void undo();
    void fill(Kind kind, Use use);
    // Two floods over the rooms of the floor, doors open, from the first passage. The wide one, a lane of 76 cm,
    // must touch every passage and every stair landing. The one of the body, every curtain and every container.
    bool reachable();
    // What reachable() found when it last said yes: the pieces it knew, the free cells of 10 cm, where the lane and
    // the body get, and a place from which a hand gets to each window and to each container.
    struct Reach {
        int level = -1;
        size_t count = 0, others = 0; // Of placed, and the objects that are not in it.
        std::vector<char> free, lane, body;
        std::vector<std::array<int, 2>> windows; // In centimetres.
        std::vector<int> pieces;
    } last;
    static int tileOf(int cm, int step) { return cm < 0 ? -1 : cm / step; }
    // Keeps the pieces placed since mark while the floor stays walkable, or takes them all out.
    bool keep(size_t mark);
    // Every spot of every wall for a piece, the cheapest first. cost gets the wall, the place along it and the
    // footprint, and returns a price in centimetres, or a negative one to skip it.
    struct Spot {
        Frame f;
        int t, cost;
    };
    template <class Cost> std::vector<Spot> spotsFor(const Space &room, int width, int depth, Cost cost) {
        std::vector<Spot> list;
        for (auto &f : frames(indexOf(room)))
            for (int t = f.start(); t + width <= f.end(); t += 10) {
                int c = cost(f, t, f.map(t, 0, t + width, depth));
                if (c >= 0)
                    list.push_back({f, t, c + rng.below(30)});
            }
        std::stable_sort(list.begin(), list.end(), [](const Spot &a, const Spot &b) { return a.cost < b.cost; });
        return list;
    }
    template <class Cost> bool best(Kind kind, const Space &room, int clearance, Cost cost, int width = 0, int depth = 0) {
        int tries = 0;
        for (auto &s : spotsFor(room, width ? width : catalog[kind].width, depth ? depth : catalog[kind].depth, cost)) {
            size_t mark = placed.size();
            if (put(kind, room, s.f, s.t, 0, 0, clearance, width, depth) && keep(mark))
                return true;
            if (placed.size() == mark && ++tries > 400)
                break;
        }
        return false;
    }
    static int edge(const Frame &f, int t, int width) { return std::min(t - f.start(), f.end() - t - width); }
    static int off(const Frame &f, int t, int width) { return abs(2 * t + width - f.start() - f.end()) / 2; }
    // Usual prices: in a corner, or in the middle of the wall.
    bool corner(Kind kind, const Space &room, int clearance, int width = 0);
    bool middle(Kind kind, const Space &room, int clearance, int width = 0);

    // ---- Rooms ----
    // Fit a rug to the exposed floor after furnishing.
    void rug(const Space &room);
    // The head on a wall without windows, away from the door, nightstands beside it, a walkway around it.
    bool bed(const Space &room, bool two);
    void desk(const Space &room);
    void bedroom(const Space &room);
    void office(const Space &room);
    // Same footprint and loot. Keep the layout random sequence unchanged.
    Kind binModel() const {
        Rng choice = rng;
        return choice.chance(50) ? Bin : SquareBin;
    }
    // Across the end of the room. Only half of its front stays free, on the side of the door: the toilet or the
    // basin stand right beside the other half, as in any small bathroom.
    bool tub(const Space &room);
    // Extend the vanity or worktop along its wall before considering a separate run.
    bool extendCounter(const Space &room, size_t first, bool bath);
    // Keep the toilet near the middle of a wall. Fit a real sink before optional storage.
    void bath(const Space &room);
    void laundry(const Space &room);
    void closet(const Space &room);
    // ---- Kitchen ----
    // Cabinets run along a wall from one free end to the other: the sink under the window, the fridge at the end,
    // the stove between counters. What does not fit goes on the wall around the corner.
    struct Module {
        Kind kind;
        int width;
    };
    // The longest free stretch of a wall for cabinets, 60 cm deep with the aisle in front.
    void freeRun(const Space &room, const Frame &f, int &a, int &b);
    bool counterAt(const Space &room, const Frame &f, int t, int width);
    // Lays the modules tightly between a and b, filling with counters. The sink looks for the window.
    bool run(const Space &room, const Frame &f, int a, int b, const std::vector<Module> &modules);
    bool cabinets(const Space &room);
    void kitchen(const Space &room, bool eatIn);
    // An island with aisles all around and two stools on one side.
    bool island(const Space &room);
    // A table with chairs on its long sides, where the room leaves the most space around it: 80 cm to walk
    // behind the chairs, or 50 in a small room. Six, four or two seats, the largest that fits.
    bool table(const Space &room, bool small);
    void dining(const Space &room);
    // ---- Living room ----
    // Free distance from a wall to the far side of the room, over a stretch of it.
    int depthAt(const Space &room, const Frame &f, int t0, int t1) const;
    // Whether there is wall behind a stretch, and not a part of the room that goes on past a corner.
    bool backed(const Space &room, const Frame &f, int t0, int t1) const;
    // Whether the way through crosses a rectangle.
    bool crossed(const Rect &r) const;
    // The sofa faces the TV across a coffee table, the group in one part of the room without the way through
    // between them: the sofa against the wall, or floating in a deep room with a walkway behind.
    bool sofaSet(const Space &room);
    // Armchairs at the ends of the coffee table, turned to it, a side table and a lamp by the sofa, and a rug.
    void around(const Space &room, const Frame &f, int t, int w, bool floating, int tableAt, int ld);
    void living(const Space &room, bool eatIn);
    // A side table next to the piece placed at an index, on the same wall.
    void beside(const Space &room, size_t index);
    void hall(const Space &room);
    void furnish();
    // ---- The life of a room, src/house_decor.cpp, after all the furniture so that it never moves any ----
    // Hangs a piece on a free stretch of wall, over low furniture, if possible above one of the kinds.
    bool mount(Kind kind, const Space &room, std::initializer_list<Kind> over = {});
    // Stands something on a counter, at its right or left end.
    bool onCounter(Kind kind, const Space &room, bool right);
    void hood(const Space &room);
    // One more piece on the floor against a wall, only where nothing else loses its way.
    bool extra(Kind kind, const Space &room, int clearance, bool centred = false, std::initializer_list<Kind> by = {});
    ObjectId attach(Kind kind, const Space &room, const Rect &r, int turn, int width = 0);
    std::vector<ObjectId> inRoom(const Space &room) const;
    void decorate();
    void dress(const Space &room);
    void yardThings();
    // What a room cannot be without. Returns the letter of the first room that misses something.
    std::string missing() const;

    // ---- Finishes and yard ----
    // The room as rectangles of the floor grid: rows that repeat join.
    std::vector<Rect> pieces(int room) const;
    void colours();
    // Everything on the ground is measured from the front door towards the street, on the 50 cm floor grid.
    Rect towards(int t0, int n0, int t1, int n1) const {
        return street == South ? Rect{t0, frontDoor.line + n0, t1, frontDoor.line + n1} : Rect{frontDoor.line + n0, t0, frontDoor.line + n1, t1};
    }
    void yard();
    void yardProps();
    std::string text() const;
    bool make();
};
bool lit(const World &loaded);
// What is inside a piece of furniture, as lines for the scene. One roll per kind of item.
void stock(Rng &rng, Kind kind, Use use, const std::function<void(const std::string &)> &line);
} // namespace housegen
