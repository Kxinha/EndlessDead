#include "house.h"
// Generated houses: placing one piece, undoing it, reachability and the cheapest free spot.

namespace housegen {
bool House::holds(int room, const Rect &r, bool body) const {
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
bool House::atWindow(const Space &room, const Rect &r, int depth) const {
    for (auto &o : room.openings)
        if (!o.passage && Frame{o.side, o.line, 0, 0}.map(o.at - o.width / 2 - 10, -10, o.at + o.width / 2 + 10, depth).overlaps(r))
            return true;
    return false;
}
int House::doorGap(const Space &room, const Rect &r) const {
    int best = 1000;
    for (auto &o : room.openings)
        if (o.passage)
            best = std::min(best, Frame{o.side, o.line, 0, 0}.map(o.at - 40, 0, o.at + 40, 10).gap(r));
    return best;
}
ObjectId House::putAt(Kind kind, const Space &room, int x, int z, int turn, int clearance, int width, int depth) {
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
void House::undo() {
    Placed p = placed.back();
    placed.pop_back();
    world.remove(p.id);
    here().text.resize(p.line);
    here().bodies.resize(p.body);
    here().clear.resize(p.zones);
}
void House::fill(Kind kind, Use use) {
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
bool House::reachable() const {
    const Floor &f = here();
    const float body = stanceTable[Standing].radius + .02f, lane = .38f;
    const int x0 = f.x0, z0 = f.z0, cols = f.w * 5 + 1, rows = f.d * 5 + 1;
    std::vector<char> free(cols * rows, 2); // 0 blocked, 1 room for the body, 2 for the lane.
    for (int j = 0; j < rows; ++j)
        for (int i = 0; i < cols; ++i)
            if (f.at(std::min(i / 5, f.w - 1), std::min(j / 5, f.d - 1)) < 0)
                free[j * cols + i] = 0;
    world.visit({x0 * .01f, z0 * .01f, (x0 + f.w * 50) * .01f, (z0 + f.d * 50) * .01f}, [&](ObjectId, const Fixture &o) {
        // A stacked flight is not a way through: the body would climb or go down instead.
        if ((!(o.flags & Solid) && !stacked(o)) || o.piece == Door + 1)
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
bool House::keep(size_t mark) {
    if (placed.size() > mark && reachable())
        return true;
    while (placed.size() > mark)
        undo();
    return false;
}
bool House::corner(Kind kind, const Space &room, int clearance, int width) {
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
bool House::middle(Kind kind, const Space &room, int clearance, int width) {
    int w = width ? width : catalog[kind].width;
    return best(kind, room, clearance, [&](const Frame &f, int t, const Rect &r) {
        return off(f, t, w) + (atWindow(room, r) ? 60 : 0) + std::max(0, 90 - doorGap(room, r)) / 2;
    }, width);
}
} // namespace housegen
