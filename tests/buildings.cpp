#undef NDEBUG
#include "../src/housegen.h"
#include "../src/maps.h"
#include "../src/scene.h"
#include "../src/simulation.h"
#include "../src/towergen.h"
#include "doors.h"
#include "stairs.h"
#include <cassert>
#include <cstdio>
#include <mutex>

// Tall buildings (src/tower.h): every storey of every one is walked on a grid, and a character goes up and down the
// stairs, the ramps and the lifts with the code of the game.
namespace {
std::string where; // "commercial 3", for the messages.
std::mutex talking;
int faults = 0;
void fault(int height, const std::string &what, float x = 0, float z = 0) {
    std::lock_guard<std::mutex> one(talking);
    if (++faults < 40)
        fprintf(stderr, "%s, storey %d: %s at %.2f %.2f\n", where.c_str(), height, what.c_str(), x, z);
}
using Count = std::array<int, KindCount>;

// From the lift hall, or from the start in the street, the body gets to every door, room, stairwell, lift, window
// with curtains and container of the storey, and to the switch of every room.
Count walk(const World &whole, int n, Ground from) {
    Simulation game;
    World &world = game.world;
    world = whole.copy(n);
    const int height = world.heights[n];
    const Box b = world.levels[n];
    Count count{};
    std::vector<ObjectId> containers, curtains, doors, wells, lifts;
    world.visit(b, [&](ObjectId id, const Fixture &o) {
        ++count[o.piece - 1];
        if (o.piece == Door + 1)
            doors.push_back(id);
        if (o.piece == Pane + 1 && !(o.visual & (bareWindow | barredWindow)))
            curtains.push_back(id);
        if (o.piece == Well + 1)
            wells.push_back(id);
        if (o.piece == LiftDoor + 1)
            lifts.push_back(id);
        if (Carrier::storage(world, Place::furniture(id)).litres)
            containers.push_back(id);
    });
    const std::vector<ObjectId> all = doors;
    for (ObjectId id : doors)
        if (world.get(id).flags & Solid)
            game.interact(id);
    Rooms rooms;
    rooms.build(world, b);
    for (ObjectId id : doors)
        if (const std::string wrong = doorFault(world, rooms, id); !wrong.empty())
            fault(height, wrong, world.get(id).center().x, world.get(id).center().z);
    std::vector<char> entered(rooms.lamps.size()), lit(rooms.lamps.size());
    constexpr float step = .1f;
    const int width = int(lroundf((b.right - b.x) / step)), depth = int(lroundf((b.front - b.z) / step));
    const float radius = stanceTable[Standing].radius;
    std::vector<char> seen(size_t(width) * depth);
    std::vector<int> queue;
    auto go = [&](int i, int j) {
        if (i < 1 || j < 1 || i >= width || j >= depth || seen[size_t(j) * width + i])
            return;
        seen[size_t(j) * width + i] = 1;
        if (world.fits(b.x + i * step, b.z + j * step, radius, b))
            queue.push_back(j * width + i);
    };
    go(int(lroundf((from.x - b.x) / step)), int(lroundf((from.z - b.z) / step)));
    if (queue.empty())
        fault(height, "blocked start", from.x, from.z);
    auto drop = [](std::vector<ObjectId> &list, auto done) { list.erase(std::remove_if(list.begin(), list.end(), done), list.end()); };
    for (size_t k = 0; k < queue.size(); ++k) {
        const int i = queue[k] % width, j = queue[k] / width;
        const float x = b.x + i * step, z = b.z + j * step;
        go(i - 1, j), go(i + 1, j), go(i, j - 1), go(i, j + 1);
        if (const int room = rooms.at(x, z)) {
            entered[room] = 1;
            if (!lit[room])
                lit[room] = rooms.nearby(world, x, z) == room;
        }
        auto near = [&](ObjectId id, float reach) {
            const Ground q = world.get(id).nearest(x, z);
            return hypotf(q.x - x, q.z - z) < reach;
        };
        game.carrier.x = x, game.carrier.z = z;
        drop(containers, [&](ObjectId id) { return near(id, 1) && game.carrier.reaches(game.items, world, Place::furniture(id)); });
        drop(doors, [&](ObjectId id) { return near(id, .4f); });
        drop(lifts, [&](ObjectId id) { return near(id, 1.1f) && nearbyOpening(world, x, z, false) == id; });
        drop(wells, [&](ObjectId id) { return stairLocal(world.get(id), x, z).z < wellLanding && near(id, .01f); });
        if (std::any_of(curtains.begin(), curtains.end(), [&](ObjectId id) { return near(id, 1.9f); })) {
            const ObjectId id = nearbyOpening(world, x, z, true);
            drop(curtains, [&](ObjectId o) { return o == id; });
        }
    }
    for (auto [list, what] : {std::pair<std::vector<ObjectId> *, const char *>{&containers, "out of reach "}, {&doors, "closed off "}, {&lifts, "no way to "},
                              {&wells, "no way to "}, {&curtains, "curtains out of reach, "}})
        for (ObjectId id : *list)
            fault(height, std::string(what) + catalog[world.get(id).piece - 1].name, world.get(id).center().x, world.get(id).center().z);
    std::vector<char> shaft(rooms.lamps.size()); // Nobody walks into the shaft of a lift, boarded up in a building site.
    world.visit(b, [&](ObjectId, const Fixture &o) {
        if (o.piece == Cabin + 1)
            shaft[rooms.at(o.center().x, o.center().z)] = 1;
    });
    for (size_t room = 1; room < rooms.lamps.size(); ++room) {
        if (std::find(rooms.labels.begin(), rooms.labels.end(), int(room)) == rooms.labels.end() || shaft[room])
            continue;
        const auto &lamp = rooms.lamps[room];
        if (!entered[room] && !lamp.jamb && where[2] == 'n') // "construction"
            continue;
        if (!entered[room])
            fault(height, "closed room", lamp.center.x, lamp.center.z);
        else if (lamp.jamb && !lit[room])
            fault(height, "switch out of reach", lamp.plate.x, lamp.plate.z);
    }
    return count;
}
// Walks in a straight line to a point that may move with the storey. The feet never jump.
struct Walker {
    Simulation &game;
    float height() const { return game.player.lift + flightRise * game.world.heights[game.world.level]; }
    template <class Point> void to(Point point, float close = .06f) {
        float before = height();
        for (int i = 0; i < 120 * 12; ++i) {
            const Ground p = point();
            const float dx = p.x - game.player.x, dz = p.z - game.player.z, far = hypotf(dx, dz);
            if (far < close)
                return;
            Command c;
            const float pace = std::min(1.f, far * 2 + .2f);
            c.x = dx / far * pace, c.z = dz / far * pace, c.aim = atan2f(dx, dz) * 180 / pi;
            game.step(c);
            const std::string broken = game.check();
            if (!broken.empty() || fabsf(height() - before) > .05f) {
                fprintf(stderr, "%s, storey %d: %s, feet from %.2f to %.2f\n", where.c_str(), game.world.heights[game.world.level], broken.c_str(), before, height());
                assert(false);
            }
            before = height();
        }
        fprintf(stderr, "%s, storey %d: stuck at %.2f %.2f\n", where.c_str(), game.world.heights[game.world.level], game.player.x, game.player.z);
        assert(false);
    }
    // One storey by a stairwell.
    void stairs(int k, bool up) {
        World &world = game.world;
        const int from = world.heights[world.level];
        auto at = [&](float u, float v) {
            return [&world, k, u, v] {
                const Box p = stairPart(world.get(world.wells[world.level][k]), u, v, u, v);
                return Ground{p.x, p.z};
            };
        };
        const float in = up ? .22f : .78f, out = 1 - in, turn = wellLanding * .45f;
        to(at(in, 1.12f)), to(at(in, turn)), to(at(out, turn)), to(at(out, 1.12f));
        assert(world.heights[world.level] == from + (up ? 1 : -1) && game.player.lift == 0);
    }
    // From in front of a lift, on this storey, to another one.
    void lift(int k, int height) {
        World &world = game.world;
        static constexpr float outX[] = {0, -1, 0, 1}, outZ[] = {1, 0, -1, 0}; // The way out of the cabin, by its turn.
        auto cabin = [&](float away) {
            return [&world, k, away] {
                const Fixture &c = world.get(world.stops[world.level][k].cabin);
                return Ground{c.center().x + outX[c.turn & 3] * away, c.center().z + outZ[c.turn & 3] * away};
            };
        };
        auto open = [&] { return !(world.get(world.stops[world.level][k].door).flags & Solid) && game.lifts.all[k].state == Lifts::Open; };
        const Ground hall = cabin(1.75f)();
        game.start(hall.x, hall.z, 0);
        Command c, press;
        press.use = true;
        game.step(press);
        for (int i = 0; i < 120 * 12 && !open(); ++i)
            game.step(c);
        assert(open());
        to(cabin(0));
        assert(game.lifts.inside == k);
        c.lift = height;
        game.step(c);
        c.lift = Lifts::nowhere;
        for (int i = 0; i < 120 * 16 && !(world.heights[world.level] == height && open()); ++i) {
            game.step(c);
            assert(game.check().empty());
        }
        assert(world.heights[world.level] == height && open());
        to(cabin(1.75f));
        assert(game.lifts.inside < 0);
    }
};
void building(int kind, unsigned seed) {
    where = std::string(buildingNames[kind]) + " " + std::to_string(seed);
    const int before = faults;
    const std::string text = generateBuilding(kind, seed);
    // The same again while other cores make it too: neither the order nor the number of threads shows.
    if (seed == 1) {
        std::string again[3];
        Jobs::shared().each(3, 1, [&](int i) { again[i] = generateBuilding(kind, seed); });
        for (auto &t : again)
            assert(t == text);
    }
    Simulation game;
    World &world = game.world;
    Start start;
    const std::string error = readScene(text, world, start, &game.items);
    if (!error.empty())
        fprintf(stderr, "%s: %s\n", where.c_str(), error.c_str());
    assert(error.empty() && game.items.check().empty());
    const auto [low, high] = std::minmax_element(world.heights.begin(), world.heights.end());
    const int bottom = *low, top = *high;
    assert(world.tower() && bottom == -3 && top >= 30 && top <= 40);
    std::vector<Count> counts(top - bottom + 1);
    for (int h = bottom; h <= top; ++h)
        assert(world.at(h) >= 0 && !(h && world.titles[world.at(h)].empty()));
    Jobs::shared().each(int(counts.size()), 1, [&](int i) {
        const int n = world.at(bottom + i);
        const Fixture &well = world.get(world.wells[n][0]);
        const Box hall = stairPart(well, .5f, 1.45f, .5f, 1.45f);
        counts[i] = walk(world, n, bottom + i ? Ground{hall.x, hall.z} : Ground{start.x, start.z});
    });
    // What each kind has to have.
    auto on = [&](int h, Kind k) { return counts[h - bottom][k]; };
    auto sum = [&](Kind k, int from, int to) {
        int total = 0;
        for (int h = from; h <= to; ++h)
            total += on(h, k);
        return total;
    };
    auto need = [&](int h, Kind k, int least) {
        if (on(h, k) < least)
            fault(h, "needs more " + std::string(catalog[k].name) + " than " + std::to_string(on(h, k)));
    };
    for (int h = bottom; h <= top; ++h) {
        need(h, Well, 2), need(h, StoreySign, 2);
        need(h, LiftDoor, kind == Construction ? h >= 0 : h == top ? 0 : 4);
    }
    need(-3, Transformer, 2), need(-3, Switchgear, 4), need(-3, Generator, 1), need(-3, Tank, 1), need(-3, Pump, 1), need(-3, Bench, 1);
    if (kind == Construction) {
        need(top, RebarColumn, 8), need(top, SafetyRail, 20);
        assert(sum(Scaffold, 1, top) >= 10 && sum(Bricks, 1, top) >= 20);
    } else {
        need(0, Reception, 1), need(0, Seats, 2), need(-1, Car, 8), need(-2, Car, 8), need(-1, Stairs, 1), need(-1, Steps, 1);
        need(top, Parapet, 40), need(top, AirUnit, 6), need(top, Tank, 2), need(top / 2, AirUnit, 6);
        for (int h = 1; h < top; ++h) {
            int things = 0;
            for (int k = Table; k < Rail; ++k)
                things += on(h, Kind(k));
            if (things < 60)
                fault(h, "looks empty");
        }
        if (kind == Residential) {
            for (int h = 2; h < top; ++h)
                if (h != top / 2 && (on(h, Bed) + on(h, Single) < 6 || on(h, Toilet) < 4 || on(h, Fridge) + on(h, DoubleFridge) < 4))
                    fault(h, "not enough beds, toilets or refrigerators");
        } else
            assert(sum(Workstation, 1, top) >= 300 && sum(MeetingTable, 1, top) >= 20 && sum(Toilet, 1, top) >= top * 2);
        if (kind == Government)
            need(1, Dais, 1), need(2, Toilet, 6), need(0, Detector, 1), need(0, Teller, 3);
    }
    if (faults > before)
        return; // Nobody could walk it.
    // On foot, from the street to the garages, by the ramps when there are any, and up again.
    game.start(start.x, start.z, start.aim);
    Walker body{game};
    auto hall = [&](int height, int k) {
        const int n = world.at(height);
        const Box p = stairPart(world.get(world.wells[n][k]), .5f, 1.15f, .5f, 1.15f);
        world.selectLevel(n);
        game.start(p.x, p.z, 0);
        assert(world.level == n);
    };
    if (kind != Construction)
        for (int h : {0, -1})
            takeStairs(game, world.at(h), true), takeStairs(game, world.at(h - 1), false);
    hall(-3, 0);
    for (int h = -3; h < 4; ++h)
        body.stairs(0, true);
    hall(top, 1);
    for (int i = 0; i < 4; ++i)
        body.stairs(1, false);
    // And by the lifts, from one end to the other.
    if (kind == Construction)
        body.game.start(start.x, start.z, 0), world.selectLevel(world.at(0)), body.lift(0, top), body.lift(0, 0);
    else {
        hall(0, 0);
        for (int k = 0; k < int(game.lifts.all.size()); ++k)
            body.lift(k, k % 2 ? -3 : top - 1), body.lift(k, 0);
    }
}
} // namespace
// A ride starts and stops gently, passes every storey once and ends exactly at the one asked for.
static void rides() {
    for (int to : {-3, 1, 2, 12, 39}) {
        Lifts::Lift l;
        l.state = Lifts::Moving;
        l.to = to;
        l.total = Lifts::rideTime(std::abs(to));
        const float way = to > 0 ? 1.f : -1.f;
        float before = 0, fastest = 0;
        for (; l.clock < l.total; l.clock += 1 / 120.f) {
            const float now = l.height() * way;
            assert(now >= before - 1e-4f && now <= std::abs(to) + 1e-4f);
            if (l.clock < .1f || l.total - l.clock < .1f)
                assert(l.speed() < .05f);
            fastest = std::max(fastest, l.speed());
            before = now;
        }
        assert(fastest > .99f && std::abs(before - std::abs(to)) < .01f);
        l.clock = l.total;
        assert(l.passing() == to);
    }
}
int main(int count, char **arguments) {
    // A map keeps its name with the seed, to open it again.
    assert(MapMaker::named("zombies:7") == "zombies:7" && MapMaker::named("zombies").size() > 8 && MapMaker::named("zombiesx").empty());
    assert(MapMaker::named("random:7") == "random:7" && MapMaker::make("zombies:7").rfind(MapMaker::make("random:7") + "\nroamers ", 0) == 0);
    rides();
    for (int kind = 0; kind < BuildingKinds; ++kind) {
        if (count > 1 && arguments[1] != std::string(buildingNames[kind]))
            continue;
        for (int seed = count > 3 ? atoi(arguments[2]) : 1; seed <= (count > 3 ? atoi(arguments[3]) : 4); ++seed)
            building(kind, unsigned(seed));
        assert(!faults);
        printf("%s buildings: every storey walked, stairs, ramps and lifts taken\n", buildingNames[kind]);
    }
}
