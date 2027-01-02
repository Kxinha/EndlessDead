#pragma once
#include "grid.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

struct Box {
    float x, z, right, front;
    bool overlaps(Box b) const { return x <= b.right && right >= b.x && z <= b.front && front >= b.z; }
};
struct Ground {
    float x, z;
};
// Storeys of a house. The ground floor comes first: scenes start there and may have nothing else. A tower adds
// as many as it needs after these (World::addLevel). Ask the world which one is above or below another.
enum Storey { Street, Cellar, Upstairs, houseStoreys };
enum Property : unsigned { Solid = 1, Opaque = 2, StopsShot = 4, Cutaway = 8, Glass = 16 };
using ObjectId = unsigned;
struct Fixture {
    Box box;    // Always the axis-aligned bounds, also for turned objects.
    float rise; // Height above the floor in metres.
    unsigned flags;
    uint16_t visual = 0; // Free for the renderer.
    bool seen = false;
    // Only for free angles, see turnedBox. Zero half sizes mean a straight box.
    float halfW = 0, halfD = 0, c = 1, s = 0;
    float open = 0; // Drawing only: 1 lets the bubble around the player cut through.
    uint8_t piece = 0; // Catalog entry plus one, see build.h. Zero is something else.

    uint8_t turn = 0; // Orientation in quarter turns. Walls: 1 runs along Z.
    bool turned() const { return halfW > 0; }
    Ground center() const { return {(box.x + box.right) / 2, (box.z + box.front) / 2}; }
    // World to object axes, relative to the centre, and a direction back to the world.
    Ground local(float x, float z) const {
        auto m = center();
        return {(x - m.x) * c + (z - m.z) * s, (z - m.z) * c - (x - m.x) * s};
    }
    Ground outward(float u, float v) const { return {u * c - v * s, u * s + v * c}; }
    // Ring order, shared by shadows and sight tests.
    void corners(Ground out[4]) const {
        if (!turned()) {
            out[0] = {box.x, box.z};
            out[1] = {box.right, box.z};
            out[2] = {box.right, box.front};
            out[3] = {box.x, box.front};
            return;
        }
        auto m = center();
        for (int i = 0; i < 4; i++) {
            auto p = outward(i == 1 || i == 2 ? halfW : -halfW, i > 1 ? halfD : -halfD);
            out[i] = {m.x + p.x, m.z + p.z};
        }
    }
    Ground nearest(float x, float z) const {
        if (!turned())
            return {std::clamp(x, box.x, box.right), std::clamp(z, box.z, box.front)};
        auto l = local(x, z), m = center();
        auto p = outward(std::clamp(l.x, -halfW, halfW), std::clamp(l.z, -halfD, halfD));
        return {m.x + p.x, m.z + p.z};
    }
    // Mean Z of the footprint along a vertical line at x.
    float middle(float x) const {
        if (!turned())
            return center().z;
        Ground p[4];
        corners(p);
        float lo = INFINITY, hi = -INFINITY;
        for (int i = 0; i < 4; i++) {
            Ground a = p[i], b = p[(i + 1) % 4];
            if (x < std::min(a.x, b.x) || x > std::max(a.x, b.x) || a.x == b.x)
                continue;
            float z = a.z + (b.z - a.z) * (x - a.x) / (b.x - a.x);
            lo = std::min(lo, z);
            hi = std::max(hi, z);
        }
        return lo > hi ? center().z : (lo + hi) / 2;
    }
};
// Separating-axis test. Positive gap ignores contacts shallower than it.
inline bool overlap(const Fixture &a, const Fixture &b, float gap = 0) {
    if (a.box.x > b.box.right - gap || a.box.right < b.box.x + gap || a.box.z > b.box.front - gap ||
        a.box.front < b.box.z + gap)
        return false;
    for (auto o : {&a, &b}) {
        if (!o->turned())
            continue; // Its axes are the bounds already compared.
        Ground p[4];
        (o == &a ? b : a).corners(p);
        float u0 = INFINITY, u1 = -INFINITY, v0 = INFINITY, v1 = -INFINITY;
        for (auto q : p) {
            auto l = o->local(q.x, q.z);
            u0 = std::min(u0, l.x), u1 = std::max(u1, l.x);
            v0 = std::min(v0, l.z), v1 = std::max(v1, l.z);
        }
        if (u0 > o->halfW - gap || u1 < gap - o->halfW || v0 > o->halfD - gap || v1 < gap - o->halfD)
            return false;
    }
    return true;
}
// Any angle in degrees, clockwise on screen. Right angles return a cheaper straight box.
// Sizes and positions are metres around the centre, as needed by moving vehicles.
inline Fixture turnedBox(float x, float z, float width, float depth, float degrees, float rise,
                         unsigned flags, uint16_t visual = 0) {
    float w = width / 2, d = depth / 2, quarter = std::round(degrees / 90);
    if (fabsf(degrees - quarter * 90) < .01f) {
        if (std::fmod(quarter, 2.f) != 0)
            std::swap(w, d);
        return {{x - w, z - d, x + w, z + d}, rise, flags, visual};
    }
    float c = cosf(degrees * .01745329252f), s = sinf(degrees * .01745329252f);
    float ex = w * fabsf(c) + d * fabsf(s), ez = w * fabsf(s) + d * fabsf(c);
    return {{x - ex, z - ez, x + ex, z + ez}, rise, flags, visual, false, w, d, c, s};
}
struct Hit {
    ObjectId id = 0;
    float distance = 0;
};

// All positions are metres. Zero means empty ground or no hit.
// Sizes come from src/grid.h: 50 cm tiles, 4 m sectors of the object index, 16 m chunks.
template <int Tiles = grid::chunkTiles> class Grid {
  public:
    static constexpr float tile = grid::tileCm * .01f, binSize = grid::sectorTiles * tile;
    static constexpr float span = Tiles * tile, range = 300.f;
    static constexpr int bins = Tiles / grid::sectorTiles;
    static_assert(Tiles >= grid::sectorTiles && Tiles % grid::sectorTiles == 0);
    struct Chunk {
        std::array<uint16_t, Tiles * Tiles> floor{};
        std::array<std::vector<ObjectId>, bins * bins> objects;
    };

  private:
    std::unordered_map<uint64_t, Chunk> chunks;
    std::vector<Fixture> objects{{}};
    std::vector<ObjectId> freeIds;
    unsigned revision = 0;
    float tallest = 0;
    static uint64_t key(int x, int z) { return (uint64_t(uint32_t(x)) << 32) | uint32_t(z); }
    static int divFloor(int n, int size) { return n / size - (n % size < 0); }
    static int mod(int n, int size) { return n - divFloor(n, size) * size; }
    static int cell(float x) { return int(std::floor(x / binSize)); }
    const Chunk *find(int x, int z) const {
        auto it = chunks.find(key(x, z));
        return it == chunks.end() ? nullptr : &it->second;
    }
    const std::vector<ObjectId> *bucket(int i, int j) const {
        auto c = find(divFloor(i, bins), divFloor(j, bins));
        return c ? &c->objects[mod(j, bins) * bins + mod(i, bins)] : nullptr;
    }
    static bool inBin(const Fixture &o, int i, int j) {
        constexpr float slack = .001f;
        return overlap(o, {{i * binSize - slack, j * binSize - slack, (i + 1) * binSize + slack,
                            (j + 1) * binSize + slack}, 0, 0});
    }
    // A turned object skips the bins its bounds cover but its footprint does not.
    static bool ownsTurned(const Fixture &o, int i, int j, int x0, int z0, int x1) {
        x0 = std::max(x0, cell(o.box.x));
        x1 = std::min(x1, cell(o.box.right));
        for (int v = std::max(z0, cell(o.box.z)); v <= j; ++v)
            for (int u = x0; u <= x1; ++u)
                if (inBin(o, u, v))
                    return u == i && v == j;
        return false;
    }
    void index(ObjectId id, bool add) {
        tallest = std::max(tallest, objects[id].rise);
        Box a = objects[id].box;
        for (int j = cell(a.z); j <= cell(a.front); ++j)
            for (int i = cell(a.x); i <= cell(a.right); ++i) {
                if (objects[id].turned() && !inBin(objects[id], i, j))
                    continue;
                auto &v = chunks[key(divFloor(i, bins), divFloor(j, bins))]
                              .objects[mod(j, bins) * bins + mod(i, bins)];
                if (add)
                    v.push_back(id);
                else
                    v.erase(std::remove(v.begin(), v.end(), id), v.end());
            }
        ++revision;
    }

  public:
    float maxRise() const { return tallest; }
    Box limits{-INFINITY, -INFINITY, INFINITY, INFINITY};
    // Disjoint regions share the object and item IDs, one per storey (Storey). Only the active one is
    // simulated and drawn. A flight of stairs is a pair of pieces: down[n] is the one that leaves storey n
    // downwards (Stairs in src/build.h) and up[n] the one that leaves it upwards (Steps).
    std::vector<Box> levels = std::vector<Box>(houseStoreys);
    std::vector<ObjectId> down = std::vector<ObjectId>(houseStoreys), up = std::vector<ObjectId>(houseStoreys);
    std::vector<int> heights{0, -1, 1};    // Of the floor of each storey, in storeys above the ground.
    std::vector<std::string> titles = std::vector<std::string>(houseStoreys); // Shown by the lift. Houses have none.
    // Stairwells and lifts of each storey, always in the same order: number k is the same shaft everywhere.
    struct Stop {
        ObjectId cabin = 0, door = 0;
    };
    std::vector<std::vector<ObjectId>> wells = std::vector<std::vector<ObjectId>>(houseStoreys);
    std::vector<std::vector<Stop>> stops = std::vector<std::vector<Stop>>(houseStoreys);
    int level = 0;
    int storeys() const { return int(levels.size()); }
    bool has(int n) const { return n >= 0 && n < storeys() && levels[n].right > levels[n].x; }
    int addLevel(int height) {
        levels.push_back({});
        down.push_back(0);
        up.push_back(0);
        heights.push_back(height);
        titles.emplace_back();
        wells.emplace_back();
        stops.emplace_back();
        return storeys() - 1;
    }
    // The storey at a height, or -1. Below and above another: it may not exist.
    int at(int height) const {
        for (int n = 0; n < storeys(); ++n)
            if (heights[n] == height && has(n))
                return n;
        return -1;
    }
    int below(int n) const { return at(heights[n] - 1); }
    int above(int n) const { return at(heights[n] + 1); }
    // More than a house: its storeys are prepared as the player gets near them (Room::stream).
    bool tower() const { return storeys() > houseStoreys; }
    bool house = false, showroom = false;
    // Only for the drawing: a number that tells scenes apart (it picks the colours of furniture sets) and the
    // paint of the walls of each area (an index of paints in src/paints.h).
    unsigned style = 0;
    uint8_t cladding = 0; // Of the outside of the walls, in src/paints.h.
    struct PaintArea {
        Box area;
        uint8_t paint;
    };
    struct Post { // Of a training dummy: metres and degrees.
        float x, z, aim;
        bool undead = false; // A zombie, which walks away from it.
        bool called = false; // It only comes when the player calls.
    };
    std::vector<Post> posts;
    int roamers = 0; // Zombies that wander about the ground floor, wherever they fit.
    std::vector<PaintArea> paintAreas;
    std::vector<Box> passages; // Open doorways still separate lighting zones.
    void selectLevel(int n) {
        level = n;
        limits = levels[n];
    }
    unsigned version() const { return revision; }
    size_t countChunks() const { return chunks.size(); }
    size_t countObjects() const { return objects.size() - 1 - freeIds.size(); } // slot 0 is "none"
    size_t slots() const { return objects.size(); } // Every ID is below this.
    // Unload only after removing resident objects. Adjacent chunks can share IDs.
    bool unload(int cx, int cz) {
        auto it = chunks.find(key(cx, cz));
        if (it == chunks.end())
            return false;
        for (auto &list : it->second.objects)
            if (!list.empty())
                return false;
        chunks.erase(it);
        return true;
    }
    const Fixture &get(ObjectId id) const { return objects[id]; }
    // Everything of one storey and nothing else, for a job to read while the game changes this one.
    Grid copy(int n) const {
        Grid g;
        g.levels = levels;
        g.heights = heights;
        g.style = style;
        g.cladding = cladding;
        g.house = house;
        g.showroom = showroom;
        g.selectLevel(n);
        const Box b = levels[n];
        for (const PaintArea &a : paintAreas)
            if (a.area.overlaps(b))
                g.paintAreas.push_back(a);
        for (int j = int(std::floor(b.z / tile)); j * tile < b.front; ++j)
            for (int i = int(std::floor(b.x / tile)); i * tile < b.right; ++i)
                if (int tone = tileAt(i, j))
                    g.setTile(i, j, uint16_t(tone));
        visit(b, [&](ObjectId, const Fixture &o) { g.add(o); });
        return g;
    }
    // Takes everything of another world, whose regions touch none of these. Returns what to add to its ids.
    ObjectId absorb(const Grid &o) {
        const ObjectId first = ObjectId(objects.size()) - 1;
        objects.insert(objects.end(), o.objects.begin() + 1, o.objects.end());
        for (ObjectId id : o.freeIds)
            freeIds.push_back(id + first);
        for (const auto &[place, from] : o.chunks) {
            Chunk &to = chunks[place];
            for (size_t i = 0; i < to.floor.size(); ++i)
                if (from.floor[i])
                    to.floor[i] = from.floor[i];
            for (size_t i = 0; i < to.objects.size(); ++i)
                for (ObjectId id : from.objects[i])
                    to.objects[i].push_back(id + first);
        }
        paintAreas.insert(paintAreas.end(), o.paintAreas.begin(), o.paintAreas.end());
        passages.insert(passages.end(), o.passages.begin(), o.passages.end());
        tallest = std::max(tallest, o.tallest);
        house = house || o.house;
        ++revision;
        return first;
    }
    void remember(ObjectId id) { objects[id].seen = true; }
    void setVisual(ObjectId id, uint16_t visual) { objects[id].visual = visual; }
    void setOpen(ObjectId id, float open) { objects[id].open = open; }
    void setTile(int i, int j, uint16_t kind) {
        chunks[key(divFloor(i, Tiles), divFloor(j, Tiles))]
            .floor[mod(j, Tiles) * Tiles + mod(i, Tiles)] = kind;
    }
    uint16_t tileAt(int i, int j) const {
        auto c = find(divFloor(i, Tiles), divFloor(j, Tiles));
        return c ? c->floor[mod(j, Tiles) * Tiles + mod(i, Tiles)] : 0;
    }
    ObjectId add(Fixture item) {
        ObjectId id;
        if (freeIds.empty()) {
            id = objects.size();
            objects.push_back(item);
        } else {
            id = freeIds.back();
            freeIds.pop_back();
            objects[id] = item;
        }
        index(id, true);
        return id;
    }
    void remove(ObjectId id) {
        index(id, false);
        objects[id] = {};
        freeIds.push_back(id);
    }
    void replace(ObjectId id, Fixture item) {
        index(id, false);
        objects[id] = item;
        index(id, true);
    }
    template <class F> void visit(Box area, F fn) const {
        int x0 = cell(area.x), z0 = cell(area.z), x1 = cell(area.right);
        for (int j = z0; j <= cell(area.front); ++j)
            for (int i = x0; i <= x1; ++i) {
                auto list = bucket(i, j);
                if (!list)
                    continue;
                for (auto id : *list) {
                    const auto &o = objects[id];
                    auto b = o.box;
                    if (!b.overlaps(area))
                        continue;
                    if (o.turned()) {
                        if (overlap(o, {area, 0, 0}) && ownsTurned(o, i, j, x0, z0, x1))
                            fn(id, o);
                        continue;
                    }
                    // Only the first common bucket owns this visit.
                    if (i == std::max(x0, cell(b.x)) && j == std::max(z0, cell(b.z)))
                        fn(id, o);
                }
            }
    }
    // DDA traverses only the bins crossed by the segment. Slab tests use exact footprints.
    Hit trace(float x, float z, float tx, float tz, unsigned mask, ObjectId ignore = 0) const {
        return traceFiltered(x, z, tx, tz, mask, ignore, [](const Fixture &, float, float) { return true; });
    }
    // A filter can inspect the fraction of the segment inside each footprint before accepting a hit.
    template <class Filter>
    Hit traceFiltered(float x, float z, float tx, float tz, unsigned mask, ObjectId ignore, Filter accept) const {
        float dx = tx - x, dz = tz - z, len = hypotf(dx, dz);
        if (len == 0)
            return {};
        dx /= len;
        dz /= len;
        int i = cell(x), j = cell(z), sx = dx < 0 ? -1 : 1, sz = dz < 0 ? -1 : 1;
        float nextX = dx ? ((i + (sx > 0)) * binSize - x) / dx : INFINITY;
        float nextZ = dz ? ((j + (sz > 0)) * binSize - z) / dz : INFINITY;
        float stepX = dx ? binSize / fabsf(dx) : INFINITY, stepZ = dz ? binSize / fabsf(dz) : INFINITY;
        Hit hit{0, std::min(len, range)};
        for (;;) {
            if (auto list = bucket(i, j))
                for (auto id : *list) {
                    const auto &o = objects[id];
                    if (id == ignore || !(o.flags & mask))
                        continue;
                    float a = 0, b = hit.distance;
                    auto slab = [&](float p, float d, float lo, float hi) {
                        if (!d)
                            return p >= lo && p <= hi;
                        float t = (lo - p) / d, u = (hi - p) / d;
                        a = std::max(a, std::min(t, u));
                        b = std::min(b, std::max(t, u));
                        return a <= b;
                    };
                    if (o.turned()) {
                        auto p = o.local(x, z);
                        if (slab(p.x, dx * o.c + dz * o.s, -o.halfW, o.halfW) &&
                            slab(p.z, dz * o.c - dx * o.s, -o.halfD, o.halfD) && accept(o, a / len, b / len))
                            hit = {id, a};
                    } else if (slab(x, dx, o.box.x, o.box.right) && slab(z, dz, o.box.z, o.box.front) &&
                               accept(o, a / len, b / len))
                        hit = {id, a};
                }
            if (std::min(nextX, nextZ) > hit.distance)
                break;
            if (nextX < nextZ) {
                i += sx;
                nextX += stepX;
            } else {
                j += sz;
                nextZ += stepZ;
            }
        }
        return hit;
    }
    bool clearSight(float x, float z, float tx, float tz, ObjectId ignore = 0) const {
        return hypotf(tx - x, tz - z) <= range && !trace(x, z, tx, tz, Opaque, ignore).id;
    }
    bool clearReach(float x, float z, float tx, float tz, ObjectId ignore = 0) const {
        return !trace(x, z, tx, tz, Opaque | Glass, ignore).id;
    }
    bool fits(float x, float z, float radius, Box bounds) const {
        // A clamped float can round just beyond the x87 result for the same edge.
        float clearance = radius - .0001f;
        if (x < bounds.x + clearance || x > bounds.right - clearance ||
            z < bounds.z + clearance || z > bounds.front - clearance)
            return false;
        bool free = true;
        visit({x - radius, z - radius, x + radius, z + radius}, [&](ObjectId, const Fixture &o) {
            if (free && (o.flags & Solid)) {
                Ground q = o.nearest(x, z);
                free = hypotf(q.x - x, q.z - z) >= clearance;
            }
        });
        return free;
    }
    void collide(float &x, float &z, float &vx, float &vz, float radius) const {
        visit({x - radius, z - radius, x + radius, z + radius}, [&](ObjectId, const Fixture &o) {
            if (!(o.flags & Solid))
                return;
            // Turned boxes use the same test in their own axes.
            Box b = o.box;
            Ground p{x, z};
            if (o.turned()) {
                b = {-o.halfW, -o.halfD, o.halfW, o.halfD};
                p = o.local(x, z);
            }
            float dx = p.x - std::clamp(p.x, b.x, b.right), dz = p.z - std::clamp(p.z, b.z, b.front);
            float d = hypotf(dx, dz);
            if (d >= radius)
                return;
            if (!d) {
                float s = std::min({p.x - b.x, b.right - p.x, p.z - b.z, b.front - p.z});
                if (s == p.x - b.x)
                    dx = -1;
                else if (s == b.right - p.x)
                    dx = 1;
                else
                    dz = s == p.z - b.z ? -1 : 1;
                d = -s;
            } else {
                dx /= d;
                dz /= d;
            }
            if (o.turned()) {
                auto n = o.outward(dx, dz);
                dx = n.x;
                dz = n.z;
            }
            x += dx * (radius - d);
            z += dz * (radius - d);
            float inward = std::min(0.f, vx * dx + vz * dz);
            vx -= inward * dx;
            vz -= inward * dz;
        });
    }
};
using World = Grid<>;
