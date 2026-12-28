#include "house.h"
// Generated houses: what each kind of room gets and in which order.

namespace housegen {
void House::rug(const Space &room) {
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
bool House::bed(const Space &room, bool two) {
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
void House::desk(const Space &room) {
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
void House::bedroom(const Space &room) {
    const bool master = room.use == Master, large = room.area() >= 14;
    const bool two = master || (large && rng.chance(45));
    if (!bed(room, two) && two)
        bed(room, false);
    // Clothes on a blind wall: as many doors as the room has space for, from six down to two.
    auto blind = [&](int w) {
        return [this, &room, w](const Frame &f, int t, const Rect &r) {
            return atWindow(room, r) ? -1 : edge(f, t, w) + std::max(0, 90 - doorGap(room, r)) / 2;
        };
    };
    const bool wide = large && rng.chance(60);
    if (!(wide && room.area() >= 20 && best(Wardrobe6, room, 90, blind(320))) && !(wide && best(Wardrobe4, room, 90, blind(240))) &&
        !best(Wardrobe, room, 80, blind(160)))
        best(Wardrobe2, room, 70, blind(100));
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
void House::office(const Space &room) {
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
bool House::tub(const Space &room) {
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
bool House::extendCounter(const Space &room, size_t first, bool bath) {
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
void House::bath(const Space &room) {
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
void House::laundry(const Space &room) {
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
void House::closet(const Space &room) {
    const bool pantry = rng.chance(50);
    corner(pantry ? Rack : Shelves, room, 60);
    if (room.area() >= 4)
        corner(pantry ? Shelves : Wardrobe, room, 60);
    if (room.area() >= 6)
        corner(Rack, room, 60);
    if (rng.chance(60))
        corner(rng.chance(50) ? Laundry : binModel(), room, 0);
}
void House::freeRun(const Space &room, const Frame &f, int &a, int &b) {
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
bool House::counterAt(const Space &room, const Frame &f, int t, int width) {
    // Two shorter counters read better than a long one.
    if (width > 120) {
        int half = width / 20 * 10;
        return counterAt(room, f, t, half) && counterAt(room, f, t + half, width - half);
    }
    return put(Counter, room, f, t, 0, 0, 100, width, 60);
}
bool House::run(const Space &room, const Frame &f, int a, int b, const std::vector<Module> &modules) {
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
bool House::cabinets(const Space &room) {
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
void House::kitchen(const Space &room, bool eatIn) {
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
    if (room.area() >= 14 && rng.chance(40)) // The good plates.
        corner(Cabinet, room, 80);
}
bool House::island(const Space &room) {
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
bool House::table(const Space &room, bool small) {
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
void House::dining(const Space &room) {
    table(room, false);
    if (rng.chance(80))
        middle(Console, room, 70);
    if (rng.chance(40))
        corner(Cabinet, room, 70);
    if (rng.chance(60))
        corner(Fern, room, 0);
}
int House::depthAt(const Space &room, const Frame &f, int t0, int t1) const {
    int n = 0;
    while (n < 1200 && holds(indexOf(room), f.map(t0, n, t1, n + 10), false))
        n += 10;
    return n;
}
bool House::backed(const Space &room, const Frame &f, int t0, int t1) const {
    for (int t = t0; t < t1; t += 10) {
        Rect r = f.map(t, -20, t + 1, -20);
        if (here().at(tileOf(r.x0 - here().x0, 50), tileOf(r.z0 - here().z0, 50)) == indexOf(room))
            return false;
    }
    return true;
}
bool House::crossed(const Rect &r) const {
    for (int j = tile(r.z0 - here().z0); j <= tile(r.z1 - 1 - here().z0); ++j)
        for (int i = tile(r.x0 - here().x0); i <= tile(r.x1 - 1 - here().x0); ++i)
            if (here().wayAt(i, j) == Through)
                return true;
    return false;
}
bool House::sofaSet(const Space &room) {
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
void House::around(const Space &room, const Frame &f, int t, int w, bool floating, int tableAt, int ld) {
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
void House::living(const Space &room, bool eatIn) {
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
void House::beside(const Space &room, size_t index) {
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
void House::hall(const Space &room) {
    for (int i = room.area() >= 9 ? 2 : 1; i > 0; --i)
        if (rng.chance(60))
            corner(rng.chance(65) ? Console : Shelf, room, 80);
    if (rng.chance(50))
        corner(Fern, room, 0);
}
void House::furnish() {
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
std::string House::missing() const {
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
            case Master: fine = has({Bed}) && has({Wardrobe, Wardrobe2, Wardrobe4, Wardrobe6}); break;
            case Bedroom: fine = has({Bed, Single}) && has({Wardrobe, Wardrobe2, Wardrobe4, Wardrobe6}); break;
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
} // namespace housegen
