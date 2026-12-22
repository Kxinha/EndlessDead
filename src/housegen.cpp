#include "housegen.h"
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
#include <random>
#include <vector>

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
    Rect grow(int a) const { return {x0 - a, z0 - a, x1 + a, z1 + a}; }
    int gap(const Rect &o) const { // Distance along the axis that separates them the most.
        return std::max({o.x0 - x1, x0 - o.x1, o.z0 - z1, z0 - o.z1, 0});
    }
};
// Room uses. DiningRoom and LaundryRoom: Dining and Laundry are pieces of furniture (build.h).
enum Use { Living, DiningRoom, Kitchen, Bedroom, Master, Office, Bath, Powder, LaundryRoom, Closet, Hall, Workshop, Storage };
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
enum Way : char { Free, Through, Flight }; // Of a tile: furniture may stand on it, way through, stairs.
// One storey: a grid of 50 cm tiles from (x0, z0), with the room of each one.
struct Floor {
    int x0 = 0, z0 = 0, w = 0, d = 0;
    std::vector<int> room;
    std::vector<char> way;
    std::vector<Space> spaces;
    std::vector<std::string> text;
    Rect region{};
    std::vector<Rect> clear, bodies; // Floor that stays walkable, and what stands on it.
    int at(int i, int j) const { return i < 0 || j < 0 || i >= w || j >= d ? -1 : room[j * w + i]; }
    char wayAt(int i, int j) const { return i < 0 || j < 0 || i >= w || j >= d ? char(Free) : way[j * w + i]; }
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
    int storey;
    size_t line, body, zones; // Sizes before it, to take it out again.
    bool container;
};
// Loot: item, most units, chance in percent. One roll per line.
struct Loot {
    const char *item;
    int most, chance;
};
std::vector<std::string> split(const char *text) {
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
    House(unsigned seed, const Plan &p, bool under) : rng(seed), plan(p), basement(under && p.cellar) {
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
    static Use useOf(char c) {
        switch (c) {
        case 'L': return Living;
        case 'K': return Kitchen;
        case 'D': return DiningRoom;
        case 'M': return Master;
        case 'A': case 'C': case 'E': return Bedroom;
        case 'O': return Office;
        case 'B': case 'Q': return Bath;
        case 'P': return Powder;
        case 'W': return LaundryRoom;
        case 'S': case 'X': return Closet;
        case 'T': return Storage;
        case 'R': return Workshop;
        default: return Hall;
        }
    }
    std::vector<int> sizes(const char *text) {
        std::vector<int> at{0};
        for (auto &s : split(text)) {
            int lo = std::stoi(s), hi = lo;
            if (size_t dash = s.find('-'); dash != std::string::npos)
                hi = std::stoi(s.substr(dash + 1));
            at.push_back(at.back() + rng.range(lo, hi, 50));
        }
        return at;
    }
    void lay() {
        const auto xs = sizes(plan.columns), zs = sizes(plan.rows);
        const bool mirror = rng.chance(50), turned = rng.chance(50);
        street = turned ? East : South;
        const int w = xs.back() / 50, d = zs.back() / 50, W = turned ? d : w, D = turned ? w : d;
        home = {-W / 2 * 50, -D / 2 * 50, -W / 2 * 50 + W * 50, -D / 2 * 50 + D * 50};
        auto margin = [&](Side s) { return s == street ? rng.range(400, 550, 50) : s == opposite(street) ? rng.range(300, 450, 50) : rng.range(250, 400, 50); };
        lot = {home.x0 - margin(West), home.z0 - margin(North), home.x1 + margin(East), home.z1 + margin(South)};
        int next = lot.x1 + 300;
        for (int n : {int(Street), int(Upstairs), int(Cellar)}) {
            const char *drawing = n == Street ? plan.ground : n == Upstairs ? plan.upper : basement ? plan.cellar : nullptr;
            if (!drawing)
                continue;
            const auto rows = split(drawing);
            Floor &f = floors[n];
            f.w = W, f.d = D;
            f.room.assign(W * D, -1);
            f.way.assign(W * D, Free);
            std::string cells(W * D, '.');
            for (int j = 0, r = 0; j < d; ++j) {
                while (zs[r + 1] <= j * 50)
                    ++r;
                for (int i = 0, c = 0; i < w; ++i) {
                    while (xs[c + 1] <= i * 50)
                        ++c;
                    char cell = rows[r][c];
                    if (!basement && (cell == 'v' || cell == 'Z'))
                        cell = 'X';
                    int u = mirror ? w - 1 - i : i;
                    cells[turned ? u * W + j : j * W + u] = cell;
                }
            }
            // The way a flight is entered: from the street side on the storey it goes up from (the plan has the
            // street at the bottom), from the back on the one it goes down from.
            const int sx = street == East, sz = street == South;
            for (int j = 0; j < D; ++j)
                for (int i = 0; i < W; ++i) {
                    char cell = cells[j * W + i];
                    if (cell == '.')
                        continue;
                    if (cell == '^' || cell == 'v') {
                        bool climbs = cell == '^' ? n == Street : n == Cellar;
                        int u = i, v = j;
                        while (cells[v * W + u] == cell)
                            u += climbs ? sx : -sx, v += climbs ? sz : -sz;
                        f.way[j * W + i] = Flight;
                        cell = cells[v * W + u];
                    } else if (cell >= 'a')
                        f.way[j * W + i] = Through;
                    char letter = cell >= 'a' ? char(cell - 32) : cell;
                    size_t k = 0;
                    while (k < f.spaces.size() && f.spaces[k].letter != letter)
                        ++k;
                    if (k == f.spaces.size())
                        f.spaces.push_back({useOf(letter), letter});
                    f.room[j * W + i] = int(k);
                }
            if (n == Street)
                f.region = lot;
            else {
                // The black around an upper floor hides the shaft of its stairs, 3 m deep: seen at 30 degrees it
                // reaches 3.7 m further along X and Z.
                const int front = n == Upstairs ? 400 : 100;
                f.region = {next, home.z0 - 100, next + 100 + home.w() + front, home.z1 + front};
                next = f.region.x1 + 300;
            }
            f.x0 = n == Street ? home.x0 : f.region.x0 + 100;
            f.z0 = home.z0;
            world.levels[n] = {f.region.x0 * .01f, f.region.z0 * .01f, f.region.x1 * .01f, f.region.z1 * .01f};
            for (size_t k = 0; k < f.spaces.size(); ++k) {
                Space &s = f.spaces[k];
                s.box = {INT32_MAX, INT32_MAX, INT32_MIN, INT32_MIN};
                for (int j = 0; j < D; ++j)
                    for (int i = 0; i < W; ++i)
                        if (f.at(i, j) == int(k)) {
                            int x = f.x0 + i * 50, z = f.z0 + j * 50;
                            s.box = {std::min(s.box.x0, x), std::min(s.box.z0, z), std::max(s.box.x1, x + 50), std::max(s.box.z1, z + 50)};
                            s.tiles += f.wayAt(i, j) != Flight;
                        }
            }
        }
        // Now and then the smallest bedroom of a larger house is a study.
        Space *spare = nullptr;
        int beds = 0;
        for (Floor &f : floors)
            for (Space &s : f.spaces)
                if (s.use == Bedroom && ++beds && (!spare || s.tiles < spare->tiles))
                    spare = &s;
        if (beds > 1 && rng.chance(30))
            spare->use = Office;
        if (plan.upper) // The suite of the owners is upstairs in most of them: the one downstairs is for guests.
            for (Space &s : floors[Street].spaces)
                if (s.use == Master)
                    s.use = Bedroom;
    }
    void enter(int n) { world.selectLevel(n); }

    // ---- Walls and openings ----
    // Every stretch of the walls of a room, cut where the room behind changes if apart. Stairs have none.
    std::vector<Frame> frames(int room, bool apart = false) const {
        const Floor &f = here();
        std::vector<Frame> list;
        for (Side side : {North, East, South, West}) {
            const bool x = alongX(side);
            const int di = side == East ? 1 : side == West ? -1 : 0, dj = side == South ? 1 : side == North ? -1 : 0;
            for (int line = 0; line < (x ? f.d : f.w); ++line)
                for (int k = 0, open = -2; k <= (x ? f.w : f.d); ++k) {
                    int i = x ? k : line, j = x ? line : k, other = -2;
                    if (k < (x ? f.w : f.d) && f.at(i, j) == room && f.wayAt(i, j) != Flight && f.at(i + di, j + dj) != room)
                        other = apart ? f.at(i + di, j + dj) : 0;
                    int at = (x ? f.x0 : f.z0) + k * 50;
                    if (open != -2 && other == open)
                        list.back().b = at + 50;
                    else if (other != -2)
                        list.push_back({side, (x ? f.z0 : f.x0) + (line + (side == South || side == East)) * 50, at, at + 50, other});
                    open = other;
                }
        }
        return list;
    }
    void addWalls() {
        Floor &f = here();
        const bool cellar = world.level == Cellar;
        // Walls beside the stairs, inside the room they start from: always behind the high end, often at the side.
        const bool enclosed = rng.chance(55);
        auto beside = [&](int i, int j, int di, int dj) {
            for (int flip : {0, 1}) {
                int u = flip ? i + di : i, v = flip ? j + dj : j, a = flip ? -di : di, b = flip ? -dj : dj;
                if (f.wayAt(u, v) != Flight || f.wayAt(u + a, v + b) == Flight || !climbs(u, v))
                    continue;
                bool sideways = street == South ? a != 0 : b != 0, back = street == South ? b < 0 : a < 0;
                return back || (sideways && enclosed);
            }
            return false;
        };
        for (bool x : {true, false})
            for (int line = 0; line <= (x ? f.d : f.w); ++line) {
                int from = 0, kind = 0;
                for (int k = 0; k <= (x ? f.w : f.d); ++k) {
                    int now = 0;
                    if (k < (x ? f.w : f.d)) {
                        int i = x ? k : line, j = x ? line : k, di = x ? 0 : -1, dj = x ? -1 : 0;
                        int a = f.at(i + di, j + dj), b = f.at(i, j);
                        if (a != b)
                            now = a < 0 || b < 0 ? 2 : 1;
                        else if (a >= 0 && beside(i, j, di, dj))
                            now = 1;
                    }
                    if (now == kind)
                        continue;
                    if (kind) {
                        int lo = (x ? f.x0 : f.z0) + from * 50, hi = (x ? f.x0 : f.z0) + k * 50, at = (x ? f.z0 : f.x0) + line * 50;
                        int thick = cellar && kind == 2 ? 20 : 0;
                        bool facade = !cellar && kind == 2;
                        int p[4] = {x ? lo : at, x ? at : lo, x ? hi : at, x ? at : hi};
                        addWall(world, facade ? Facade : Wall, p[0], p[1], p[2], p[3], thick);
                        this->line((facade ? "facade " : "wall ") + four(p[0], p[1], p[2], p[3]) + (thick ? " 20" : ""));
                    }
                    kind = now;
                    from = k;
                }
            }
    }
    // Whether the flight on a tile goes up from this storey. A basement and an upper flight can stand side by side.
    bool climbs(int i, int j) const {
        for (auto &s : steps)
            if (s.storey == world.level && i * 50 + here().x0 >= s.cell.x0 && i * 50 + here().x0 < s.cell.x1 &&
                j * 50 + here().z0 >= s.cell.z0 && j * 50 + here().z0 < s.cell.z1)
                return s.up;
        return false;
    }
    struct Step {
        int storey;
        Rect cell;
        bool up;
        int host;
    };
    std::vector<Step> steps;
    // Finds the flights of every storey. The two letters may touch, so each one is a block of 3 x 7 tiles.
    void findSteps() {
        const auto rowsOf = [&](int n) { return n == Street ? plan.ground : n == Upstairs ? plan.upper : plan.cellar; };
        for (int n = 0; n < storeys; ++n) {
            Floor &f = floors[n];
            if (f.room.empty())
                continue;
            const bool z = street == South; // The flight runs along Z.
            const int wide = z ? 3 : 7, deep = z ? 7 : 3;
            std::vector<char> done(f.w * f.d);
            for (int j = 0; j < f.d; ++j)
                for (int i = 0; i < f.w; ++i) {
                    if (f.wayAt(i, j) != Flight || done[j * f.w + i])
                        continue;
                    for (int v = j; v < std::min(f.d, j + deep); ++v)
                        for (int u = i; u < std::min(f.w, i + wide); ++u)
                            done[v * f.w + u] = 1;
                    Rect cell{f.x0 + i * 50, f.z0 + j * 50, f.x0 + (i + wide) * 50, f.z0 + (j + deep) * 50};
                    // The room of the tiles was taken from the end it is entered at.
                    bool both = std::string(rowsOf(n)).find('^') != std::string::npos && n == Street && basement;
                    bool up = n == Cellar || (n == Street && !both && plan.upper);
                    if (both) { // Side by side on the ground floor: the one the upper storey also has goes up.
                        const Floor &above = floors[Upstairs];
                        up = above.wayAt(i, j) == Flight && above.wayAt(i + wide - 1, j + deep - 1) == Flight;
                    }
                    steps.push_back({n, cell, up, f.at(i, j)});
                }
        }
    }
    void addSteps() {
        for (auto &s : steps) {
            if (s.storey != world.level)
                continue;
            const bool z = street == South;
            const Rect &c = s.cell;
            // 130 x 300 cm inside the 150 x 350 cell, between the wall faces.
            Rect r = z ? Rect{c.x0 + 10, c.z0 + 30, c.x0 + 140, c.z0 + 330} : Rect{c.x0 + 30, c.z0 + 10, c.x0 + 330, c.z0 + 140};
            int turn = s.up ? (z ? 0 : 3) : (z ? 2 : 1);
            Kind kind = s.up ? Steps : Stairs;
            ObjectId id = place(world, kind, r.x0, r.z0, turn, 130, 300);
            if (!id) {
                complete = false;
                return;
            }
            (s.up ? world.up : world.down)[world.level] = id;
            line("furniture " + std::string(catalog[kind].name) + " " + num(r.x0) + " " + num(r.z0) + " " + num(turn) + " 130 300");
            Rect zone = frontZone(r, turn, 120);
            here().bodies.push_back(c);
            here().clear.push_back(zone);
            here().spaces[s.host].spots.push_back({(zone.x0 + zone.x1) / 20 * 10, (zone.z0 + zone.z1) / 20 * 10});
        }
    }
    Space *spaceOf(char letter) {
        for (auto &s : here().spaces)
            if (s.letter == letter)
                return &s;
        return nullptr;
    }
    static int doorDepth(const Space &s) { return s.use == Closet ? 80 : s.use == Bath || s.use == Powder ? 90 : 110; }
    // Records an opening on both sides and keeps the floor in front of it free.
    void open(int room, const Frame &f, int at, int width, bool leaf) {
        for (int k : {room, f.other}) {
            if (k < 0)
                continue;
            Space &s = here().spaces[k];
            Side side = k == room ? f.side : opposite(f.side);
            s.openings.push_back({side, f.line, at, width, true});
            int depth = leaf ? doorDepth(s) : 80;
            here().clear.push_back(Frame{side, f.line, 0, 0}.map(at - width / 2 - 10, 0, at + width / 2 + 10, depth));
        }
    }
    // Whether an opening on a wall stays clear of the ones already there.
    bool apart(int room, const Frame &f, int at, int width) {
        for (auto &o : here().spaces[room].openings)
            if (o.side == f.side && o.line == f.line && abs(o.at - at) < (o.width + width) / 2 + 30)
                return false;
        return true;
    }
    std::vector<std::string> openings;
    void link(char a, char b, char type) {
        Space *first = spaceOf(a), *second = spaceOf(b);
        if (!first || !second)
            return;
        int room = int(first - here().spaces.data()), other = int(second - here().spaces.data());
        std::vector<Frame> shared;
        for (auto &f : frames(room, true))
            if (f.other == other)
                shared.push_back(f);
        std::sort(shared.begin(), shared.end(), [](const Frame &p, const Frame &q) { return p.b - p.a > q.b - q.a; });
        if (type == '*')
            type = rng.chance(65) ? '=' : '-';
        if (type == '=' && !shared.empty() && shared[0].b - shared[0].a >= 350) {
            const Frame &f = shared[0];
            int most = std::min(500, f.b - f.a - 40) / 20 * 20, width = std::min(most, rng.range(300, 500, 20));
            int slack = (f.b - f.a - 40 - width) / 2, at = (f.a + f.b) / 2 + rng.range(-slack, slack, 10);
            at = snap(at, 10);
            if (f.a + 20 <= at - width / 2 && at + width / 2 <= f.b - 20 && apart(room, f, at, width) && addDoorway(world, f.side == North || f.side == South ? at : f.line,
                                                        f.side == North || f.side == South ? f.line : at, width)) {
                openings.push_back("doorway " + point(f, at) + " " + num(width));
                open(room, f, at, width, false);
                return;
            }
        }
        // A door: near an end of the wall, and onto the way through when there is one.
        struct Spot {
            const Frame *f;
            int at, cost;
        };
        std::vector<Spot> spots;
        for (auto &f : shared)
            for (int at = f.a + 70; at <= f.b - 70; at += 10) {
                int cost = std::min(at - f.a, f.b - at) + rng.below(25);
                bool through = false;
                for (int side : {-20, 20}) {
                    int x = alongX(f.side) ? at : f.line + side, z = alongX(f.side) ? f.line + side : at;
                    through |= here().wayAt(tile(x - here().x0), tile(z - here().z0)) == Through;
                }
                spots.push_back({&f, at, cost + (through ? 0 : 300)});
            }
        std::stable_sort(spots.begin(), spots.end(), [](const Spot &p, const Spot &q) { return p.cost < q.cost; });
        for (auto &s : spots)
            if (apart(room, *s.f, s.at, 100) && apart(other, *s.f, s.at, 100) && !blocked(*s.f, s.at) && cutDoor(*s.f, s.at)) {
                open(room, *s.f, s.at, 100, true);
                return;
            }
        complete = false;
    }
    static int tile(int cm) { return cm < 0 ? (cm - 49) / 50 : cm / 50; }
    static std::string point(const Frame &f, int at) {
        return alongX(f.side) ? num(at) + " " + num(f.line) : num(f.line) + " " + num(at);
    }
    bool cutDoor(const Frame &f, int at) {
        if (!addDoor(world, alongX(f.side) ? at : f.line, alongX(f.side) ? f.line : at))
            return false;
        openings.push_back("door " + point(f, at));
        return true;
    }
    // A door never opens against the stairs.
    bool blocked(const Frame &f, int at) {
        for (Side side : {f.side, opposite(f.side)})
            for (auto &s : steps)
                if (s.storey == world.level && s.cell.overlaps(Frame{side, f.line, 0, 0}.map(at - 50, 0, at + 50, 90)))
                    return true;
        return false;
    }
    void outsideDoor(char letter, bool front) {
        Space *s = spaceOf(letter);
        if (!s)
            return;
        int room = int(s - here().spaces.data());
        std::vector<std::pair<Frame, int>> spots;
        for (auto &f : frames(room, true)) {
            if (f.other >= 0 || (f.side == street) != front)
                continue;
            for (int at = f.a + 70; at <= f.b - 70; at += 10) {
                // Nothing of the house in front of it, up to the end of the lot.
                Rect ahead = Frame{opposite(f.side), f.line, 0, 0}.map(at - 60, 10, at + 60, 3000);
                bool free = true;
                for (int j = 0; j < here().d && free; ++j)
                    for (int i = 0; i < here().w && free; ++i)
                        free = here().at(i, j) < 0 || !ahead.overlaps({here().x0 + i * 50, here().z0 + j * 50, here().x0 + i * 50 + 50, here().z0 + j * 50 + 50});
                if (free && !blocked(f, at))
                    spots.push_back({f, at});
            }
        }
        std::shuffle(spots.begin(), spots.end(), std::default_random_engine(rng.next()));
        // Out of the way of the sofa and the counters: near an end of the wall.
        std::stable_sort(spots.begin(), spots.end(), [](const std::pair<Frame, int> &p, const std::pair<Frame, int> &q) {
            auto edge = [](const std::pair<Frame, int> &s) { return std::min(s.second - s.first.a, s.first.b - s.second) / 60; };
            return edge(p) < edge(q);
        });
        for (auto &[f, at] : spots)
            if (apart(room, f, at, 100) && cutDoor(f, at)) {
                open(room, f, at, 100, true);
                if (front) {
                    frontDoor = {f.side, f.line, at, 100, true};
                    entrance = true;
                }
                return;
            }
    }
    void addLinks(const char *links) {
        for (auto &l : split(links))
            if (l[1] == '>')
                outsideDoor(l[0], true);
            else if (l[1] == '<') {
                Space *s = spaceOf(l[0]);
                if (rng.chance(60) && s && s->area() >= 13) // A small kitchen needs its walls for the cabinets.
                    outsideDoor(l[0], false);
            } else
                link(l[0], l[2], l[1]);
    }
    // One window in a small room, none in a closet. Larger rooms get more, on different walls first.
    int windowBudget(const Space &s) const {
        const float area = s.area();
        switch (s.use) {
        case Closet: case Workshop: case Storage: return 0;
        case Bath: case Powder: case LaundryRoom: return 1;
        case Hall: return rng.s & 64 ? 1 : 0;
        case Living: return area >= 34 ? 4 : area >= 20 ? 3 : 2;
        case Kitchen: return area >= 15 ? 2 : 1;
        default: return area >= 14 ? 2 : 1;
        }
    }
    // The same facade can span several rooms. Measure between opening edges, not centres.
    bool windowFits(const Frame &f, int at, int width) const {
        for (const auto &s : here().spaces)
            for (const auto &o : s.openings)
                if (!o.passage && o.side == f.side && o.line == f.line && abs(o.at - at) < (o.width + width) / 2 + 80)
                    return false;
        return true;
    }
    void addWindows() {
        if (world.level == Cellar)
            return;
        for (size_t k = 0; k < here().spaces.size(); ++k) {
            Space &s = here().spaces[k];
            int left = windowBudget(s);
            const bool sash = rng.chance(35), small = s.use == Bath || s.use == Powder || s.use == LaundryRoom;
            std::vector<Frame> outer;
            for (auto &f : frames(int(k), true))
                if (f.other < 0 && f.b - f.a >= 150)
                    outer.push_back(f);
            std::shuffle(outer.begin(), outer.end(), std::default_random_engine(rng.next()));
            std::stable_sort(outer.begin(), outer.end(), [](const Frame &p, const Frame &q) { return (p.b - p.a) / 150 > (q.b - q.a) / 150; });
            for (int round = 0; round < 2; ++round)
                for (auto &f : outer) {
                    if (left <= 0)
                        break;
                    const int length = f.b - f.a;
                    if (round && length < 450)
                        continue; // Two on the same wall only when it is long.
                    int width = small ? rng.pick({60, 80}) : s.use == Living ? rng.pick({150, 180, 240}) : s.use == Kitchen || s.area() < 11 ? rng.pick({100, 120}) : rng.pick({120, 150, 180});
                    if (s.use == Hall)
                        width = 80;
                    if (sash)
                        width = std::clamp(width - 30, 60, 100);
                    width = std::min(width, (length - 60) / 20 * 20);
                    // The middle of the wall, or of the half still free.
                    std::vector<int> spots;
                    for (int at = f.a + 30 + width / 2; at <= f.b - 30 - width / 2; at += 10)
                        spots.push_back(at);
                    int middle = length >= 450 ? (rng.chance(50) ? f.a + length / 4 : f.b - length / 4) : (f.a + f.b) / 2;
                    std::stable_sort(spots.begin(), spots.end(), [&](int p, int q) { return abs(p - middle) < abs(q - middle); });
                    for (int at : spots) {
                        at = snap(at, 10);
                        if (!apart(int(k), f, at, width) || !windowFits(f, at, width) ||
                            at - width / 2 < f.a + 20 || at + width / 2 > f.b - 20)
                            continue;
                        ObjectId pane = addWindow(world, alongX(f.side) ? at : f.line, alongX(f.side) ? f.line : at, width, sash);
                        if (!pane)
                            continue;
                        openings.push_back((sash ? "sash " : "window ") + point(f, at) + " " + num(width));
                        s.openings.push_back({f.side, f.line, at, width, false, pane});
                        --left;
                        break;
                    }
                }
        }
    }
    void build(int n) {
        enter(n);
        addWalls();
        openings.clear();
        addLinks(n == Street ? plan.links : n == Upstairs ? plan.upperLinks : plan.cellarLinks);
        addWindows();
        for (auto &o : openings)
            line(o);
        addSteps();
    }

    // ---- Furniture ----
    // Whether a footprint, 10 cm away from every wall axis, lies in the room. Furniture also avoids the ways through.
    bool holds(int room, const Rect &r, bool body) const {
        const Floor &f = here();
        Rect g = r.grow(10);
        for (int j = tile(g.z0 - f.z0); j <= tile(g.z1 - 1 - f.z0); ++j)
            for (int i = tile(g.x0 - f.x0); i <= tile(g.x1 - 1 - f.x0); ++i)
                if (f.at(i, j) != room || f.wayAt(i, j) == Flight)
                    return false;
        if (body)
            for (int j = tile(r.z0 - f.z0); j <= tile(r.z1 - 1 - f.z0); ++j)
                for (int i = tile(r.x0 - f.x0); i <= tile(r.x1 - 1 - f.x0); ++i)
                    if (f.wayAt(i, j) == Through)
                        return false;
        return true;
    }
    int indexOf(const Space &s) const { return int(&s - here().spaces.data()); }
    static bool any(const std::vector<Rect> &list, const Rect &r) {
        return std::any_of(list.begin(), list.end(), [&](const Rect &o) { return o.overlaps(r); });
    }
    bool atWindow(const Space &room, const Rect &r, int depth = 40) const {
        for (auto &o : room.openings)
            if (!o.passage && Frame{o.side, o.line, 0, 0}.map(o.at - o.width / 2 - 10, -10, o.at + o.width / 2 + 10, depth).overlaps(r))
                return true;
        return false;
    }
    int doorGap(const Space &room, const Rect &r) const {
        int best = 1000;
        for (auto &o : room.openings)
            if (o.passage)
                best = std::min(best, Frame{o.side, o.line, 0, 0}.map(o.at - 40, 0, o.at + 40, 10).gap(r));
        return best;
    }
    // One piece by its corner and quarter turn, with clearance centimetres of free floor in front.
    ObjectId putAt(Kind kind, const Space &room, int x, int z, int turn, int clearance, int width = 0, int depth = 0) {
        const int w = width ? width : catalog[kind].width, d = depth ? depth : catalog[kind].depth, k = indexOf(room);
        turn &= 3;
        Rect r{x, z, x + (turn & 1 ? d : w), z + (turn & 1 ? w : d)};
        if (!holds(k, r, true) || any(here().clear, r))
            return 0;
        if (room.use == Hall)
            clearance = std::max(clearance, 120); // Protect the aisle from later placements too.
        if (kind == Shelf || kind == Shelves) {
            // Leave a usable passage at either end, or fit the shelf flush to its neighbour.
            for (int side : {turn + 1, turn + 3}) {
                Rect end = frontZone(r, side, 60);
                Rect joint = frontZone(r, side, 10);
                if (holds(k, joint, false) && !any(here().bodies, joint) &&
                    (!holds(k, end, false) || any(here().bodies, end)))
                    return 0;
            }
        }
        Rect zone = frontZone(r, turn, clearance);
        if (clearance && (!holds(k, zone, false) || any(here().bodies, zone)))
            return 0;
        // Use the same rule for regular runs and for individually placed kitchen modules.
        // A side window beyond the wall and curtain must not suppress a wall cabinet.
        const bool window = atWindow(room, r, room.use == Kitchen ? 20 : 40);
        if (room.use == Kitchen && !window) {
            if (kind == CounterCorner)
                kind = UpperCorner;
            if (kind == Counter)
                kind = UpperCounter;
            if (kind == Sink)
                kind = UpperSink;
        }
        const Piece &p = catalog[kind];
        if (window && (p.height > 150 || kind == Basin || kind == DoubleBasin)) // Mirrors rise above the base.
            return 0;
        Rect sides = r;
        int margin = kind == Toilet ? 30 : (kind == Couch || kind == Couch2 || kind == Couch4) ? 60 : 0;
        if (margin) {
            int dx = turn & 1 ? 0 : margin, dz = turn & 1 ? margin : 0;
            sides = {r.x0 - dx, r.z0 - dz, r.x1 + dx, r.z1 + dz};
            if (!holds(k, sides, false) || any(here().bodies, sides))
                return 0;
        }
        size_t lines = here().text.size(), body = here().bodies.size(), zones = here().clear.size();
        ObjectId id = place(world, kind, x, z, turn, width, depth);
        if (!id)
            return 0;
        here().bodies.push_back(r);
        if (margin)
            here().clear.push_back(sides);
        if (kind == Shelf || kind == Shelves)
            for (int side : {turn + 1, turn + 3}) {
                Rect end = frontZone(r, side, 60);
                if (holds(k, end, false) && !any(here().bodies, end))
                    here().clear.push_back(end);
            }
        if (clearance)
            here().clear.push_back(zone);
        std::string text = "furniture " + std::string(p.name) + " " + num(x) + " " + num(z) + " " + num(turn);
        if (width || depth)
            text += " " + num(w) + " " + num(d);
        line(text);
        placed.push_back({id, world.level, lines, body, zones, p.litres > 0});
        if (p.litres > 0)
            fill(kind, room.use);
        return id;
    }
    // The same against a wall: t along it, n away from it, relative quarter turns from facing the room.
    ObjectId put(Kind kind, const Space &room, const Frame &f, int t, int n, int relative, int clearance, int width = 0, int depth = 0) {
        const int w = width ? width : catalog[kind].width, d = depth ? depth : catalog[kind].depth;
        Rect r = relative & 1 ? f.map(t, n, t + d, n + w) : f.map(t, n, t + w, n + d);
        return putAt(kind, room, r.x0, r.z0, f.turn() + relative, clearance, width, depth);
    }
    void undo() {
        Placed p = placed.back();
        placed.pop_back();
        world.remove(p.id);
        here().text.resize(p.line);
        here().bodies.resize(p.body);
        here().clear.resize(p.zones);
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
        static const Loot dishes[] = {{"knife", 1, 40}, {"towel", 1, 30}};
        const Loot *table = nullptr;
        int count = 0;
        auto take = [&](const Loot *t, int n) { table = t, count = n; };
        switch (kind) {
        case Stove: case Stove6: take(oven, 2); break;
        case Bin: case SquareBin: take(trash, 2); break;
        case Fridge: case DoubleFridge: take(fridge, 3); break;
        case Counter: case Island: case UpperCounter: take(counter, 4); break;
        case Sink: case UpperSink: use == LaundryRoom ? take(laundry, 2) : take(sink, 2); break;
        case Basin: case UpperBasin: case DoubleBasin: case BathCounter: take(medicine, 6); break;
        case Wardrobe: case Wardrobe4: case Wardrobe6: take(clothes, 7); break;
        case Nightstand: take(bedside, 4); break;
        case Dresser: take(drawers, 4); break;
        case Washer: case Laundry: take(laundry, 2); break;
        case Shelf: case Shelves:
            use == Living ? take(living, 4) : use == Storage || use == Kitchen ? take(store, 6)
            : use == Closet ? take(drawers, 4) : take(desk, 3);
            break;
        case Cabinet:
            if (use == Bedroom || use == Master) {
                take(clothes, 7);
                break;
            }
            [[fallthrough]];
        case Console: case Television: take(living, 4); break;
        case Desk: take(desk, 3); break;
        case Bench: case ToolChest: take(bench, 5); break;
        case Crate: take(crate, 5); break;
        case Rack: use == Closet ? take(drawers, 4) : take(store, 6); break;
        case Dishwasher: take(dishes, 2); break;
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
    // Two floods over the rooms of the floor, doors open, from the first passage. The wide one, a lane of 76 cm,
    // must touch every passage and every stair landing. The one of the body, every curtain and every container.
    bool reachable() const {
        const Floor &f = here();
        const float body = stanceTable[Standing].radius + .02f, lane = .38f;
        const int x0 = f.x0, z0 = f.z0, cols = f.w * 5 + 1, rows = f.d * 5 + 1;
        std::vector<char> free(cols * rows, 2); // 0 blocked, 1 room for the body, 2 for the lane.
        for (int j = 0; j < rows; ++j)
            for (int i = 0; i < cols; ++i)
                if (f.at(std::min(i / 5, f.w - 1), std::min(j / 5, f.d - 1)) < 0)
                    free[j * cols + i] = 0;
        world.visit({x0 * .01f, z0 * .01f, (x0 + f.w * 50) * .01f, (z0 + f.d * 50) * .01f}, [&](ObjectId, const Fixture &o) {
            if (!(o.flags & Solid) || o.piece == Door + 1)
                return;
            int i0 = std::max(0, int(floorf(((o.box.x - lane) * 100 - x0) / 10))), i1 = std::min(cols - 1, int(ceilf(((o.box.right + lane) * 100 - x0) / 10)));
            int j0 = std::max(0, int(floorf(((o.box.z - lane) * 100 - z0) / 10))), j1 = std::min(rows - 1, int(ceilf(((o.box.front + lane) * 100 - z0) / 10)));
            for (int j = j0; j <= j1; ++j)
                for (int i = i0; i <= i1; ++i) {
                    float x = (x0 + i * 10) * .01f, z = (z0 + j * 10) * .01f;
                    Ground q = o.nearest(x, z);
                    float gap = hypotf(q.x - x, q.z - z);
                    char &c = free[j * cols + i];
                    c = std::min(c, char(gap < body ? 0 : gap < lane ? 1 : 2));
                }
        });
        std::vector<int> goals;
        auto goal = [&](int x, int z) { goals.push_back((z - z0) / 10 * cols + (x - x0) / 10); };
        for (auto &s : f.spaces) {
            for (auto &o : s.openings)
                if (o.passage) {
                    Rect spot = Frame{o.side, o.line, 0, 0}.map(o.at, 40, o.at, 40);
                    goal(spot.x0, spot.z0);
                }
            for (auto &p : s.spots)
                goal(p[0], p[1]);
        }
        if (goals.empty())
            return true;
        std::vector<char> seen(cols * rows);
        std::vector<int> queue;
        for (char need : {char(2), char(1)}) {
            std::fill(seen.begin(), seen.end(), 0);
            queue.assign(1, goals[0]);
            if (free[goals[0]] < need)
                return false;
            seen[goals[0]] = 1;
            for (size_t k = 0; k < queue.size(); ++k) {
                int n = queue[k], i = n % cols, j = n / cols;
                auto go = [&](bool inside, int to) {
                    if (inside && !seen[to] && free[to] >= need)
                        seen[to] = 1, queue.push_back(to);
                };
                go(i > 0, n - 1), go(i < cols - 1, n + 1), go(j > 0, n - cols), go(j < rows - 1, n + cols);
            }
            if (need == 2)
                for (int g : goals)
                    if (!seen[g])
                        return false;
        }
        // Every marked passage tile must contain a reachable standing point, including
        // dead ends that are not on a route between two doors.
        for (int j = 0; j < f.d; ++j)
            for (int i = 0; i < f.w; ++i) {
                if (f.wayAt(i, j) != Through)
                    continue;
                bool reached = false;
                for (int z = 1; z < 5 && !reached; ++z)
                    for (int x = 1; x < 5; ++x)
                        reached |= seen[(j * 5 + z) * cols + i * 5 + x];
                if (!reached)
                    return false;
            }
        for (const auto &room : f.spaces)
            for (const auto &o : room.openings) {
                if (o.passage)
                    continue;
                Frame w{o.side, o.line, 0, 0};
                int half = o.width / 2 + 40;
                bool reached = false;
                for (int n = 40; !reached && n <= 160; n += 10)
                    for (int t = o.at - half; t <= o.at + half && !reached; t += 10) {
                        auto p = w.map(t, n, t, n);
                        int i = tileOf(p.x0 - x0, 10), j = tileOf(p.z0 - z0, 10);
                        const float x = p.x0 * .01f, z = p.z0 * .01f;
                        reached = i >= 0 && j >= 0 && i < cols && j < rows && seen[j * cols + i] &&
                                  nearbyOpening(world, x, z, true) == o.pane && nearbyOpening(world, x + .01f, z - .01f, true) == o.pane &&
                                  nearbyOpening(world, x - .01f, z + .01f, true) == o.pane;
                    }
                if (!reached)
                    return false;
            }
        for (auto &p : placed) {
            if (p.storey != world.level)
                continue;
            const Fixture &o = world.get(p.id);
            int kind = o.piece - 1;
            // A free rectangle can still be cut off from the door. Test actual standing positions.
            if (kind == Tub || kind == Shower || kind == Toilet || kind == Couch || kind == Couch2 || kind == Couch4) {
                auto accessible = [&](int turn) {
                    Rect face = frontZone(f.bodies[p.body], turn, 30);
                    if (turn & 1)
                        face.z0 += 20, face.z1 -= 20;
                    else
                        face.x0 += 20, face.x1 -= 20;
                    for (int z = face.z0; z <= face.z1; z += 10)
                        for (int x = face.x0; x <= face.x1; x += 10) {
                            int i = tileOf(x - x0, 10), j = tileOf(z - z0, 10);
                            if (i >= 0 && j >= 0 && i < cols && j < rows && seen[j * cols + i])
                                return true;
                        }
                    return false;
                };
                if (kind == Couch || kind == Couch2 || kind == Couch4) {
                    if (!accessible(o.turn + 1) || !accessible(o.turn + 3))
                        return false;
                } else if (!accessible(o.turn))
                    return false;
            }
            if (!p.container)
                continue;
            Ground m = o.center();
            if (m.x * 100 < x0 || m.x * 100 > x0 + f.w * 50 || m.z * 100 < z0 || m.z * 100 > z0 + f.d * 50)
                continue;
            int i0 = std::max(0, int((o.box.x * 100 - x0) / 10) - 9), i1 = std::min(cols - 1, int((o.box.right * 100 - x0) / 10) + 9);
            int j0 = std::max(0, int((o.box.z * 100 - z0) / 10) - 9), j1 = std::min(rows - 1, int((o.box.front * 100 - z0) / 10) + 9);
            bool reached = false;
            for (int j = j0; j <= j1 && !reached; ++j)
                for (int i = i0; i <= i1 && !reached; ++i) {
                    if (!seen[j * cols + i])
                        continue;
                    float x = (x0 + i * 10) * .01f, z = (z0 + j * 10) * .01f;
                    // With a centimetre to spare on every side: a reach that only just clears a neighbour depends
                    // on how the position is rounded.
                    reached = true;
                    for (auto [dx, dz] : {std::pair<float, float>{0, 0}, {.01f, .01f}, {-.01f, .01f}, {.01f, -.01f}, {-.01f, -.01f}}) {
                        Ground q = o.nearest(x + dx, z + dz);
                        reached = reached && hypotf(q.x - x, q.z - z) < .85f && world.clearReach(x + dx, z + dz, q.x, q.z, p.id);
                    }
                }
            if (!reached)
                return false;
        }
        return true;
    }
    static int tileOf(int cm, int step) { return cm < 0 ? -1 : cm / step; }
    // Keeps the pieces placed since mark while the floor stays walkable, or takes them all out.
    bool keep(size_t mark) {
        if (placed.size() > mark && reachable())
            return true;
        while (placed.size() > mark)
            undo();
        return false;
    }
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
    bool corner(Kind kind, const Space &room, int clearance, int width = 0) {
        int w = width ? width : catalog[kind].width;
        return best(kind, room, clearance, [&](const Frame &f, int t, const Rect &r) {
            int cost = edge(f, t, w) + (atWindow(room, r) ? 60 : 0) + std::max(0, 90 - doorGap(room, r)) / 2;
            for (auto &p : placed) // Two of the same go to different corners.
                if (p.storey == world.level && world.get(p.id).piece == kind + 1) {
                    const Box &b = world.get(p.id).box;
                    Rect other{int(b.x * 100), int(b.z * 100), int(b.right * 100), int(b.front * 100)};
                    cost += std::max(0, 150 - r.gap(other)) / 2;
                }
            return cost;
        }, width);
    }
    bool middle(Kind kind, const Space &room, int clearance, int width = 0) {
        int w = width ? width : catalog[kind].width;
        return best(kind, room, clearance, [&](const Frame &f, int t, const Rect &r) {
            return off(f, t, w) + (atWindow(room, r) ? 60 : 0) + std::max(0, 90 - doorGap(room, r)) / 2;
        }, width);
    }

    // ---- Rooms ----
    // Fit a rug to the exposed floor after furnishing.
    void rug(const Space &room) {
        const Rect r = room.box;
        bool bath = room.use == Bath || room.use == Powder;
        int length = bath ? 100 : room.use == Master ? 200 : 150, width = bath ? 50 : 100, best = INT32_MIN;
        Rect chosen{};
        for (int turn : {0, 1}) {
            int w = turn ? width : length, d = turn ? length : width;
            for (int z = r.z0 + 50; z + d <= r.z1 - 50; z += 50)
                for (int x = r.x0 + 50; x + w <= r.x1 - 50; x += 50) {
                    Rect patch{x, z, x + w, z + d};
                    if (!holds(indexOf(room), patch, false))
                        continue;
                    int exposed = w * d;
                    for (auto &b : here().bodies)
                        if (patch.overlaps(b))
                            exposed -= (std::min(x + w, b.x1) - std::max(x, b.x0)) * (std::min(z + d, b.z1) - std::max(z, b.z0));
                    int score = exposed - abs(2 * x + w - r.x0 - r.x1) - abs(2 * z + d - r.z0 - r.z1);
                    if (score > best)
                        best = score, chosen = patch;
                }
        }
        if (best > INT32_MIN)
            floor(chosen, bath ? "runner" : "rug");
    }
    // The head on a wall without windows, away from the door, nightstands beside it, a walkway around it.
    bool bed(const Space &room, bool two) {
        const Kind kind = two ? Bed : Single;
        const int w = catalog[kind].width, d = catalog[kind].depth;
        const bool tucked = !two && rng.chance(60); // Single beds often stand in a corner.
        for (int sides : {two ? 2 : 1, 1, 0})
            for (auto &s : spotsFor(room, w, d, [&](const Frame &f, int t, const Rect &r) {
                     int cost = tucked ? edge(f, t, w) : off(f, t, w) / 2;
                     cost += atWindow(room, r, 30) ? 160 : 0;
                     for (auto &o : room.openings)
                         if (o.passage && o.side == f.side && o.line == f.line)
                             cost += 80;
                     return cost + std::max(0, 120 - doorGap(room, r));
                 })) {
                auto wall = [&](int side) { return side < 0 ? s.t - s.f.start() < 20 : s.f.end() - s.t - w < 20; };
                if (!wall(-1) + !wall(1) < sides)
                    continue;
                size_t mark = placed.size(), zones = here().clear.size();
                if (!put(kind, room, s.f, s.t, 0, 0, 70))
                    continue;
                int stands = 0;
                bool fits = true;
                for (int side : {-1, 1}) {
                    if (wall(side))
                        continue;
                    int at = side < 0 ? s.t - 70 : s.t + w;
                    Rect lane = s.f.map(at, 45, at + 70, d);
                    if (sides && holds(indexOf(room), lane, false) && !any(here().bodies, lane))
                        here().clear.push_back(lane);
                    else
                        fits = fits && sides < 2;
                    if (two || side > 0 || rng.chance(50) || !stands)
                        stands += put(Nightstand, room, s.f, side < 0 ? s.t - 50 : s.t + w, 0, 0, 0) != 0;
                }
                if (fits && (stands || !sides) && keep(mark))
                    return true;
                while (placed.size() > mark)
                    undo();
                here().clear.resize(zones);
            }
        return false;
    }
    void desk(const Space &room) {
        for (auto &s : spotsFor(room, 120, 60, [&](const Frame &f, int t, const Rect &r) {
                 return edge(f, t, 120) + (atWindow(room, r) ? 0 : 40) + std::max(0, 100 - doorGap(room, r));
             })) {
            size_t mark = placed.size(), zones = here().clear.size();
            if (!put(Desk, room, s.f, s.t, 0, 0, 0))
                continue;
            Rect pull = s.f.map(s.t, 60, s.t + 120, 140); // Room to pull the chair out.
            if (holds(indexOf(room), pull, false) && !any(here().bodies, pull) && put(Chair, room, s.f, s.t + 30, 60, 2, 0)) {
                here().clear.push_back(pull);
                if (keep(mark))
                    return;
            }
            while (placed.size() > mark)
                undo();
            here().clear.resize(zones);
        }
    }
    void bedroom(const Space &room) {
        const bool master = room.use == Master, large = room.area() >= 14;
        const bool two = master || (large && rng.chance(45));
        if (!bed(room, two) && two)
            bed(room, false);
        // Clothes on a blind wall. A large bedroom has a wider wardrobe.
        auto blind = [&](int w) {
            return [this, &room, w](const Frame &f, int t, const Rect &r) {
                return atWindow(room, r) ? -1 : edge(f, t, w) + std::max(0, 90 - doorGap(room, r)) / 2;
            };
        };
        if (!(large && rng.chance(60) && best(Wardrobe4, room, 90, blind(240))) && !best(Wardrobe, room, 80, blind(160)))
            best(Cabinet, room, 70, blind(100));
        if (master || rng.chance(45))
            middle(Dresser, room, 80);
        if (!two || (large && rng.chance(30)))
            desk(room);
        if (!two && rng.chance(60))
            corner(rng.chance(50) ? Shelf : Shelves, room, 80);
        if (large && rng.chance(room.area() >= 20 ? 85 : 40))
            corner(Armchair, room, 60);
        if (room.area() >= 20) {
            corner(rng.chance(50) ? Shelf : Shelves, room, 80);
            if (rng.chance(50))
                middle(Console, room, 70);
        }
        if (rng.chance(50))
            corner(Fern, room, 0);
        if (rng.chance(30))
            corner(Laundry, room, 0);
        if (rng.chance(30))
            corner(FloorLamp, room, 0);
    }
    void office(const Space &room) {
        desk(room);
        corner(Shelf, room, 80);
        if (rng.chance(70))
            corner(Shelves, room, 80);
        if (rng.chance(60))
            corner(Armchair, room, 60);
        if (room.area() >= 11 && rng.chance(50))
            middle(Console, room, 80);
        corner(rng.chance(50) ? Fern : FloorLamp, room, 0);
        corner(binModel(), room, 0);
    }
    // Same footprint and loot. Keep the layout random sequence unchanged.
    Kind binModel() const {
        Rng choice = rng;
        return choice.chance(50) ? Bin : SquareBin;
    }
    // Across the end of the room. Only half of its front stays free, on the side of the door: the toilet or the
    // basin stand right beside the other half, as in any small bathroom.
    bool tub(const Space &room) {
        for (auto &s : spotsFor(room, 170, 70, [&](const Frame &f, int t, const Rect &r) {
                 return 3 * edge(f, t, 170) + (f.length() - 170) / 2 + std::max(0, 200 - doorGap(room, r)) + (atWindow(room, r) ? 40 : 0);
             })) {
            size_t mark = placed.size(), zones = here().clear.size();
            if (!put(Tub, room, s.f, s.t, 0, 0, 0))
                continue;
            Rect a = s.f.map(s.t, 70, s.t + 80, 130), b = s.f.map(s.t + 90, 70, s.t + 170, 130);
            if (doorGap(room, b) < doorGap(room, a))
                std::swap(a, b);
            if (holds(indexOf(room), a, false) && !any(here().bodies, a)) {
                here().clear.push_back(a);
                if (keep(mark))
                    return true;
            }
            while (placed.size() > mark)
                undo();
            here().clear.resize(zones);
        }
        return false;
    }
    // Extend the vanity or worktop along its wall before considering a separate run.
    bool extendCounter(const Space &room, size_t first, bool bath) {
        Kind kind = bath ? BathCounter : Counter;
        for (int width = bath ? 90 : 80; width >= (bath ? 90 : 40); width -= 10) {
            auto rank = [&](const Frame &f, int t, const Rect &r) {
                bool joined = false;
                for (size_t j = first; j < placed.size(); ++j) {
                    const auto &p = placed[j];
                    const Fixture &o = world.get(p.id);
                    if (o.piece == Shower + 1)
                        continue;
                    const Rect &other = here().bodies[p.body];
                    int gap = r.gap(other);
                    bool same = o.turn == f.turn() && (alongX(f.side) ? r.z0 == other.z0 : r.x0 == other.x0);
                    if (same && gap == 0)
                        joined = true;
                    else if (gap < (bath ? 80 : 40) && (bath || same))
                        return -1;
                }
                if (joined)
                    return 0;
                if (bath && placed.size() > first + 1 && world.get(placed.back().id).piece == BathCounter + 1)
                    return -1;
                return width < 80 ? -1 : 500 + edge(f, t, width) + std::max(0, 90 - doorGap(room, r));
            };
            if (best(kind, room, bath ? 60 : 90, rank, width))
                return true;
        }
        return false;
    }
    // Keep the toilet near the middle of a wall. Fit a real sink before optional storage.
    void bath(const Space &room) {
        if (room.use == Bath)
            tub(room);
        auto wall = [&](int w, int weight, int door) {
            return [this, &room, w, weight, door](const Frame &f, int t, const Rect &r) {
                int cost = weight * edge(f, t, w) + (atWindow(room, r) ? 50 : 0) + std::max(0, door - doorGap(room, r)) / 2;
                for (auto &o : room.openings) // Better not on the wall of the door.
                    if (o.passage && o.side == f.side && o.line == f.line)
                        cost += 40;
                return cost;
            };
        };
        middle(Toilet, room, 60);
        const float area = room.area();
        size_t vanity = placed.size();
        Kind sink = Basin;
        if (room.use == Powder)
            sink = rng.chance(60) ? Pedestal : Basin;
        else if (area >= 8.5f && rng.chance(65))
            sink = DoubleBasin;
        else if (rng.chance(35))
            sink = UpperBasin;
        // Try both ends of a continuous vanity before committing to a stand-alone sink.
        auto pair = [&](Kind bowl) {
            const int w = catalog[bowl].width;
            for (auto &s : spotsFor(room, w + 90, 50, wall(w + 90, 1, 60)))
                for (int offset : {0, 90}) {
                    if (!put(bowl, room, s.f, s.t + offset, 0, 0, 60))
                        continue;
                    if (put(BathCounter, room, s.f, s.t + (offset ? 0 : w), 0, 0, 60) && keep(vanity))
                        return true;
                    while (placed.size() > vanity)
                        undo();
                }
            return false;
        };
        bool joined = area >= 5 && sink != Pedestal && (pair(sink) || (sink == DoubleBasin && pair(Basin)));
        if (!joined && !best(sink, room, 60, wall(catalog[sink].width, 1, 60)) &&
            (sink == Basin || !best(Basin, room, 60, wall(60, 1, 60))))
            best(Pedestal, room, 60, wall(60, 1, 60));
        size_t afterSink = placed.size();
        if (area >= 8)
            best(Shower, room, 70, wall(90, 3, 80));
        if (area >= 5 && afterSink > vanity)
            for (int i = joined ? 1 : 0; i < (area >= 8 ? 2 : 1); ++i)
                if (!extendCounter(room, vanity, true))
                    break;
        if (rng.chance(50))
            corner(Laundry, room, 0);
        if (rng.chance(40))
            corner(binModel(), room, 0);
        if (area >= 9 && rng.chance(50))
            corner(Shelves, room, 70);
    }
    void laundry(const Space &room) {
        corner(Washer, room, 80);
        if (rng.chance(80))
            corner(Sink, room, 80, 80);
        if (rng.chance(60))
            corner(Rack, room, 70);
        if (rng.chance(50))
            corner(Boiler, room, 70);
        corner(Laundry, room, 0);
        if (room.area() >= 8 && rng.chance(50))
            corner(Shelves, room, 70);
    }
    void closet(const Space &room) {
        const bool pantry = rng.chance(50);
        corner(pantry ? Rack : Shelves, room, 60);
        if (room.area() >= 4)
            corner(pantry ? Shelves : Wardrobe, room, 60);
        if (room.area() >= 6)
            corner(Rack, room, 60);
        if (rng.chance(60))
            corner(rng.chance(50) ? Laundry : binModel(), room, 0);
    }
    // ---- Kitchen ----
    // Cabinets run along a wall from one free end to the other: the sink under the window, the fridge at the end,
    // the stove between counters. What does not fit goes on the wall around the corner.
    struct Module {
        Kind kind;
        int width;
    };
    // The longest free stretch of a wall for cabinets, 60 cm deep with the aisle in front.
    void freeRun(const Space &room, const Frame &f, int &a, int &b) {
        a = b = f.start();
        for (int t = f.start(), from = t; t < f.end(); t += 10) {
            Rect strip = f.map(t, 0, t + 10, 60), aisle = f.map(t, 60, t + 10, 160);
            bool free = holds(indexOf(room), strip, true) && !any(here().clear, strip) && !any(here().bodies, strip) &&
                        holds(indexOf(room), aisle, false) && !any(here().bodies, aisle);
            if (!free)
                from = t + 10;
            else if (t + 10 - from > b - a)
                a = from, b = t + 10;
        }
    }
    bool counterAt(const Space &room, const Frame &f, int t, int width) {
        // Two shorter counters read better than a long one.
        if (width > 120) {
            int half = width / 20 * 10;
            return counterAt(room, f, t, half) && counterAt(room, f, t + half, width - half);
        }
        return put(Counter, room, f, t, 0, 0, 100, width, 60);
    }
    // Lays the modules tightly between a and b, filling with counters. The sink looks for the window.
    bool run(const Space &room, const Frame &f, int a, int b, const std::vector<Module> &modules) {
        int total = 0;
        for (auto &m : modules)
            total += m.width;
        int slack = (b - a) - total;
        if (slack < 0)
            return false;
        const int gaps = int(modules.size()); // One before each module: the last one closes the run.
        std::vector<int> fillers(gaps + 1);
        int window = -1, sink = -1;
        for (auto &o : room.openings)
            if (!o.passage && o.side == f.side && o.line == f.line && o.at > a && o.at < b)
                window = o.at;
        for (int i = 0; i < gaps; ++i)
            if (modules[i].kind == Sink)
                sink = i;
        // Counters of 40 cm or more, or none.
        auto share = [&](int length, int from, int to) { // Evenly over the gaps from..to.
            int n = to - from + 1;
            while (n > 1 && length / n < 40)
                --n;
            for (int i = 0; i < n; ++i) {
                int part = i == n - 1 ? length : length / (n - i) / 10 * 10;
                fillers[from + i] = part;
                length -= part;
            }
        };
        if (sink >= 0 && window >= 0) {
            int before = 0;
            for (int i = 0; i < sink; ++i)
                before += modules[i].width;
            int left = std::clamp(snap(window - modules[sink].width / 2, 10) - a - before, 0, slack);
            if (left < 40)
                left = left < 20 || slack < 40 ? 0 : 40;
            if (slack - left < 40 && slack != left)
                left = slack >= 80 ? slack - 40 : slack;
            share(left, 0, sink);
            if (sink < gaps - 1)
                share(slack - left, sink + 1, gaps - 1);
            else
                fillers[gaps] = slack - left;
        } else
            share(slack, 0, gaps - 1);
        // Widen the sink base for small remainders. Appliance-only runs leave them at the outer end.
        int extra = 0;
        for (int &width : fillers)
            if (width < 40) {
                extra += width;
                width = 0;
            }
        int t = a;
        for (int i = 0; i <= gaps; ++i) {
            if (fillers[i]) {
                if (!counterAt(room, f, t, fillers[i]))
                    return false;
                t += fillers[i];
            }
            if (i == gaps)
                break;
            const Module &m = modules[i];
            if (!put(m.kind, room, f, t, 0, 0, 100, m.kind == Sink ? m.width + extra : 0))
                return false;
            t += m.width + (m.kind == Sink ? extra : 0);
        }
        return true;
    }
    bool cabinets(const Space &room) {
        const Kind cold = wide && room.area() >= 13 ? DoubleFridge : Fridge, stove = wide && room.area() >= 13 ? Stove6 : Stove;
        const Module fridge{cold, catalog[cold].width}, oven{stove, catalog[stove].width}, sink{Sink, 100}, washer{Dishwasher, 60};
        const bool dishes = room.area() >= 12 && rng.chance(50);
        struct Wall {
            Frame f;
            int a, b, cost;
        };
        std::vector<Wall> walls;
        for (auto &f : frames(indexOf(room))) {
            Wall w{f, 0, 0, 0};
            freeRun(room, f, w.a, w.b);
            bool window = false;
            for (auto &o : room.openings)
                window |= !o.passage && o.side == f.side && o.line == f.line && o.at > w.a && o.at < w.b;
            if (w.b - w.a < 100)
                continue;
            w.cost = 400 - std::min(400, w.b - w.a) - (window ? 130 : 0) + rng.below(60);
            walls.push_back(w);
        }
        std::stable_sort(walls.begin(), walls.end(), [](const Wall &p, const Wall &q) { return p.cost < q.cost; });
        auto attempt = [&](const Wall &m, const Wall *n) {
            size_t mark = placed.size();
            bool done;
            if (!n) { // One wall holds everything. The fridge goes to the end away from the sink's window.
                std::vector<Module> row{sink, oven, fridge};
                if (dishes && m.b - m.a >= 420)
                    row.insert(row.begin() + 1, washer);
                Frame f = m.f;
                bool flip = rng.chance(50);
                if (flip)
                    std::reverse(row.begin(), row.end());
                done = run(room, f, m.a, std::min(m.b, m.a + 520), row);
            } else {
                // Both runs start beyond the shared 60 cm corner so every door opens fully.
                bool low = std::min(abs(n->f.line - m.f.a), abs(n->f.line - m.f.b)) == abs(n->f.line - m.f.a);
                bool near = abs(m.f.line - n->f.a) < abs(m.f.line - n->f.b);
                int a = m.a, b = m.b, c = near ? std::max(n->a, m.f.line + 70) : n->a, d = near ? n->b : std::min(n->b, m.f.line - 70);
                std::vector<Module> first{sink}, second{oven, fridge};
                if (dishes && b - a >= 320)
                    first.push_back(washer);
                if (low && a > m.f.start() + 5)
                    return false; // The corner itself is taken: not a corner kitchen.
                if (!low && b < m.f.end() - 5)
                    return false;
                if (near ? c > m.f.line + 75 : d < m.f.line - 75)
                    return false;
                (near ? d : c) = near ? std::min(d, c + 330) : std::max(c, d - 330);
                done = b - a >= 220 && counterAt(room, m.f, low ? a + 60 : b - 120, 60) &&
                       run(room, m.f, low ? a + 120 : a, low ? b : b - 120, first);
                if (!near)
                    std::reverse(second.begin(), second.end());
                // Leave sub-module slack at the exposed end, never next to the corner.
                int spare = d - c - oven.width - fridge.width;
                if (!near && spare > 0 && spare < 40)
                    c += spare;
                done = done && run(room, n->f, c, d, second);
                if (done) {
                    // Local back-left is the intersection of the two walls.
                    bool north = m.f.side == North || n->f.side == North;
                    bool west = m.f.side == West || n->f.side == West;
                    int turn = north ? (west ? 0 : 1) : (west ? 3 : 2);
                    done = put(CounterCorner, room, m.f, low ? a : b - 60, 0, turn - m.f.turn(), 0);
                }
            }
            if (done && keep(mark))
                return true;
            while (placed.size() > mark)
                undo();
            return false;
        };
        const bool prefersCorner = rng.chance(70);
        for (int pass : {0, 1, 2})
            for (auto &m : walls) {
                if (pass == 2) { // Doors on every corner: two separate runs.
                    for (auto &n : walls)
                        if (&n != &m) {
                            size_t mark = placed.size();
                            if (run(room, m.f, m.a, std::min(m.b, m.a + 300), {sink}) &&
                                run(room, n.f, n.a, std::min(n.b, n.a + 300), {oven, fridge}) && keep(mark))
                                return true;
                            while (placed.size() > mark)
                                undo();
                        }
                } else if ((pass == 0) == prefersCorner) {
                    for (auto &n : walls)
                        if (alongX(m.f.side) != alongX(n.f.side) && (n.f.line == m.f.a || n.f.line == m.f.b) &&
                            (m.f.line == n.f.a || m.f.line == n.f.b) && attempt(m, &n))
                            return true;
                } else if (m.b - m.a >= 100 + oven.width + fridge.width && attempt(m, nullptr))
                    return true;
            }
        return false;
    }
    void kitchen(const Space &room, bool eatIn) {
        if (!cabinets(room)) { // Irregular walls: piece by piece, wherever each fits.
            for (Kind k : {Fridge, Stove})
                corner(k, room, 90);
            size_t first = placed.size();
            middle(Sink, room, 90, 100);
            for (int i = 0; i < 2; ++i)
                if (!extendCounter(room, first, false))
                    break;
        }
        bool seated = false;
        if (room.area() >= 18 && rng.chance(60))
            seated = island(room);
        if (!seated && eatIn)
            seated = table(room, true);
        if (room.area() >= 13 && rng.chance(60))
            corner(Shelves, room, 80);
        corner(binModel(), room, 0);
        if (rng.chance(30))
            corner(Fern, room, 0);
    }
    // An island with aisles all around and two stools on one side.
    bool island(const Space &room) {
        const Rect in = room.box.grow(-10);
        for (int turn : {0, 1}) {
            int w = turn ? 90 : 160, d = turn ? 160 : 90, bestGap = 95;
            Rect chosen{};
            for (int z = in.z0; z + d <= in.z1; z += 10)
                for (int x = in.x0; x + w <= in.x1; x += 10) {
                    Rect r{x, z, x + w, z + d}, seats = turn ? Rect{x + w, z, x + w + 40, z + d} : Rect{x, z + d, x + w, z + d + 40};
                    if (!holds(indexOf(room), r.grow(90), false) || !holds(indexOf(room), seats, true) || any(here().clear, seats))
                        continue;
                    int gap = 300;
                    for (auto &b : here().bodies)
                        gap = std::min({gap, b.gap(r), b.gap(seats) + 10});
                    if (gap > bestGap)
                        bestGap = gap, chosen = r;
                }
            size_t mark = placed.size();
            // The aisle of the cabinets reaches the island, so its own body is checked by hand above.
            if (!chosen.w())
                continue;
            auto zones = here().clear;
            here().clear.erase(std::remove_if(here().clear.begin(), here().clear.end(), [&](const Rect &c) { return c.overlaps(chosen) && c.w() * c.d() <= 120 * 130; }), here().clear.end());
            bool fits = !any(here().clear, chosen) && putAt(Island, room, chosen.x0, chosen.z0, turn ? 1 : 0, 0);
            here().clear = zones;
            if (fits) {
                for (int i : {20, 100}) // Facing it.
                    turn ? putAt(Stool, room, chosen.x1, chosen.z0 + i, 1, 0) : putAt(Stool, room, chosen.x0 + i, chosen.z1, 2, 0);
                if (keep(mark))
                    return true;
            }
        }
        return false;
    }
    // A table with chairs on its long sides, where the room leaves the most space around it: 80 cm to walk
    // behind the chairs, or 50 in a small room. Six, four or two seats, the largest that fits.
    bool table(const Space &room, bool small) {
        struct Size {
            int w, d;
        };
        static const Size sizes[] = {{160, 90}, {120, 80}, {80, 80}};
        const Rect in = room.box.grow(-10);
        for (int k = small; k < 3; ++k)
            for (int aisle : {80, 50}) {
                struct Seat {
                    int x, z, turn, cost;
                };
                std::vector<Seat> seats;
                for (int turn : {0, 1}) {
                    int w = turn ? sizes[k].d : sizes[k].w, d = turn ? sizes[k].w : sizes[k].d;
                    int ax = turn ? 50 + aisle : aisle, az = turn ? aisle : 50 + aisle;
                    for (int z = in.z0 + az; z + d + az <= in.z1; z += 10)
                        for (int x = in.x0 + ax; x + w + ax <= in.x1; x += 10) {
                            Rect all{x - ax, z - az, x + w + ax, z + d + az};
                            Rect set = turn ? Rect{x - 50, z, x + w + 50, z + d} : Rect{x, z - 50, x + w, z + d + 50};
                            if (!holds(indexOf(room), all, false) || any(here().bodies, all) || !holds(indexOf(room), set, true) || any(here().clear, set))
                                continue;
                            int gap = 160;
                            for (auto &b : here().bodies)
                                gap = std::min(gap, b.gap(set));
                            // In a dining room, in the middle. Elsewhere away from the rest, close to the kitchen.
                            int cost = room.use == DiningRoom ? abs(2 * x + w - in.x0 - in.x1) + abs(2 * z + d - in.z0 - in.z1) : 160 - gap;
                            seats.push_back({x, z, turn, cost + rng.below(10)});
                        }
                }
                std::stable_sort(seats.begin(), seats.end(), [](const Seat &a, const Seat &b) { return a.cost < b.cost; });
                if (seats.size() > 12)
                    seats.resize(12);
                for (auto &s : seats) {
                    size_t mark = placed.size(), zones = here().clear.size();
                    int w = s.turn ? sizes[k].d : sizes[k].w, d = s.turn ? sizes[k].w : sizes[k].d;
                    if (!putAt(Dining, room, s.x, s.z, s.turn, 0, sizes[k].w, sizes[k].d))
                        continue;
                    int length = s.turn ? d : w, per = std::max(1, length / 60), chairs = 0;
                    for (int i = 0; i < per; ++i) {
                        int a = length * (2 * i + 1) / (2 * per) - 25;
                        a -= ((a % 10) + 10) % 10;
                        if (s.turn) {
                            chairs += putAt(Chair, room, s.x - 50, s.z + a, 3, 0) != 0;
                            chairs += putAt(Chair, room, s.x + w, s.z + a, 1, 0) != 0;
                        } else {
                            chairs += putAt(Chair, room, s.x + a, s.z - 50, 0, 0) != 0;
                            chairs += putAt(Chair, room, s.x + a, s.z + d, 2, 0) != 0;
                        }
                    }
                    if (chairs >= 2 && keep(mark)) {
                        int ax = s.turn ? 50 + aisle : aisle, az = s.turn ? aisle : 50 + aisle;
                        here().clear.push_back({s.x - ax, s.z - az, s.x + w + ax, s.z + d + az}); // After the chairs.
                        return true;
                    }
                    while (placed.size() > mark)
                        undo();
                    here().clear.resize(zones);
                }
            }
        return false;
    }
    void dining(const Space &room) {
        table(room, false);
        if (rng.chance(80))
            middle(Console, room, 70);
        if (rng.chance(40))
            corner(Cabinet, room, 70);
        if (rng.chance(60))
            corner(Fern, room, 0);
    }
    // ---- Living room ----
    // Free distance from a wall to the far side of the room, over a stretch of it.
    int depthAt(const Space &room, const Frame &f, int t0, int t1) const {
        int n = 0;
        while (n < 1200 && holds(indexOf(room), f.map(t0, n, t1, n + 10), false))
            n += 10;
        return n;
    }
    // Whether there is wall behind a stretch, and not a part of the room that goes on past a corner.
    bool backed(const Space &room, const Frame &f, int t0, int t1) const {
        for (int t = t0; t < t1; t += 10) {
            Rect r = f.map(t, -20, t + 1, -20);
            if (here().at(tileOf(r.x0 - here().x0, 50), tileOf(r.z0 - here().z0, 50)) == indexOf(room))
                return false;
        }
        return true;
    }
    // Whether the way through crosses a rectangle.
    bool crossed(const Rect &r) const {
        for (int j = tile(r.z0 - here().z0); j <= tile(r.z1 - 1 - here().z0); ++j)
            for (int i = tile(r.x0 - here().x0); i <= tile(r.x1 - 1 - here().x0); ++i)
                if (here().wayAt(i, j) == Through)
                    return true;
        return false;
    }
    // The sofa faces the TV across a coffee table, the group in one part of the room without the way through
    // between them: the sofa against the wall, or floating in a deep room with a walkway behind.
    bool sofaSet(const Space &room) {
        const float area = room.area();
        for (Kind sofa : {area >= 30 ? Couch4 : Couch, Couch, Couch2}) {
            const int w = catalog[sofa].width;
            struct Group {
                Frame f;
                int t, cost, depth;
                bool floating;
            };
            std::vector<Group> groups;
            for (auto &f : frames(indexOf(room)))
                for (int t = f.start(); t + w <= f.end(); t += 10) {
                    int depth = depthAt(room, f, t, t + w);
                    if (depth < 280)
                        continue;
                    int common = off(f, t, w) / 2 + rng.below(40);
                    for (auto &o : room.openings)
                        if (o.passage && o.side == f.side && o.line == f.line)
                            common += 30;
                    if (depth <= 620) { // TV on the wall across.
                        Rect between = f.map(t, 90, t + w, depth - 40);
                        groups.push_back({f, t, common + abs(depth - 400) / 3 + (crossed(between) ? 220 : 0) + (atWindow(room, f.map(t, 0, t + w, 30)) ? 20 : 0), depth, false});
                    }
                    if (depth >= 430) // TV on this wall.
                        groups.push_back({f, t, common + 60 + (crossed(f.map(t, 0, t + w, 330)) ? 220 : 0) + (atWindow(room, f.map(t, 0, t + w, 30)) ? 60 : 0), depth, true});
                }
            std::stable_sort(groups.begin(), groups.end(), [](const Group &a, const Group &b) { return a.cost < b.cost; });
            int tries = 0;
            for (auto &g : groups) {
                if (++tries > 260)
                    break;
                size_t mark = placed.size(), zones = here().clear.size();
                const Frame &f = g.f;
                const int mid = g.t + w / 2;
                auto fail = [&] {
                    while (placed.size() > mark)
                        undo();
                    here().clear.resize(zones);
                };
                const Kind low = rng.chance(35) ? OvalCoffee : Coffee;
                const int lw = catalog[low].width, ld = catalog[low].depth;
                int seat, tableAt; // Distance from the wall to the sofa and to the coffee table.
                if (g.floating) {
                    seat = 240, tableAt = 140;
                    if (!put(Television, room, f, snap(mid - 80, 10), 0, 0, 90) || !put(sofa, room, f, g.t, seat, 2, 0) ||
                        !put(low, room, f, snap(mid - lw / 2, 10), tableAt, 2, 0)) {
                        fail();
                        continue;
                    }
                    here().clear.push_back(f.map(g.t, 40, g.t + w, 130));
                    here().clear.push_back(f.map(g.t, seat + 90, g.t + w, seat + 170)); // Walkway behind.
                } else {
                    seat = 0, tableAt = 140;
                    if (!put(sofa, room, f, g.t, 0, 0, 0) || !put(low, room, f, snap(mid - lw / 2, 10), tableAt, 0, 0)) {
                        fail();
                        continue;
                    }
                    here().clear.push_back(f.map(g.t, 90, g.t + w, 140)); // Knees and feet.
                    Frame across = f;
                    across.side = opposite(f.side);
                    across.line = f.line + (f.side == North || f.side == West ? 1 : -1) * (g.depth + 20);
                    bool tv = false;
                    for (int shift : {0, 20, -20, 40, -40, 70, -70})
                        if (backed(room, across, snap(mid - 80 + shift, 10), snap(mid - 80 + shift, 10) + 160) &&
                            put(Television, room, across, snap(mid - 80 + shift, 10), 0, 0, 80)) {
                            tv = true;
                            break;
                        }
                    if (!tv) {
                        fail();
                        continue;
                    }
                }
                if (!keep(mark)) {
                    here().clear.resize(zones);
                    continue;
                }
                around(room, f, g.t, w, g.floating, tableAt, ld);
                return true;
            }
        }
        return false;
    }
    // Armchairs at the ends of the coffee table, turned to it, a side table and a lamp by the sofa, and a rug.
    void around(const Space &room, const Frame &f, int t, int w, bool floating, int tableAt, int ld) {
        int chairs = 0, most = room.area() >= 26 ? 2 : 1;
        for (int side : rng.chance(50) ? std::array<int, 2>{1, -1} : std::array<int, 2>{-1, 1}) {
            if (chairs == most || !rng.chance(75))
                continue;
            size_t mark = placed.size();
            int at = side > 0 ? t + w / 2 + 110 : t + w / 2 - 190, n = tableAt + ld / 2 - 40;
            chairs += put(Armchair, room, f, snap(at, 10), n / 10 * 10, f.facing(-side), 0) && keep(mark);
        }
        if (!floating)
            for (int side : {1, -1}) {
                size_t mark = placed.size();
                Kind k = side > 0 ? (rng.chance(50) ? SideTable : SquareSide) : FloorLamp;
                if (rng.chance(65))
                    put(k, room, f, side > 0 ? t + w : t - catalog[k].width, 0, 0, 0) && keep(mark);
            }
        Rect rug = f.map(t, tableAt - 40, t + w, tableAt + ld + 40);
        rug = {(rug.x0 + 5000) / 50 * 50 - 5000, (rug.z0 + 5000) / 50 * 50 - 5000, (rug.x1 + 5049) / 50 * 50 - 5000, (rug.z1 + 5049) / 50 * 50 - 5000};
        if (holds(indexOf(room), rug.grow(-10), false))
            floor(rug, rng.chance(70) ? "rug" : "carpet");
    }
    void living(const Space &room, bool eatIn) {
        if (!sofaSet(room)) {
            if (!middle(Couch, room, 80))
                middle(Couch2, room, 80);
            middle(Television, room, 90);
        }
        if (eatIn)
            table(room, room.area() < 24);
        corner(rng.chance(50) ? Shelf : Shelves, room, 80);
        if (room.area() >= 25 && rng.chance(60))
            corner(Shelf, room, 80);
        if (rng.chance(70))
            middle(Console, room, 80);
        // Without a table to fill it, the rest of a large room gets a place to read or work.
        if (room.area() >= 24) {
            size_t before = placed.size();
            if (corner(Armchair, room, 60))
                beside(room, before);
            if (rng.chance(50))
                corner(Cabinet, room, 80);
            if (!eatIn && rng.chance(45))
                desk(room);
            if (room.area() >= 32 && rng.chance(60))
                middle(Couch2, room, 80);
        }
        for (int i = 1 + rng.below(2) + (room.area() >= 30); i > 0; --i)
            corner(Fern, room, 0);
        if (rng.chance(40))
            corner(FloorLamp, room, 0);
    }
    // A side table next to the piece placed at an index, on the same wall.
    void beside(const Space &room, size_t index) {
        const Fixture o = world.get(placed[index].id);
        const int x0 = lroundf(o.box.x * 100), z0 = lroundf(o.box.z * 100), x1 = lroundf(o.box.right * 100), z1 = lroundf(o.box.front * 100);
        size_t mark = placed.size();
        const Kind k = rng.chance(50) ? SideTable : FloorLamp;
        const int w = catalog[k].width;
        const bool x = !(o.turn & 1); // Its back runs along X.
        for (int side : {0, 1}) {
            int a = x ? (side ? x1 : x0 - w) : (o.turn == 3 ? x0 : x1 - w), b = x ? (o.turn == 0 ? z0 : z1 - w) : (side ? z1 : z0 - w);
            if (putAt(k, room, a, b, o.turn, 0) && keep(mark))
                return;
        }
    }
    void hall(const Space &room) {
        for (int i = room.area() >= 9 ? 2 : 1; i > 0; --i)
            if (rng.chance(60))
                corner(rng.chance(65) ? Console : Shelf, room, 80);
        if (rng.chance(50))
            corner(Fern, room, 0);
    }
    void furnish() {
        bool dining = false, eaten = false;
        for (auto &s : floors[Street].spaces)
            dining |= s.use == DiningRoom;
        for (int n = 0; n < storeys; ++n) {
            enter(n);
            // The kitchen first: a table in it leaves the living room for the sofas.
            std::vector<Space *> order;
            for (auto &s : here().spaces)
                order.push_back(&s);
            std::stable_sort(order.begin(), order.end(), [](const Space *a, const Space *b) { return (a->use == Kitchen) > (b->use == Kitchen); });
            for (Space *p : order) {
                Space &s = *p;
                switch (s.use) {
                case Living: living(s, !dining && !eaten && s.area() >= 18); break;
                case DiningRoom: this->dining(s); break;
                case Kitchen: {
                    bool here = !dining && s.area() >= 14 && rng.chance(60);
                    size_t before = placed.size();
                    kitchen(s, here);
                    for (size_t i = before; i < placed.size(); ++i)
                        eaten |= world.get(placed[i].id).piece == Dining + 1;
                    break;
                }
                case Master: case Bedroom: bedroom(s); break;
                case Office: office(s); break;
                case Bath: case Powder: bath(s); break;
                case LaundryRoom: laundry(s); break;
                case Closet: closet(s); break;
                case Hall: hall(s); break;
                case Workshop:
                    middle(Bench, s, 90);
                    corner(ToolChest, s, 80);
                    corner(Rack, s, 80);
                    for (int i = rng.range(1, 3, 1) + int(s.area() / 12); i > 0; --i)
                        corner(rng.chance(60) ? Crate : Rack, s, 70);
                    break;
                case Storage:
                    for (int i = rng.range(2, 4, 1) + int(s.area() / 12); i > 0; --i)
                        corner(Rack, s, 80);
                    for (int i = rng.range(1, 3, 1) + int(s.area() / 12); i > 0; --i)
                        corner(Crate, s, 70);
                    corner(Boiler, s, 80);
                    break;
                }
                if (s.use == Master || s.use == Bedroom || s.use == Bath || s.use == Powder)
                    rug(s);
            }
        }
    }
    // What a room cannot be without. Returns the letter of the first room that misses something.
    std::string missing() const {
        for (int n = 0; n < storeys; ++n)
            for (const auto &s : floors[n].spaces) {
                std::array<int, KindCount> count{};
                for (const auto &p : placed) {
                    const Fixture &o = world.get(p.id);
                    Ground m = o.center();
                    int i = tileOf(int(m.x * 100) - floors[n].x0, 50), j = tileOf(int(m.z * 100) - floors[n].z0, 50);
                    if (p.storey == n && floors[n].at(i, j) == int(&s - floors[n].spaces.data()))
                        count[o.piece - 1]++;
                }
                auto has = [&](std::initializer_list<Kind> kinds) {
                    return std::any_of(kinds.begin(), kinds.end(), [&](Kind k) { return count[k] > 0; });
                };
                bool fine = true;
                switch (s.use) {
                case Kitchen: fine = has({Fridge, DoubleFridge}) && has({Stove, Stove6}) && has({Sink, UpperSink}); break;
                case Living: fine = has({Couch, Couch2, Couch4}); break;
                case DiningRoom: fine = has({Dining}); break;
                case Master: fine = has({Bed}) && has({Wardrobe, Wardrobe4, Cabinet}); break;
                case Bedroom: fine = has({Bed, Single}) && has({Wardrobe, Wardrobe4, Cabinet}); break;
                case Office: fine = has({Desk}); break;
                case Bath: fine = has({Tub}) && has({Toilet}) && has({Basin, UpperBasin, DoubleBasin, Pedestal}); break;
                case Powder: fine = has({Toilet}) && has({Basin, Pedestal}); break;
                case LaundryRoom: fine = has({Washer}); break;
                case Closet: fine = has({Rack, Shelves}); break;
                default: break;
                }
                if (!fine)
                    return std::string(1, s.letter) + num(n);
            }
        return {};
    }

    // ---- Finishes and yard ----
    // The room as rectangles of the floor grid: rows that repeat join.
    std::vector<Rect> pieces(int room) const {
        const Floor &f = here();
        std::vector<Rect> done, open;
        for (int j = 0; j <= f.d; ++j) {
            std::vector<Rect> row;
            for (int i = 0; j < f.d && i < f.w; ++i)
                if (f.at(i, j) == room) {
                    int x = f.x0 + i * 50, z = f.z0 + j * 50;
                    if (!row.empty() && row.back().x1 == x)
                        row.back().x1 += 50;
                    else
                        row.push_back({x, z, x + 50, z + 50});
                }
            std::vector<Rect> next;
            for (auto &r : row) {
                auto same = std::find_if(open.begin(), open.end(), [&](const Rect &o) { return o.x0 == r.x0 && o.x1 == r.x1; });
                if (same != open.end())
                    r.z0 = same->z0, open.erase(same);
                next.push_back(r);
            }
            done.insert(done.end(), open.begin(), open.end());
            open = next;
        }
        return done;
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
        const char *cellarPaint = rng.chance(60) ? "concrete" : rng.chance(50) ? "brick" : "grey";
        for (int n = 0; n < storeys; ++n) {
            enter(n);
            for (size_t k = 0; k < here().spaces.size(); ++k) {
                const char *f = social, *p = socialPaint;
                switch (here().spaces[k].use) {
                case Kitchen: f = rng.pick(kitchenFloors), p = rng.pick(kitchenPaints); break;
                case Bedroom: case Master: case Office: f = rng.pick(bedFloors), p = rng.pick(bedPaints); break;
                case Bath: case Powder: f = rng.pick(bathFloors), p = rng.pick(bathPaints); break;
                case LaundryRoom: f = rng.chance(50) ? "white_tile" : "concrete", p = rng.chance(50) ? "tiles" : "grey"; break;
                case Workshop: case Storage: f = "concrete", p = cellarPaint; break;
                default: break;
                }
                for (auto &r : pieces(int(k))) {
                    floor(r, f);
                    line("paint " + four(r.x0, r.z0, r.w(), r.d()) + " " + p);
                }
            }
        }
        enter(Street);
    }
    // Everything on the ground is measured from the front door towards the street, on the 50 cm floor grid.
    Rect towards(int t0, int n0, int t1, int n1) const {
        return street == South ? Rect{t0, frontDoor.line + n0, t1, frontDoor.line + n1} : Rect{frontDoor.line + n0, t0, frontDoor.line + n1, t1};
    }
    void yard() {
        enter(Street);
        floor(lot, "grass");
        // Garden path from the front door to the street, a doormat, hedges with a gap for the path.
        int a = tile(frontDoor.at - 50) * 50, b = tile(frontDoor.at + 99) * 50, end = (street == South ? lot.z1 : lot.x1) - frontDoor.line;
        floor(towards(a, 0, b, end), rng.chance(60) ? "stone" : "gravel");
        floor(towards(a, 0, b, 50), "mat");
        for (auto &s : here().spaces) // A slab at the back door.
            for (auto &o : s.openings)
                if (o.passage && !(o.side == street && o.line == frontDoor.line)) {
                    Rect out = Frame{opposite(o.side), o.line, 0, 0}.map(o.at, 40, o.at, 40);
                    if (here().at(tile(out.x0 - here().x0), tile(out.z0 - here().z0)) >= 0)
                        continue;
                    int c = tile(o.at - 50) * 50, d = tile(o.at + 99) * 50;
                    bool patio = rng.chance(50);
                    int depth = patio ? 200 : 100;
                    if (patio)
                        c -= 100, d += 50;
                    Rect r = alongX(o.side) ? (o.side == North ? Rect{c, o.line - depth, d, o.line} : Rect{c, o.line, d, o.line + depth})
                                            : (o.side == West ? Rect{o.line - depth, c, o.line, d} : Rect{o.line, c, o.line + depth, d});
                    bool outside = true;
                    for (int j = 0; j < here().d; ++j)
                        for (int i = 0; i < here().w; ++i)
                            outside &= here().at(i, j) < 0 || !r.overlaps({here().x0 + i * 50, here().z0 + j * 50, here().x0 + i * 50 + 50, here().z0 + j * 50 + 50});
                    if (outside)
                        floor(r, "stone");
                }
    }
    void yardProps() {
        enter(Street);
        auto hedge = [&](int x, int z, int turn, int length) {
            if (length >= 50 && place(world, Hedge, x, z, turn, length, 50))
                line("furniture hedge " + four(x, z, turn, length) + " 50");
        };
        const int gap0 = frontDoor.at - 100, gap1 = frontDoor.at + 100;
        const bool south = street == South;
        hedge(lot.x0, lot.z0, 0, lot.w());
        hedge(lot.x0, lot.z0 + 50, 1, lot.d() - 100);
        if (south) {
            hedge(lot.x0, lot.z1 - 50, 0, gap0 - lot.x0);
            hedge(gap1, lot.z1 - 50, 0, lot.x1 - gap1);
            hedge(lot.x1 - 50, lot.z0 + 50, 1, lot.d() - 100);
        } else {
            hedge(lot.x0, lot.z1 - 50, 0, lot.w());
            hedge(lot.x1 - 50, lot.z0 + 50, 1, gap0 - lot.z0 - 50);
            hedge(lot.x1 - 50, gap1, 1, lot.z1 - 50 - gap1);
        }
        // Flowerbeds under the windows that face the street.
        for (auto &s : here().spaces)
            for (auto &o : s.openings)
                if (!o.passage && o.side == street && rng.chance(70)) {
                    int w = (o.width + 40) / 10 * 10, t = snap(o.at - w / 2, grid::cm);
                    if (o.line == frontDoor.line && abs(o.at - frontDoor.at) < w / 2 + 120)
                        continue;
                    Rect r = south ? Rect{t, o.line + 20, t + w, o.line + 70} : Rect{o.line + 20, t, o.line + 70, t + w};
                    if (r.overlaps(towards(frontDoor.at - 60, 0, frontDoor.at + 60, 2000)))
                        continue;
                    if (place(world, Flowers, r.x0, r.z0, south ? 0 : 1, w, 50))
                        line("furniture flowerbed " + four(r.x0, r.z0, south ? 0 : 1, w) + " 50");
                }
        // A few things in the back yard, a body away from the walls.
        for (int i = rng.range(1, 3, 1); i > 0; i--) {
            Kind k = rng.chance(40) ? Crate : rng.chance(50) ? binModel() : Fern;
            const int w = catalog[k].width, d = catalog[k].depth;
            int x = south ? rng.range(lot.x0 + 130, lot.x1 - 130 - w, 10) : rng.range(lot.x0 + 130, home.x0 - 90 - w, 10);
            int z = south ? rng.range(lot.z0 + 130, home.z0 - 90 - d, 10) : rng.range(lot.z0 + 130, lot.z1 - 130 - d, 10);
            if ((south ? z + d > home.z0 - 90 : x + w > home.x0 - 90) || any(here().clear, {x, z, x + w, z + d}))
                continue;
            if (ObjectId id = place(world, k, x, z)) {
                line("furniture " + std::string(catalog[k].name) + " " + num(x) + " " + num(z));
                if (k != Fern) {
                    placed.push_back({id, Street, here().text.size() - 1, here().bodies.size(), here().clear.size(), true});
                    fill(k, Storage);
                }
            }
        }
    }
    std::string text() const {
        std::string t = "# Random house, plan " + std::string(plan.name) + ". Made by src/housegen.cpp: the same seed gives the same house.\n";
        t += "room " + four(lot.x0, lot.z0, lot.x1, lot.z1) + "\n";
        const bool south = street == South;
        const int out = frontDoor.line + 160;
        t += "start " + num(south ? frontDoor.at : out) + " " + num(south ? out : frontDoor.at) + (south ? " 180\n" : " 270\n");
        for (auto &l : floors[Street].text)
            t += l + "\n";
        t += "wear tshirt\nwear pants\nwear boots\nwear belt\n";
        for (int n : {int(Upstairs), int(Cellar)}) {
            const Floor &f = floors[n];
            if (f.room.empty())
                continue;
            t += (n == Cellar ? "basement " : "upper ") + four(f.region.x0, f.region.z0, f.region.x1, f.region.z1) + "\n";
            t += "floor " + four(f.region.x0, f.region.z0, f.region.w(), f.region.d()) + " 0\n"; // Nothing around the rooms.
            for (auto &l : f.text)
                t += l + "\n";
        }
        return t;
    }
    bool make() {
        lay();
        findSteps();
        for (int n = 0; n < storeys; ++n)
            if (!floors[n].room.empty())
                build(n);
        if (!entrance || !complete)
            return false;
        // Floors and paint go before the walls in the text: walls and furniture never change them.
        yard();
        colours();
        yardProps();
        for (int n = 0; n < storeys; ++n) {
            enter(n);
            if (!floors[n].room.empty() && !reachable())
                return false;
        }
        furnish();
        return missing().empty();
    }
};
// Every room needs its switch within reach (Rooms::nearby), also with the furniture in place.
bool lit(const World &loaded) {
    World world = loaded;
    for (int n = 0; n < storeys; ++n) {
        if (!world.has(n))
            continue;
        world.selectLevel(n);
        Rooms rooms;
        rooms.build(world, world.levels[n]);
        for (size_t k = 1; k < rooms.lamps.size(); ++k) {
            const auto &lamp = rooms.lamps[k];
            if (std::find(rooms.labels.begin(), rooms.labels.end(), int(k)) == rooms.labels.end())
                continue;
            bool found = false;
            for (int j = -12; j <= 12 && !found && lamp.jamb; ++j)
                for (int i = -12; i <= 12 && !found; ++i) {
                    float x = roundf(lamp.plate.x * 10 + i) * .1f, z = roundf(lamp.plate.z * 10 + j) * .1f;
                    found = rooms.nearby(world, x, z) == int(k) && world.fits(x, z, stanceTable[Standing].radius, world.levels[n]);
                }
            if (!found)
                return false;
        }
    }
    return true;
}
} // namespace

int housePlans() { return int(sizeof(plans) / sizeof(*plans)); }
bool planHasBasement(int plan) { return plans[plan].cellar; }
bool planHasUpper(int plan) { return plans[plan].upper; }

std::string generateHouse(unsigned seed, HouseInfo *info, int chosen, int basement) {
    for (unsigned attempt = 0; attempt < 60; attempt++) {
        // The kind of house comes from the seed alone: a plan that is harder to furnish is as common as the rest.
        Rng choice(seed + attempt / 12 * 104729u);
        bool under = basement < 0 ? choice.chance(35) : basement, tall = choice.chance(50);
        int plan = chosen;
        if (plan < 0) {
            std::vector<int> options;
            for (int i = 0; i < housePlans(); ++i)
                if (planHasUpper(i) == tall && (!under || planHasBasement(i)))
                    options.push_back(i);
            plan = options[choice.below(int(options.size()))];
        }
        House h(seed + attempt * 7919u, plans[plan], under);
        if (!h.make())
            continue;
        std::string text = h.text();
        World world;
        Start start;
        Items items;
        if (!readScene(text, world, start, &items).empty() || !lit(world))
            continue;
        if (info) {
            *info = {plans[plan].name, {}, {}};
            for (int n = 0; n < storeys; ++n)
                for (auto &s : h.floors[n].spaces) {
                    int windows = 0, passages = 0;
                    for (auto &o : s.openings)
                        (o.passage ? passages : windows)++;
                    info->rooms.push_back({s.letter, n, s.area(), windows, passages});
                }
            for (int n = 0; n < storeys; ++n)
                for (size_t i = 0; i < h.floors[n].way.size(); ++i)
                    if (h.floors[n].way[i] == Through) {
                        const Floor &f = h.floors[n];
                        info->ways.push_back({(f.x0 + int(i) % f.w * 50 + 25) * .01f, (f.z0 + int(i) / f.w * 50 + 25) * .01f, n,
                                             f.room[i] >= 0 && f.spaces[f.room[i]].use == Hall});
                    }
        }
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
