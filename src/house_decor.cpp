#include "house.h"
// Generated houses and units: what gives a room its life. Runs after every other piece is in place, so a seed keeps
// the rooms it always had: a few more pieces on the floor first, then what hangs on the walls and stands on counters.

namespace housegen {
static Rect footprint(const Fixture &o) {
    return {int(lroundf(o.box.x * 100)), int(lroundf(o.box.z * 100)), int(lroundf(o.box.right * 100)), int(lroundf(o.box.front * 100))};
}
static bool among(std::initializer_list<Kind> list, int piece) {
    return std::any_of(list.begin(), list.end(), [&](Kind k) { return piece == k + 1; });
}
// How high a piece really gets: some carry a mirror, a television or tools above what the eyes are stopped by.
static int top(const Fixture &o) {
    if (among({Basin, UpperBasin, DoubleBasin, Bench, Vanity}, o.piece))
        return 190;
    if (among({Console, Television, Workstation}, o.piece))
        return 160;
    return int(lroundf(o.rise * 100)) + 25;
}
std::vector<ObjectId> House::inRoom(const Space &room) const {
    std::vector<ObjectId> list;
    const Floor &f = here();
    for (const Placed &p : placed) {
        if (p.storey != world.level)
            continue;
        const Ground m = world.get(p.id).center();
        if (f.at(tile(int(lroundf(m.x * 100)) - f.x0), tile(int(lroundf(m.z * 100)) - f.z0)) == indexOf(room))
            list.push_back(p.id);
    }
    return list;
}
// Takes no floor, so it asks nothing of the ways through and leaves them as they are.
ObjectId House::attach(Kind kind, const Space &room, const Rect &r, int turn, int width) {
    const size_t mark = placed.size(), lines = here().text.size();
    const Piece &p = catalog[kind];
    ObjectId id = place(world, kind, r.x0, r.z0, turn, width, width ? p.depth : 0);
    if (!id)
        return 0;
    line("furniture " + std::string(p.name) + " " + num(r.x0) + " " + num(r.z0) + " " + num(turn & 3) +
         (width ? " " + num(width) + " " + num(p.depth) : ""));
    placed.push_back({id, world.level, lines, here().bodies.size(), here().clear.size(), p.litres > 0});
    if (p.litres > 0) {
        fill(kind, room.use);
        if (!keep(mark))
            return 0;
    }
    return id;
}
bool House::mount(Kind kind, const Space &room, std::initializer_list<Kind> over) {
    const Piece &p = catalog[kind];
    const int w = p.width, d = p.depth, k = indexOf(room);
    struct Place {
        Frame f;
        int t, cost;
    };
    std::vector<Place> list;
    for (auto &f : frames(k)) {
        // What stands or hangs along this wall, as far as it matters.
        std::vector<Rect> taken;
        std::vector<int> middles;
        const Rect strip = f.map(f.a - 20, -5, f.b + 20, d + 20);
        world.visit({strip.x0 * .01f, strip.z0 * .01f, strip.x1 * .01f, strip.z1 * .01f}, [&](ObjectId, const Fixture &o) {
            if (!o.piece || isWall(o.piece) || o.piece == Door + 1)
                return;
            const Rect r = footprint(o);
            const int from = catalog[o.piece - 1].above;
            if (among(over, o.piece) && f.map(f.a, 0, f.b, 20).overlaps(r))
                middles.push_back(alongX(f.side) ? (r.x0 + r.x1) / 2 : (r.z0 + r.z1) / 2);
            if (from >= 95 || o.piece == Whiteboard + 1 || o.piece == StoreySign + 1)
                taken.push_back(r.grow(20));
            else if (top(o) > p.above || (p.litres && std::min(r.w(), r.d()) > 50))
                taken.push_back(r.grow(o.rise * 100 > p.above ? 10 : 0));
        });
        for (int t = f.start(); t + w <= f.end(); t += 10) {
            const Rect r = f.map(t, 0, t + w, d);
            if (any(taken, r) || !holds(k, r, false) || doorGap(room, r) < 45)
                continue;
            bool open = false;
            for (auto &o : room.openings) {
                const Frame side{o.side, o.line, 0, 0};
                open |= side.map(o.at - o.width / 2 - 20, -10, o.at + o.width / 2 + 20, 30).overlaps(r) ||
                        (o.passage && side.map(o.at - o.width / 2, 0, o.at + o.width / 2, 100).overlaps(r));
            }
            if (open)
                continue;
            // In the middle of the wall, or right above what it goes with. The camera sees the walls of the north
            // and of the west from the front, and the others from behind.
            int cost = off(f, t, w) / 2 + rng.below(80) + (f.side == South || f.side == East ? 150 : 0);
            if (over.size()) {
                int near = 200;
                for (int m : middles)
                    near = std::min(near, abs(t + w / 2 - m));
                cost += near * 2;
            }
            list.push_back({f, t, cost});
        }
    }
    std::stable_sort(list.begin(), list.end(), [](const Place &a, const Place &b) { return a.cost < b.cost; });
    for (size_t i = 0; i < list.size() && i < 6; ++i)
        if (attach(kind, room, list[i].f.map(list[i].t, 0, list[i].t + w, d), list[i].f.turn()))
            return true;
    return false;
}
bool House::onCounter(Kind kind, const Space &room, bool right) {
    std::vector<ObjectId> tops;
    for (ObjectId id : inRoom(room)) {
        const Fixture &o = world.get(id);
        const Rect r = footprint(o);
        if (among({Counter, UpperCounter}, o.piece) && (o.turn & 1 ? r.d() : r.w()) >= std::max(60, catalog[kind].width + 20))
            tops.push_back(id);
    }
    for (size_t n = tops.size(), first = n ? rng.below(int(n)) : 0, i = 0; i < n; ++i) {
        const Fixture &o = world.get(tops[(first + i) % n]);
        const Rect c = footprint(o);
        const int w = catalog[kind].width, d = catalog[kind].depth, back = 5 + (d < 40 ? 5 : 0);
        const int turn = o.turn & 3;
        if (right && (turn & 1 ? c.d() : c.w()) > 170)
            continue; // The kettle that some counters have (props.cpp) would show beside it.
        // The right of the piece seen from the front, as its shape is drawn: +x, +z, -x and -z.
        const bool far = right == (turn < 2);
        Rect r;
        if (turn & 1) {
            const int z = far ? c.z1 - w : c.z0, x = turn == 1 ? c.x1 - d - back / 10 * 10 : c.x0 + back / 10 * 10;
            r = {x, z, x + d, z + w};
        } else {
            const int x = far ? c.x1 - w : c.x0, z = turn == 0 ? c.z0 + back / 10 * 10 : c.z1 - d - back / 10 * 10;
            r = {x, z, x + w, z + d};
        }
        bool free = true;
        world.visit({r.x0 * .01f, r.z0 * .01f, r.x1 * .01f, r.z1 * .01f}, [&](ObjectId, const Fixture &other) {
            free = free && !(other.piece && catalog[other.piece - 1].above == 90 && footprint(other).overlaps(r));
        });
        if (free && attach(kind, room, r, turn))
            return true;
    }
    return false;
}
void House::hood(const Space &room) {
    for (ObjectId id : inRoom(room)) {
        const Fixture &o = world.get(id);
        if (!among({Stove, Stove6}, o.piece))
            continue;
        Rect r = footprint(o);
        const int turn = o.turn & 3, d = catalog[RangeHood].depth;
        if (turn & 1)
            turn == 1 ? r.x0 = r.x1 - d : r.x1 = r.x0 + d;
        else
            turn == 0 ? r.z1 = r.z0 + d : r.z0 = r.z1 - d;
        bool against = false; // Not over a stove in the middle of the room.
        for (auto &f : frames(indexOf(room)))
            against |= f.turn() == turn && f.map(f.a, 0, f.b, 10).overlaps(r);
        const int width = turn & 1 ? r.d() : r.w();
        if (against && !atWindow(room, r, 20))
            attach(RangeHood, room, r, turn, width == catalog[RangeHood].width ? 0 : width);
        return;
    }
}
bool House::extra(Kind kind, const Space &room, int clearance, bool centred, std::initializer_list<Kind> by) {
    const int w = catalog[kind].width, d = catalog[kind].depth;
    std::vector<Rect> friends;
    if (by.size())
        for (ObjectId id : inRoom(room))
            if (among(by, world.get(id).piece))
                friends.push_back(footprint(world.get(id)));
    int tries = 0;
    for (auto &s : spotsFor(room, w, d, [&](const Frame &f, int t, const Rect &r) {
             const int gap = doorGap(room, r);
             if (atWindow(room, r) && (catalog[kind].height > 100 || kind == ChestFreezer))
                 return -1;
             if (gap < 45 && catalog[kind].height > 100)
                 return -1; // The light switch.
             int cost = (centred ? off(f, t, w) : edge(f, t, w)) + std::max(0, 90 - gap) / 2;
             if (friends.size()) {
                 int near = 200;
                 for (auto &o : friends)
                     near = std::min(near, o.gap(r));
                 cost += near;
             }
             return cost;
         })) {
        const size_t mark = placed.size();
        if (!put(kind, room, s.f, s.t, 0, 0, clearance))
            continue;
        if (keep(mark))
            return true;
        if (++tries == 12) // Each one floods the storey: a room this full needs nothing more.
            break;
    }
    return false;
}
void House::dress(const Space &s) {
    const bool house = gates.empty(); // Not a unit of a tall building.
    const float area = s.area();
    // Pieces on the floor, as many as the room can take without looking like a store.
    int room = area < 7 ? 1 : area < 14 ? 2 : area < 24 ? 3 : 4 + int(area / 40);
    auto stand = [&](Kind kind, int chance, int clearance, bool centred = false, std::initializer_list<Kind> by = {}) {
        if (!rng.chance(chance) || room <= 0 || !extra(kind, s, clearance, centred, by))
            return false;
        --room;
        return true;
    };
    auto wall = [&](Kind kind, int chance, std::initializer_list<Kind> over = {}) { return rng.chance(chance) && mount(kind, s, over); };
    const int large = std::clamp(int(area / 25), 0, 4); // Long walls take more.
    switch (s.use) {
    case Living:
        if (!(house && world.level == Street && stand(Fireplace, 55, 50, true)))
            stand(WoodStove, house ? 10 : 0, 70);
        stand(Piano, area > 16 ? 30 : 0, 50, true);
        stand(GrandfatherClock, 16, 40);
        stand(Speaker, 16, 0, false, {Console, Television});
        stand(Jukebox, 7, 50);
        stand(Ficus, 35, 0);
        stand(Ottoman, 25, 0);
        wall(DeerTrophy, 14, {Fireplace});
        wall(Painting, 80, {Couch, Couch2, Couch4, Fireplace, Piano});
        wall(Photos, 50, {Couch, Couch2, Console});
        wall(WallShelf, 50, {Console, Television});
        wall(WallClock, 40);
        wall(WallLamp, 35, {Armchair, Couch});
        wall(WallMirror, 12);
        for (int i = 0; i < large; ++i)
            wall(Painting, 50);
        stand(SideTable, 25, 0, false, {Couch, Couch2, Couch4, Armchair});
        break;
    case DiningRoom:
        stand(GrandfatherClock, 18, 40);
        stand(Piano, area > 14 ? 8 : 0, 60, true);
        stand(Ficus, 25, 0);
        wall(Painting, 75, {Cabinet});
        wall(WallClock, 40);
        wall(Photos, 30);
        wall(WallShelf, 25);
        wall(WallMirror, 15);
        break;
    case Kitchen:
        if (rng.chance(working ? 100 : 80))
            hood(s);
        if (rng.chance(80))
            onCounter(Microwave, s, true);
        if (rng.chance(65))
            onCounter(CoffeeMaker, s, false);
        if (rng.chance(25))
            onCounter(Radio, s, false);
        stand(ChestFreezer, working ? 70 : area > 11 ? 12 : 0, 70);
        wall(KitchenShelf, 65, {Counter, Sink, CounterCorner, Dishwasher});
        wall(WallClock, 50);
        wall(Calendar, 45);
        wall(working ? FirstAidBox : WallPhone, 35);
        wall(Painting, working ? 0 : 20);
        break;
    case Master:
        stand(Vanity, 45, 60);
        stand(Safe, 9, 50);
        stand(Ottoman, 20, 0);
        stand(Ficus, 15, 0);
        wall(Painting, 80, {Bed});
        wall(WallMirror, 45, {Dresser});
        wall(Photos, 45, {Dresser});
        wall(WallLamp, 40, {Nightstand});
        wall(WallShelf, 25);
        wall(WallClock, 15);
        break;
    case Bedroom:
        stand(Vanity, 18, 60);
        stand(Ottoman, 15, 0);
        stand(Speaker, 9, 0);
        stand(Arcade, 6, 60);
        wall(WallShelf, 60, {Desk, Bed, Single});
        wall(Poster, 50, {Bed, Single});
        wall(Poster, 25);
        wall(Painting, 35, {Bed, Single});
        wall(WallMirror, 30, {Dresser});
        wall(Photos, 20, {Dresser});
        wall(WallClock, 22);
        wall(Calendar, 18, {Desk});
        wall(Dartboard, 12);
        wall(CoatRack, 14);
        break;
    case Office:
        stand(Safe, 22, 50);
        stand(Ficus, 25, 0);
        wall(Diploma, 60, {Desk});
        wall(Noteboard, 55, {Desk});
        wall(WallShelf, 60, {Desk});
        wall(WallClock, 35);
        wall(Calendar, 35, {Desk});
        wall(Painting, 35);
        break;
    case Bath: case Powder:
        wall(MedicineCabinet, s.use == Bath ? 60 : 25, {Toilet});
        wall(TowelRack, 80, {Tub, Shower});
        break;
    case LaundryRoom:
        stand(Dryer, 75, 60, false, {Washer});
        wall(KitchenShelf, 55, {Washer, Dryer, Sink});
        wall(TowelRack, 25);
        wall(Calendar, 10);
        break;
    case Closet:
        wall(CoatRack, 50);
        wall(WallShelf, 40);
        break;
    case Hall:
        wall(CoatRack, world.level == Street ? 50 : 10);
        wall(Painting, 60);
        wall(WallMirror, 40);
        wall(Photos, 45);
        wall(WallLamp, 40);
        wall(WallPhone, 25);
        wall(WallClock, 15);
        break;
    case Workshop:
        stand(HandTruck, 25, 0);
        stand(WoodStove, 10, 70);
        stand(Safe, 8, 50);
        wall(Pegboard, 90, {Bench});
        wall(WallShelf, 45);
        wall(FirstAidBox, 35);
        wall(Dartboard, 25);
        wall(WallClock, 25);
        wall(Poster, 20);
        break;
    case Storage:
        stand(ChestFreezer, working ? 10 : 40, 70);
        stand(HandTruck, working ? 65 : 20, 0);
        wall(WallShelf, 55);
        wall(FirstAidBox, working ? 35 : 10);
        break;
    // ---- Tall buildings ----
    case OpenOffice:
        stand(Ficus, 55, 0);
        stand(Ficus, 35, 0);
        wall(WallClock, 90);
        wall(Noteboard, 65);
        wall(Calendar, 40);
        wall(CoatRack, 40);
        wall(FirstAidBox, 25);
        for (int i = 0; i <= large; ++i)
            wall(rng.chance(50) ? Poster : Painting, 60);
        stand(Shelves, 30, 60);
        wall(WallShelf, 45, {Workstation});
        wall(WallPhone, 25);
        break;
    case Meeting:
        stand(Ficus, 45, 0);
        wall(WallClock, 70);
        wall(Painting, 70);
        wall(Diploma, 20);
        stand(Console, 40, 60, true);
        wall(Noteboard, 35);
        wall(WallShelf, 25);
        wall(CoatRack, 30);
        break;
    case Boss: case Duo:
        stand(Safe, s.use == Boss ? 35 : 8, 50);
        stand(GrandfatherClock, s.use == Boss ? 10 : 0, 40);
        stand(Ficus, 45, 0);
        wall(Diploma, s.use == Boss ? 85 : 40, {Desk, Workstation});
        wall(Painting, 70, {Couch, Couch2});
        wall(Diploma, s.use == Boss ? 50 : 0);
        wall(WallShelf, 40);
        wall(WallClock, 45);
        wall(Noteboard, s.use == Duo ? 60 : 15);
        stand(SideTable, s.use == Boss ? 40 : 10, 0, false, {Couch, Couch2, Armchair});
        stand(Cabinet, s.use == Boss ? 30 : 0, 70);
        stand(Ottoman, s.use == Boss ? 25 : 0, 0);
        wall(WallLamp, s.use == Boss ? 45 : 10, {Couch, Couch2, Armchair});
        wall(Photos, 35, {Couch, Couch2});
        wall(CoatRack, 35);
        wall(DeerTrophy, s.use == Boss ? 10 : 0);
        break;
    case Break:
        if (!onCounter(Microwave, s, true))
            stand(PopcornMachine, 8, 60);
        onCounter(CoffeeMaker, s, false);
        stand(Arcade, 12, 60);
        stand(Ficus, 30, 0);
        wall(WallClock, 80);
        wall(Noteboard, 65);
        wall(Calendar, 45);
        wall(Poster, 45);
        wall(KitchenShelf, 40, {Counter, Sink});
        wall(Dartboard, 15);
        onCounter(Radio, s, true);
        stand(Jukebox, 6, 60);
        stand(ChestFreezer, 12, 70);
        wall(FirstAidBox, 40);
        wall(WallPhone, 30);
        wall(CoatRack, 30);
        break;
    case Servers:
        wall(WallPhone, 40);
        wall(FirstAidBox, 30);
        wall(Noteboard, 25);
        break;
    case CopyRoom:
        wall(WallClock, 45);
        wall(Noteboard, 60);
        wall(WallShelf, 60, {Copier});
        stand(HandTruck, 20, 0);
        wall(KitchenShelf, 30);
        wall(Calendar, 35);
        break;
    case Front:
        stand(Ficus, 60, 0);
        stand(MagazineStand, 25, 50);
        wall(Painting, 85, {Couch, Couch2, Seats});
        wall(WallClock, 80);
        wall(Diploma, 30);
        wall(CoatRack, 30);
        stand(SideTable, 40, 0, false, {Couch, Couch2, Armchair, Seats});
        stand(Console, 25, 60);
        wall(WallLamp, 45);
        wall(WallMirror, 25);
        wall(WallPhone, 20);
        break;
    case Files:
        wall(WallClock, 35);
        wall(Calendar, 25);
        stand(HandTruck, 20, 0);
        wall(Noteboard, 30);
        wall(FirstAidBox, 15);
        break;
    case Passage:
        wall(Noteboard, 40);
        wall(FirstAidBox, 35);
        wall(WallClock, 30);
        wall(WallPhone, 20);
        for (int i = 0; i < 1 + int(area / 10); ++i)
            wall(rng.chance(70) ? Painting : Poster, 60);
        for (int i = 0; i < 1 + int(area / 20); ++i)
            wall(WallLamp, 45);
        wall(WallMirror, 20);
        wall(CoatRack, 10);
        break;
    case Men: case Women:
        wall(TowelRack, 35, {Basin});
        wall(WallMirror, 45);
        wall(FirstAidBox, 12);
        break;
    case Janitor:
        wall(WallShelf, 55);
        wall(CoatRack, 25);
        wall(KitchenShelf, 35);
        wall(TowelRack, 30);
        wall(Calendar, 25);
        break;
    case Electrical: case Substation: case Generators: case Pumps: case Machines:
        stand(HandTruck, 15, 0);
        wall(FirstAidBox, 45);
        wall(WallPhone, 35);
        wall(Pegboard, s.use == Electrical ? 15 : 35);
        break;
    case Maintenance:
        stand(HandTruck, 55, 0);
        wall(Pegboard, 95, {Bench});
        wall(FirstAidBox, 60);
        wall(WallClock, 50);
        wall(Calendar, 50);
        wall(WallShelf, 40);
        break;
    case Waste:
        stand(Dumpster, 80, 80);
        stand(HandTruck, 30, 0);
        break;
    case Gym:
        stand(Speaker, 70, 0);
        for (int i = 0; i < 2 + large; ++i)
            wall(WallMirror, 70);
        wall(WallClock, 80);
        wall(Poster, 80);
        wall(Poster, 50);
        wall(FirstAidBox, 40);
        wall(TowelRack, 60);
        wall(TowelRack, 40);
        break;
    case Party:
        stand(BarCounter, 85, 60, true);
        stand(Jukebox, 45, 60);
        stand(Piano, 25, 60, true);
        stand(Arcade, 40, 60);
        stand(PopcornMachine, 25, 60);
        stand(Speaker, 50, 0);
        stand(Ficus, 30, 0);
        wall(NeonSign, 65, {BarCounter});
        wall(Dartboard, 60);
        wall(WallClock, 50);
        for (int i = 0; i <= large; ++i)
            wall(Painting, 60);
        stand(Ottoman, 35, 0);
        wall(DeerTrophy, 20);
        wall(WallMirror, 30);
        wall(Poster, 50);
        for (int i = 0; i <= large; ++i)
            wall(WallLamp, 50);
        break;
    case Washers:
        stand(Dryer, 90, 70, false, {Washer});
        stand(Dryer, 70, 70, false, {Dryer});
        wall(WallClock, 70);
        wall(Noteboard, 60);
        wall(KitchenShelf, 40, {Washer, Dryer});
        stand(Laundry, 60, 0);
        wall(TowelRack, 30);
        wall(Calendar, 25);
        break;
    case Cafeteria:
        stand(PopcornMachine, 18, 60);
        stand(Jukebox, 18, 60);
        stand(ChestFreezer, 35, 80);
        stand(Ficus, 45, 0);
        wall(MenuBoard, 95, {Reception, Counter, BarCounter});
        wall(WallClock, 85);
        wall(NeonSign, 20);
        for (int i = 0; i <= large; ++i)
            wall(rng.chance(50) ? Poster : Painting, 60);
        stand(Speaker, 15, 0);
        wall(FirstAidBox, 30);
        wall(WallShelf, 35);
        wall(WallLamp, 40);
        break;
    case Hearing: case Lobby:
        stand(Ficus, 70, 0);
        stand(Ficus, 45, 0);
        stand(MagazineStand, s.use == Lobby ? 35 : 0, 60);
        wall(WallClock, 85);
        for (int i = 0; i < 2 + large; ++i)
            wall(Painting, 70);
        wall(Noteboard, 25);
        stand(GrandfatherClock, 20, 50);
        stand(Console, s.use == Lobby ? 35 : 0, 60);
        wall(WallMirror, s.use == Lobby ? 40 : 0);
        for (int i = 0; i <= large; ++i)
            wall(WallLamp, 50);
        wall(Diploma, s.use == Hearing ? 50 : 0);
        break;
    case Tellers:
        stand(Safe, 80, 60);
        stand(Ficus, 60, 0);
        stand(MagazineStand, 20, 60);
        wall(WallClock, 95);
        wall(Poster, 70);
        wall(Painting, 50);
        wall(Noteboard, 40);
        wall(WallLamp, 30);
        break;
    case Shop:
        if (rng.chance(40)) { // Clothes.
            stand(ClothesRack, 100, 80);
            stand(ClothesRack, 80, 80);
            wall(WallMirror, 90);
        } else {
            stand(DisplayCase, 90, 60);
            stand(MagazineStand, 80, 70);
            stand(ChestFreezer, 65, 80);
            stand(PopcornMachine, 12, 60);
        }
        wall(NeonSign, 55);
        wall(Poster, 70);
        wall(Poster, 50);
        wall(WallClock, 55);
        stand(Speaker, 20, 0);
        wall(WallShelf, 55);
        wall(WallShelf, 40);
        wall(FirstAidBox, 15);
        break;
    case MailRoom:
        stand(HandTruck, 70, 0);
        wall(Noteboard, 60);
        wall(WallClock, 60);
        wall(Calendar, 40);
        stand(Safe, 20, 50);
        wall(WallShelf, 50);
        wall(WallPhone, 30);
        break;
    case Cell:
        wall(Calendar, 20);
        wall(Poster, 15);
        break;
    case Security:
        stand(Safe, 45, 50);
        wall(WallClock, 75);
        wall(Noteboard, 65);
        wall(WallPhone, 65, {Workstation, Desk});
        wall(FirstAidBox, 45);
        break;
    case Classroom:
        wall(WallClock, 95);
        wall(Noteboard, 70);
        wall(Poster, 80);
        wall(Poster, 60);
        wall(WallShelf, 40);
        stand(Piano, area > 30 ? 12 : 0, 60);
        stand(Speaker, 20, 0);
        wall(CoatRack, 50);
        wall(Calendar, 40);
        break;
    case FirstAid:
        stand(Gurney, 80, 0);
        wall(FirstAidBox, 95);
        wall(MedicineCabinet, 80);
        wall(Poster, 65);
        wall(WallClock, 60);
        wall(Diploma, 50);
        stand(Safe, 20, 50);
        wall(TowelRack, 40);
        wall(CoatRack, 30);
        break;
    default: break;
    }
}
void House::decorate() {
    for (int n = 0; n < storeys; ++n) {
        enter(n);
        for (const Space &s : here().spaces)
            dress(s);
    }
    enter(Street);
}
// The yard behind the house, and a gnome that may stand in front too. A body passes all around everything.
void House::yardThings() {
    enter(Street);
    const bool south = street == South;
    const Rect path = towards(frontDoor.at - 100, 0, frontDoor.at + 100, 3000);
    auto add = [&](Kind kind, int chance, bool anywhere = false) {
        if (!rng.chance(chance))
            return;
        for (int tries = 0; tries < 12; ++tries) {
            const int turn = rng.below(4) & (anywhere || catalog[kind].width != catalog[kind].depth ? 3 : 0);
            const int w = turn & 1 ? catalog[kind].depth : catalog[kind].width, d = turn & 1 ? catalog[kind].width : catalog[kind].depth;
            const int right = (south || anywhere ? lot.x1 - 130 : home.x0 - 90) - w, front = (south && !anywhere ? home.z0 - 90 : lot.z1 - 130) - d;
            if (right < lot.x0 + 130 || front < lot.z0 + 130)
                continue;
            const int x = rng.range(lot.x0 + 130, right, 10), z = rng.range(lot.z0 + 130, front, 10);
            const Rect r{x, z, x + w, z + d}, around = r.grow(80);
            if (r.overlaps(home.grow(90)) || r.overlaps(path) || any(here().clear, r))
                continue;
            bool free = true;
            world.visit({around.x0 * .01f, around.z0 * .01f, around.x1 * .01f, around.z1 * .01f}, [&](ObjectId, const Fixture &o) {
                free = free && !((o.flags & Solid || o.piece) && footprint(o).overlaps(around));
            });
            if (free && place(world, kind, x, z, turn)) {
                line("furniture " + std::string(catalog[kind].name) + " " + num(x) + " " + num(z) + " " + num(turn));
                return;
            }
        }
    };
    add(SwingSet, 28);
    add(PicnicTable, 45);
    add(DogHouse, 28);
    add(BirdBath, 32, true);
    add(Gnome, 40, true);
}
} // namespace housegen
