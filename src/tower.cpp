#include "tower.h"
#include "jobs.h"
#include <memory>
// Tall buildings: the plate, the core, the corridors and the storeys people live and work in.

namespace housegen {
namespace {
bool startsWith(const std::string &line, const char *word) { return line.rfind(word, 0) == 0; }
// A line of the scene in another place: only its coordinates change.
std::string moved(const std::string &line, int dx, int dz) {
    const size_t space = line.find(' ');
    const std::string word = line.substr(0, space);
    int skip = 0, pairs = 1;
    if (word == "furniture" || word == "rotated" || word == "item" || word == "ramp")
        skip = 1;
    else if (word == "wall" || word == "facade")
        pairs = 2;
    else if (word.empty() || word == "inside" || word == "style" || word == "cladding" || word == "wear")
        return line;
    std::string out = word;
    size_t at = space;
    for (int field = 0; at != std::string::npos && at < line.size(); ++field) {
        const size_t next = line.find(' ', at + 1);
        const std::string value = line.substr(at + 1, next == std::string::npos ? next : next - at - 1);
        const int n = field - skip;
        out += ' ';
        out += n >= 0 && n < 2 * pairs ? std::to_string(std::stoi(value) + (n % 2 ? dz : dx)) : value;
        at = next;
    }
    return out;
}
} // namespace

Plate::Plate(Rng &rng) {
    flank = rng.pick({850, 950, 1050});
    north = rng.pick({650, 700, 750});
    south = rng.pick({650, 700});
    W = 2 * flank + 2 * ringWide + coreWide;
    D = north + ringWide + coreDeep + hallDeep + south;
    core = {flank + ringWide, north + ringWide, flank + ringWide + coreWide, north + ringWide + coreDeep};
    ring = {flank, north, W - flank, D - south};
}

// ---- One storey ----
Sheet::Sheet(unsigned seed, int storey, Rect where, const std::string &name) : rng(seed), region(where), title(name), height(storey) {
    world.levels[0] = {where.x0 * .01f, where.z0 * .01f, where.x1 * .01f, where.z1 * .01f};
    world.selectLevel(0);
}
void Sheet::add(const std::string &line) {
    if (startsWith(line, "floor ") || startsWith(line, "paint "))
        base.push_back(line);
    else if (startsWith(line, "wall ") || startsWith(line, "facade "))
        walls.push_back(line);
    else if (startsWith(line, "door") || startsWith(line, "glass_door ") || startsWith(line, "window ") || startsWith(line, "sash ") ||
             startsWith(line, "glazing ") || startsWith(line, "bare_") || startsWith(line, "barred_window ")) {
        cuts.push_back(line);
        if (startsWith(line, "door") || startsWith(line, "glass_door ")) { // Of a unit: the corridor keeps it free.
            int x = 0, z = 0;
            sscanf(line.c_str(), "%*s %d %d", &x, &z);
            clear.push_back({x - 70, z - 70, x + 70, z + 70});
        }
    } else
        things.push_back(line);
}
void Sheet::wall(Kind kind, int x0, int z0, int x1, int z1, int thick) {
    if (addWall(world, kind, x0, z0, x1, z1, thick))
        walls.push_back((kind == Facade ? "facade " : "wall ") + House::four(x0, z0, x1, z1) + (thick ? " " + House::num(thick) : ""));
}
void Sheet::edge(int x0, int z0, int x1, int z1) {
    if (z0 == z1)
        edges.push_back({true, z0, std::min(x0, x1), std::max(x0, x1)});
    else
        edges.push_back({false, x0, std::min(z0, z1), std::max(z0, z1)});
}
void Sheet::joinEdges() {
    std::sort(edges.begin(), edges.end(), [](const Line &a, const Line &b) {
        return std::tie(a.x, a.at, a.from, a.to) < std::tie(b.x, b.at, b.from, b.to);
    });
    for (size_t i = 0; i < edges.size();) {
        Line l = edges[i++];
        while (i < edges.size() && edges[i].x == l.x && edges[i].at == l.at && edges[i].from <= l.to)
            l.to = std::max(l.to, edges[i++].to);
        l.x ? wall(Wall, l.from, l.at, l.to, l.at) : wall(Wall, l.at, l.from, l.at, l.to);
    }
    edges.clear();
}
bool Sheet::door(int x, int z, Side to, bool glass) {
    const ObjectId id = addDoor(world, x, z, glass);
    if (!id)
        return false;
    hangDoor(world, id, to == South || to == East);
    cuts.push_back((glass ? "glass_door " : "door ") + House::num(x) + " " + House::num(z) + " " + House::letterOf(to));
    clear.push_back({x - 70, z - 70, x + 70, z + 70});
    return true;
}
bool Sheet::doorway(int x, int z, int width) {
    if (!addDoorway(world, x, z, width))
        return false;
    cuts.push_back("doorway " + House::num(x) + " " + House::num(z) + " " + House::num(width));
    clear.push_back({x - width / 2 - 20, z - width / 2 - 20, x + width / 2 + 20, z + width / 2 + 20});
    return true;
}
bool Sheet::window(int x, int z, int width, unsigned look) {
    if (!addWindow(world, x, z, width, look))
        return false;
    cuts.push_back((look == glazedPane ? "glazing " : look == (glazedPane | bareWindow) ? "bare_glazing " : look == bareWindow ? "bare_window " : "window ") + House::num(x) + " " + House::num(z) + " " + House::num(width));
    return true;
}
bool Sheet::put(Kind kind, int x, int z, int turn, int width, int depth, int style, Use loot) {
    x = snap(x, grid::cm), z = snap(z, grid::cm);
    const int w = width ? width : catalog[kind].width, d = depth ? depth : catalog[kind].depth;
    const Rect r{x, z, x + (turn & 1 ? d : w), z + (turn & 1 ? w : d)};
    if (r.x0 < region.x0 || r.z0 < region.z0 || r.x1 > region.x1 || r.z1 > region.z1 || (catalog[kind].flags & Solid && House::any(clear, r)))
        return false;
    ObjectId id = place(world, kind, x, z, turn, width, depth);
    if (!id)
        return false;
    const size_t from = things.size();
    std::string line = "furniture " + std::string(catalog[kind].name) + " " + House::num(x) + " " + House::num(z) + " " + House::num(turn);
    if (width || depth)
        line += " " + House::num(w) + " " + House::num(d);
    things.push_back(line);
    if (style >= 0)
        things.push_back("style " + House::num(style));
    if (catalog[kind].litres > 0)
        stock(rng, kind, loot, [this](const std::string &l) { things.push_back(l); });
    placed.push_back({id, from, things.size()});
    return true;
}
void Sheet::well(int x, int z, unsigned lanes) {
    addWell(world, x, z, 0, lanes);
    clear.push_back({x, z, x + catalog[Well].width, z + catalog[Well].depth + 140});
    things.push_back("well " + House::num(x) + " " + House::num(z) + (lanes == (WellUp | WellDown) ? " both" : lanes == WellUp ? " up" : " down"));
}
bool Sheet::lift(int x, int z, char side) {
    if (!addLift(world, x, z, side == 'e' ? 1 : side == 'w' ? -1 : 0, side == 's' ? 1 : side == 'n' ? -1 : 0))
        return false;
    cuts.push_back("lift " + House::num(x) + " " + House::num(z) + " " + side);
    const int out = side == 'n' ? 1 : -1;
    clear.push_back(side == 'n' || side == 's' ? Rect{x - 60, std::min(z, z + out * 110), x + 60, std::max(z, z + out * 110)}
                                               : Rect{x - 110, z - 60, x + 110, z + 60});
    return true;
}
bool Sheet::ramp(bool down, int x, int z, int turn, int width, int depth) {
    const ObjectId id = place(world, down ? Stairs : Steps, x, z, turn, width, depth);
    if (!id)
        return false;
    things.push_back(std::string("ramp ") + (down ? "down " : "up ") + House::four(x, z, turn, width) + " " + House::num(depth));
    const Rect r{x, z, x + (turn & 1 ? depth : width), z + (turn & 1 ? width : depth)};
    clear.push_back(frontZone(r, turn, 300));
    return true;
}
// The body walks on a grid of 20 cm from a point. A container out of reach of it goes away with what it holds.
void Sheet::tidy(int x, int z) {
    constexpr int step = 20;
    const int w = region.w() / step + 1, d = region.d() / step + 1;
    const float radius = stanceTable[Standing].radius + .02f;
    std::vector<char> free(w * d, 1), seen(w * d);
    world.visit(world.levels[0], [&](ObjectId, const Fixture &o) {
        if (!(o.flags & Solid) || o.piece == Door + 1)
            return;
        const int i0 = std::max(0, int(floorf((o.box.x - radius) * 100 - region.x0) / step)), i1 = std::min(w - 1, int(ceilf((o.box.right + radius) * 100 - region.x0) / step) + 1);
        const int j0 = std::max(0, int(floorf((o.box.z - radius) * 100 - region.z0) / step)), j1 = std::min(d - 1, int(ceilf((o.box.front + radius) * 100 - region.z0) / step) + 1);
        for (int j = j0; j <= j1; ++j)
            for (int i = i0; i <= i1; ++i) {
                const float px = (region.x0 + i * step) * .01f, pz = (region.z0 + j * step) * .01f;
                const Ground q = o.nearest(px, pz);
                if (hypotf(q.x - px, q.z - pz) < radius)
                    free[j * w + i] = 0;
            }
    });
    std::vector<int> queue{(z - region.z0) / step * w + (x - region.x0) / step};
    seen[queue[0]] = 1;
    for (size_t k = 0; k < queue.size(); ++k) {
        const int n = queue[k], i = n % w;
        for (int to : {i > 0 ? n - 1 : -1, i < w - 1 ? n + 1 : -1, n - w, n + w})
            if (to >= 0 && to < w * d && !seen[to] && free[to])
                seen[to] = 1, queue.push_back(to);
    }
    for (size_t k = placed.size(); k-- > 0;) {
        const Fixture &o = world.get(placed[k].id);
        if (catalog[o.piece - 1].litres <= 0)
            continue;
        bool reached = false;
        const int i0 = std::max(0, (int(o.box.x * 100) - region.x0) / step - 5), i1 = std::min(w - 1, (int(o.box.right * 100) - region.x0) / step + 5);
        const int j0 = std::max(0, (int(o.box.z * 100) - region.z0) / step - 5), j1 = std::min(d - 1, (int(o.box.front * 100) - region.z0) / step + 5);
        for (int j = j0; j <= j1 && !reached; ++j)
            for (int i = i0; i <= i1 && !reached; ++i) {
                if (!seen[j * w + i])
                    continue;
                const float px = (region.x0 + i * step) * .01f, pz = (region.z0 + j * step) * .01f;
                const Ground q = o.nearest(px, pz);
                reached = hypotf(q.x - px, q.z - pz) < .8f && world.clearReach(px, pz, q.x, q.z, placed[k].id);
            }
        if (reached)
            continue;
        world.remove(placed[k].id);
        const size_t from = placed[k].from, count = placed[k].to - from;
        things.erase(things.begin() + from, things.begin() + from + count);
        placed.erase(placed.begin() + k);
        for (Thing &t : placed)
            if (t.from > from)
                t.from -= count, t.to -= count;
    }
}
std::string Sheet::text(int dx, int dz) const {
    const std::string where = House::four(region.x0 + dx, region.z0 + dz, region.x1 + dx, region.z1 + dz);
    std::string t = height ? "storey " + House::num(height) + " " + where + " " + title + "\n" : "";
    t += "floor " + House::four(region.x0 + dx, region.z0 + dz, region.w(), region.d()) + " 0\n";
    for (auto *list : {&base, &walls, &cuts, &things})
        for (auto &l : *list)
            t += moved(l, dx, dz) + "\n";
    return t;
}

// ---- The building ----
Tower::Tower(int k, unsigned s) : kind(k), seed(s), rng(s * 4u + unsigned(k) + 77u), plate(rng), storeys(30 + rng.below(11)), taste(rng.below(1000)) {
    static const char *glassy[] = {"dark_glass", "steel", "white_panel", "dark_glass"}, *homes[] = {"brick", "limestone", "white_panel", "concrete"},
                      *state[] = {"limestone", "granite", "concrete"};
    cladding = kind == Commercial ? rng.pick(glassy) : kind == Residential ? rng.pick(homes) : kind == Government ? rng.pick(state) : "raw_block";
}
unsigned Tower::seedOf(int storey, int part) const {
    unsigned h = seed * 2246822519u ^ unsigned(storey + 500) * 3266489917u ^ unsigned(part + 1) * 668265263u ^ unsigned(kind) * 374761393u;
    h = (h ^ (h >> 15)) * 2246822519u;
    return h ^ (h >> 13);
}
std::vector<Slot> Tower::slots(bool northWhole, bool southWhole) const {
    const Plate &p = plate;
    const int a = p.flank, b = p.W - p.flank, corner = p.flank + 350, z0 = p.north, z1 = p.D - p.south;
    std::vector<Slot> list;
    for (bool north : {true, false}) {
        const int top = north ? 0 : z1, low = north ? z0 : p.D;
        const Side door = north ? South : North;
        const bool n = north, s = !north;
        if (north ? northWhole : southWhole) {
            list.push_back({{0, top, p.W, low}, door, a, b, {n, true, s, true}, Strip, false});
            continue;
        }
        list.push_back({{0, top, corner, low}, door, a, corner, {n, false, s, true}, Corner, false});
        list.push_back({{corner, top, p.W - corner, low}, door, corner, p.W - corner, {n, false, s, false}, Middle, false});
        list.push_back({{p.W - corner, top, p.W, low}, door, p.W - corner, b, {n, true, s, false}, Corner, true});
    }
    list.push_back({{0, z0, a, z1}, East, z0, z1, {false, false, false, true}, Flank, false});
    list.push_back({{b, z0, p.W, z1}, West, z0, z1, {false, true, false, false}, Flank, false});
    return list;
}
void Tower::addShell(Sheet &s, const std::vector<Slot> &slots) {
    const Plate &p = plate;
    s.wall(Facade, 0, 0, p.W, 0);
    s.wall(Facade, 0, p.D, p.W, p.D);
    s.wall(Facade, 0, 0, 0, p.D);
    s.wall(Facade, p.W, 0, p.W, p.D);
    for (const Slot &u : slots) {
        const Rect &r = u.at;
        if (!u.facade[North])
            s.edge(r.x0, r.z0, r.x1, r.z0);
        if (!u.facade[South])
            s.edge(r.x0, r.z1, r.x1, r.z1);
        if (!u.facade[West])
            s.edge(r.x0, r.z0, r.x0, r.z1);
        if (!u.facade[East])
            s.edge(r.x1, r.z0, r.x1, r.z1);
    }
}
void Tower::addCore(Sheet &s, unsigned lanes, bool lifts, const std::vector<const UnitPlan *> &service) {
    const Rect c = plate.core;
    const int shaft = c.z1 - 200, x0 = c.x0 + 300, x1 = c.x1 - 300;
    // A wall under the corridor of the units may already run here: all of them join.
    s.edge(c.x0, c.z0, c.x1, c.z0);
    s.edge(c.x0, c.z1, c.x1, c.z1);
    s.edge(c.x0, c.z0, c.x0, c.z1);
    s.edge(c.x1, c.z0, c.x1, c.z1);
    s.edge(x0, c.z0, x0, c.z1);
    s.edge(x1, c.z0, x1, c.z1);
    s.edge(x0, shaft, x1, shaft);
    if (lifts)
        for (int k = 1; k < liftCount; ++k)
            s.edge(x0 + 200 * k, shaft, x0 + 200 * k, c.z1);
    s.joinEdges();
    for (int x : {c.x0, x1}) {
        const Rect room{x, c.z0, x + 300, c.z1};
        s.floor(room, "concrete");
        s.paint(room, "concrete");
        s.well(x + 10, c.z0 + 10, lanes);
        s.door(x + 150, c.z1, North);
    }
    const Rect shafts{x0, shaft, x1, c.z1};
    s.floor(shafts, "steel_plate");
    s.paint(shafts, "concrete");
    if (lifts)
        for (int k = 0; k < liftCount; ++k)
            s.lift(plate.lift(k), c.z1, 'n');
    if (!service.empty())
        fill(s, {{x0, c.z0, x1, shaft}, North, x0, x1, {}, Service, false}, service, false, taste, seedOf(s.height, 90));
    // Fire hoses and extinguishers beside the stairs, as the code asks.
    s.put(FireHose, c.x0 + 215, c.z1 + 10, 0);
    s.put(FireHose, c.x1 - 285, c.z1 + 10, 0);
    s.put(Extinguisher, c.x0 + 74, c.z1 + 10, 0);
    s.put(Extinguisher, c.x1 - 28, c.z1 + 10, 0);
    addSigns(s);
}
// The number of the storey beside the doors of the stairs, and inside them.
void Tower::addSigns(Sheet &s) const {
    const Rect c = plate.core;
    for (int x : {c.x0 + 6, c.x1 - 92})
        s.put(StoreySign, x, c.z1 + 10, 0, 0, 0, s.height + garages + 1);
}
void Tower::addCorridor(Sheet &s, const char *floor, const char *paint) {
    const Rect r = plate.ring, c = plate.core;
    for (Rect q : {Rect{r.x0, r.z0, r.x1, c.z0}, Rect{r.x0, c.z1, r.x1, r.z1}, Rect{r.x0, c.z0, c.x0, c.z1}, Rect{c.x1, c.z0, r.x1, c.z1}}) {
        s.floor(q, floor);
        s.paint(q, paint);
    }
}
bool Tower::fill(Sheet &s, const Slot &u, const std::vector<const UnitPlan *> &plans, bool glass, int colours, unsigned key) {
    Rng pick(key);
    for (int attempt = 0; attempt < 36 && !plans.empty(); ++attempt) {
        const UnitPlan *plan = plans[pick.below(int(plans.size()))];
        const unsigned layout = pick.next(), furniture = pick.next();
        Unit unit(*plan, u.at, u.door, u.from, u.to, u.facade, glass, colours, layout);
        if (!unit.shape(u.where == Corner || u.where == Half ? u.mirror : layout & 1) || !unit.settle(furniture))
            continue;
        for (auto &l : unit.lines())
            s.add(l);
        return true;
    }
    // To let: bare walls and a door.
    const bool x = alongX(u.door);
    const int line = u.door == North ? u.at.z0 : u.door == South ? u.at.z1 : u.door == West ? u.at.x0 : u.at.x1, at = snap((u.from + u.to) / 2, 10);
    s.floor(u.at, "concrete");
    s.paint(u.at, "plaster");
    s.cuts.push_back("door " + House::num(x ? at : line) + " " + House::num(x ? line : at) + " " + House::letterOf(opposite(u.door)));
    return false;
}
// The pipes of a building go straight down: every flat of a column has the same walls.
void Tower::designHomes() {
    const auto list = slots(false, false);
    shapes.resize(list.size());
    Jobs::shared().each(int(list.size()), 1, [&](int i) {
        const Slot &u = list[i];
        const auto plans = plansFor(flats, u.where);
        Rng pick(seedOf(1000, i));
        for (int attempt = 0; attempt < 60; ++attempt) {
            const unsigned layout = pick.next();
            auto unit = std::make_unique<Unit>(*plans[pick.below(int(plans.size()))], u.at, u.door, u.from, u.to, u.facade, false, taste, layout);
            if (!unit->shape(u.where == Corner ? u.mirror : layout & 1))
                continue;
            // Easy to furnish: most of the storeys must come out at the first try.
            int good = 0;
            for (int k = 0; k < 3; ++k) {
                Unit trial = *unit;
                good += trial.settle(pick.next());
            }
            if (good >= 2) {
                shapes[i] = std::move(unit);
                return;
            }
        }
    });
}
Sheet Tower::typical(int height) {
    const Plate &p = plate;
    Rng pick(seedOf(height, 0));
    const int middle = storeys / 2;
    const bool machines = height == middle, homes = kind == Residential;
    const int company = homes ? taste : pick.below(1000);
    std::string title = homes ? "Flats" : "Offices";
    bool north = false, south = false;
    std::vector<const UnitPlan *> northPlans, southPlans, half;
    const bool pent = homes && height >= storeys - 2;
    if (machines) {
        title = "Machine floor";
        north = south = true;
        northPlans = southPlans = plansFor(machineRooms, Strip);
    } else if (homes) {
        if (height == 1) {
            title = "Gym and laundry";
            north = south = true;
            northPlans = {&amenities[pick.below(2)]};
            southPlans = {northPlans[0] == &amenities[0] ? &amenities[1] : &amenities[0]};
        } else if (pent)
            title = "Penthouses";
    } else if (kind == Commercial) {
        northPlans = southPlans = plansFor(offices, Strip);
        north = pick.chance(65), south = pick.chance(55);
        if (height == 1) {
            title = "Canteen", south = true;
            southPlans = plansFor(canteens, Strip);
        } else if (height == storeys - 1) {
            title = "Board", north = south = true;
            northPlans = southPlans = {&offices[1]};
        }
    } else {
        north = south = true;
        // Each storey is a department. The courts are near the street and the holding cells below them.
        static const struct {
            const char *title;
            int first, second;
        } uses[] = {{"Registry", 3, 1}, {"Offices", 1, 1}, {"Archive", 2, 2}, {"Offices", 1, 3}, {"Offices", 1, 2}};
        if (height == 1)
            title = "Courts", northPlans = {&bureaus[0]}, southPlans = {&bureaus[0]};
        else if (height == 2)
            title = "Police", northPlans = {&bureaus[4]}, southPlans = {&bureaus[1]};
        else {
            const auto &u = uses[pick.below(5)];
            title = u.title, northPlans = {&bureaus[u.first]}, southPlans = {&bureaus[u.second]};
            if (pick.chance(25))
                south = false;
        }
    }
    Sheet s(seedOf(height, 1), height, {-100, -100, p.W + 100, p.D + 100}, title);
    std::vector<Slot> list = slots(north, south);
    if (pent) { // Two flats on each long side.
        list.clear();
        const int a = p.flank, b = p.W - p.flank, m = p.W / 100 * 50, z0 = p.north, z1 = p.D - p.south;
        for (bool n : {true, false}) {
            const int top = n ? 0 : z1, low = n ? z0 : p.D;
            list.push_back({{0, top, m, low}, n ? South : North, a, m, {n, false, !n, true}, Half, false});
            list.push_back({{m, top, p.W, low}, n ? South : North, m, b, {n, true, !n, false}, Half, true});
        }
        list.push_back({{0, z0, a, z1}, East, z0, z1, {false, false, false, true}, Flank, false});
        list.push_back({{b, z0, p.W, z1}, West, z0, z1, {false, true, false, false}, Flank, false});
    }
    addShell(s, list);
    static const char *homeFloors[] = {"carpet", "terrazzo", "marble"}, *homePaints[] = {"cream", "sand", "white", "sage"};
    if (machines)
        addCorridor(s, "epoxy", "concrete");
    else if (homes)
        addCorridor(s, homeFloors[taste % 3], homePaints[taste / 3 % 4]);
    else if (kind == Commercial)
        addCorridor(s, company % 3 == 0 ? "marble" : company % 3 == 1 ? "office_carpet" : "terrazzo", company % 2 ? "white" : "grey");
    else
        addCorridor(s, "terrazzo", "cream");
    addCore(s, WellUp | WellDown, true, machines || homes ? plansFor(homeServices, Service) : plansFor(restrooms, Service));
    for (size_t i = 0; i < list.size(); ++i) {
        const Slot &u = list[i];
        const unsigned key = seedOf(height, 10 + int(i));
        const bool up = u.door == South || u.door == East; // North and west.
        if (machines)
            fill(s, u, u.where == Strip ? (up ? northPlans : southPlans) : plansFor(technicalFlank, Flank), false, taste, key);
        else if (homes && u.where == Strip)
            fill(s, u, up ? northPlans : southPlans, true, taste, key);
        else if (pent)
            fill(s, u, plansFor(penthouses, u.where), false, taste, key);
        else if (homes) {
            bool done = false;
            const size_t column = height == 1 ? i + 4 : i; // Under the gym only the flanks are flats.
            Rng tries(key);
            for (int k = 0; k < 12 && !done && column < shapes.size() && shapes[column]; ++k) {
                Unit flat = *shapes[column];
                if ((done = flat.settle(tries.next())))
                    for (auto &l : flat.lines())
                        s.add(l);
            }
            if (!done)
                fill(s, u, plansFor(flats, u.where), false, taste, key);
        } else if (kind == Commercial)
            fill(s, u, u.where == Strip ? (up ? northPlans : southPlans) : plansFor(offices, u.where), true, company, key);
        else
            fill(s, u, u.where == Strip ? (up ? northPlans : southPlans) : plansFor(bureaus, u.where), false, company, key);
    }
    // The hall of the lifts and the corridor behind it.
    const int z = p.hall();
    if (!machines) {
        const int along = p.ring.x0 + 10;
        for (int x : {along, p.ring.x1 - 60})
            s.put(Fern, x, z + 100, 0);
        s.put(homes ? SquareBin : Bin, p.core.x0 + 5, z + 10, 0);
        if (homes)
            s.put(Console, p.core.x0 + 295 - 120 + 5, z + 10, 0, 40, 40);
    }
    return s;
}
std::string Tower::make(std::atomic<int> *done, std::atomic<int> *total) {
    struct Storey {
        int height;
        std::string text;
    };
    std::vector<Storey> list{{0, {}}};
    for (int h = 1; h <= storeys; ++h)
        list.push_back({h, {}});
    for (int h = 1; h <= garages + 1; ++h)
        list.push_back({-h, {}});
    if (total)
        *total = int(list.size());
    if (kind == Residential)
        designHomes();
    // Regions in rows, each in a cell large enough for the widest storey.
    constexpr int cellX = 5800, cellZ = 4400, perRow = 6;
    Jobs::shared().each(int(list.size()), 1, [&](int i) {
        const int h = list[i].height;
        Sheet s = kind == Construction && h > -garages - 1 ? site(h)
                  : h == 0                                ? street()
                  : h == storeys                          ? roof()
                  : h == -garages - 1                     ? technical()
                  : h < 0                                 ? garage(h)
                                                          : typical(h);
        list[i].text = s.text(i % perRow * cellX, i / perRow * cellZ);
        if (done)
            ++*done;
    });
    const Plate &p = plate;
    std::string t = std::string("# ") + buildingNames[kind] + " building, " + House::num(storeys) + " storeys. Made by src/tower.cpp: the same seed gives the same building.\n";
    t += "room " + House::four(lot().x0, lot().z0, lot().x1, lot().z1) + (kind == Construction ? " Building site\n" : " Lobby\n");
    t += "cladding " + std::string(cladding) + "\n";
    t += "start " + House::num(p.W / 100 * 50) + " " + House::num(p.D + 500) + " 180\n";
    t += "wear tshirt\nwear pants\nwear boots\nwear belt\n";
    for (auto &s : list)
        t += s.text;
    return t;
}
} // namespace housegen
using namespace housegen;

const char *const buildingNames[BuildingKinds] = {"commercial", "residential", "government", "construction"};
std::string generateBuilding(int kind, unsigned seed, std::atomic<int> *done, std::atomic<int> *total) {
    return Tower(kind, seed).make(done, total);
}
bool buildingScene(const std::string &name, int &kind, unsigned &seed) {
    if (name.rfind("building:", 0) != 0)
        return false;
    const std::string rest = name.substr(9);
    const size_t colon = rest.find(':');
    for (int k = 0; k < BuildingKinds; ++k)
        if (rest.substr(0, colon) == buildingNames[k]) {
            unsigned number = 0;
            if (!randomScene(colon == std::string::npos ? "random" : "random" + rest.substr(colon), number))
                return false;
            kind = k;
            seed = number;
            return true;
        }
    return false;
}
