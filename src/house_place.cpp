#include <cstring>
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
                if (f.wayAt(i, j) == Through && !(working && f.spaces[room].use == Passage))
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
    int margin = kind == Toilet ? (tight ? 0 : 30) : (kind == Couch || kind == Couch2 || kind == Couch4) ? 60 : 0;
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
    if (tones[kind] >= 0)
        line("style " + num(tones[kind]));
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
    if (placed.size() < last.count)
        last.level = -1; // What it knew is no longer there.
}
void House::fill(Kind kind, Use use) {
    stock(rng, kind, use, [this](const std::string &item) { line(item); });
}
void stock(Rng &rng, Kind kind, Use use, const std::function<void(const std::string &)> &line) {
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
    // Buildings.
    static const Loot papers[] = {{"tape", 1, 30}, {"battery", 2, 15}, {"bar", 1, 12}};
    static const Loot snacks[] = {{"bar", 8, 80}, {"water", 5, 70}};
    static const Loot jugs[] = {{"water", 3, 60}};
    static const Loot front[] = {{"flashlight", 1, 40}, {"battery", 4, 40}, {"tape", 1, 40}, {"bandage", 1, 20}};
    static const Loot locker[] = {{"towel", 1, 45}, {"tshirt", 1, 45}, {"school_backpack", 1, 25}, {"water", 1, 35}, {"boots", 1, 15}, {"cap", 1, 25}};
    static const Loot trunk[] = {{"gas_can", 1, 18}, {"crowbar", 1, 14}, {"rope", 1, 20}, {"blanket", 1, 25}, {"backpack", 1, 14}, {"water", 2, 30}, {"screwdriver", 1, 25}};
    static const Loot panel[] = {{"tape", 1, 45}, {"screwdriver", 1, 35}, {"battery", 2, 30}};
    static const Loot cart[] = {{"towel", 3, 70}, {"antiseptic", 1, 50}, {"gloves", 1, 40}};
    static const Loot drum[] = {{"gas_can", 1, 20}, {"rope", 1, 20}};
    static const Loot clinic[] = {{"bandage", 6, 90}, {"gauze", 8, 80}, {"antiseptic", 1, 70}, {"tourniquet", 1, 50}, {"splint", 1, 50},
                                  {"painkiller", 3, 70}, {"antibiotic", 1, 40}, {"sedative", 1, 30}};
    static const Loot post[] = {{"tape", 1, 20}, {"bar", 1, 15}};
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
    case Wardrobe: case Wardrobe2: case Wardrobe4: case Wardrobe6: take(clothes, 7); break;
    case Nightstand: take(bedside, 4); break;
    case Dresser: take(drawers, 4); break;
    case Washer: case Laundry: take(laundry, 2); break;
    case Shelf: case Shelves:
        use == Living ? take(living, 4) : use == Storage || use == Kitchen || use == Shop ? take(store, 6)
        : use == Closet ? take(drawers, 4) : use == FirstAid ? take(clinic, 8) : take(desk, 3);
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
    case Rack: use == Closet || use == Washers ? take(drawers, 4) : use == Janitor ? take(cart, 3) : take(store, 6); break;
    case Dishwasher: take(dishes, 2); break;
    case Workstation: case Dais: take(desk, 3); break;
    case FileCabinet: case Archive: case Copier: use == FirstAid ? take(clinic, 8) : take(papers, 3); break;
    case Vending: take(snacks, 2); break;
    case WaterCooler: take(jugs, 1); break;
    case Reception: case Teller: take(front, 4); break;
    case Lockers: use == FirstAid ? take(clinic, 8) : take(locker, 6); break;
    case Car: take(trunk, 7); break;
    case Switchgear: take(panel, 3); break;
    case CleaningCart: take(cart, 3); break;
    case Drum: take(drum, 2); break;
    case Mailboxes: take(post, 2); break;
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
        // Crates were once too short for a plank. Leaving it out keeps the houses of the known seeds.
        if (kind == Crate && !strcmp(item.id, "plank"))
            continue;
        // These once stacked: they still take their draw, so a seed keeps giving the same house.
        const bool stacked = !strcmp(item.id, "crowbar") || !strcmp(item.id, "hammer") || !strcmp(item.id, "screwdriver");
        int units = item.stacks() || stacked ? 1 + rng.below(table[i].most) : 1;
        if (item.litres * units > left)
            continue;
        line("inside " + std::string(item.id) + " " + std::to_string(units));
        left -= item.litres * units;
        if (item.capacity)
            return; // The next "inside" would put loot in the bag.
    }
    // Weapons come last and from their own dice, for the same reason.
    static const Loot sport[] = {{"bat", 1, 7}, {"aluminum_bat", 1, 5}, {"golf_club", 1, 5}};
    static const Loot shed[] = {{"sledgehammer", 1, 9}, {"iron_bar", 1, 12}, {"timber", 1, 10}, {"pickaxe", 1, 6}};
    static const Loot yard[] = {{"pointed_shovel", 1, 10}, {"square_shovel", 1, 8}, {"pickaxe", 1, 7}, {"timber", 1, 14}, {"sledgehammer", 1, 6}};
    static const Loot boot[] = {{"golf_club", 1, 5}, {"bat", 1, 6}, {"iron_bar", 1, 6}, {"pointed_shovel", 1, 5}, {"axe", 1, 4}};
    static const Loot rescue[] = {{"halligan", 1, 6}, {"fire_axe", 1, 6}, {"aluminum_bat", 1, 4}};
    switch (kind) {
    case Wardrobe: case Wardrobe2: case Wardrobe4: case Wardrobe6: take(sport, 3); break;
    case Bench: case ToolChest: take(shed, 4); break;
    case Crate: take(yard, 5); break;
    case Car: take(boot, 5); break;
    case Lockers: take(rescue, use == FirstAid ? 0 : 3); break;
    case Shelf: case Shelves: take(shed, use == Storage ? 4 : 0); break;
    default: count = 0;
    }
    // One is enough of a find.
    auto weapon = [&](unsigned salt) {
        Rng dice = rng;
        dice.s = (dice.s ^ salt) | 1u;
        dice.next();
        for (int i = 0; i < count; i++) {
            const ItemType &item = itemTypes[findItemType(table[i].item)];
            if (!dice.chance(table[i].chance) || item.length > catalog[kind].opening || item.litres > left)
                continue;
            line(" inside " + std::string(item.id) + " 1"); // The space keeps the colours of the house, see readScene.
            return true;
        }
        return false;
    };
    if (weapon(0x5bd1e995u))
        return;
    // The second batch, only where the first one left nothing: known houses keep what they had.
    static const Loot keepsakes[] = {{"cane", 1, 7}, {"hockey_stick", 1, 4}, {"broom", 1, 4}, {"crutch", 1, 4}, {"katana", 1, 3}, {"longsword", 1, 3}};
    static const Loot tools[] = {{"long_wrench", 1, 8}, {"broom", 1, 6}};
    static const Loot poles[] = {{"rake", 1, 12}, {"hoe", 1, 10}, {"broom", 1, 12}, {"mop", 1, 8}, {"canoe_paddle", 1, 6}, {"kayak_paddle", 1, 5}, {"hockey_stick", 1, 5}, {"long_wrench", 1, 4}};
    static const Loot chores[] = {{"broom", 1, 25}, {"mop", 1, 25}};
    static const Loot leisure[] = {{"hockey_stick", 1, 5}, {"canoe_paddle", 1, 3}, {"crutch", 1, 3}, {"cane", 1, 3}, {"long_wrench", 1, 3}};
    static const Loot orderly[] = {{"mop", 1, 45}, {"broom", 1, 35}};
    static const Loot care[] = {{"crutch", 1, 22}, {"cane", 1, 14}};
    count = 0;
    switch (kind) {
    case Wardrobe: case Wardrobe2: case Wardrobe4: case Wardrobe6: take(keepsakes, 6); break;
    case Bench: case ToolChest: take(tools, 2); break;
    case Car: take(leisure, 5); break;
    case Shelf: case Shelves: case Cabinet: case Rack:
        use == FirstAid ? take(care, 2) : use == Storage ? take(poles, 8) : take(chores, use == LaundryRoom || use == Janitor || use == Washers || use == Closet ? 2 : 0);
        break;
    case CleaningCart: take(orderly, 2); break;
    }
    if (weapon(0x2f0b4c47u))
        return;
    // The third one, in the same way.
    static const Loot blades[] = {{"machete", 1, 5}, {"hunting_knife", 1, 5}};
    static const Loot kept[] = {{"hunting_knife", 1, 3}, {"machete", 1, 1}};
    static const Loot field[] = {{"machete", 1, 6}, {"hunting_knife", 1, 3}};
    count = 0;
    switch (kind) {
    case Wardrobe: case Wardrobe2: case Wardrobe4: case Wardrobe6: case Dresser: take(kept, 2); break;
    case Bench: case ToolChest: take(blades, 2); break;
    case Crate: case Car: take(field, 2); break;
    case Shelf: case Shelves: take(field, use == Storage ? 2 : 0); break;
    case Lockers: take(kept, use == FirstAid ? 0 : 2); break;
    }
    if (weapon(0x7a3c19d3u))
        return;
    // The fourth one.
    static const Loot kitchen[] = {{"ice_pick", 1, 5}};
    static const Loot blunt[] = {{"club", 1, 5}, {"ice_pick", 1, 3}};
    count = 0;
    switch (kind) {
    case Counter: case Island: case UpperCounter: case Dishwasher: take(kitchen, 1); break;
    case Bench: case ToolChest: case Car: case Lockers: take(blunt, kind == Lockers && use == FirstAid ? 0 : 2); break;
    case Wardrobe: case Wardrobe2: case Wardrobe4: case Wardrobe6: case Nightstand: take(blunt, 1); break;
    }
    weapon(0x3d6e51b9u);
}
// Asked for every piece, so it starts from what it learnt the last time (Reach): the grid only changes around the
// new pieces, and a flood only runs again when they may have cut a way. The answer is the same as from nothing.
bool House::reachable() {
    const Floor &f = here();
    const float body = stanceTable[Standing].radius + .02f, lane = .38f;
    const int x0 = f.x0, z0 = f.z0, cols = f.w * 5 + 1, rows = f.d * 5 + 1;
    const bool fresh = last.level != world.level || last.count > placed.size() || last.others != world.countObjects() - placed.size() ||
                       last.free.size() != size_t(cols) * rows;
    const size_t known = fresh ? 0 : last.count;
    Reach now;
    now.level = world.level, now.count = placed.size(), now.others = world.countObjects() - placed.size();
    std::vector<char> &free = now.free; // 0 blocked, 1 room for the body, 2 for the lane.
    int left = cols, right = -1, top = rows, low = -1; // The cells that changed.
    auto block = [&](const Fixture &o) {
        int i0 = std::max(0, int(floorf(((o.box.x - lane) * 100 - x0) / 10))), i1 = std::min(cols - 1, int(ceilf(((o.box.right + lane) * 100 - x0) / 10)));
        int j0 = std::max(0, int(floorf(((o.box.z - lane) * 100 - z0) / 10))), j1 = std::min(rows - 1, int(ceilf(((o.box.front + lane) * 100 - z0) / 10)));
        left = std::min(left, i0), right = std::max(right, i1), top = std::min(top, j0), low = std::max(low, j1);
        for (int j = j0; j <= j1; ++j)
            for (int i = i0; i <= i1; ++i) {
                float x = (x0 + i * 10) * .01f, z = (z0 + j * 10) * .01f;
                Ground q = o.nearest(x, z);
                float gap = hypotf(q.x - x, q.z - z);
                char &c = free[j * cols + i];
                c = std::min(c, char(gap < body ? 0 : gap < lane ? 1 : 2));
            }
    };
    bool hides = fresh; // Something new stands in the way of a hand.
    if (fresh) {
        free.assign(cols * rows, 2);
        for (int j = 0; j < rows; ++j)
            for (int i = 0; i < cols; ++i)
                if (f.at(std::min(i / 5, f.w - 1), std::min(j / 5, f.d - 1)) < 0)
                    free[j * cols + i] = 0;
        world.visit({x0 * .01f, z0 * .01f, (x0 + f.w * 50) * .01f, (z0 + f.d * 50) * .01f}, [&](ObjectId, const Fixture &o) {
            // A stacked flight is not a way through: the body would climb or go down instead.
            if ((o.flags & Solid || stacked(o)) && o.piece != Door + 1)
                block(o);
        });
    } else {
        free = last.free;
        for (size_t k = known; k < placed.size(); ++k) {
            const Fixture &o = world.get(placed[k].id);
            hides |= (o.flags & (Opaque | Glass)) != 0;
            if (o.flags & Solid)
                block(o);
        }
    }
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
    // From the corridor of the building, or in a house from any passage.
    std::vector<int> starts, queue;
    for (auto &g : gates)
        starts.push_back((g[1] - z0) / 10 * cols + (g[0] - x0) / 10);
    if (starts.empty())
        starts.push_back(goals[0]);
    // Whether what was seen around the change still holds together without going away from it. Then every way that
    // crossed it has another one, and nothing else is cut off.
    auto mends = [&](std::vector<char> &seen, char need) {
        for (int n : starts)
            if (free[n] < need && last.free[n] >= need)
                return false;
        const int i0 = std::max(0, left - 1), i1 = std::min(cols - 1, right + 1), j0 = std::max(0, top - 1), j1 = std::min(rows - 1, low + 1);
        int count = 0, first = -1;
        for (int j = j0; j <= j1; ++j)
            for (int i = i0; i <= i1; ++i) {
                const int n = j * cols + i;
                if (seen[n] && free[n] < need)
                    seen[n] = 0;
                if (seen[n])
                    ++count, first = n, seen[n] = 2;
            }
        if (!count)
            return true;
        queue.assign(1, first);
        seen[first] = 1;
        for (size_t k = 0; k < queue.size(); ++k) {
            const int n = queue[k], i = n % cols, j = n / cols;
            auto go = [&](bool inside, int to) {
                if (inside && seen[to] == 2)
                    seen[to] = 1, queue.push_back(to);
            };
            go(i > i0, n - 1), go(i < i1, n + 1), go(j > j0, n - cols), go(j < j1, n + cols);
        }
        return int(queue.size()) == count;
    };
    for (char need : {char(2), char(1)}) {
        std::vector<char> &seen = need == 2 ? now.lane : now.body;
        if (free[starts[0]] < need)
            return false;
        if (!fresh)
            seen = need == 2 ? last.lane : last.body;
        if (fresh || (right >= left && !mends(seen, need))) {
            seen.assign(cols * rows, 0);
            queue.clear();
            for (int n : starts)
                if (free[n] >= need && !seen[n])
                    seen[n] = 1, queue.push_back(n);
            for (size_t k = 0; k < queue.size(); ++k) {
                int n = queue[k], i = n % cols, j = n / cols;
                auto go = [&](bool inside, int to) {
                    if (inside && !seen[to] && free[to] >= need)
                        seen[to] = 1, queue.push_back(to);
                };
                go(i > 0, n - 1), go(i < cols - 1, n + 1), go(j > 0, n - cols), go(j < rows - 1, n + cols);
            }
        }
        if (need == 2)
            for (int g : goals)
                if (!seen[g])
                    return false;
    }
    const std::vector<char> &seen = now.body;
    // Every marked passage tile must contain a reachable standing point, including
    // dead ends that are not on a route between two doors.
    for (int j = 0; j < f.d; ++j)
        for (int i = 0; i < f.w; ++i) {
            if (f.wayAt(i, j) != Through || (working && f.spaces[f.at(i, j)].use == Passage))
                continue;
            bool reached = false;
            for (int z = 1; z < 5 && !reached; ++z)
                for (int x = 1; x < 5; ++x)
                    reached |= seen[(j * 5 + z) * cols + i * 5 + x];
            if (!reached)
                return false;
        }
    size_t window = 0;
    for (const auto &room : f.spaces)
        for (const auto &o : room.openings) {
            if (o.passage || !o.pane)
                continue;
            auto works = [&](const std::array<int, 2> &p) {
                const int i = tileOf(p[0] - x0, 10), j = tileOf(p[1] - z0, 10);
                const float x = p[0] * .01f, z = p[1] * .01f;
                return i >= 0 && j >= 0 && i < cols && j < rows && seen[j * cols + i] && nearbyOpening(world, x, z, true) == o.pane && nearbyOpening(world, x + .01f, z - .01f, true) == o.pane &&
                       nearbyOpening(world, x - .01f, z + .01f, true) == o.pane;
            };
            if (!fresh) {
                const auto &p = last.windows[window++];
                if (hides ? works(p) : seen[(p[1] - z0) / 10 * cols + (p[0] - x0) / 10] != 0) {
                    now.windows.push_back(p);
                    continue;
                }
            }
            Frame w{o.side, o.line, 0, 0};
            // Units ask only at the points of the grid, where the body is known to fit.
            const int half = gates.empty() ? o.width / 2 + 40 : (o.width / 2 + 40) / 10 * 10;
            bool found = false;
            for (int n = 40; !found && n <= 160; n += 10)
                for (int t = o.at - half; t <= o.at + half && !found; t += 10) {
                    auto p = w.map(t, n, t, n);
                    if ((found = works({p.x0, p.z0})))
                        now.windows.push_back({p.x0, p.z0});
                }
            if (!found)
                return false;
        }
    now.pieces.assign(placed.size(), -1);
    for (size_t k = 0; k < placed.size(); ++k) {
        const Placed &p = placed[k];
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
        auto reaches = [&](int i, int j) {
            float x = (x0 + i * 10) * .01f, z = (z0 + j * 10) * .01f;
            // With a centimetre to spare on every side: a reach that only just clears a neighbour depends
            // on how the position is rounded.
            for (auto [dx, dz] : {std::pair<float, float>{0, 0}, {.01f, .01f}, {-.01f, .01f}, {.01f, -.01f}, {-.01f, -.01f}}) {
                Ground q = o.nearest(x + dx, z + dz);
                if (!(hypotf(q.x - x, q.z - z) < .85f && world.clearReach(x + dx, z + dz, q.x, q.z, p.id)))
                    return false;
            }
            return true;
        };
        int &found = now.pieces[k];
        const int before = k < known ? last.pieces[k] : -1;
        if (before >= 0 && seen[before] && (!hides || reaches(before % cols, before / cols))) {
            found = before;
            continue;
        }
        int i0 = std::max(0, int((o.box.x * 100 - x0) / 10) - 9), i1 = std::min(cols - 1, int((o.box.right * 100 - x0) / 10) + 9);
        int j0 = std::max(0, int((o.box.z * 100 - z0) / 10) - 9), j1 = std::min(rows - 1, int((o.box.front * 100 - z0) / 10) + 9);
        for (int j = j0; j <= j1 && found < 0; ++j)
            for (int i = i0; i <= i1 && found < 0; ++i)
                if (seen[j * cols + i] && reaches(i, j))
                    found = j * cols + i;
        if (found < 0)
            return false;
    }
    last = std::move(now);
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
