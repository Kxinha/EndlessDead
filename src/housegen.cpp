#include "housegen.h"
#include "build.h"
#include "items.h"
#include "scene.h"
#include "stance.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <charconv>
#include <random>
#include <vector>

// How a house is made, all in whole centimetres on the 10 cm grid (rooms on the 50 cm floor grid):
//  1. A footprint of 9 to 15 by 8.5 to 12.5 m on a lot with a front yard (+Z, where the player starts), a back yard
//     and hedges. One of two plans common in single storey homes, mirrored at random: a hallway across the
//     house with the living room, kitchen and dining in front and the bedrooms and baths behind, or a hallway
//     from front to back with the social rooms on one side and the private ones on the other.
//  2. Every room opens on the hallway (door, or a doorway in open plans); the front door opens on the living
//     room or the hallway. Windows on outside walls, sized by room.
//  3. Furniture by room, as real layouts do: beds with their head on a wall and nightstands, sofa facing the
//     TV with the coffee table, dining set in the middle, kitchen runs along walls, bathroom fixtures. Each
//     piece keeps the floor in front of it clear: NKBA kitchen guidelines ask 107 cm for a work aisle and
//     91 cm for walkways, designers 61 to 91 cm around beds and 91 cm around dining tables. The body here is
//     64 cm wide (stanceTable), with extra room at doors and landings. After each room a flood fill with the real body
//     radius checks that every door and every container of the room can still be reached; a piece that
//     breaks it is taken out.
//  4. Colours: paint and floors by room, furniture variants (props.cpp) from the scene text. Items by
//     container: food in the kitchen, medicine in the bathroom, clothes in bedrooms, tools in the basement.
//  5. Sometimes a basement, reached by stairs in the living room, with a workshop and storage or laundry.
// The text then goes through readScene; invalid layouts are retried with a deterministic seed.
namespace {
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
    bool within(const Rect &o) const { return x0 >= o.x0 && z0 >= o.z0 && x1 <= o.x1 && z1 <= o.z1; }
    Rect grow(int a) const { return {x0 - a, z0 - a, x1 + a, z1 + a}; }
};
// Room uses. DiningRoom and LaundryRoom: Dining and Laundry are pieces of furniture (build.h).
enum Use { Living, DiningRoom, Kitchen, Bedroom, Master, Bath, LaundryRoom, Hall, Workshop, Storage };
enum Side { North, East, South, West }; // -Z, +X, +Z, -X of a room.
struct Opening {
    Side side;
    int at, width; // Centre along the wall and width.
    bool passage;  // Door or doorway, else window.
    ObjectId pane = 0;
};
struct Space {
    Use use;
    Rect r; // Wall centre lines.
    std::vector<Opening> openings;
    std::vector<std::array<int, 2>> spots; // More places that must stay reachable, as stair landings.
    bool below = false;                     // In the basement.
    Rect inner() const { return {r.x0 + 10, r.z0 + 10, r.x1 - 10, r.z1 - 10}; }
};
// A wall of a room seen from inside: t runs along it (x or z), n goes into the room. Pieces with their back
// on it turn to face the room (quarter turns of build.h: 0 faces +Z).
struct WallFrame {
    Side side;
    Rect in;
    int start() const { return side == North || side == South ? in.x0 : in.z0; }
    int end() const { return side == North || side == South ? in.x1 : in.z1; }
    int depth() const { return side == North || side == South ? in.d() : in.w(); }
    int turn() const { return side == North ? 0 : side == South ? 2 : side == West ? 3 : 1; }
    Rect map(int t0, int n0, int t1, int n1) const {
        switch (side) {
        case North: return {t0, in.z0 + n0, t1, in.z0 + n1};
        case South: return {t0, in.z1 - n1, t1, in.z1 - n0};
        case West: return {in.x0 + n0, t0, in.x0 + n1, t1};
        default: return {in.x1 - n1, t0, in.x1 - n0, t1};
        }
    }
};
Rect frontZone(Rect f, int turn, int c) {
    switch (turn & 3) {
    case 0: return {f.x0, f.z1, f.x1, f.z1 + c};
    case 1: return {f.x0 - c, f.z0, f.x0, f.z1};
    case 2: return {f.x0, f.z0 - c, f.x1, f.z0};
    default: return {f.x1, f.z0, f.x1 + c, f.z1};
    }
}
struct Placed {
    ObjectId id;
    size_t line, body, zones; // Sizes before it, to take it out again.
    bool container;
};
// Loot: item, most units, chance in percent. One roll per line.
struct Loot {
    const char *item;
    int most, chance;
};

struct House {
    Rng rng;
    World world;
    std::vector<std::string> ground, under, *out = &ground;
    std::vector<Rect> clear, bodies; // Floor that stays walkable, and what stands on it.
    std::vector<Placed> placed;
    std::vector<Space> spaces;
    Rect lot{}, home{}, cellar{};
    int frontDoor = 0;
    bool entrance = false;
    bool hasBasement = false;
    int stairsTurn = -1;
    explicit House(unsigned seed) : rng(seed) {}

    void line(const std::string &text) { out->push_back(text); }
    static std::string num(int v) { return std::to_string(v); }
    void floor(Rect r, const char *material) {
        line("floor " + num(r.x0) + " " + num(r.z0) + " " + num(r.w()) + " " + num(r.d()) + " " + material);
    }

    // ---- Furniture ----
    ObjectId put(Kind kind, const Space &room, const WallFrame &f, int t, int n, int relative, int clearance,
                 int width = 0, int depth = 0) {
        const Piece &p = catalog[kind];
        int w = width ? width : p.width, d = depth ? depth : p.depth;
        int turn = (f.turn() + relative) & 3;
        Rect r = relative & 1 ? f.map(t, n, t + d, n + w) : f.map(t, n, t + w, n + d);
        Rect in = room.inner();
        if (!r.within(in))
            return 0;
        for (auto &c : clear)
            if (c.overlaps(r))
                return 0;
        Rect zone = frontZone(r, turn, clearance);
        if (clearance) {
            if (!zone.within(in))
                return 0;
            for (auto &b : bodies)
                if (b.overlaps(zone))
                    return 0;
        }
        // Tall pieces (wardrobes, bookcases, the fridge) never stand in front of a window.
        if (p.height > 150)
            for (auto &o : room.openings)
                if (!o.passage) {
                    WallFrame wf{o.side, in};
                    Rect band = wf.map(o.at - o.width / 2 - 10, 0, o.at + o.width / 2 + 10, 30);
                    if (band.overlaps(r))
                        return 0;
                }
        size_t lines = out->size(), body = bodies.size(), zones = clear.size();
        ObjectId id = place(world, kind, r.x0, r.z0, turn, width, depth);
        if (!id)
            return 0;
        bodies.push_back(r);
        if (clearance)
            clear.push_back(zone);
        std::string text = "furniture " + std::string(p.name) + " " + num(r.x0) + " " + num(r.z0) + " " + num(turn);
        if (width || depth)
            text += " " + num(w) + " " + num(d);
        line(text);
        placed.push_back({id, lines, body, zones, p.litres > 0});
        if (p.litres > 0)
            fill(kind, room.use);
        return id;
    }
    void undo() {
        Placed p = placed.back();
        placed.pop_back();
        world.remove(p.id);
        out->resize(p.line);
        bodies.resize(p.body);
        clear.resize(p.zones);
    }
    void fill(Kind kind, Use use) {
        static const Loot oven[] = {{"beans", 2, 45}, {"bar", 1, 15}};
        static const Loot trash[] = {{"battery", 2, 25}, {"tape", 1, 15}};
        static const Loot fridge[] = {{"water", 4, 90}, {"bar", 3, 60}, {"beans", 2, 30}};
        static const Loot counter[] = {{"rice", 1, 50}, {"beans", 6, 60}, {"knife", 1, 30}, {"water", 2, 30}};
        static const Loot sink[] = {{"towel", 1, 50}, {"water", 2, 20}};
        static const Loot medicine[] = {{"bandage", 3, 60}, {"gauze", 4, 50}, {"antiseptic", 1, 40},
                                        {"painkiller", 2, 50}, {"antibiotic", 1, 15}, {"sedative", 1, 10}};
        static const Loot clothes[] = {{"jacket", 1, 35}, {"scarf", 1, 30}, {"cap", 1, 30}, {"gloves", 1, 30},
                                       {"tshirt", 1, 40}, {"pants", 1, 30}, {"school_backpack", 1, 15}};
        static const Loot bedside[] = {{"flashlight", 1, 35}, {"battery", 4, 45}, {"painkiller", 1, 25},
                                       {"sleeping_pill", 1, 20}};
        static const Loot drawers[] = {{"blanket", 1, 40}, {"towel", 1, 40}, {"tshirt", 1, 40}, {"pants", 1, 30}};
        static const Loot living[] = {{"tape", 2, 35}, {"battery", 4, 40}, {"rope", 1, 15}, {"backpack", 1, 10}};
        static const Loot desk[] = {{"screwdriver", 1, 35}, {"tape", 1, 40}, {"battery", 2, 30}};
        static const Loot bench[] = {{"hammer", 1, 70}, {"nail", 40, 70}, {"screwdriver", 1, 50}, {"saw", 1, 40},
                                     {"crowbar", 1, 30}};
        static const Loot crate[] = {{"rope", 1, 40}, {"axe", 1, 15}, {"gas_can", 1, 20}, {"tape", 2, 30},
                                     {"plank", 3, 30}};
        static const Loot store[] = {{"water", 6, 60}, {"beans", 8, 60}, {"rice", 1, 40}, {"bar", 4, 40},
                                     {"flashlight", 1, 25}, {"battery", 8, 30}};
        static const Loot laundry[] = {{"towel", 2, 70}, {"blanket", 1, 20}};
        const Loot *table = nullptr;
        int count = 0;
        auto take = [&](const Loot *t, int n) { table = t, count = n; };
        switch (kind) {
        case Stove: case Stove6: take(oven, 2); break;
        case Bin: case SquareBin: take(trash, 2); break;
        case Fridge: take(fridge, 3); break;
        case Counter: case Island: take(counter, 4); break;
        case Sink: use == LaundryRoom ? take(laundry, 2) : take(sink, 2); break;
        case Basin: take(medicine, 6); break;
        case Wardrobe: take(clothes, 7); break;
        case Nightstand: take(bedside, 4); break;
        case Dresser: take(drawers, 4); break;
        case Washer: case Laundry: take(laundry, 2); break;
        case Shelf: use == Living ? take(living, 4) : use == Storage ? take(store, 6) : take(desk, 3); break;
        case Console: case Television: case Cabinet: take(living, 4); break;
        case Desk: take(desk, 3); break;
        case Bench: case ToolChest: take(bench, 5); break;
        case Crate: take(crate, 5); break;
        case Rack: take(store, 6); break;
        default: return;
        }
        float left = catalog[kind].litres;
        for (int i = 0; i < count; i++) {
            if (!rng.chance(table[i].chance))
                continue;
            int type = findItemType(table[i].item);
            if (type < 0 || itemTypes[type].length > catalog[kind].opening)
                continue;
            const auto &item = itemTypes[type];
            int units = item.stacks() ? 1 + rng.below(table[i].most) : 1;
            if (item.litres * units > left)
                continue;
            line("inside " + std::string(item.id) + " " + num(units));
            left -= item.litres * units;
            if (item.capacity)
                break; // The next "inside" would put loot in the bag.
        }
    }
    // Clearance check of the whole floor (open plans join rooms): from the first passage, every passage, every
    // landing and every container can be reached by the body, a little wider than it is.
    bool reachable() {
        const bool under = world.level == 1;
        Rect in = (under ? cellar : home).grow(40);
        const float radius = stanceTable[Standing].radius + .02f;
        int cols = in.w() / 10 + 1, rows = in.d() / 10 + 1;
        std::vector<char> seen(cols * rows);
        std::vector<int> queue;
        // Where the body cannot stand: within its radius of something solid (as World::collide), or of the limits.
        // Doors open.
        world.visit({in.x0 * .01f, in.z0 * .01f, in.x1 * .01f, in.z1 * .01f}, [&](ObjectId, const Fixture &o) {
            if (!(o.flags & Solid) || o.piece == Door + 1)
                return;
            int i0 = std::max(0, int(floorf(((o.box.x - radius) * 100 - in.x0) / 10))),
                i1 = std::min(cols - 1, int(ceilf(((o.box.right + radius) * 100 - in.x0) / 10)));
            int j0 = std::max(0, int(floorf(((o.box.z - radius) * 100 - in.z0) / 10))),
                j1 = std::min(rows - 1, int(ceilf(((o.box.front + radius) * 100 - in.z0) / 10)));
            for (int j = j0; j <= j1; j++)
                for (int i = i0; i <= i1; i++) {
                    float x = (in.x0 + i * 10) * .01f, z = (in.z0 + j * 10) * .01f;
                    Ground q = o.nearest(x, z);
                    if (hypotf(q.x - x, q.z - z) < radius)
                        seen[j * cols + i] = 1;
                }
        });
        auto open = [&](int i, int j) {
            if (i < 0 || j < 0 || i >= cols || j >= rows || seen[j * cols + i])
                return;
            seen[j * cols + i] = 1;
            float x = (in.x0 + i * 10) * .01f, z = (in.z0 + j * 10) * .01f;
            if (x < world.limits.x + radius || z < world.limits.z + radius || x > world.limits.right - radius ||
                z > world.limits.front - radius)
                return;
            queue.push_back(j * cols + i), seen[j * cols + i] = 2;
        };
        // Standing just inside each passage, and on each landing.
        std::vector<int> goals;
        auto goal = [&](int x, int z) { goals.push_back((z - in.z0) / 10 * cols + (x - in.x0) / 10); };
        for (auto &room : spaces) {
            if (room.below != under)
                continue;
            for (auto &o : room.openings)
                if (o.passage) {
                    Rect spot = WallFrame{o.side, room.inner()}.map(o.at, 40, o.at, 40);
                    goal(spot.x0, spot.z0);
                }
            for (auto &p : room.spots)
                goal(p[0], p[1]);
        }
        if (goals.empty())
            return true;
        open(goals[0] % cols, goals[0] / cols);
        for (size_t k = 0; k < queue.size(); k++) {
            int i = queue[k] % cols, j = queue[k] / cols;
            open(i - 1, j), open(i + 1, j), open(i, j - 1), open(i, j + 1);
        }
        for (int g : goals)
            if (seen[g] != 2)
                return false;
        // A free square behind a sofa may be isolated. Require a path to the curtains from the
        // entrance before accepting furniture, allowing a sideways reach past the window frame.
        for (const auto &room : spaces) {
            if (room.below != under)
                continue;
            for (const auto &o : room.openings) {
                if (o.passage)
                    continue;
                WallFrame f{o.side, room.inner()};
                int half = o.width / 2 + 40;
                bool reached = false;
                for (int n = 40; !reached && n <= std::min(160, f.depth()); n += 10)
                    for (int t = std::max(f.start(), o.at - half); t <= std::min(f.end(), o.at + half); t += 10) {
                        auto p = f.map(t, n, t, n);
                        int i = (p.x0 - in.x0) / 10, j = (p.z0 - in.z0) / 10;
                        if (seen[j * cols + i] == 2 &&
                            nearbyOpening(world, p.x0 * .01f, p.z0 * .01f, true) == o.pane) {
                            reached = true;
                            break;
                        }
                    }
                if (!reached)
                    return false;
            }
        }
        // Every container of the floor within reach of some free spot, with nothing in between.
        for (auto &p : placed) {
            if (!p.container)
                continue;
            const Fixture &o = world.get(p.id);
            Ground m = o.center();
            if (m.x * 100 < in.x0 || m.x * 100 > in.x1 || m.z * 100 < in.z0 || m.z * 100 > in.z1)
                continue;
            int i0 = std::max(0, int((o.box.x * 100 - in.x0) / 10) - 10), i1 = std::min(cols - 1, int((o.box.right * 100 - in.x0) / 10) + 10);
            int j0 = std::max(0, int((o.box.z * 100 - in.z0) / 10) - 10), j1 = std::min(rows - 1, int((o.box.front * 100 - in.z0) / 10) + 10);
            bool reached = false;
            for (int j = j0; j <= j1 && !reached; j++)
                for (int i = i0; i <= i1 && !reached; i++) {
                    if (seen[j * cols + i] != 2)
                        continue;
                    float x = (in.x0 + i * 10) * .01f, z = (in.z0 + j * 10) * .01f;
                    Ground q = o.nearest(x, z);
                    reached = hypotf(q.x - x, q.z - z) < .95f && world.clearReach(x, z, q.x, q.z, p.id);
                }
            if (!reached)
                return false;
        }
        return true;
    }
    // Tries a piece at every spot of a wall, in the given order of preference, until one fits.
    enum Pref { Middle, Corner, Anywhere };
    ObjectId alongWall(Kind kind, const Space &room, const WallFrame &f, int clearance, Pref pref, int width = 0,
                       int depth = 0, int *at = nullptr) {
        int w = width ? width : catalog[kind].width;
        std::vector<int> spots;
        for (int t = f.start(); t + w <= f.end(); t += 10)
            spots.push_back(t);
        int mid = (f.start() + f.end() - w) / 2;
        std::shuffle(spots.begin(), spots.end(), std::default_random_engine(rng.next()));
        if (pref == Middle)
            std::stable_sort(spots.begin(), spots.end(), [&](int a, int b) { return abs(a - mid) / 30 < abs(b - mid) / 30; });
        if (pref == Corner)
            std::stable_sort(spots.begin(), spots.end(), [&](int a, int b) {
                auto edge = [&](int t) { return std::min(t - f.start(), f.end() - (t + w)); };
                return edge(a) / 20 < edge(b) / 20;
            });
        for (int t : spots)
            if (ObjectId id = put(kind, room, f, t, 0, 0, clearance, width, depth)) {
                if (at)
                    *at = t;
                return id;
            }
        return 0;
    }
    std::vector<WallFrame> walls(const Space &room) {
        std::vector<WallFrame> list;
        for (Side s : {North, East, South, West})
            list.push_back({s, room.inner()});
        std::shuffle(list.begin(), list.end(), std::default_random_engine(rng.next()));
        // Walls without passages first: furniture against them blocks nothing.
        std::stable_sort(list.begin(), list.end(), [&](const WallFrame &a, const WallFrame &b) {
            auto doors = [&](Side s) {
                int n = 0;
                for (auto &o : room.openings)
                    n += o.passage && o.side == s;
                return n;
            };
            return doors(a.side) < doors(b.side);
        });
        return list;
    }
    // Keeps a piece only while the room stays walkable.
    bool keep(ObjectId id) {
        if (!id)
            return false;
        if (reachable())
            return true;
        undo();
        return false;
    }
    // Keeps a group of pieces placed since mark, or takes them all out.
    bool keepGroup(size_t mark) {
        if (placed.size() > mark && reachable())
            return true;
        while (placed.size() > mark)
            undo();
        return false;
    }
    bool tryWalls(Kind kind, const Space &room, int clearance, Pref pref) {
        for (auto &f : walls(room))
            if (keep(alongWall(kind, room, f, clearance, pref)))
                return true;
        return false;
    }

    // ---- Rooms ----
    // Fit a rug to the exposed floor after furnishing. No random draws: existing seeds keep their layout.
    void rug(const Space &room) {
        const Rect r = room.r;
        bool bath = room.use == Bath;
        int length = bath ? 100 : room.use == Master ? 200 : 150;
        int width = bath ? 50 : 100;
        int best = -1;
        Rect chosen{};
        for (int turn : {0, 1}) {
            int w = turn ? width : length, d = turn ? length : width;
            for (int z = r.z0 + 50; z + d <= r.z1 - 50; z += 50)
                for (int x = r.x0 + 50; x + w <= r.x1 - 50; x += 50) {
                    Rect patch{x, z, x + w, z + d};
                    int exposed = w * d;
                    for (auto &b : bodies)
                        if (patch.overlaps(b))
                            exposed -= (std::min(x + w, b.x1) - std::max(x, b.x0)) *
                                       (std::min(z + d, b.z1) - std::max(z, b.z0));
                    int score = exposed - abs(2 * x + w - r.x0 - r.x1) - abs(2 * z + d - r.z0 - r.z1);
                    if (score > best)
                        best = score, chosen = patch;
                }
        }
        if (best >= 0)
            floor(chosen, bath ? "runner" : "rug");
    }
    void bedroom(const Space &room, bool master) {
        Kind bed = master ? Bed : Single;
        const Piece &b = catalog[bed];
        bool done = false;
        for (auto &f : walls(room)) {
            std::vector<int> spots;
            for (int t = f.start() + (master ? 60 : 0); t + b.width + (master ? 60 : 0) <= f.end(); t += 10)
                spots.push_back(t);
            int mid = (f.start() + f.end() - b.width) / 2;
            std::sort(spots.begin(), spots.end(), [&](int a, int c) { return abs(a - mid) < abs(c - mid); });
            if (!master && rng.chance(50)) // Single beds often stand in a corner.
                std::sort(spots.begin(), spots.end(), [&](int a, int c) {
                    return std::min(a - f.start(), f.end() - a - b.width) < std::min(c - f.start(), f.end() - c - b.width);
                });
            for (int t : spots) {
                // Walkways on the sides and at the foot, unless a side touches a wall.
                ObjectId id = put(bed, room, f, t, 0, 0, 70);
                if (!id)
                    continue;
                size_t mark = placed.size();
                for (int side : {-1, 1}) {
                    int edge = side < 0 ? t : t + b.width;
                    bool wall = side < 0 ? edge - f.start() < 20 : f.end() - edge < 20;
                    if (!wall)
                        clear.push_back(side < 0 ? f.map(edge - 70, 45, edge, b.depth) : f.map(edge, 45, edge + 70, b.depth));
                    int stand = side < 0 ? edge - 50 : edge;
                    if (!wall && (master || side > 0 || rng.chance(50)))
                        put(Nightstand, room, f, stand, 0, 0, 0);
                }
                if (reachable()) {
                    done = true;
                    break;
                }
                while (placed.size() > mark)
                    undo();
                undo();
            }
            if (done)
                break;
        }
        if (!done)
            tryWalls(bed, room, 80, Corner);
        tryWalls(Wardrobe, room, 90, Corner);
        if (master || rng.chance(40))
            tryWalls(Dresser, room, 80, Anywhere);
        if (!master || rng.chance(30)) {
            for (auto &f : walls(room)) {
                int t = 0;
                size_t mark = placed.size();
                if (alongWall(Desk, room, f, 0, Anywhere, 0, 0, &t)) {
                    put(Chair, room, f, t + 30, 60, 2, 0);
                    clear.push_back(f.map(t, 60, t + 120, 140)); // Room to pull the chair out.
                    if (keepGroup(mark))
                        break;
                }
            }
        }
        if (!master && rng.chance(50))
            tryWalls(Shelf, room, 80, Corner);
        if (rng.chance(60))
            tryWalls(Fern, room, 0, Corner);
        if (rng.chance(30))
            tryWalls(Laundry, room, 0, Corner);
        if (rng.chance(30))
            tryWalls(FloorLamp, room, 0, Corner);
    }
    // Same footprint and loot. Keep the layout random sequence unchanged.
    Kind binModel() const {
        Rng choice = rng;
        return choice.chance(50) ? Bin : SquareBin;
    }
    void bath(const Space &room) {
        Rect in = room.inner();
        if (std::max(in.w(), in.d()) >= 180)
            for (auto &f : walls(room))
                if (keep(alongWall(Tub, room, f, 70, Corner)))
                    break;
        tryWalls(Toilet, room, 60, Corner);
        tryWalls(Basin, room, 70, Anywhere);
        if (rng.chance(50))
            tryWalls(Laundry, room, 0, Corner);
        if (rng.chance(30))
            tryWalls(binModel(), room, 0, Corner);
    }
    void laundry(const Space &room) {
        tryWalls(Washer, room, 90, Corner);
        if (rng.chance(70))
            for (auto &f : walls(room))
                if (keep(alongWall(Sink, room, f, 90, Anywhere, 80, 60)))
                    break;
        tryWalls(Laundry, room, 0, Corner);
        if (rng.chance(60))
            tryWalls(Rack, room, 80, Corner);
        if (rng.chance(50))
            tryWalls(Boiler, room, 80, Corner);
    }
    // A run of kitchen pieces along a wall: fridge at an end, the sink and stove between counters.
    int run(const Space &room, const WallFrame &f, int from, int to, std::array<bool, KindCount> &installed) {
        struct Module {
            Kind kind;
            int width;
        };
        bool cookFirst = rng.chance(50);
        const Module modules[] = {{Fridge, 70}, {Counter, 60}, {cookFirst ? Stove : Sink, 0},
                                  {Counter, rng.range(60, 100, 10)}, {cookFirst ? Sink : Stove, 0}, {Counter, 200}};
        int t = from, count = 0;
        for (auto m : modules) {
            if (m.kind != Counter && installed[m.kind])
                continue;
            int w = m.width ? m.width : m.kind == Sink ? 100 : catalog[m.kind].width;
            if (m.kind == Counter)
                w = std::min(w, to - t);
            if (w < 40)
                break;
            ObjectId id = 0;
            for (int s = t; !id && s + w <= to; s += 10) {
                id = put(m.kind, room, f, s, 0, 0, 107, m.kind == Counter || m.kind == Sink ? w : 0,
                         m.kind == Counter || m.kind == Sink ? 60 : 0);
                if (id && !keep(id))
                    id = 0;
                if (id)
                    t = s + w;
            }
            if (id) {
                installed[m.kind] = true;
                count++;
            }
        }
        return count;
    }
    void kitchen(const Space &room) {
        auto list = walls(room);
        std::stable_sort(list.begin(), list.end(), [](const WallFrame &a, const WallFrame &b) {
            return a.end() - a.start() > b.end() - b.start();
        });
        std::array<bool, KindCount> installed{};
        int runs = 0;
        for (auto &f : list) {
            if (runs == 2)
                break;
            runs += run(room, f, f.start(), f.end(), installed) > 0;
        }
        for (Kind k : {Fridge, Stove, Sink})
            if (!installed[k])
                tryWalls(k, room, 107, Anywhere);
        Rect in = room.inner();
        if (in.w() >= 380 && in.d() >= 380 && rng.chance(70)) { // An island with aisles all around.
            int x = (in.x0 + in.x1) / 2 - 80, z = (in.z0 + in.z1) / 2 - 45;
            x -= x % 10, z -= z % 10;
            Rect r{x, z, x + 160, z + 90};
            bool free = true;
            for (auto &b : bodies)
                free = free && !b.overlaps(r.grow(100));
            WallFrame f{North, in};
            if (free)
                if (ObjectId id = put(Island, room, f, x, z - in.z0, 0, 0)) {
                    if (keep(id)) {
                        // Leave space behind occupied stools as well as beside the island.
                        Rect seating{x, z + 90, x + 160, z + 210};
                        if (seating.within(in) && std::none_of(bodies.begin(), bodies.end(),
                                [&](Rect body) { return body.overlaps(seating); }))
                            for (int i = 0; i < 2; i++)
                                keep(put(Stool, room, f, x + 30 + i * 60, z - in.z0 + 90, 2, 0));
                        clear.push_back(r.grow(100));
                    }
                }
        } else if (rng.chance(40))
            table(room, room.inner(), true);
        tryWalls(binModel(), room, 0, Corner);
    }
    // A table in the middle of an area with chairs on its long sides: 90 cm free at the ends (36 inches, as
    // dining room guides ask) and on the long sides the chairs and 80 cm to walk behind them, or 40 where the
    // room is small. Six, four or two seats, the largest that fits.
    bool table(const Space &room, Rect area, bool small) {
        struct Size {
            int w, d;
        };
        const Size sizes[] = {{160, 90}, {120, 80}, {80, 80}};
        const bool along = area.w() >= area.d();
        WallFrame f{North, room.inner()};
        for (int k = small; k < 3; k++)
            for (int aisle : {80, 40}) {
                int tw = along ? sizes[k].w : sizes[k].d, td = along ? sizes[k].d : sizes[k].w;
                int endsX = along ? 90 : 50 + aisle, endsZ = along ? 50 + aisle : 90;
                if (area.w() < tw + 2 * endsX || area.d() < td + 2 * endsZ)
                    continue;
                int x = (area.x0 + area.x1 - tw) / 2, z = (area.z0 + area.z1 - td) / 2;
                x -= ((x % 10) + 10) % 10, z -= ((z % 10) + 10) % 10;
                size_t mark = placed.size();
                if (!put(Dining, room, f, x, z - f.in.z0, along ? 0 : 1, 0, sizes[k].w, sizes[k].d))
                    continue;
                int length = along ? tw : td, per = std::max(1, length / 60), chairs = 0;
                for (int i = 0; i < per; i++) {
                    int a = length * (2 * i + 1) / (2 * per) - 25;
                    a -= ((a % 10) + 10) % 10;
                    if (along) {
                        chairs += put(Chair, room, f, x + a, z - 50 - f.in.z0, 0, 0) != 0;
                        chairs += put(Chair, room, f, x + a, z + td - f.in.z0, 2, 0) != 0;
                    } else {
                        chairs += put(Chair, room, f, x - 50, z + a - f.in.z0, 3, 0) != 0;
                        chairs += put(Chair, room, f, x + tw, z + a - f.in.z0, 1, 0) != 0;
                    }
                }
                clear.push_back({x - endsX, z - endsZ, x + tw + endsX, z + td + endsZ}); // After the chairs.
                if (chairs >= 2 && keepGroup(mark))
                    return true;
                while (placed.size() > mark)
                    undo();
            }
        return false;
    }
    void dining(const Space &room) {
        table(room, room.inner(), false);
        if (rng.chance(70))
            tryWalls(Console, room, 80, Middle);
        if (rng.chance(50))
            tryWalls(Fern, room, 0, Corner);
    }
    void living(Space &room, bool withDining) {
        Rect in = room.inner();
        // Stairs down along a wall, entered from the room: they come first and keep their landing clear.
        if (hasBasement && stairsTurn < 0)
            stairs(room);
        if (!sofaSet(room))
            tryWalls(Couch, room, 80, Middle);
        if (withDining) {
            Rect half = in;
            if (in.w() >= in.d())
                (rng.chance(50) ? half.x0 : half.x1) = (in.x0 + in.x1) / 2;
            else
                (rng.chance(50) ? half.z0 : half.z1) = (in.z0 + in.z1) / 2;
            table(room, half, in.w() * in.d() < 220000);
        }
        if (rng.chance(70))
            tryWalls(Shelf, room, 80, Corner);
        if (rng.chance(60))
            tryWalls(Console, room, 80, Anywhere);
        for (int i = rng.below(3); i > 0; i--)
            tryWalls(Fern, room, 0, Corner);
    }
    // Sofa against a wall with the coffee table in front (50 cm between them), the TV on
    // the wall across when it is 3 to 6.5 m away, a lamp, an armchair or a side table, and a rug.
    bool sofaSet(Space &room) {
        Rect in = room.inner();
        for (auto &f : walls(room)) {
            if (f.depth() < 300)
                continue;
            std::vector<int> spots;
            for (int t = f.start(); t + 200 <= f.end(); t += 10)
                spots.push_back(t);
            int mid = (f.start() + f.end() - 200) / 2;
            std::sort(spots.begin(), spots.end(), [&](int a, int b) { return abs(a - mid) < abs(b - mid); });
            for (int t : spots) {
                size_t mark = placed.size();
                if (!put(Couch, room, f, t, 0, 0, 0))
                    continue;
                if (!put(Coffee, room, f, t + 50, 140, 0, 80)) {
                    undo();
                    continue;
                }
                clear.push_back(f.map(t, 90, t + 200, 140)); // Knees and feet.
                if (!keepGroup(mark))
                    continue;
                int across = f.depth();
                if (across <= 650) {
                    WallFrame o{Side((f.side + 2) % 4), in};
                    for (int shift : {20, 0, 40, -20, 60, -40, 80, -60, 100})
                        if (keep(put(Television, room, o, t + shift, 0, 0, 80)))
                            break;
                }
                if (rng.chance(60))
                    keep(put(FloorLamp, room, f, t - 50, 0, 0, 0));
                if (rng.chance(60))
                    keep(put(Armchair, room, f, t + 210, 100, 1, 0)) || keep(put(Armchair, room, f, t - 90, 100, 3, 0));
                else if (rng.chance(50))
                    keep(put(SideTable, room, f, t + 210, 10, 0, 0));
                // A rug under the coffee table, on the 50 cm floor grid.
                Rect rug = f.map(t, 100, t + 200, 230);
                rug = {(rug.x0 + 49) / 50 * 50, (rug.z0 + 49) / 50 * 50, rug.x1 / 50 * 50, rug.z1 / 50 * 50};
                if (rug.w() >= 100 && rug.d() >= 100 && rug.within(in))
                    floor(rug, rng.chance(70) ? "rug" : "carpet");
                return true;
            }
        }
        // No free wall for it: the TV on a wall and the sofa floating in the room facing it, 2.1 m away, with a
        // walkway behind.
        for (auto &f : walls(room)) {
            if (f.depth() < 420)
                continue;
            for (int t = f.start(); t + 200 <= f.end(); t += 10) {
                size_t mark = placed.size();
                if (!put(Television, room, f, t + 20, 0, 0, 0))
                    continue;
                if (!put(Couch, room, f, t, 250, 2, 0) || !put(Coffee, room, f, t + 50, 150, 2, 0)) {
                    while (placed.size() > mark)
                        undo();
                    continue;
                }
                clear.push_back(f.map(t, 40, t + 200, 150));  // Between the TV and the table.
                clear.push_back(f.map(t, 200, t + 200, 250)); // Knees and feet.
                clear.push_back(f.map(t, 340, t + 200, 420)); // Walkway behind.
                if (keepGroup(mark))
                    return true;
            }
        }
        return false;
    }
    void hall(const Space &room) {
        Rect in = room.inner();
        if (std::min(in.w(), in.d()) < 130)
            return;
        if (rng.chance(60))
            tryWalls(Console, room, 90, Anywhere);
        for (int i = rng.below(3); i > 0; i--)
            tryWalls(Fern, room, 0, Corner);
    }
    // A flight and the railings that came with it (place in build.h), which stand inside its footprint.
    void removeFlight(ObjectId id) {
        std::vector<ObjectId> rails;
        world.visit(world.get(id).box, [&](ObjectId k, const Fixture &o) {
            if (o.piece == Rail + 1)
                rails.push_back(k);
        });
        for (ObjectId k : rails)
            world.remove(k);
        world.remove(id);
    }
    void stairs(Space &room) {
        Rect in = room.inner();
        for (auto &f : walls(room)) {
            if (f.end() - f.start() < 400)
                continue;
            // Along the wall, entered at its low end: turn 1 or 2 go down towards the camera, so the flight in the
            // basement climbs away from it and never hides the body.
            bool alongX = f.side == North || f.side == South;
            int turn = alongX ? 1 : 2;
            for (int t = f.start() + 110; t + 300 <= f.end(); t += 10) {
                Rect r = f.map(t, 0, t + 300, 100);
                Rect landing = alongX ? Rect{r.x0 - 110, r.z0, r.x0, r.z1} : Rect{r.x0, r.z0 - 110, r.x1, r.z0};
                if (!r.within(in) || !landing.within(in))
                    continue;
                bool blocked = false;
                for (auto &c : clear)
                    blocked = blocked || c.overlaps(r) || c.overlaps(landing);
                if (blocked)
                    continue;
                ObjectId id = place(world, Stairs, r.x0, r.z0, turn);
                if (!id)
                    continue;
                room.spots.push_back({(landing.x0 + landing.x1) / 2 / 10 * 10, (landing.z0 + landing.z1) / 2 / 10 * 10});
                if (!reachable()) {
                    room.spots.pop_back();
                    removeFlight(id);
                    continue;
                }
                line("furniture downstairs " + num(r.x0) + " " + num(r.z0) + " " + num(turn));
                bodies.push_back(r);
                clear.push_back(r.grow(10));
                clear.push_back(landing);
                stairsTurn = turn;
                return;
            }
        }
    }

    // ---- Plan ----
    void addSpace(Use use, Rect r, bool below = false) { spaces.push_back({use, r, {}, {}, below}); }
    // Splits [a, b) into pieces near the given sizes, on the 50 cm grid, the last taking the rest.
    std::vector<int> cuts(int a, int b, const std::vector<int> &sizes) {
        std::vector<int> at{a};
        int left = b - a, total = 0;
        for (int s : sizes)
            total += s;
        for (size_t i = 0; i + 1 < sizes.size(); i++) {
            int s = sizes[i] * left / total / 50 * 50;
            at.push_back(at.back() + std::max(150, s));
        }
        at.push_back(b);
        return at;
    }
    void plan() {
        int W = rng.range(900, 1500, 50), D = rng.range(850, 1250, 50);
        int hx = -W / 2 / 50 * 50, hz = -D / 2 / 50 * 50;
        home = {hx, hz, hx + W, hz + D};
        lot = {hx - rng.range(250, 400, 50), hz - rng.range(300, 450, 50), hx + W + rng.range(250, 400, 50),
               hz + D + rng.range(400, 550, 50)};
        hasBasement = rng.chance(55);
        bool across = rng.chance(55); // Hallway across the house, else from front to back.
        bool mirror = rng.chance(50);
        const int hall = rng.chance(50) ? 100 : 150;
        // Private rooms: a master bedroom, a bathroom, one to three more bedrooms, maybe a laundry.
        auto privateRooms = [&](int length) {
            std::vector<std::pair<Use, int>> rooms{{Master, rng.range(350, 450, 50)}, {Bath, rng.range(200, 250, 50)}};
            int used = rooms[0].second + rooms[1].second;
            while (length - used >= 300 && rooms.size() < 5) {
                int s = rng.range(300, 400, 50);
                if (length - used - s >= 0)
                    rooms.push_back({Bedroom, s}), used += s;
                else
                    break;
                if (length - used >= 200 && rng.chance(30))
                    rooms.push_back({rng.chance(50) ? Bath : LaundryRoom, 200}), used += 200;
            }
            std::shuffle(rooms.begin() + 1, rooms.end(), std::default_random_engine(rng.next()));
            return rooms;
        };
        if (across) {
            int back = std::max(300, rng.range(350, 450, 50));
            back = std::min(back, D - hall - 350);
            int z1 = hz + back, z2 = z1 + hall;
            addSpace(Hall, {hx, z1, hx + W, z2});
            auto rooms = privateRooms(W);
            std::vector<int> sizes;
            for (auto &r : rooms)
                sizes.push_back(r.second);
            auto at = cuts(hx, hx + W, sizes);
            for (size_t i = 0; i < rooms.size(); i++) {
                int a = mirror ? hx + W - (at[i + 1] - hx) : at[i], b = mirror ? hx + W - (at[i] - hx) : at[i + 1];
                addSpace(rooms[i].first, {a, hz, b, z1});
            }
            // Front: living room, kitchen, and a dining room or an open plan.
            std::vector<std::pair<Use, int>> front{{Living, rng.range(400, 550, 50)}, {Kitchen, rng.range(300, 400, 50)}};
            if (W >= 1150 && rng.chance(60))
                front.insert(front.begin() + 1, {DiningRoom, rng.range(300, 400, 50)});
            sizes.clear();
            for (auto &r : front)
                sizes.push_back(r.second);
            at = cuts(hx, hx + W, sizes);
            for (size_t i = 0; i < front.size(); i++) {
                int a = !mirror ? hx + W - (at[i + 1] - hx) : at[i], b = !mirror ? hx + W - (at[i] - hx) : at[i + 1];
                addSpace(front[i].first, {a, z2, b, hz + D});
            }
        } else {
            int side = std::clamp(rng.range(450, 600, 50), 400, W - hall - 300);
            int x1 = mirror ? hx + W - side : hx + side; // The social side.
            Rect social = mirror ? Rect{x1, hz, hx + W, hz + D} : Rect{hx, hz, x1, hz + D};
            Rect hallway = mirror ? Rect{x1 - hall, hz, x1, hz + D} : Rect{x1, hz, x1 + hall, hz + D};
            Rect priv = mirror ? Rect{hx, hz, x1 - hall, hz + D} : Rect{x1 + hall, hz, hx + W, hz + D};
            addSpace(Hall, hallway);
            std::vector<std::pair<Use, int>> front{{Kitchen, rng.range(300, 400, 50)}};
            if (D >= 1050 && rng.chance(50))
                front.push_back({DiningRoom, rng.range(300, 350, 50)});
            front.push_back({Living, rng.range(400, 550, 50)});
            std::vector<int> sizes;
            for (auto &r : front)
                sizes.push_back(r.second);
            auto at = cuts(hz, hz + D, sizes);
            for (size_t i = 0; i < front.size(); i++)
                addSpace(front[i].first, {social.x0, at[i], social.x1, at[i + 1]});
            auto rooms = privateRooms(D);
            sizes.clear();
            for (auto &r : rooms)
                sizes.push_back(r.second);
            at = cuts(hz, hz + D, sizes);
            for (size_t i = 0; i < rooms.size(); i++)
                addSpace(rooms[i].first, {priv.x0, at[i], priv.x1, at[i + 1]});
        }
    }
    // Shared wall between two spaces, as the side of the first one, or -1.
    static int sharedSide(const Rect &a, const Rect &b, int &from, int &to) {
        if (a.z0 == b.z1 || a.z1 == b.z0) {
            from = std::max(a.x0, b.x0), to = std::min(a.x1, b.x1);
            if (to - from > 0)
                return a.z0 == b.z1 ? North : South;
        }
        if (a.x0 == b.x1 || a.x1 == b.x0) {
            from = std::max(a.z0, b.z0), to = std::min(a.z1, b.z1);
            if (to - from > 0)
                return a.x0 == b.x1 ? West : East;
        }
        return -1;
    }
    void addOpening(Space &s, Side side, int at, int width, bool passage) { s.openings.push_back({side, at, width, passage}); }
    // Point on the wall line of a side.
    static void wallPoint(const Rect &r, Side side, int at, int &x, int &z) {
        x = side == West ? r.x0 : side == East ? r.x1 : at;
        z = side == North ? r.z0 : side == South ? r.z1 : at;
    }
    void build() {
        // Outer walls, then one wall per shared edge between spaces (only once: doors cut a single wall).
        std::vector<std::string> walls;
        auto facade = [&](int a, int b, int c, int d) {
            addWall(world, Facade, a, b, c, d);
            walls.push_back("facade " + num(a) + " " + num(b) + " " + num(c) + " " + num(d));
        };
        facade(home.x0, home.z0, home.x1, home.z0);
        facade(home.x1, home.z0, home.x1, home.z1);
        facade(home.x1, home.z1, home.x0, home.z1);
        facade(home.x0, home.z1, home.x0, home.z0);
        const bool openPlan = rng.chance(45);
        std::vector<std::array<int, 4>> made;
        for (size_t i = 0; i < spaces.size(); i++)
            for (size_t j = i + 1; j < spaces.size(); j++) {
                int from, to;
                int side = sharedSide(spaces[i].r, spaces[j].r, from, to);
                if (side < 0)
                    continue;
                Use a = spaces[i].use, b = spaces[j].use;
                bool social = (a == Living || a == DiningRoom || a == Kitchen) && (b == Living || b == DiningRoom || b == Kitchen);
                if (social && openPlan && !(a == Kitchen || b == Kitchen))
                    continue; // Living and dining as one room.
                int x0, z0, x1, z1;
                wallPoint(spaces[i].r, Side(side), from, x0, z0);
                wallPoint(spaces[i].r, Side(side), to, x1, z1);
                addWall(world, Wall, x0, z0, x1, z1);
                walls.push_back("wall " + num(x0) + " " + num(z0) + " " + num(x1) + " " + num(z1));
                // Passages: every room opens on the hallway; kitchen, dining and living open on each other.
                bool hall = a == Hall || b == Hall;
                if (!hall && !social)
                    continue;
                if (hall && (a == Living || b == Living) && openPlan && to - from >= 260) {
                    int at = (from + to) / 2 / 10 * 10;
                    passage(i, j, side, at, rng.chance(50) ? 160 : 200, true);
                } else if (to - from >= 140) {
                    int at = rng.chance(50) ? from + 70 + rng.range(0, 20, 10) : to - 70 - rng.range(0, 20, 10);
                    if (social && openPlan) {
                        at = (from + to) / 2 / 10 * 10;
                        passage(i, j, side, at, std::min(200, (to - from - 60) / 10 * 10), true);
                    } else
                        passage(i, j, side, at, 100, false);
                }
            }
        for (auto &w : walls)
            line(w);
        frontEntrance();
        windows();
    }
    std::vector<std::string> openings;
    void passage(size_t i, size_t j, int side, int at, int width, bool open) {
        int x, z;
        wallPoint(spaces[i].r, Side(side), at, x, z);
        bool ok = open ? addDoorway(world, x, z, width) : addDoor(world, x, z) != 0;
        if (!ok)
            return;
        openings.push_back((open ? "doorway " : "door ") + num(x) + " " + num(z) + (open ? " " + num(width) : ""));
        addOpening(spaces[i], Side(side), at, width, true);
        addOpening(spaces[j], Side((side + 2) % 4), at, width, true);
        // Both sides of a passage stay free, as deep as a door leaf.
        for (size_t k : {i, j}) {
            WallFrame f{spaces[k].openings.back().side, spaces[k].inner()};
            clear.push_back(f.map(at - width / 2 - 10, 0, at + width / 2 + 10, 110));
        }
    }
    void frontEntrance() {
        // On the front facade (+Z), in the living room or at the end of the hallway, on the 50 cm grid so the
        // garden path lines up with the floor tiles.
        std::vector<size_t> candidates;
        for (size_t i = 0; i < spaces.size(); i++)
            if (spaces[i].r.z1 == home.z1 && (spaces[i].use == Living || spaces[i].use == Hall))
                candidates.push_back(i);
        std::shuffle(candidates.begin(), candidates.end(), std::default_random_engine(rng.next()));
        for (size_t i : candidates) {
            Rect r = spaces[i].r;
            std::vector<int> spots;
            for (int x = (r.x0 + 70 + 49) / 50 * 50; x <= r.x1 - 70; x += 50)
                spots.push_back(x);
            if (spots.empty())
                continue;
            int x = spots[rng.below(int(spots.size()))];
            if (!addDoor(world, x, home.z1))
                continue;
            openings.push_back("door " + num(x) + " " + num(home.z1));
            addOpening(spaces[i], South, x, 100, true);
            WallFrame f{South, spaces[i].inner()};
            clear.push_back(f.map(x - 60, 0, x + 60, 110));
            frontDoor = x;
            entrance = true;
            return;
        }
    }
    void windows() {
        for (auto &s : spaces) {
            if (s.use == Hall)
                continue;
            for (Side side : {North, East, South, West}) {
                bool outside = (side == North && s.r.z0 == home.z0) || (side == South && s.r.z1 == home.z1) ||
                               (side == West && s.r.x0 == home.x0) || (side == East && s.r.x1 == home.x1);
                if (!outside)
                    continue;
                int a = side == North || side == South ? s.r.x0 : s.r.z0, b = side == North || side == South ? s.r.x1 : s.r.z1;
                int width = s.use == Bath ? rng.pick({60, 80}) : s.use == LaundryRoom ? 80 : s.use == Kitchen ? rng.pick({100, 120, 150})
                            : s.use == Living ? rng.pick({150, 180, 240}) : rng.pick({120, 150, 180});
                bool sash = rng.chance(35);
                if (sash)
                    width = std::clamp(width - 30, 60, 100);
                int count = s.use == Living && b - a >= 550 ? 2 : 1;
                for (int k = 0; k < count; k++) {
                    int lo = a + 60 + width / 2, hi = b - 60 - width / 2;
                    if (hi < lo)
                        continue;
                    int at = count == 1 ? (lo + hi) / 2 : k ? hi - (hi - lo) / 6 : lo + (hi - lo) / 6;
                    at = at / 10 * 10;
                    bool near = false;
                    for (auto &o : s.openings)
                        near = near || (o.side == side && abs(o.at - at) < (o.width + width) / 2 + 40);
                    if (near)
                        continue;
                    int x, z;
                    wallPoint(s.r, side, at, x, z);
                    ObjectId pane = addWindow(world, x, z, width, sash);
                    if (!pane)
                        continue;
                    openings.push_back((sash ? "sash " : "window ") + num(x) + " " + num(z) + " " + num(width));
                    s.openings.push_back({side, at, width, false, pane});
                }
            }
        }
        for (auto &o : openings)
            line(o);
    }
    void colours() {
        static const char *livingFloors[] = {"wood", "parquet", "walnut", "rustic", "wood", "carpet",
                                             "fitted_carpet", "fitted_carpet", "fitted_carpet"};
        static const char *kitchenFloors[] = {"slate", "tile", "white_tile", "dark_tile", "wood"};
        static const char *bedFloors[] = {"wood", "parquet", "walnut", "carpet", "rustic",
                                          "fitted_carpet", "fitted_carpet", "fitted_carpet"};
        static const char *bathFloors[] = {"tile", "white_tile", "dark_tile", "slate"};
        static const char *livingPaints[] = {"white", "cream", "sand", "sage", "sky", "blush", "grey", "butter", "olive", "terracotta"};
        static const char *bedPaints[] = {"white", "cream", "sky", "blush", "lilac", "mint", "sage", "grey", "navy", "butter"};
        static const char *kitchenPaints[] = {"white", "cream", "butter", "tiles", "green_tiles", "blue_tiles", "mint"};
        static const char *bathPaints[] = {"tiles", "blue_tiles", "green_tiles", "tiles", "white"};
        const char *social = rng.pick(livingFloors), *socialPaint = rng.pick(livingPaints);
        for (auto &s : spaces) {
            const char *f = social, *p = socialPaint;
            switch (s.use) {
            case Kitchen: f = rng.pick(kitchenFloors), p = rng.pick(kitchenPaints); break;
            case Bedroom: case Master: f = rng.pick(bedFloors), p = rng.pick(bedPaints); break;
            case Bath: f = rng.pick(bathFloors), p = rng.pick(bathPaints); break;
            case LaundryRoom: f = rng.chance(50) ? "white_tile" : "concrete", p = rng.chance(50) ? "tiles" : "grey"; break;
            case Workshop: case Storage: f = "concrete", p = rng.chance(60) ? "concrete" : rng.chance(50) ? "brick" : "grey"; break;
            default: break;
            }
            floor(s.r, f);
            line("paint " + num(s.r.x0) + " " + num(s.r.z0) + " " + num(s.r.w()) + " " + num(s.r.d()) + " " + p);
        }
    }
    void yard() {
        floor(lot, "grass");
        // Garden path from the front door to the street, a doormat, hedges with a gap for the path.
        Rect path{frontDoor - 50, home.z1, frontDoor + 50, lot.z1};
        floor(path, rng.chance(60) ? "stone" : "gravel");
        floor({frontDoor - 50, home.z1, frontDoor + 50, home.z1 + 50}, "mat");
        if (rng.chance(40)) // A patio at the back.
            floor({home.x0 + 100, home.z0 - 200, home.x0 + 100 + rng.range(200, 400, 100), home.z0}, "stone");
    }
    void yardProps() {
        auto hedge = [&](int x, int z, int turn, int length) {
            if (length < 50)
                return;
            if (place(world, Hedge, x, z, turn, length, 50))
                line("furniture hedge " + num(x) + " " + num(z) + " " + num(turn) + " " + num(length) + " 50");
        };
        int gap0 = frontDoor - 100, gap1 = frontDoor + 100;
        hedge(lot.x0, lot.z0, 0, lot.w());
        hedge(lot.x0, lot.z1 - 50, 0, gap0 - lot.x0);
        hedge(gap1, lot.z1 - 50, 0, lot.x1 - gap1);
        hedge(lot.x0, lot.z0 + 50, 1, lot.d() - 100);
        hedge(lot.x1 - 50, lot.z0 + 50, 1, lot.d() - 100);
        // Flowerbeds under the front windows.
        for (auto &s : spaces)
            for (auto &o : s.openings)
                if (!o.passage && o.side == South && s.r.z1 == home.z1 && rng.chance(70)) {
                    int w = (o.width + 40) / 10 * 10, x = snap(o.at - w / 2, grid::cm);
                    if (abs(o.at - frontDoor) < w / 2 + 120)
                        continue;
                    if (place(world, Flowers, x, home.z1 + 20, 0, w, 50))
                        line("furniture flowerbed " + num(x) + " " + num(home.z1 + 20) + " 0 " + num(w) + " 50");
                }
        // A few things in the back yard.
        for (int i = rng.range(1, 3, 1); i > 0; i--) {
            Kind k = rng.chance(40) ? Crate : rng.chance(50) ? binModel() : Fern;
            int x = rng.range(lot.x0 + 100, lot.x1 - 200, 10), z = rng.range(lot.z0 + 130, home.z0 - 140, 10);
            if (z + catalog[k].depth > home.z0 - 90)
                continue;
            if (ObjectId id = place(world, k, x, z)) {
                line("furniture " + std::string(catalog[k].name) + " " + num(x) + " " + num(z));
                if (k == Crate || k == Bin || k == SquareBin) {
                    placed.push_back({id, out->size() - 1, bodies.size(), clear.size(), true});
                    fill(k, Storage);
                }
            }
        }
    }
    bool furnished() const {
        std::array<int, KindCount> count{};
        for (const auto &p : placed)
            count[world.get(p.id).piece - 1]++;
        for (auto k : {Fridge, Sink, Stove, Couch, Bed, Basin, Toilet})
            if (!count[k])
                return false;
        for (const auto &s : spaces) {
            if (s.use == Bedroom && --count[Single] < 0)
                return false;
            if (s.use == Bath && (--count[Toilet] < 0 || --count[Basin] < 0))
                return false;
        }
        return true;
    }
    void furnish() {
        bool dining = false;
        for (auto &s : spaces)
            dining |= s.use == DiningRoom;
        // Living room first: it holds the stairs.
        std::stable_sort(spaces.begin(), spaces.end(), [](const Space &a, const Space &b) {
            return (a.use == Living) > (b.use == Living);
        });
        for (auto &s : spaces) {
            switch (s.use) {
            case Living: living(s, !dining && s.inner().w() * s.inner().d() >= 200000); break;
            case DiningRoom: this->dining(s); break;
            case Kitchen: kitchen(s); break;
            case Master: bedroom(s, true); break;
            case Bedroom: bedroom(s, false); break;
            case Bath: bath(s); break;
            case LaundryRoom: laundry(s); break;
            case Hall: hall(s); break;
            default: break;
            }
            if (s.use == Master || s.use == Bedroom || s.use == Bath)
                rug(s);
        }
    }
    void basement() {
        if (stairsTurn < 0)
            return;
        out = &under;
        int W = rng.range(800, 1200, 50), D = rng.range(650, 950, 50);
        int x0 = (lot.x1 + 300 + 49) / 50 * 50, z0 = home.z0;
        cellar = {x0, z0, x0 + W, z0 + D};
        line("basement " + num(x0) + " " + num(z0) + " " + num(x0 + W) + " " + num(z0 + D));
        world.selectLevel(1);
        world.levels[1] = world.limits = {x0 * .01f, z0 * .01f, (x0 + W) * .01f, (z0 + D) * .01f};
        size_t first = spaces.size();
        Rect inside{x0 + 10, z0 + 10, x0 + W - 10, z0 + D - 10};
        int split = x0 + std::clamp(rng.range(400, 600, 50), 300, W - 300);
        addSpace(Workshop, {inside.x0 - 10, inside.z0 - 10, split, inside.z1 + 10}, true);
        addSpace(rng.chance(50) ? LaundryRoom : Storage, {split, inside.z0 - 10, inside.x1 + 10, inside.z1 + 10}, true);
        floor(cellar, "concrete");
        const char *paint = rng.chance(60) ? "concrete" : rng.chance(50) ? "brick" : "grey";
        line("paint " + num(x0) + " " + num(z0) + " " + num(W) + " " + num(D) + " " + paint);
        for (auto [a, b, c, d] : {std::array<int, 4>{x0, z0, x0 + W, z0}, {x0 + W, z0, x0 + W, z0 + D}, {x0 + W, z0 + D, x0, z0 + D},
                                  {x0, z0 + D, x0, z0}}) {
            addWall(world, Wall, a, b, c, d, 20);
            line("wall " + num(a) + " " + num(b) + " " + num(c) + " " + num(d) + " 20");
        }
        addWall(world, Wall, split, z0, split, z0 + D);
        line("wall " + num(split) + " " + num(z0) + " " + num(split) + " " + num(z0 + D));
        int at = rng.range(z0 + 80, z0 + D - 80, 10);
        if (addDoorway(world, split, at, 120)) {
            line("doorway " + num(split) + " " + num(at) + " 120");
            addOpening(spaces[first], East, at, 120, true);
            addOpening(spaces[first + 1], West, at, 120, true);
            for (size_t k : {first, first + 1}) {
                WallFrame f{spaces[k].openings.back().side, spaces[k].inner()};
                clear.push_back(f.map(at - 70, 0, at + 70, 110));
            }
        }
        // The same flight half a turn round, against a wall of one room, its landing inside.
        int turn = (stairsTurn + 2) & 3;
        bool placedStairs = false;
        for (size_t k = first; k < spaces.size() && !placedStairs; k++) {
            Rect in = spaces[k].inner();
            for (int tries = 0; tries < 400 && !placedStairs; tries++) {
                bool alongX = turn & 1;
                int w = alongX ? 300 : 100, d = alongX ? 100 : 300;
                int x = rng.range(in.x0, in.x1 - w, 10), z = rng.range(in.z0, in.z1 - d, 10);
                if (tries % 2)
                    (alongX ? z : x) = rng.chance(50) ? (alongX ? in.z0 : in.x0) : (alongX ? in.z1 - d : in.x1 - w);
                Rect r{x, z, x + w, z + d};
                Rect landing = turn == 3 ? Rect{r.x1, r.z0, r.x1 + 110, r.z1} : Rect{r.x0, r.z1, r.x1, r.z1 + 110};
                if (!r.within(in) || !landing.within(in))
                    continue;
                bool blocked = false;
                for (auto &c : clear)
                    blocked = blocked || c.overlaps(r) || c.overlaps(landing);
                if (blocked)
                    continue;
                ObjectId id = place(world, Steps, x, z, turn);
                if (!id)
                    continue;
                spaces[k].spots.push_back({(landing.x0 + landing.x1) / 2 / 10 * 10, (landing.z0 + landing.z1) / 2 / 10 * 10});
                if (!reachable()) {
                    spaces[k].spots.pop_back();
                    removeFlight(id);
                    continue;
                }
                line("furniture upstairs " + num(x) + " " + num(z) + " " + num(turn));
                bodies.push_back(r);
                clear.push_back(r.grow(10));
                clear.push_back(landing);
                placedStairs = true;
            }
        }
        for (size_t k = first; k < spaces.size(); k++) {
            Space &s = spaces[k];
            if (s.use == Workshop) {
                tryWalls(Bench, s, 90, Middle);
                tryWalls(ToolChest, s, 80, Corner);
                tryWalls(Rack, s, 80, Corner);
                for (int i = rng.range(1, 3, 1); i > 0; i--)
                    tryWalls(Crate, s, 70, Anywhere);
            } else if (s.use == LaundryRoom)
                laundry(s);
            else {
                for (int i = rng.range(2, 4, 1); i > 0; i--)
                    tryWalls(Rack, s, 80, Anywhere);
                for (int i = rng.range(1, 3, 1); i > 0; i--)
                    tryWalls(Crate, s, 70, Anywhere);
                if (rng.chance(50))
                    tryWalls(Boiler, s, 80, Corner);
            }
        }
        world.selectLevel(0);
        out = &ground;
    }
    std::string text() {
        std::string t = "# Random house. Made by src/housegen.cpp: the same seed gives the same house.\n";
        t += "room " + num(lot.x0) + " " + num(lot.z0) + " " + num(lot.x1) + " " + num(lot.z1) + "\n";
        t += "start " + num(frontDoor) + " " + num(home.z1 + 160) + " 180\n";
        for (auto &l : ground)
            t += l + "\n";
        t += "wear tshirt\nwear pants\nwear boots\nwear belt\n";
        for (auto &l : under)
            t += l + "\n";
        return t;
    }
};
} // namespace

std::string generateHouse(unsigned seed) {
    for (unsigned attempt = 0; attempt < 24; attempt++) {
        House h(seed + attempt * 7919u);
        h.plan();
        h.world.limits = h.world.levels[0] = {h.lot.x0 * .01f, h.lot.z0 * .01f, h.lot.x1 * .01f, h.lot.z1 * .01f};
        h.build(); // Walls first: the path and the hedges follow the front door.
        if (!h.entrance)
            continue;
        h.yard();
        h.colours();
        h.yardProps();
        h.furnish();
        if (!h.furnished())
            continue;
        if (h.stairsTurn >= 0)
            h.basement();
        std::string text = h.text();
        World world;
        Start start;
        Items items;
        if (readScene(text, world, start, &items).empty())
            return text;
    }
    return {}; // Report a failed layout instead of starting the player in an empty room.
}
bool randomScene(const std::string &name, unsigned &seed) {
    if (name.rfind("random", 0) != 0)
        return false;
    if (name.size() > 7 && name[6] == ':') {
        auto end = name.data() + name.size();
        auto result = std::from_chars(name.data() + 7, end, seed);
        return result.ec == std::errc{} && result.ptr == end;
    }
    if (name == "random")
        seed = unsigned(std::chrono::steady_clock::now().time_since_epoch().count() % 1000000007u);
    else
        return false;
    return true;
}
