#pragma once
#include "build.h"
#include <algorithm>
#include <vector>

// A flight of stairs as somebody on this storey meets it: where it begins, a step before it, and a place past its middle,
// where the body is already on the other storey (Simulation::ride).
struct Flight {
    ObjectId id = 0;
    int to = -1;
    Ground entry{}, inner{};
    Ground moved{}; // From this storey to the same point of the other one.
};
inline Flight flightFrom(const World &w, int storey, bool up) {
    const ObjectId id = up ? w.up[storey] : w.down[storey];
    const int to = id ? up ? w.above(storey) : w.below(storey) : -1;
    const ObjectId other = to >= 0 ? up ? w.down[to] : w.up[to] : 0;
    if (!other)
        return {};
    const Fixture &s = w.get(id);
    const Box foot = stairPart(s, .5f, 1, .5f, 1), back = stairPart(s, .5f, 0, .5f, 0);
    const float dx = foot.x - back.x, dz = foot.z - back.z, deep = hypotf(dx, dz);
    const Ground here = s.center(), there = w.get(other).center();
    return {id, to, {foot.x + dx / deep * .4f, foot.z + dz / deep * .4f}, {back.x + .3f * dx, back.z + .3f * dz}, {there.x - here.x, there.z - here.z}};
}
// The flight that leads from one storey towards another one.
inline Flight flightTo(const World &w, int storey, int to) {
    return to < 0 || to == storey ? Flight{} : flightFrom(w, storey, w.heights[to] > w.heights[storey]);
}

// Ways on foot around walls and furniture, on one storey. The floor is cut in small squares, and each one is looked at only
// when somebody needs it, so a change (a door) just forgets them. No Raylib: a server walks the same.
class Paths {
  public:
    static constexpr float cell = .25f, radius = .24f; // Metres. A little thinner than a body, which slides along a corner.
    static constexpr float room = .36f;                // With less than this around it, a square is tight.
    static constexpr float squeeze = .6f;              // How much longer a metre of tight squares seems.
    static constexpr float body = 1.6f;                // Metres that somebody in the way is worth: with another way, some take it.
    static constexpr float gate = 5;                   // Metres that a closed door is worth: it takes a while to break.
    static constexpr int most = 12000;                 // Squares looked at in one search.
    enum Square : uint8_t { Unknown, Free, Tight, Blocked, Doorway };

    // Before anything else, in each step. Cheap when nothing changed.
    void use(const World &w, int storey) {
        world = &w;
        if (level == storey && version == w.version() && wide)
            return;
        level = storey, version = w.version();
        area = w.levels[storey];
        wide = std::max(1, int(ceilf((area.right - area.x) / cell))), deep = std::max(1, int(ceilf((area.front - area.z) / cell)));
        squares.assign(size_t(wide) * deep, Unknown);
        if (cost.size() != squares.size())
            cost.assign(squares.size(), 0), crowd.assign(squares.size(), 0), from.assign(squares.size(), -1), stamp.assign(squares.size(), 0), search = 0;
    }
    bool inside(float x, float z) const { return x > area.x && x < area.right && z > area.z && z < area.front; }
    Square at(float x, float z) { return inside(x, z) ? look(column(x), row(z)) : Blocked; }
    bool open(float x, float z) { return at(x, z) == Free || at(x, z) == Tight; }
    // A body goes straight from one place to the other, without a door in between. Tight: metres of it that may be so.
    bool straight(Ground a, Ground b, float tight = 1e9f) {
        const float dx = b.x - a.x, dz = b.z - a.z, far = hypotf(dx, dz);
        const int n = int(far / (.4f * cell)) + 1;
        for (int i = 1; i <= n; i++) {
            const Square s = at(a.x + dx * i / n, a.z + dz * i / n);
            if ((s != Free && s != Tight) || (s == Tight && (tight -= far / n) < 0))
                return false;
        }
        return true;
    }
    // Somebody stands here, for the next searches. And nobody does any more.
    void occupy(Ground p) {
        const int i = column(p.x), j = row(p.z);
        for (int dz = -1; dz <= 1; dz++)
            for (int dx = -1; dx <= 1; dx++)
                if (i + dx >= 0 && j + dz >= 0 && i + dx < wide && j + dz < deep) {
                    const int n = (j + dz) * wide + i + dx;
                    crowd[n] = 1, crowded.push_back(n);
                }
    }
    void vacate() {
        for (int n : crowded)
            crowd[n] = 0;
        crowded.clear();
    }
    // The corners to walk through, the last one at the goal or as near as it gets. False: there is nowhere to go.
    bool find(Ground a, Ground b, bool doors, std::vector<Ground> &way) {
        way.clear();
        const int start = around(a, 3), goal = around(b, 5);
        if (start < 0 || goal < 0)
            return false;
        ++search;
        queue.clear();
        auto left = [&](int n) {
            const float dx = float(abs(n % wide - goal % wide)), dz = float(abs(n / wide - goal / wide));
            return cell * (std::max(dx, dz) + .4142f * std::min(dx, dz));
        };
        auto worse = [](const Step &p, const Step &q) { return p.whole > q.whole; };
        cost[start] = 0, from[start] = -1, stamp[start] = search;
        queue.push_back({left(start), start});
        int nearest = start, seen = 0;
        while (!queue.empty() && seen++ < most) {
            std::pop_heap(queue.begin(), queue.end(), worse);
            const Step now = queue.back();
            queue.pop_back();
            const int n = now.square, i = n % wide, j = n / wide;
            if (now.whole > cost[n] + left(n) + .001f)
                continue; // It was reached by a shorter way later.
            if (left(n) < left(nearest))
                nearest = n;
            if (n == goal)
                break;
            for (int dz = -1; dz <= 1; dz++)
                for (int dx = -1; dx <= 1; dx++) {
                    if ((!dx && !dz) || !walkable(i + dx, j + dz, doors))
                        continue;
                    if (dx && dz && (!walkable(i + dx, j, doors) || !walkable(i, j + dz, doors)))
                        continue; // Not through the corner of something.
                    const int to = n + dz * wide + dx;
                    const bool enters = squares[to] == Doorway && squares[n] != Doorway;
                    const float far = cell * (dx && dz ? 1.4142f : 1);
                    const float all = cost[n] + far * (1 + (squares[to] == Tight ? squeeze : 0) + (crowd[to] ? body / (3 * cell) : 0)) + (enters ? gate : 0);
                    if (stamp[to] == search && cost[to] <= all)
                        continue;
                    cost[to] = all, from[to] = n, stamp[to] = search;
                    queue.push_back({all + left(to), to});
                    std::push_heap(queue.begin(), queue.end(), worse);
                }
        }
        looked = seen;
        for (int n = nearest; n >= 0; n = from[n])
            way.push_back(middle(n));
        std::reverse(way.begin(), way.end());
        if (nearest == goal && open(b.x, b.z))
            way.back() = b;
        // Only the corners stay. The squares of a door stay too: it is met face to face. A shortcut does not go closer to
        // things than the way itself.
        size_t kept = 0;
        for (size_t i = 0; i + 1 < way.size();) {
            size_t next = i + 1;
            float tight = .1f + tightness(way[i], way[next]);
            while (next + 1 < way.size()) {
                tight += tightness(way[next], way[next + 1]);
                if (!straight(way[i], way[next + 1], tight))
                    break;
                next++;
            }
            way[kept++] = way[i];
            i = next;
        }
        way[kept++] = way.back();
        way.resize(kept);
        return true;
    }
    int looked = 0; // Squares of the last search, for the tests.

  private:
    struct Step {
        float whole;
        int square;
    };
    const World *world = nullptr;
    int level = -1, wide = 0, deep = 0;
    unsigned version = 0, search = 0;
    Box area{};
    std::vector<Square> squares;
    std::vector<float> cost;
    std::vector<int> from;
    std::vector<unsigned> stamp;
    std::vector<Step> queue;
    std::vector<uint8_t> crowd;
    std::vector<int> crowded;

    int column(float x) const { return std::clamp(int((x - area.x) / cell), 0, wide - 1); }
    int row(float z) const { return std::clamp(int((z - area.z) / cell), 0, deep - 1); }
    Ground middle(int n) const { return {area.x + (n % wide + .5f) * cell, area.z + (n / wide + .5f) * cell}; }
    // Of one step of the way, squares that touch each other.
    float tightness(Ground a, Ground b) { return at(b.x, b.z) == Tight ? hypotf(b.x - a.x, b.z - a.z) * 1.1f : 0; }
    bool walkable(int i, int j, bool doors) {
        if (i < 0 || j < 0 || i >= wide || j >= deep)
            return false;
        const Square s = look(i, j);
        return s == Free || s == Tight || (doors && s == Doorway);
    }
    Square look(int i, int j) {
        Square &s = squares[size_t(j) * wide + i];
        if (s != Unknown)
            return s;
        const Ground m = middle(j * wide + i);
        if (m.x < area.x + radius || m.x > area.right - radius || m.z < area.z + radius || m.z > area.front - radius)
            return s = Blocked;
        Square found = Free;
        world->visit({m.x - room, m.z - room, m.x + room, m.z + room}, [&](ObjectId, const Fixture &o) {
            const Ground q = o.nearest(m.x, m.z);
            // Stairs and lifts are for the living.
            const bool stairs = o.piece == Steps + 1 || o.piece == Stairs + 1 || o.piece == Well + 1 || o.piece == Cabin + 1;
            const float far = hypotf(q.x - m.x, q.z - m.z);
            if (found == Blocked || !((o.flags & Solid) || stairs) || far >= room)
                return;
            if (far >= radius)
                found = found == Free ? Tight : found;
            else
                found = o.piece == Door + 1 ? Doorway : Blocked;
        });
        return s = found;
    }
    // The free square nearest to a place, a few squares around it at most. Or -1.
    int around(Ground p, int reach) {
        const int i = column(p.x), j = row(p.z);
        int best = -1;
        float nearest = 1e9f;
        for (int r = 0; r <= reach && best < 0; r++)
            for (int dz = -r; dz <= r; dz++)
                for (int dx = -r; dx <= r; dx++) {
                    if (std::max(abs(dx), abs(dz)) != r || !walkable(i + dx, j + dz, false))
                        continue;
                    const Ground m = middle((j + dz) * wide + i + dx);
                    if (const float far = hypotf(m.x - p.x, m.z - p.z); far < nearest)
                        nearest = far, best = (j + dz) * wide + i + dx;
                }
        return best;
    }
};
