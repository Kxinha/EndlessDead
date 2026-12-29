#undef NDEBUG
#include "../src/housegen.h"
#include "../src/look.h"
#include "../src/scene.h"
#include "../src/rooms.h"
#include "../src/paints.h"
#include "../src/plantext.h"
#include "../src/simulation.h"
#include "doors.h"
#include "stairs.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <sstream>
static std::string file(const std::string &name) {
    std::string text;
    assert(readText(std::string(SOURCE_DIR) + "/" + name, text));
    return text;
}
static std::string sceneError(const std::string &text) {
    World world;
    Start start;
    return readScene(text, world, start);
}
// Walkable grid of one floor. Check with the player radius, not just the tile centre. Every flight must be reached.
static void checkAccess(Simulation &game, const std::string &scene = "house", const HouseInfo *info = nullptr) {
    auto &world = game.world;
    Box b = world.limits;
    int width = lroundf((b.right - b.x) * 10), depth = lroundf((b.front - b.z) * 10);
    std::vector<char> visited(width * depth);
    std::vector<int> queue;
    const ObjectId flights[] = {world.down[world.level], world.up[world.level]};
    bool taken[] = {!flights[0], !flights[1]};
    auto tryStep = [&](int i, int j) {
        int index = i + width * j;
        if (i < 4 || j < 4 || i > width - 4 || j > depth - 4 || visited[index])
            return;
        visited[index] = 1;
        float x = b.x + i * .1f, z = b.z + j * .1f, a = x, c = z, vx = 0, vz = 0;
        // Stacked flights are no way through: stepping in from behind goes down, from the front up (climb).
        if (flights[0] && stacked(world.get(flights[0]))) {
            float lower = flightDepth(world.get(flights[0]), x, z);
            if (lower >= 0) {
                taken[lower < .5f ? 0 : 1] = true;
                return;
            }
        }
        world.collide(a, c, vx, vz, stanceTable[Standing].radius);
        if (fabsf(x - a) + fabsf(z - c) < .001f)
            queue.push_back(index);
    };
    auto &floor = game.rooms[world.level];
    // The whole faceplate must be supported by a wall and clear of the door trim.
    for (const auto &lamp : floor.lamps) {
        if (!lamp.jamb)
            continue;
        Ground p = lamp.plate;
        bool mounted = false;
        world.visit({p.x - .08f, p.z - .08f, p.x + .08f, p.z + .08f}, [&](ObjectId, const Fixture &o) {
            assert(o.piece != Jamb + 1 && o.piece != Door + 1);
            if (!isWall(o.piece) || bool(o.turn) != lamp.turned)
                return;
            Box w = o.box;
            mounted |= lamp.turned ? w.z <= p.z - .07f && w.front >= p.z + .07f
                                   : w.x <= p.x - .07f && w.right >= p.x + .07f;
        });
        assert(mounted);
    }
    std::vector<bool> switches(floor.lamps.size(), false);
    std::vector<ObjectId> doors, containers, curtains;
    world.visit(b, [&](ObjectId id, const Fixture &o) {
        if (o.piece == Door + 1)
            doors.push_back(id);
        if (o.piece == Pane + 1 && !(o.visual & (bareWindow | barredWindow)))
            curtains.push_back(id);
        if (Carrier::storage(world, Place::furniture(id)).litres)
            containers.push_back(id);
    });
    for (auto id : doors) {
        const std::string wrong = doorFault(world, floor, id);
        if (!wrong.empty())
            fprintf(stderr, "%s at %.2f %.2f, level %d\n", wrong.c_str(), world.get(id).center().x, world.get(id).center().z, world.level);
        assert(wrong.empty());
        game.interact(id);
    }
    tryStep(lroundf((game.player.x - b.x) * 10), lroundf((game.player.z - b.z) * 10));
    for (size_t n = 0; n < queue.size(); ++n) {
        int i = queue[n] % width, j = queue[n] / width;
        auto &c = game.carrier;
        c.x = game.player.x = b.x + i * .1f;
        c.z = game.player.z = b.z + j * .1f;
        if (int room = game.nearbySwitch())
            switches[room] = true;
        for (int k : {0, 1})
            taken[k] |= flights[k] && flightDepth(world.get(flights[k]), game.player.x, game.player.z) >= 0;
        if (!curtains.empty()) {
            auto target = game.interaction();
            if (target)
                curtains.erase(std::remove(curtains.begin(), curtains.end(), target), curtains.end());
        }
        containers.erase(
            std::remove_if(containers.begin(), containers.end(),
                           [&](ObjectId id) { return c.reaches(game.items, world, Place::furniture(id)); }),
            containers.end());
        tryStep(i - 1, j);
        tryStep(i + 1, j);
        tryStep(i, j - 1);
        tryStep(i, j + 1);
    }
    if (info) {
        // Check the approach from the actual spawn with doors open and runtime collisions.
        for (int n : queue)
            visited[n] = 2;
        for (const auto &way : info->ways) {
            if (way.storey != world.level)
                continue;
            bool reached = false;
            for (float dz : {-.15f, -.05f, .05f, .15f})
                for (float dx : {-.15f, -.05f, .05f, .15f}) {
                    int i = lroundf((way.x + dx - b.x) * 10), j = lroundf((way.z + dz - b.z) * 10);
                    reached |= visited[j * width + i] == 2;
                }
            assert(reached);
        }
        world.visit(b, [&](ObjectId, const Fixture &o) {
            int k = o.piece - 1;
            bool sofa = k == Couch || k == Couch2 || k == Couch4;
            if (!sofa && k != Tub && k != Toilet && k != Shower)
                return;
            auto approach = [&](int side) {
                Box r = o.box;
                switch (side & 3) {
                case 0: r.z = r.front + .3f; r.front = r.z; break;
                case 1: r.right = r.x - .3f; r.x = r.right; break;
                case 2: r.front = r.z - .3f; r.z = r.front; break;
                case 3: r.x = r.right + .3f; r.right = r.x; break;
                }
                for (int j = lroundf((r.z - b.z) * 10); j <= lroundf((r.front - b.z) * 10); ++j)
                    for (int i = lroundf((r.x - b.x) * 10); i <= lroundf((r.right - b.x) * 10); ++i)
                        if (i >= 0 && j >= 0 && i < width && j < depth && visited[j * width + i] == 2)
                            return true;
                return false;
            };
            assert(sofa ? approach(o.turn + 1) && approach(o.turn + 3) : approach(o.turn));
        });
    }
    for (int room : floor.labels)
        if (room && !switches[room] && (floor.lamps[room].jamb || !world.tower())) { // The shaft of a lift has none.
            auto &lamp = floor.lamps[room];
            fprintf(stderr, "%s: switch unreachable in room %d center %.2f %.2f switch %.2f %.2f\n",
                    scene.c_str(), room, lamp.center.x, lamp.center.z, lamp.plate.x, lamp.plate.z);
            assert(false);
        }
    for (auto id : curtains)
        fprintf(stderr, "%s: curtains out of reach at %.2f %.2f\n", scene.c_str(),
                world.get(id).center().x, world.get(id).center().z);
    assert(curtains.empty());
    for (auto id : containers)
        fprintf(stderr, "%s, floor %d, out of reach: %s at %.2f %.2f\n", scene.c_str(), world.level,
                catalog[world.get(id).piece - 1].name, world.get(id).box.x, world.get(id).box.z);
    if (!taken[0] || !taken[1])
        fprintf(stderr, "%s, floor %d: stairs out of reach\n", scene.c_str(), world.level);
    assert(taken[0] && taken[1] && containers.empty());
}
// Test the finished map, including adjacent bedrooms and bathrooms separated by doors.
static void checkRugs(const World &world) {
    if (world.limits.right <= world.limits.x)
        return;
    Rooms rooms;
    rooms.build(world, world.limits);
    world.visit(world.limits, [&](ObjectId, const Fixture &o) {
        bool bath = o.piece == Toilet + 1;
        if (!bath && o.piece != Bed + 1 && o.piece != Single + 1)
            return;
        int room = rooms.at(o.center().x, o.center().z);
        assert(room);
        for (int i = 0; i < rooms.width * rooms.depth; ++i)
            if (rooms.labels[i] == room &&
                world.tileAt(rooms.x0 + i % rooms.width, rooms.z0 + i / rooms.width) == (bath ? Runner : Rug))
                return;
        assert(false && "Missing rug in a bedroom or bathroom");
    });
}
static void house() {
    Simulation game;
    Start entry;
    auto &world = game.world;
    auto error = readScene(file("assets/house.txt"), world, entry, &game.items);
    if (!error.empty())
        fprintf(stderr, "%s\n", error.c_str());
    assert(error.empty());
    game.start(entry.x, entry.z, entry.aim);
    assert(game.check().empty() && game.items.check().empty());
    checkRugs(world);
    // The front switch toggles once per press without operating the door or neighbouring rooms.
    game.start(3, 5.3f, 0);
    int living = game.nearbySwitch();
    assert(living && !game.rooms[0].lamps[living].on);
    Command toggle;
    toggle.light = true;
    game.step(toggle);
    game.step(toggle);
    for (int i = 1; i < int(game.rooms[0].lamps.size()); ++i)
        assert(game.rooms[0].lamps[i].on == (i == living));
    assert(!world.clearSight(3, 5, 3, 7));
    game.step({});
    game.step(toggle);
    assert(!game.rooms[0].lamps[living].on);
    game.step({});
    game.start(-.5f, -4.8f, 180);
    auto sash = game.interaction();
    assert(sash && world.get(sash).piece == Pane + 1 && (world.get(sash).visual & sashWindow));
    assert(world.clearSight(-.5f, -4.8f, -.5f, -7));
    game.interact(sash);
    assert(!world.clearSight(-.5f, -4.8f, -.5f, -7));
    game.interact(sash);
    // Bedroom door in the wall at x = -2, kitchen window in the facade at z = -6.
    assert(!world.clearSight(-1.2f, -1.8f, -2.8f, -1.8f));
    assert(world.clearSight(4.5f, -5, 4.5f, -7) && !world.clearReach(4.5f, -5, 4.5f, -7));
    assert(world.trace(4.5f, -5, 4.5f, -7, Solid).id);
    assert(!world.clearSight(7, -5.5f, 7, -7));
    Command use;
    use.use = true;
    // Curtains are operated from the room. Holding E must not repeatedly toggle them.
    game.start(6, 7, 180);
    assert(!game.interaction());
    game.start(6, 5, 0);
    auto pane = game.interaction();
    assert(pane && world.get(pane).piece == Pane + 1 && world.clearSight(6, 5, 6, 7));
    auto version = world.version();
    unsigned flags = world.get(pane).flags;
    game.step(use);
    game.step(use);
    assert(world.version() != version && world.get(pane).flags == (flags | Opaque));
    assert(!world.clearSight(6, 5, 6, 7) && !world.clearSight(6, 7, 6, 5));
    game.step({});
    game.step(use);
    assert(world.get(pane).flags == flags && world.clearSight(6, 5, 6, 7) && !world.clearReach(6, 5, 6, 7));
    game.step({});
    game.start(-1.4f, -1.6f, 270);
    auto door = game.interaction();
    assert(door && world.get(door).piece == Door + 1);
    for (int i = 0; i < 12; ++i)
        game.step(use);
    assert(!(world.get(door).flags & Solid) && world.clearSight(-1.2f, -1.8f, -2.8f, -1.8f));
    game.start(-2, -1.8f, 270); // Standing in the doorway: it cannot close.
    game.step({});
    game.step(use);
    assert(!(world.get(door).flags & Solid));
    game.start(-2.8f, -1.8f, 90);
    game.step({});
    game.step(use);
    assert(world.get(door).flags & Opaque);
    // Hold the direction key against the closed front door, then open it and walk through.
    game.start(3, 5.3f, 0);
    Command walk;
    walk.z = 1;
    for (int i = 0; i < 120; ++i)
        game.step(walk);
    auto entrance = game.interaction();
    assert(entrance && world.get(entrance).piece == Door + 1);
    assert(fabsf(game.player.z + stanceTable[Standing].radius - world.get(entrance).box.z) < .001f);
    game.step(use);
    for (int i = 0; i < 120; ++i)
        game.step(walk);
    assert(game.player.z > 6.5f && game.check().empty());
    game.start(3, 6.8f, 180);
    game.step({});
    game.step(use);
    assert(!world.clearSight(3, 5, 3, 7));
    auto boots = game.items.worn(Feet, 0);
    assert(boots);
    takeStairs(game, Street, true);
    takeStairs(game, Cellar, false);
    assert(game.items.worn(Feet, 0) == boots && world.get(door).flags & Opaque);
    game.start(entry.x, entry.z, entry.aim);
    checkAccess(game);
    takeStairs(game, Street, true);
    checkAccess(game);
}
// Check the final geometry after loading, independently of the placement scores.
static void checkFurnishing(const World &world) {
    Rooms rooms;
    rooms.build(world, world.limits);
    struct Contents { bool sink = false, wardrobe = false, china = false, stove = false; };
    std::vector<Contents> items(rooms.lamps.size());
    auto roomOf = [&](const Fixture &o) { return rooms.at(o.center().x, o.center().z); };
    world.visit(world.limits, [&](ObjectId, const Fixture &o) {
        int k = o.piece - 1;
        auto &room = items[roomOf(o)];
        room.sink |= k == Basin || k == DoubleBasin || k == UpperBasin || k == Pedestal;
        room.wardrobe |= k == Wardrobe || k == Wardrobe2 || k == Wardrobe4 || k == Wardrobe6;
        room.china |= k == Cabinet;
        room.stove |= k == Stove || k == Stove6;
    });
    world.visit(world.limits, [&](ObjectId id, const Fixture &o) {
        int k = o.piece - 1;
        const auto &room = items[roomOf(o)];
        Box b = o.box;
        if (k == Bed || k == Single)
            assert(room.wardrobe && !room.china);
        if (k == Pane) {
            Box line = o.turn ? Box{b.x, b.z - .799f, b.right, b.front + .799f}
                              : Box{b.x - .799f, b.z, b.right + .799f, b.front};
            world.visit(line, [&](ObjectId other, const Fixture &v) {
                assert(other == id || v.piece != Pane + 1 || v.turn != o.turn);
            });
        }
        if (k == Shower)
            assert(room.sink && (o.flags & Solid) && !(o.flags & Opaque));
        if (k == Toilet || k == Couch || k == Couch2 || k == Couch4) {
            if (k == Toilet)
                assert(room.sink);
            float margin = k == Toilet ? .299f : .599f;
            float dx = o.turn & 1 ? -.001f : margin, dz = o.turn & 1 ? margin : -.001f;
            world.visit({b.x - dx, b.z - dz, b.right + dx, b.front + dz}, [&](ObjectId other, const Fixture &v) {
                assert(other == id || !(v.flags & Solid));
            });
        }
        if (k == CounterCorner || k == UpperCorner) {
            // Both runs must meet the filler, even if an appliance starts a run.
            bool alongX = false, alongZ = false;
            world.visit({b.x - .001f, b.z - .001f, b.right + .001f, b.front + .001f}, [&](ObjectId, const Fixture &v) {
                int type = v.piece - 1;
                if (type != Counter && type != UpperCounter && type != Stove && type != Stove6 &&
                    type != Fridge && type != DoubleFridge && type != Dishwasher && type != Sink && type != UpperSink)
                    return;
                alongX |= v.box.z < b.front - .01f && v.box.front > b.z + .01f;
                alongZ |= v.box.x < b.right - .01f && v.box.right > b.x + .01f;
            });
            assert(alongX && alongZ);
        }
        bool kitchen = k == Counter || k == UpperCounter || k == UpperSink || (k == Sink && room.stove);
        if (kitchen || k == Basin || k == DoubleBasin || k == UpperBasin) {
            bool window = false;
            world.visit({b.x - .095f, b.z - .095f, b.right + .095f, b.front + .095f}, [&](ObjectId, const Fixture &v) {
                window |= v.piece == Pane + 1;
            });
            if (k == Counter || k == Sink)
                assert(window);
            else
                assert(!window);
        }
        if (kitchen) {
            // A short void between coplanar worktops is never useful walking space.
            world.visit({b.x - .39f, b.z - .39f, b.right + .39f, b.front + .39f}, [&](ObjectId other, const Fixture &v) {
                int type = v.piece - 1;
                if (other == id || o.turn != v.turn || (type != Counter && type != UpperCounter &&
                    type != Sink && type != UpperSink) || roomOf(v) != roomOf(o))
                    return;
                if (o.turn & 1) {
                    if (fabsf(b.x - v.box.x) < .001f)
                        assert(std::max(b.z - v.box.front, v.box.z - b.front) < .001f);
                } else if (fabsf(b.z - v.box.z) < .001f)
                    assert(std::max(b.x - v.box.right, v.box.x - b.right) < .001f);
            });
            Box front = b;
            switch (o.turn) {
            case 0: front.z = b.front; front.front += .9f; break;
            case 1: front.right = b.x; front.x -= .9f; break;
            case 2: front.front = b.z; front.z -= .9f; break;
            case 3: front.x = b.right; front.right += .9f; break;
            }
            world.visit({front.x + .001f, front.z + .001f, front.right - .001f, front.front - .001f},
                        [](ObjectId, const Fixture &v) { assert(!(v.flags & Solid)); });
        }
    });
}
// Rules of the plans that a player notices: rooms, windows by size, framed openings and halls.
static void checkPlan(const World &loaded, const std::string &text, const HouseInfo &info, const std::string &name) {
    World world = loaded;
    int kitchens = 0, baths = 0, beds = 0;
    for (auto &r : info.rooms) {
        const bool small = r.area < 8;
        kitchens += r.letter == 'K';
        baths += r.letter == 'B' || r.letter == 'Q' || r.letter == 'P';
        beds += r.letter == 'M' || r.letter == 'A' || r.letter == 'C' || r.letter == 'E';
        bool fine = r.passages > 0 && r.windows <= (small ? 1 : r.area < 14 ? 2 : 4);
        if (r.letter == 'S' || r.letter == 'X' || r.storey == Cellar)
            fine = fine && !r.windows;
        if (r.letter == 'M')
            fine = fine && r.windows > 0 && r.area >= 9;
        if ((r.letter == 'B' || r.letter == 'Q') && r.storey != Cellar)
            fine = fine && r.windows > 0; // Full bathrooms, with a tub, always get a window. Powder rooms may not.
        if (!fine)
            fprintf(stderr, "%s: room %c of floor %d, %.1f m2, %d windows, %d passages\n", name.c_str(), r.letter, r.storey,
                    r.area, r.windows, r.passages);
        assert(fine);
    }
    assert(kitchens == 1 && baths > 0 && beds > 0);
    // Three to five doors wide, with the lintel at the height of a door.
    std::istringstream lines(text);
    for (std::string line; std::getline(lines, line);)
        if (line.rfind("doorway ", 0) == 0) {
            int x, z, width;
            assert(sscanf(line.c_str(), "doorway %d %d %d", &x, &z, &width) == 3);
            assert(width >= 300 && width <= 500);
            bool arch = false;
            world.visit({x * .01f, z * .01f, x * .01f, z * .01f}, [&](ObjectId, const Fixture &o) {
                arch |= o.piece == Arch + 1 && !(o.flags & Solid);
            });
            assert(arch);
        }
    // Halls and ways through: from 1.2 m between walls. A hall is never wider than 1.8 m: no square larger than
    // that fits between its walls and stairs, which still lets it turn and meet another one.
    for (auto &w : info.ways) {
        world.selectLevel(w.storey);
        auto reach = [&](float dx, float dz) { // To a wall, and in a hall also to the furniture.
            return world.traceFiltered(w.x, w.z, w.x + dx * 20, w.z + dz * 20, Opaque | Glass | Solid, 0,
                [&](const Fixture &o, float, float) { return w.hall || (o.piece >= Wall + 1 && o.piece <= Pane + 1); }).distance;
        };
        float across = std::min(reach(1, 0) + reach(-1, 0), reach(0, 1) + reach(0, -1));
        if (across < 1.2f)
            fprintf(stderr, "%s: hall of %.2f m at %.2f %.2f\n", name.c_str(), across, w.x, w.z);
        assert(across >= 1.2f);
        for (int k = 0; w.hall && k < 16; ++k) {
            const float x = w.x - .25f - .5f * (k & 3) + .085f, z = w.z - .25f - .5f * (k >> 2) + .085f;
            bool open = true;
            world.visit({x, z, x + 1.83f, z + 1.83f}, [&](ObjectId, const Fixture &o) {
                open = open && !(o.piece >= Wall + 1 && o.piece <= Pane + 1) && !isStairs(o.piece) && o.piece != Rail + 1 && o.piece != Arch + 1;
            });
            if (open)
                fprintf(stderr, "%s: hall wider than 1.8 m at %.2f %.2f\n", name.c_str(), w.x, w.z);
            assert(!open);
        }
    }
}
// Random houses (src/housegen.cpp) load as they are, the same seed gives the same text, and from the start
// every container, every floor and the stairs can be reached.
struct HouseCount {
    bool curtains[5]{}, finishes[5]{}, stones[10]{}, roundBin = false, squareBin = false;
    int carpeted = 0, loadedWashers = 0, mixedWindows = 0, basements = 0, uppers = 0, rooms = 0, arches = 0, houses = 0;
    void add(const HouseCount &o) {
        for (int i = 0; i < 5; ++i)
            curtains[i] |= o.curtains[i], finishes[i] |= o.finishes[i];
        for (int i = 0; i < 10; ++i)
            stones[i] |= o.stones[i];
        roundBin |= o.roundBin, squareBin |= o.squareBin;
        for (auto key : {&HouseCount::carpeted, &HouseCount::loadedWashers, &HouseCount::mixedWindows, &HouseCount::basements,
                         &HouseCount::uppers, &HouseCount::rooms, &HouseCount::arches, &HouseCount::houses})
            this->*key += o.*key;
    }
};
static void randomHouse(unsigned seed, int plan, int basement, HouseCount &all) {
    HouseInfo info;
    std::string text = generateHouse(seed, &info, plan, basement);
    const std::string name = plan < 0 ? "random:" + std::to_string(seed) : info.plan + ":" + std::to_string(seed);
    if (text.empty())
        fprintf(stderr, "no house: plan %d, seed %u\n", plan, seed);
    assert(!text.empty() && text == generateHouse(seed, nullptr, plan, basement));
    Simulation game;
    World &world = game.world;
    Start entry;
    auto error = readScene(text, world, entry, &game.items);
    if (!error.empty())
        fprintf(stderr, "%s: %s\n", name.c_str(), error.c_str());
    assert(error.empty());
    checkPlan(world, text, info, name);
    all.houses++;
    all.rooms += int(info.rooms.size());
    for (int i = 0; i < 5; ++i)
        all.curtains[i] |= curtainColor(world.style) == curtainColors[i];
    for (int i = 0; i < 10; ++i)
        all.stones[i] |= sillStone(world.style) == sillStones[i];
    all.carpeted += text.find(" fitted_carpet\n") != std::string::npos;
    all.mixedWindows += text.find("\nsash ") != std::string::npos && text.find("\nwindow ") != std::string::npos;
    all.arches += text.find("\ndoorway ") != std::string::npos;
    int finish = -1, stoves = 0, fridges = 0, sofas = 0, doubles = 0, loot = 0;
    for (int n = 0; n < world.storeys(); ++n) {
        if (!world.has(n))
            continue;
        world.selectLevel(n);
        world.visit(world.limits, [&](ObjectId id, const Fixture &o) {
            const int k = o.piece - 1;
            stoves += k == Stove || k == Stove6;
            fridges += k == Fridge || k == DoubleFridge;
            sofas += k == Couch || k == Couch2 || k == Couch4;
            doubles += k == Bed;
            loot += catalog[k].litres > 0 && game.items.held(Place::furniture(id)) > 0;
            all.loadedWashers += k == Washer && game.items.held(Place::furniture(id)) > 0;
            all.roundBin |= k == Bin;
            all.squareBin |= k == SquareBin;
            if (!applianceFinish(k))
                return;
            int tone = (o.visual & 255) % 5;
            assert(finish == -1 || finish == tone);
            finish = tone;
            all.finishes[tone] = true;
        });
        checkRugs(world);
        checkFurnishing(world);
    }
    if (stoves != 1 || fridges != 1 || !sofas || !doubles || loot < 3)
        fprintf(stderr, "%s: %d stoves, %d fridges, %d sofas, %d double beds, %d places with items\n", name.c_str(), stoves,
                fridges, sofas, doubles, loot);
    assert(stoves == 1 && fridges == 1 && sofas > 0 && doubles > 0 && loot >= 3);
    world.selectLevel(Street);
    game.start(entry.x, entry.z, entry.aim);
    assert(game.check().empty() && game.items.check().empty());
    checkAccess(game, name, &info);
    for (bool down : {true, false}) {
        if (!(down ? world.down : world.up)[Street])
            continue;
        const int other = down ? int(Cellar) : int(Upstairs);
        takeStairs(game, Street, down);
        checkAccess(game, name, &info);
        takeStairs(game, other, !down);
        (down ? all.basements : all.uppers)++;
    }
}
// Every plan with and without its basement. Each house on whichever core is free.
static void everyPlan() {
    struct One {
        int plan, under;
        unsigned seed;
    };
    std::vector<One> list;
    for (int plan = 0; plan < housePlans(); ++plan)
        for (int under = 0; under <= int(planHasBasement(plan)); ++under)
            for (unsigned seed = 1; seed <= 3; ++seed)
                list.push_back({plan, under, seed});
    Jobs::shared().each(int(list.size()), 1, [&](int i) {
        const auto [plan, under, seed] = list[i];
        HouseCount one;
        randomHouse(seed, plan, under, one);
        assert((one.basements > 0) == bool(under) && (one.uppers > 0) == planHasUpper(plan));
        if (under && planHasUpper(plan)) {
            // With a basement and an upper floor, the basement flight runs under the one going up.
            World world;
            Start start;
            assert(readScene(generateHouse(seed, nullptr, plan, under), world, start).empty());
            world.selectLevel(Street);
            assert(stacked(world.get(world.up[Street])) && stacked(world.get(world.down[Street])));
        }
    });
}
// The houses the game itself would make.
static void randomHouses() {
    std::vector<HouseCount> each(80);
    Jobs::shared().each(80, 1, [&](int i) { randomHouse(unsigned(i) + 1, -1, -1, each[i]); });
    HouseCount all;
    for (const HouseCount &one : each)
        all.add(one);
    assert(all.carpeted > 20 && all.loadedWashers > 0 && all.mixedWindows > 0 && all.arches > 60);
    for (bool seen : all.stones)
        assert(seen);
    for (bool seen : all.finishes)
        assert(seen);
    for (bool seen : all.curtains)
        assert(seen);
    assert(all.roundBin && all.squareBin && all.rooms > 80 * 6);
    assert(all.basements > 12 && all.basements < 50 && all.uppers > 25 && all.uppers < 55);
    unsigned seed = 0;
    assert(!randomScene("random:12x", seed) && !randomScene("random:-1", seed));
    assert(!randomScene("random:4294967296", seed) && randomScene("random:0", seed) && seed == 0);
    assert(randomScene("random:42", seed) && seed == 42 && randomScene("random", seed) && !randomScene("house", seed));
}
// Between the two, every piece, floor and wood finish is on show.
static void showrooms() {
    bool pieces[KindCount]{}, floors[SurfaceEnd]{}, wood[timberCount]{};
    for (const char *name : {"showroom", "showroom_buildings"}) {
        Simulation game;
        World &w = game.world;
        Start start;
        std::string error = readScene(file(std::string("assets/") + name + ".txt"), w, start, &game.items);
        if (!error.empty())
            fprintf(stderr, "%s: %s\n", name, error.c_str());
        assert(error.empty() && w.showroom);
        for (auto bounds : w.levels)
            w.visit(bounds, [&](ObjectId id, const Fixture &o) {
                if (o.piece == Bin + 1 || o.piece == SquareBin + 1 || o.piece == Washer + 1 ||
                    o.piece == Stove + 1 || o.piece == Stove6 + 1) {
                    auto place = Place::furniture(id);
                    assert(Carrier::storage(w, place).litres > 0 && game.items.held(place) > 0);
                }
                if (o.piece)
                    pieces[o.piece - 1] = true;
                if (o.piece == Dresser + 1) {
                    int sample = o.visual >> 8;
                    assert(sample > 0 && sample <= timberCount && !wood[sample - 1]);
                    wood[sample - 1] = true;
                }
            });
        for (int x = lroundf(w.limits.x * 2); x < w.limits.right * 2; ++x)
            for (int z = lroundf(w.limits.z * 2); z < w.limits.front * 2; ++z)
                floors[w.tileAt(x, z)] = true;
        game.start(start.x, start.z, start.aim);
        checkAccess(game, name);
        if (w.has(Cellar)) {
            takeStairs(game, Street, true);
            takeStairs(game, Cellar, false);
        }
    }
    for (int k = 0; k < KindCount; ++k)
        if (!pieces[k])
            fprintf(stderr, "not in a showroom: %s\n", catalog[k].name);
    for (int k = Lawn; k < SurfaceEnd; ++k)
        if (!floors[k])
            fprintf(stderr, "floor not in a showroom: %s\n", surfaceNames[k - Lawn]);
    for (bool present : pieces)
        assert(present);
    for (bool present : floors)
        assert(present);
    for (bool present : wood)
        assert(present);
}
// What the hands hold comes from the inventory. A blow only starts in the stance, and what needs two hands gives none
// with one.
static void weapons() {
    std::string shown = file("assets/showroom.txt");
    for (int i = 0; i < itemTypeCount; i++) {
        assert(shown.find(std::string("item ") + itemTypes[i].id + " ") != std::string::npos);
        if (!itemTypes[i].force) // The shotgun has only its pose.
            continue;
        Simulation game;
        game.world.limits = {-10, -8, 10, 8};
        game.start(0, 0, 0);
        const ItemId item = game.items.add(i, 1, Place::worn(MainHand));
        const Player &p = game.player;
        Command c;
        auto run = [&](int steps) {
            int blows = 0;
            for (int k = 0; k < steps; k++) {
                const float before = p.action == Swinging ? p.actionTime : 1;
                game.step(c);
                blows += p.action == Swinging && p.actionTime < before;
            }
            return blows;
        };
        run(60);
        const int hold = itemTypes[i].hold;
        const bool heavy = itemTypes[i].twoHanded;
        assert((hold == BothHands) == heavy && p.hold == hold && p.held == i + 1 && !p.other && p.grip == 1);
        c.action = Swinging;
        assert(run(120) == 0); // Not in the stance.
        c.ready = true;
        assert(run(480) >= 2); // Held down, one after the other.
        // Shift: runs with the weapon raised and hits without slowing down. The left Alt still falls into the stance.
        for (int pace : {Running, Sprinting}) {
            game.start(-9, 0, 90);
            c = {};
            c.x = 1, c.pace = pace, c.aim = 90;
            run(110);
            c.ready = true;
            run(40);
            const bool runs = pace == Running;
            assert((p.speed > 4.4f) == runs && p.ready > .8f);
            c.action = Swinging;
            float slowest = 9;
            for (int k = 0; k < 120; k++) {
                assert(run(1) == 0 || p.action == Swinging);
                slowest = std::min(slowest, p.speed);
            }
            assert(p.action == Swinging && (runs ? slowest > 4.4f : p.speed < 1.5f));
        }
        c.x = 0;
        c.ready = false, c.action = 0;
        run(30);
        c = {};
        run(240);
        assert(!p.action && p.ready < .01f);
        const ItemId torch = game.items.add(findItemType("flashlight"), 1, Place::worn(OffHand));
        run(120);
        assert(p.hold == OneHand && p.held == i + 1 && p.armed() != heavy);
        c.ready = true, c.action = Swinging;
        assert((run(240) == 0) == heavy); // The other hand is busy.
        c = {};
        game.items.put(torch, 0, Place::floor(5, 5));
        run(120);
        assert(p.hold == hold);
        // Alone in the other hand, then one in each.
        c.ready = true, c.action = Swinging;
        game.items.put(item, 0, Place::worn(OffHand));
        run(120);
        assert(p.hold == OtherHand && !p.held && p.other == i + 1 && (run(240) == 0) == heavy);
        const ItemId blade = game.items.add(findItemType("machete"), 1, Place::worn(MainHand));
        run(120);
        assert(p.hold == TwoWeapons && p.held == findItemType("machete") + 1 && p.other == i + 1);
        int hands[2] = {}, last = -1;
        for (int k = 0; k < 1200; k++)
            if (run(1)) {
                assert(heavy ? p.arm == 0 : p.arm != last); // By turns.
                hands[last = p.arm]++;
            }
        assert(heavy ? hands[0] >= 10 && !hands[1] : hands[0] + hands[1] >= 16);
        c = {};
        run(240);
        game.items.put(blade, 0, Place::floor(5, 5));
        run(1);
        assert(!p.held);
        run(120);
        assert(p.hold == OtherHand && p.other == i + 1);
        game.items.put(item, 0, Place::floor(5, 5));
        run(1);
        assert(!p.held && !p.other);
        run(60);
        assert(p.grip == 0 && p.hold == FreeHands);
    }
}
// Punches and kicks, and the zombie of the menu: it comes, stops at arm's length, is stunned, dies and is followed.
static void bareHands() {
    Simulation game;
    Start start;
    assert(readScene("room -800 -800 800 800\nstart 0 0 0\ndummy 0 100 180\n", game.world, start, &game.items).empty());
    auto fresh = [&] {
        game.raiseDummies();
        game.start(0, 0, 0);
    };
    Command c;
    auto run = [&](int steps) {
        for (int k = 0; k < steps; k++)
            game.step(c);
    };
    for (int blow = Jab; blow <= LowKick; blow++) {
        fresh();
        c = {};
        c.ready = true;
        run(120);
        assert(game.dummies[0].health.life == 100);
        c.action = blow;
        run(120);
        assert(game.player.action != blow || blow <= Hook);
        assert(game.dummies[0].health.life < 100 && game.health.life == 100);
        for (const Wound &w : game.dummies[0].health.wounds)
            assert((partOf(w.layer, w.place) >= part::Thigh || partOf(w.layer, w.place) == part::Belly) == (blow >= FrontKick) ||
                   partOf(w.layer, w.place) == part::Chest);
        fresh(); // Out of reach, or behind.
        c = {};
        c.aim = 180, c.ready = true;
        run(160);
        c.action = blow;
        run(120);
        assert(game.dummies[0].health.life == 100);
    }
    // The left button: jab, cross and hook in turn. Not outside the stance.
    fresh();
    c = {};
    c.action = Swinging;
    run(120);
    assert(!game.player.action);
    c.ready = true;
    std::vector<int> made;
    for (int k = 0; k < 480; k++) {
        const int was = game.player.action;
        const float at = game.player.actionTime;
        game.step(c);
        if (game.player.action && (game.player.action != was || game.player.actionTime < at))
            made.push_back(game.player.action);
    }
    assert(made.size() >= 6);
    for (size_t i = 0; i < made.size(); i++)
        assert(made[i] == int(Jab + i % 3));
    Simulation room;
    room.tame = true;
    assert(readScene(file("assets/zombie.txt"), room.world, start, &room.items).empty());
    room.raiseDummies();
    room.start(start.x, start.z, start.aim);
    assert(room.dummies.size() == 1 && room.dummies[0].undead);
    for (int k = 0; k < 120 * 240; k++) {
        const Dummy *alive = nullptr;
        for (const Dummy &d : room.dummies)
            if (d.health.life > 0)
                assert(!alive), alive = &d;
        c = {};
        if (alive) {
            const float dx = alive->player.x - room.player.x, dz = alive->player.z - room.player.z, away = hypotf(dx, dz);
            assert(away > .45f && room.world.fits(alive->player.x, alive->player.z, .2f, room.world.limits));
            c.aim = atan2f(dx, dz) * 180 / pi, c.reach = away, c.ready = true;
            // The first one is only waited for.
            if (k == 120 * 14)
                assert(away < 1.1f && alive->player.speed < .1f && alive->player.daze.reach > .9f);
            if (k > 120 * 14 && away > 1 && !room.player.action) // Follows it, as a player would.
                c.x = dx / away, c.z = dz / away;
            if (k > 120 * 14 && away < 1.05f)
                c.action = k % 1200 < 900 ? Swinging : k % 1200 < 1050 ? FrontKick : LowKick;
        }
        else // Back to the middle: nobody comes out right on top of the player.
            c.x = room.player.x > start.x, c.x = -c.x, c.z = 0;
        room.step(c);
        assert(room.dummies.size() <= 5 && room.health.life == 100);
    }
    if (room.risen < 7)
        fprintf(stderr, "only %u zombies in four minutes\n", room.risen);
    assert(room.risen >= 7);
}
// They come only when called, up to four standing, and the bodies do not pile up for ever.
static void calledZombies() {
    Simulation game;
    Start start;
    assert(readScene(file("assets/zombie_call.txt"), game.world, start, &game.items).empty());
    game.raiseDummies();
    game.tame = true;
    game.start(start.x, start.z, start.aim);
    Command c, call;
    call.call = true;
    for (int k = 0; k < 1200; k++)
        game.step(c);
    assert(game.dummies.empty() && game.caller() == 0);
    for (unsigned n = 1; n <= 8; n++) {
        for (int k = 0; k < 40; k++) // Held: still one, because the place is not free yet.
            game.step(call);
        assert(game.risen == n && game.caller() < 0);
        for (Dummy &d : game.dummies)
            if (d.player.daze.dead < 0)
                d.zombie.hit(d.player, 1, 0, .5f, .3f, Zombie::HighBlow, true);
        for (int k = 0; k < 120 * 7; k++)
            game.step(c);
        assert(game.risen == n && game.dummies.size() == std::min(n, 5u) && game.caller() == 0);
    }
    game.risen = 0;
    game.raiseDummies();
    for (int k = 0; k < 120 * 12; k++) {
        game.step(k % 60 < 30 ? call : c);
        for (const Dummy &a : game.dummies)
            for (const Dummy &b : game.dummies)
                assert(&a >= &b || hypotf(a.player.x - b.player.x, a.player.z - b.player.z) > .35f);
    }
    assert(game.risen == 4 && game.dummies.size() == 4 && game.caller() < 0);
    for (Dummy &d : game.dummies) // Bodies make room for others, and those who stand stay.
        if (d.look != 1)
            d.zombie.hit(d.player, 1, 0, .5f, .3f, Zombie::HighBlow, true);
    for (int k = 0; k < 120 * 20; k++)
        game.step(k % 60 < 30 ? call : c);
    assert(game.risen == 7 && game.dummies.size() >= 5);
    int first = 0, standing = 0;
    for (const Dummy &d : game.dummies)
        first += d.look == 1, standing += d.solid() && d.player.daze.dead < 0;
    assert(first == 1 && standing == 4);
    game.raiseDummies();
    game.start(4.8f, 0, 0); // On top of the place it comes from.
    assert(game.caller() < 0);
}
// The five finishing moves: only on a zombie that is stunned and nearly dead, one at a time, and they always kill.
static void finishers() {
    const std::string room = "room -800 -800 800 800\nstart 0 0 0\n";
    Simulation game;
    Start start;
    Command c;
    auto open = [&](const std::string &things) {
        game = Simulation();
        game.tame = true;
        assert(readScene(room + things, game.world, start, &game.items).empty());
        game.raiseDummies();
        game.start(0, 0, 0);
        c = {};
    };
    auto run = [&](int steps) {
        for (int k = 0; k < steps; k++) {
            game.step(c);
            const std::string wrong = game.check();
            if (!wrong.empty())
                fprintf(stderr, "finishing: %s\n", wrong.c_str()), assert(false);
        }
    };
    auto weaken = [&](Dummy &d, float life) {
        for (int k = 0; d.health.life > life && k < 60; k++)
            d.health.hurt(BoneLayer, bone::Rib + k % 24, .1f);
        d.zombie.stun = 3;
    };
    for (int move = BodySlam; move < Actions; move++) {
        open("zombie 0 100 180\n");
        Dummy *d = &game.dummies[0];
        c.action = move; // Whole, or not stunned: nothing happens.
        run(70);
        assert(game.victim < 0 && !game.player.action);
        d->zombie.stun = 3;
        run(70);
        assert(game.victim < 0 && d->health.life == 100);
        weaken(*d, finishLife), d->zombie.stun = 0;
        run(70);
        assert(game.victim < 0);
        c = {};
        run(70);
        d->zombie.stun = 3, c.action = move;
        const float x = game.player.x, z = game.player.z;
        run(1);
        assert(game.victim == 0 && game.player.action == move && game.broken() < 0 && !d->solid());
        c = {}, c.x = 1, c.aim = 90; // Nothing takes the player out of it.
        const Finisher &f = finishOf(move);
        run(int(f.kill * 120) - 3);
        assert(d->player.daze.dead < 0 && d->health.life > 0 && hypotf(game.player.x - x, game.player.z - z) < .01f);
        run(6);
        assert(d->player.daze.dead >= 0 && d->health.life == 0 && game.health.life == 100);
        for (const Finisher::Cue &cue : f.cues)
            assert(cue.at < actionTable[move].seconds && cue.sound < sound::Count);
        assert(f.grab < f.kill && f.kill <= f.loose && f.loose < actionTable[move].seconds);
        c = {};
        run(int((actionTable[move].seconds - f.kill) * 120) + 10);
        assert(game.victim < 0 && !game.player.action);
        const unsigned risen = game.risen; // And another one comes, when the player leaves its place.
        run(120 * 6);
        assert(game.risen == risen);
        game.start(0, -4, 0);
        run(10);
        assert(game.risen == risen + 1);
    }
    // Far, behind, or on the other side of a wall.
    for (const char *things : {"zombie 0 200 180\n", "zombie 0 -100 0\n", "wall -300 50 300 50\nzombie 0 110 180\n"}) {
        open(things);
        weaken(game.dummies[0], 30);
        assert(game.broken() < 0);
        c.action = BodySlam;
        game.step(c);
        assert(game.victim < 0);
    }
    // The spin takes with it who is around, and needs the floor to do it.
    open("zombie 0 100 180\nzombie 150 0 270\nzombie -120 60 90\n");
    weaken(game.dummies[0], 30);
    c.action = HammerSpin;
    run(1);
    c = {};
    run(330);
    for (const Dummy &d : game.dummies)
        assert(d.health.life == 0 && d.player.daze.dead >= 0);
    assert(!game.spills.empty() && game.spills.size() <= 64);
    open("zombie 0 100 180\nwall -100 -300 -100 300\n");
    weaken(game.dummies[0], 30);
    assert(!game.roomFor(HammerSpin) && !game.roomFor(Suplex) && game.roomFor(HeadJob));
    c.action = HammerSpin;
    run(1);
    assert(game.player.action == BodySlam);
    // With a weapon in the hands it goes away for the move and comes back. Asked in the middle of a punch, it waits for its end.
    open("zombie 0 100 180\n");
    game.items.add(findItemType("bat"), 1, Place::worn(MainHand));
    run(60);
    assert(game.player.grip == 1);
    weaken(game.dummies[0], 30);
    c.action = Disembowel;
    run(1);
    c = {};
    run(60);
    assert(game.player.action == Disembowel && game.player.grip == 0);
    run(120 * 4);
    assert(!game.player.action && game.player.grip == 1);
    open("zombie 0 100 180\n");
    c.ready = true;
    run(80);
    weaken(game.dummies[0], 60);
    c.action = Cross;
    run(20);
    assert(game.player.action == Cross);
    weaken(game.dummies[0], 30);
    c.action = HeadJob;
    run(1);
    c.action = NoAction;
    assert(game.player.action == Cross);
    run(60);
    assert(game.player.action == HeadJob && game.victim == 0);
}
// A blow hurts what is ahead, within the reach of the weapon and with nothing in between.
static void blows() {
    const std::string room = "room -1000 -800 1000 800\nstart 0 0 0\nwall 300 -800 300 800\n";
    // Blows until the dummy falls, or -1 after a minute.
    auto fight = [&](const char *weapon, float ahead, float aim, const char *second = nullptr, bool low = false, float x = 0) {
        Simulation game;
        Start start;
        const std::string post = "dummy " + std::to_string(int(x * 100)) + " " + std::to_string(int(ahead * 100)) + " 180\n";
        assert(readScene(room + post, game.world, start, &game.items).empty());
        game.raiseDummies();
        game.start(x < 0 || x > 0 ? 2.6f : 0, 0, aim);
        game.items.add(findItemType(weapon), 1, Place::worn(MainHand));
        if (second)
            game.items.add(findItemType(second), 1, Place::worn(OffHand));
        Command c;
        c.aim = aim, c.ready = true, c.stance = low ? Crouching : Standing;
        for (int k = 0; k < 120; k++)
            game.step(c);
        assert(game.dummies[0].health.life == 100); // The stance alone hurts nobody.
        c.action = Swinging;
        int count = 0;
        size_t wounds = 0;
        for (int k = 0; k < 7200; k++) {
            game.step(c);
            const Health &h = game.dummies[0].health;
            count += h.wounds.size() > wounds || (h.wounds.size() == wounds && game.dummies[0].since == dt);
            wounds = h.wounds.size();
            assert(game.health.life == 100); // Never the one who hits.
            if (low)
                for (const Wound &w : h.wounds)
                    assert(partOf(w.layer, w.place) == part::Belly || partOf(w.layer, w.place) >= part::Thigh);
            if (h.life <= 0)
                return count;
        }
        return -1;
    };
    for (int i = 0; i < itemTypeCount; i++) {
        const ItemType &t = itemTypes[i];
        assert((t.force > 0) == (t.hold == OneHand || t.hold == BothHands) && t.force < 1);
        if (!t.force)
            continue;
        const float reach = blowReach(t, bodyScale);
        const int count = fight(t.id, 1, 0);
        if (getenv("BLOWS"))
            printf("%-16s %2d\n", t.id, count);
        assert(count >= 2 && count <= 60);
        assert(fight(t.id, reach - .03f, 0) > 0);
        assert(fight(t.id, reach + .05f, 0) < 0); // Too far.
        assert(fight(t.id, 1, 180) < 0);          // Behind.
    }
    const int sledge = fight("sledgehammer", 1, 0), bat = fight("bat", 1, 0), broom = fight("broom", 1, 0);
    assert(sledge < bat && bat < broom);
    assert(fight("machete", 1, 0, nullptr, true) > 0 && fight("machete", 1, 0, "machete") > 0);
    assert(fight("bat", 0, 90, nullptr, false, 3.5f) < 0); // The wall is in between.

    // Nobody walks through it, it falls out of the way and gets up whole.
    Simulation game;
    Start start;
    assert(readScene(room + "dummy 0 200 180\n", game.world, start, &game.items).empty());
    game.raiseDummies();
    game.start(.05f, 0, 0);
    Dummy &d = game.dummies[0];
    Command c;
    c.z = 1, c.pace = Running;
    for (int k = 0; k < 40; k++) {
        game.step(c);
        assert(game.check().empty() && hypotf(game.player.x - d.player.x, game.player.z - d.player.z) > .49f);
    }
    game.start(0, 0, 0);
    d.health.hurt(OrganLayer, organ::Brain, 1), d.health.hurt(BoneLayer, bone::Skull, 1);
    assert(d.health.life <= 0 && !d.solid());
    float most = 0;
    c = {};
    for (int k = 0; k < 1200; k++) {
        game.step(c);
        most = std::max(most, d.fallen);
    }
    assert(most == 1 && d.fallen == 0 && d.solid() && d.health.life == 100);
}
// The attack of the zombies: they grab and bite, the player breaks free by pressing many times, a bite infects and the infection kills.
static void clinches() {
    const std::string room = "room -800 -800 800 800\nstart 0 0 0\n";
    Simulation game;
    Start start;
    Command c;
    auto open = [&](const std::string &things) {
        game = Simulation();
        assert(readScene(room + things, game.world, start, &game.items).empty());
        game.raiseDummies();
        game.start(0, 0, 0);
        c = {};
    };
    // Steps until something happens, or -1. Presses per second of the kick key, if any.
    auto until = [&](auto done, float seconds, float presses = 0) {
        for (int k = 0; k < int(seconds * 120); k++) {
            if (done())
                return k;
            c.action = presses > 0 && fmodf(k * dt * presses, 1) < .5f ? int(FrontKick) : int(NoAction);
            game.step(c);
            const std::string wrong = game.check();
            if (!wrong.empty())
                fprintf(stderr, "clinch: %s\n", wrong.c_str()), assert(false);
        }
        return -1;
    };
    auto held = [&] { return game.held() > 0; };
    auto loose = [&] { return game.held() == 0; };
    auto bitten = [&] { return game.infection.caught; };
    auto dead = [&] { return game.dead(); };
    const std::string one = "zombie 0 110 180\n";
    // It warns for a while, holds and, with nobody fighting it, bites after some three seconds.
    open(one);
    int wait = until(held, 5);
    assert(wait > int(clinch::windup * 120) && wait < 120 * 3 && game.health.life == 100);
    const float x = game.player.x, z = game.player.z;
    c.x = 1; // Walking does not take the player out of it.
    wait = until(bitten, 6);
    assert(wait > 120 * 2 && wait < 120 * 5 && hypotf(game.player.x - x, game.player.z - z) < .05f);
    assert(game.health.wounds.size() == 1);
    const Wound first = game.health.wounds.front();
    assert(first.layer == SkinLayer && (first.place == part::Neck || (first.place >= part::UpperArm && first.place < part::Thigh)));
    assert(first.severity >= .28f && first.severity <= .50f);
    const float loss = first.severity * (first.place == part::Neck ? 40 : 20);
    assert(fabsf(game.health.life + game.health.sickness + loss - 100) < .001f);
    printf("first bite: %s, %.1f life lost\n", placeName(first.layer, first.place), loss);
    // Escape after a real bite. It leaves a wound and a fatal infection even if the zombie never returns.
    c = {};
    assert(until(loose, 4, 7) > 0);
    game.tame = true;
    assert(game.health.wounds.size() == 1 && bitten());
    wait = until(dead, Infection::course);
    assert(wait > 120 * 190 && game.cause == Simulation::Infected && game.health.life == 0);
    assert(game.health.wounds.size() == 1 && game.condition.level[need::Feverless] < 20);
    printf("death after a single bite: %.1f s after escape\n", wait * dt);
    // Five presses a second let go before the first bite. Holding the key is worth one press only.
    for (float presses : {5.f, 7.f}) {
        open(one);
        assert(until(held, 5) > 0);
        wait = until(loose, 5, presses);
        printf("%.0f presses a second: free in %.1f s\n", presses, wait * dt);
        assert(wait > 60 && !game.infection.caught && game.health.life == 100);
        assert(game.dummies[0].zombie.stun > 0 && hypotf(game.dummies[0].player.x - game.player.x, game.dummies[0].player.z - game.player.z) < 1.2f);
        assert(until(held, clinch::grace) < 0);
    }
    open(one);
    assert(until(held, 5) > 0);
    for (int k = 0; k < 120 * 6 && !bitten(); k++)
        c.action = FrontKick, game.step(c);
    assert(bitten());
    // A blow while it gets ready, or two steps back, spoils it.
    open(one);
    c.ready = true;
    assert(until([&] { return game.dummies[0].zombie.ready > .3f; }, 5) >= 0);
    c.action = Cross;
    for (int k = 0; k < 60; k++)
        game.step(c);
    assert(!game.held() && game.dummies[0].zombie.stun > 0);
    open(one);
    assert(until([&] { return game.dummies[0].zombie.ready > .3f; }, 5) >= 0);
    c.z = -1, c.pace = Running;
    assert(until(held, 1.5f) < 0);
    // From behind the teeth arrive sooner.
    open("zombie 0 -110 0\n");
    assert(until(held, 5) > 0 && game.teeth >= clinch::surprise);
    wait = until(bitten, 6);
    assert(wait > 60 && wait < 120 * 3);
    // Not through a wall, and never by one that is tame.
    open("wall -300 50 300 50\nzombie 0 110 180\n");
    assert(until(held, 6) < 0);
    open(one);
    game.tame = true;
    assert(until(held, 6) < 0);
    // A crowd: three at most, on different sides, and nobody inside anybody. Then it eats the player, who stays there.
    std::string crowd;
    for (int k = 0; k < 8; k++)
        crowd += "zombie " + std::to_string(-140 + 40 * k) + " " + std::to_string(300 + 60 * (k % 2)) + " 180\n";
    open(crowd);
    assert(until([&] { return game.held() == clinch::most; }, 20) > 0);
    float nearest = 9;
    for (int k = 0; k < 60; k++) {
        game.step(c);
        for (const Dummy &a : game.dummies)
            for (const Dummy &b : game.dummies)
                if (&a < &b)
                    nearest = std::min(nearest, hypotf(a.player.x - b.player.x, a.player.z - b.player.z));
    }
    printf("eight zombies, three holding: the two nearest are %.2f m apart\n", nearest);
    assert(nearest > .30f && game.held() == clinch::most);
    wait = until(dead, 60);
    printf("eaten in %.0f s, %d wounds\n", wait * dt, int(game.health.wounds.size()));
    assert(wait > 120 * 4 && game.cause == Simulation::Eaten && !game.held() && game.health.life == 0);
    const float gone = game.player.daze.dead, lieX = game.player.x, lieZ = game.player.z;
    const size_t wounds = game.health.wounds.size();
    c.x = 1, c.ready = true, c.use = true;
    until([] { return false; }, 5, 5);
    assert(game.player.daze.dead > gone + 4 && !game.held() && game.health.wounds.size() == wounds);
    assert(hypotf(game.player.x - lieX, game.player.z - lieZ) < .3f);
    int eating = 0; // Six kneel around the body, and the others stay near.
    for (const Dummy &d : game.dummies)
        eating += d.player.daze.feed > .9f;
    until([] { return false; }, 6);
    int after = 0;
    for (const Dummy &d : game.dummies)
        after += d.player.daze.feed > .9f;
    printf("%d eating five seconds later, %d after eleven\n", eating, after);
    assert(after == 6);
    game.raiseDummies(); // And a new start forgets it.
    assert(!game.held() && game.dummies[0].player.daze.feed == 0 && game.noises.empty() && game.chew == 0);
    // The infection alone takes some four minutes, slowly at first, and only then kills.
    open("");
    game.infection.bitten();
    float last = 100;
    for (int k = 0; k < 120 * int(Infection::course) + 240 && !dead(); k++) {
        game.step(c);
        assert(game.health.life <= last + .001f);
        last = game.health.life;
        if (k == 120 * 60)
            assert(last > 80);
    }
    assert(dead() && game.cause == Simulation::Infected && game.infection.progress > .99f);
    // Every other bite brings it closer.
    Infection worse;
    worse.bitten(), worse.bitten(), worse.bitten();
    assert(fabsf(worse.progress - 2 * Infection::again) < .001f);
}
// Two or more at once: what the others do while the player is busy with one.
static void packs() {
    Simulation game;
    Start start;
    Command c;
    auto open = [&](const std::string &things) {
        game = Simulation();
        assert(readScene("room -800 -800 800 800\nstart 0 0 0\n" + things, game.world, start, &game.items).empty());
        game.raiseDummies();
        game.start(0, 0, 0);
        c = {};
    };
    auto step = [&] {
        game.step(c);
        const std::string wrong = game.check();
        if (!wrong.empty())
            fprintf(stderr, "pack: %s\n", wrong.c_str()), assert(false);
    };
    // One has the player: the other one comes straight in, without the warning, and walks there. It does not jump nor slide.
    open("zombie 0 110 180\nzombie 40 260 180\n");
    int first = -1, second = -1;
    float fastest = 0;
    for (int k = 0; k < 120 * 6 && second < 0; k++) {
        const Player was = game.dummies[1].player;
        step();
        first = first < 0 && game.held() == 1 ? k : first, second = game.held() == 2 ? k : second;
        if (first >= 0)
            fastest = std::max(fastest, hypotf(game.dummies[1].player.x - was.x, game.dummies[1].player.z - was.z) / dt),
            assert(game.dummies[1].zombie.lunging <= 0);
    }
    printf("the second one joins %.1f s after the first, at most at %.1f m/s\n", (second - first) * dt, fastest);
    assert(first > 0 && second > first && second - first < 120 * 3);
    for (int k = 0; k < 40; k++) {
        const Player was = game.dummies[1].player;
        step();
        fastest = std::max(fastest, hypotf(game.dummies[1].player.x - was.x, game.dummies[1].player.z - was.z) / dt);
    }
    assert(fastest < 3 && hypotf(game.dummies[0].player.x - game.dummies[1].player.x, game.dummies[0].player.z - game.dummies[1].player.z) > .4f);
    // Together they are worse than one alone, and still somebody quick gets out before the teeth.
    game.teeth = game.freedom = 0; // Until here nobody pressed anything.
    for (int k = 0; k < 120 * 6 && game.held(); k++)
        c.action = fmodf(k * dt * 9, 1) < .5f ? int(FrontKick) : int(NoAction), step();
    assert(!game.held() && !game.infection.caught);
    for (const Dummy &d : game.dummies)
        assert(d.zombie.stun > 0);
    // Coming from the same place, they do not stand in a line: each one looks for its own side.
    open("zombie 0 300 180\nzombie 10 380 180\n");
    game.tame = true;
    for (int k = 0; k < 120 * 12; k++)
        step();
    const Player &a = game.dummies[0].player, &b = game.dummies[1].player;
    const float gap = fabsf(wrap(atan2f(a.x, a.z) - atan2f(b.x, b.z)));
    printf("two from the same place end %.0f degrees apart, %.1f and %.1f m away\n", gap * 180 / pi, hypotf(a.x, a.z), hypotf(b.x, b.z));
    assert(gap > .9f && hypotf(a.x, a.z) < 1.4f && hypotf(b.x, b.z) < 1.4f);
    // They never begin to attack at the same moment, so each one can be answered.
    int attacks = 0;
    for (int seed = 0; seed < 12; seed++) {
        open("zombie 0 150 180\nzombie 150 " + std::to_string(-60 + 10 * seed) + " 270\nzombie -150 -20 90\n");
        int last = -999;
        std::vector<float> was(3);
        for (int k = 0; k < 120 * 4 && !game.held(); k++) {
            step();
            for (int i = 0; i < 3; i++) {
                const float ready = game.dummies[i].zombie.ready;
                if (ready > 0 && was[i] == 0)
                    assert(k - last >= int(clinch::apart * 120) - 2 || k - last > 900), last = k, ++attacks;
                was[i] = ready;
            }
        }
    }
    printf("%d attacks, never two at the same moment\n", attacks);
    assert(attacks > 20);
    // A kick throws one against the one behind it, and both lose their balance.
    open("zombie 0 100 180\nzombie 0 165 180\n");
    game.tame = true;
    c.ready = true, c.reach = 1;
    bool bumped = false;
    for (int k = 0; k < 120 * 2; k++) {
        c.action = k == 20 ? int(FrontKick) : int(NoAction);
        step();
        bumped = bumped || (game.dummies[0].zombie.stun > 0 && game.dummies[1].zombie.stun > 0);
    }
    assert(bumped && game.dummies[1].health.life == 100);
}
// What the zombies know: they see, hear, lose the player, search, give up, walk around things and break doors.
static void minds() {
    Simulation game;
    Start start;
    Command c;
    auto open = [&](const std::string &things) {
        game = Simulation();
        const std::string error = readScene("room -800 -800 800 800\nstart 0 0 0\n" + things, game.world, start, &game.items);
        if (!error.empty())
            fprintf(stderr, "minds: %s\n", error.c_str()), assert(false);
        game.raiseDummies();
        game.start(0, 0, 0);
        game.tame = true;
        c = {};
    };
    auto until = [&](auto done, float seconds) {
        for (int k = 0; k < int(seconds * 120); k++) {
            if (done())
                return k * dt;
            game.step(c);
            for (const Dummy &d : game.dummies)
                if (d.solid())
                    assert(game.world.fits(d.player.x, d.player.z, bodyRadius - .03f - .03f * bool(d.flight), game.world.levels[d.storey]));
        }
        return -1.f;
    };
    auto mind = [&](int i = 0) -> Mind & { return game.dummies[i].mind; };
    auto far = [&](int i = 0) { return hypotf(game.dummies[i].player.x - game.player.x, game.dummies[i].player.z - game.player.z); };
    auto hunts = [&] { return mind().hunts(); };
    // Sight: ahead of it, sooner when near, and not behind its back. Standing still makes no noise.
    open("zombie 0 250 180\n");
    const float near = until(hunts, 5);
    open("zombie 0 750 180\n");
    const float away = until(hunts, 5);
    printf("seen from 2.5 m in %.2f s, from 7.5 m in %.2f s\n", near, away);
    assert(near >= 0 && near < .6f && away > near + .2f);
    open("zombie 0 400 0\n");
    assert(until(hunts, 1) < 0); // Later it may turn around by itself.
    open("wall -300 200 300 200\nzombie 0 400 180\n");
    assert(until(hunts, 3) < 0);
    // Crouched: from half as far, and not at all behind furniture.
    open("zombie 0 770 180\n");
    c.stance = Crouching;
    until([] { return false; }, .5f);
    assert(until(hunts, 2) < 0);
    const std::string counter = "furniture counter -150 100 0\nfurniture counter -50 100 0\nfurniture counter 50 100 0\nzombie 0 420 180\n";
    open(counter);
    assert(until(hunts, 2) >= 0);
    open(counter);
    c.stance = Crouching;
    assert(until(hunts, 1.2f) < 0);
    // Ears: running behind its back is heard, crouching is not.
    for (int how : {0, 1}) {
        open("wall -800 200 800 200\nzombie 0 350 0\n");
        c.x = 1, c.pace = how ? Walking : Running, c.stance = how ? Crouching : Standing;
        const float heard = until([&] { return mind().state == Mind::Curious; }, 2.5f);
        printf(how ? "crouching: %s\n" : "running: %s\n", heard >= 0 ? "heard" : "not heard");
        assert((heard >= 0) == !how);
    }
    // Around a wall: no straight way, and it arrives.
    open("wall -300 200 300 200\nwall -300 200 -300 500\nwall 300 200 300 500\nzombie 0 350 180\n");
    mind().find(game.quarry(game.dummies[0]));
    auto keep = [&] { mind().lost = 0, mind().last = {game.player.x, game.player.z}; }; // As if it always knew.
    const float around = until([&] { return keep(), far() < 1.2f; }, 30);
    printf("around a wall in %.1f s\n", around);
    assert(around > 6);
    // Furniture too, and it does not attack over a table.
    open("furniture dining_table -90 100 0\nzombie 0 300 180\n");
    game.tame = false;
    assert(until([&] { return game.held() > 0; }, 15) > 0);
    // Out of sight: it goes to where it was last, looks around for a while and gives up.
    open("wall -100 -100 -100 800\nwall -800 100 -100 100\nzombie 100 300 200\n");
    assert(until(hunts, 3) >= 0);
    game.player.shift(-2, 0); // Around the corner, and then gone, silent.
    until([] { return false; }, 1.2f);
    assert(mind().last.x < -1.5f); // It saw which way.
    game.player.shift(-4, 6);
    const float search = until([&] { return mind().state == Mind::Searching; }, 20);
    const float quits = until([&] { return mind().state == Mind::Idle || hunts(); }, 40);
    printf("searches after %.1f s, gives up after %.1f more\n", search, quits);
    assert(search > .8f && quits > 6 && !hunts());
    const Ground there{game.dummies[0].player.x, game.dummies[0].player.z}; // And it wanders.
    float moved = 0;
    until([&] { return moved = std::max(moved, hypotf(game.dummies[0].player.x - there.x, game.dummies[0].player.z - there.z)), moved > .8f; }, 30);
    assert(moved > .8f);
    // A closed door: it bangs until the door gives in, and two are faster. A steel one lasts much longer.
    const std::string cell = "wall -200 200 200 200\ndoor 0 200\nwall -200 200 -200 700\nwall 200 200 200 700\nwall -200 700 200 700\nzombie 0 350 180\n";
    float alone = 0, together = 0;
    for (bool two : {false, true}) {
        open(cell + (two ? "zombie 60 420 180\n" : ""));
        ObjectId door = 0;
        game.world.visit(game.world.limits, [&](ObjectId id, const Fixture &o) { door = o.piece == Door + 1 ? id : door; });
        assert(door);
        for (Dummy &d : game.dummies)
            d.mind.find(game.quarry(d));
        int bangs = 0;
        const float open = until([&] {
            for (Dummy &d : game.dummies)
                d.mind.lost = std::min(d.mind.lost, 1.f), d.mind.last = {game.player.x, game.player.z};
            for (const Noise &n : game.noises)
                bangs += n.id == sound::HitWood;
            game.noises.clear();
            return !(game.world.get(door).flags & Solid);
        }, 60);
        (two ? together : alone) = open;
        printf("%d at a door: open in %.1f s, %d bangs\n", two + 1, open, bangs);
        assert(open > 4 && bangs > 5 && until([&] { return far() < 1.3f; }, 15) >= 0);
        Dummy &d = game.dummies[0]; // Nobody closes a door on a body.
        const Ground m = game.world.get(door).center();
        d.player.shift(m.x - d.player.x, m.z - d.player.z);
        game.interact(door);
        assert(!(game.world.get(door).flags & Solid));
    }
    assert(together < alone);
    // The groan of one that found somebody brings another one, which knew nothing.
    open("wall -800 300 200 300\nzombie 500 100 270\nzombie 100 550 0\n");
    const float called = until([&] { return mind(1).state != Mind::Idle; }, 8);
    printf("another one follows the groan after %.1f s\n", called);
    assert(called >= 0 && until([&] { return mind(1).hunts(); }, 40) >= 0);
    // The stairs are no refuge: down to the basement after the player, back up, and onto the stairs themselves.
    game = Simulation();
    assert(readScene(file("assets/house.txt") + "\nroamers 6\n", game.world, start, &game.items).empty());
    game.raiseDummies();
    game.start(start.x, start.z, start.aim);
    c = {};
    game.step(c);
    assert(game.dummies.size() == 6);
    int below = 0;
    for (const Dummy &d : game.dummies)
        below += d.storey == Cellar;
    assert(below >= 1 && below <= 3 && game.world.level == Street);
    while (game.dummies.size() > 1)
        game.dummies.pop_back();
    Dummy &one = game.dummies[0];
    const Flight down = flightFrom(game.world, Street, false), up = flightFrom(game.world, Cellar, true);
    assert(down.to == Cellar && up.to == Street && fabsf(down.moved.x + up.moved.x) < .001f && flightTo(game.world, Street, Cellar).id == down.id);
    auto place = [&](Ground at, int storey) { // The player, standing there.
        game.world.selectLevel(storey);
        game.start(at.x, at.z, 0);
        assert(game.world.level == storey);
    };
    // Doors would only make it longer.
    std::vector<std::pair<ObjectId, Fixture>> doors;
    for (int storey : {int(Street), int(Cellar)})
        game.world.visit(game.world.levels[storey], [&](ObjectId id, const Fixture &o) {
            if (o.piece == Door + 1)
                doors.push_back({id, o});
        });
    for (auto &[id, o] : doors)
        o.flags = unsigned(Cutaway), game.world.replace(id, o);
    game.tame = true;
    game.raise(one, -1, World::Post{down.entry.x, down.entry.z, 0, true});
    assert(one.storey == Street);
    // Two metres into the basement from the foot of the stairs.
    const Ground cellar{up.entry.x + (up.entry.x - up.inner.x) * .4f, up.entry.z + (up.entry.z - up.inner.z) * .4f};
    for (const int storey : {int(Cellar), int(Street)}) {
        const Flight &from = storey == Cellar ? up : down;
        place(storey == Cellar ? cellar : Ground{down.entry.x + (down.entry.x - down.inner.x) * .4f, down.entry.z + (down.entry.z - down.inner.z) * .4f}, storey);
        float most = 0;
        int k = 0;
        for (; k < 60 * 120 && (one.storey != storey || far() > 1.5f); k++) {
            one.mind.find(game.quarry(one));
            const float was = one.player.lift;
            const int on = one.storey;
            game.step(c);
            assert(game.world.level == storey); // Its steps do not move the player nor the world.
            if (on == one.storey)
                most = std::max(most, fabsf(one.player.lift - was));
            assert(game.world.fits(one.player.x, one.player.z, bodyRadius - .06f, game.world.levels[one.storey]));
        }
        printf("over the stairs %s in %.1f s\n", from.to == Street ? "to the basement" : "back up", k * dt);
        assert(one.storey == storey && far() <= 1.5f && most < .03f);
    }
    // Heard through the floor, by both sides.
    game.raise(one, -1, World::Post{cellar.x, cellar.z, 0, true});
    assert(one.storey == Cellar);
    place({down.entry.x, down.entry.z}, Street);
    game.noises.clear();
    game.noise(sound::Shout);
    game.step(c);
    game.step(c);
    assert(one.mind.state == Mind::Curious && one.mind.where == Street);
    game.noises.clear();
    one.mind.find(game.quarry(one));
    game.step(c);
    assert(std::any_of(game.noises.begin(), game.noises.end(), [&](const Noise &n) { return n.id == sound::Groan && n.power < .6f && hypotf(n.x - down.entry.x, n.z - down.entry.z) < 6; }));
    // Standing in the middle of the stairs, from below and from above.
    game.tame = false;
    for (const int storey : {int(Cellar), int(Street)}) {
        const Ground at = storey == Cellar ? up.entry : down.entry;
        game.raiseDummies();
        game.step(c);
        while (game.dummies.size() > 1)
            game.dummies.pop_back();
        Dummy &z = game.dummies[0];
        game.raise(z, -1, World::Post{at.x, at.z, 0, true});
        const Ground middle = game.world.get(down.id).center();
        place({middle.x + (down.entry.x - middle.x) * .1f, middle.z + (down.entry.z - middle.z) * .1f}, Street);
        assert(game.flight == down.id && game.player.lift < -.5f);
        z.mind.find(game.quarry(z));
        assert(until([&] { return game.held() > 0; }, 20) >= 0);
        until([] { return false; }, .6f); // It pulls itself close.
        assert(game.held() && z.storey == Street && fabsf(z.player.lift - game.player.lift) < .55f);
        assert(game.broken() < 0);
        game.release(), game.grace = 0;
    }
}
// Without arguments, everything. ctest runs the generated houses apart, at the same time (CMakeLists.txt).
int main(int count, char **arguments) {
    const std::string part = count > 1 ? arguments[1] : "";
    if (part.empty() || part == "plans")
        everyPlan();
    if (part == "houses" && count > 3) { // More of them, from a seed to another: check_simulation houses 1 2000.
        HouseCount all;
        for (int seed = atoi(arguments[2]); seed <= atoi(arguments[3]); ++seed)
            randomHouse(unsigned(seed), -1, -1, all);
        printf("%d houses, %d with an upper floor, %d with a basement\n", all.houses, all.uppers, all.basements);
        return 0;
    }
    if (part.empty() || part == "houses")
        randomHouses();
    if (part == "plans" || part == "houses")
        return 0;
    showrooms();
    weapons();
    bareHands();
    calledZombies();
    finishers();
    clinches();
    packs();
    minds();
    blows();
    { // Loot added later, on lines starting with a space, does not repaint the house.
        unsigned style[3];
        const char *more[] = {"\n", "\n # more\n", "\n# more\n"};
        for (int i = 0; i < 3; i++) {
            World world;
            Start start;
            assert(readScene(file("assets/house.txt") + more[i], world, start).empty());
            style[i] = world.style;
        }
        assert(style[0] == style[1] && style[0] != style[2]);
    }
    { // Every source file has a line in the code map, so an AI finds it without searching.
        std::string map = file("docs/mapa.md");
        for (const auto &entry : std::filesystem::directory_iterator(std::string(SOURCE_DIR) + "/src")) {
            std::string name = entry.path().filename().string(), stem = entry.path().stem().string();
            if (entry.is_regular_file() && (entry.path().extension() == ".h" || entry.path().extension() == ".cpp") &&
                map.find("src/" + stem + ".") == std::string::npos && map.find("`" + name + "`") == std::string::npos) {
                fprintf(stderr, "src/%s has no line in docs/mapa.md\n", name.c_str());
                assert(false);
            }
        }
    }
    { // The text plan shows walls, doors, windows, stairs, the start and a furniture legend on every storey.
        World world;
        Start start;
        assert(readScene(file("assets/house.txt"), world, start).empty());
        std::string plan = planText(world, start.x, start.z);
        for (const char *part : {"storey 0", "storey -1", "#", "D", "W", "=", "@", "bed"})
            assert(plan.find(part) != std::string::npos);
    }
    // In a 70 cm aisle the standing body fits, the 80 cm crawling body does not.
    Simulation aisle;
    aisle.world.add({{-3, -1, 0, -.35f}, 1, Solid});
    aisle.world.add({{-3, .35f, 0, 1}, 1, Solid});
    aisle.start(-1, 0, 90);
    Command crawl;
    crawl.stance = Crawling;
    for (int i = 0; i < 120; i++) {
        aisle.step(crawl);
        assert(aisle.check().empty());
    }
    crawl.x = 1;
    crawl.aim = 90;
    for (int i = 0; i < 480; i++) {
        aisle.step(crawl);
        assert(aisle.check().empty());
    }
    assert(aisle.player.x > .5f && aisle.player.posture[Crawling] == 1);
    // The hedge can push a running player back into the corner of the crate.
    Simulation corner;
    corner.world.add({{6.5f, -6.5f, 7.5f, -5.9f}, 1, Solid});
    corner.world.add({{8, -7.5f, 8.5f, 8.5f}, 1, Solid});
    corner.start(7.68f, -4, 180);
    Command run;
    run.z = -1;
    run.pace = Running;
    for (int i = 0; i < 180; i++) {
        corner.step(run);
        assert(corner.world.fits(corner.player.x, corner.player.z, stanceTable[Standing].radius, corner.world.limits));
    }
    house();
    // Scenes: the two files load, and mistakes name their line.
    std::string scenes[] = {file("assets/debug.txt"), file("tests/cenas/moveis.txt")};
    for (auto &text : scenes)
        assert(sceneError(text).empty());
    std::string room = "room -500 -500 500 500\nstart 0 0 90\n";
    assert(sceneError(room).empty());
    assert(sceneError(room + "furniture table 0 0") == "blocked start");
    const std::string stairs = room + "furniture downstairs 100 -200 1\nbasement 700 -500 1700 500\n"
                                      "furniture upstairs 800 -200 3\n";
    assert(sceneError(room + "furniture downstairs 100 -200 1\nbasement 650 -500 1700 500\n").find("gap of 2 m") != std::string::npos);
    assert(sceneError(stairs + "furniture table 1100 -150") == "blocked stair landing");
    assert(sceneError(room + "furniture downstairs 100 -200 1\nbasement 700 -500 1700 500\nfurniture upstairs 800 -200 1\n")
               .find("half a turn") != std::string::npos);
    assert(sceneError(stairs + "furniture table 150 -190").find("occupied") != std::string::npos); // Nothing on the treads.
    assert(sceneError(room + "furniture downstairs 100 -200 1 80 300").find("narrow") != std::string::npos);
    // An upper floor: the flight goes up on the ground floor and down on the upper one.
    const std::string upper = room + "furniture upstairs 100 -200 3\nupper 700 -500 1700 500\n";
    assert(sceneError(upper) == "missing stairs of the upper floor");
    assert(sceneError(upper + "furniture upstairs 800 -200 1\n").find("each floor") != std::string::npos);
    assert(sceneError(room + "upper 700 -500 1700 500\n").find("requires a start, stairs") != std::string::npos);
    assert(sceneError(upper + "furniture downstairs 800 -200 1\nupper 1900 -500 2700 500\n").find("duplicate") != std::string::npos);
    Simulation storeyed;
    Start step;
    assert(readScene(upper + "furniture downstairs 800 -200 1\n", storeyed.world, step).empty());
    takeStairs(storeyed, Street, false);
    assert(storeyed.world.level == Upstairs && storeyed.player.x < 8);
    takeStairs(storeyed, Upstairs, true);
    // Nothing stands under the lintel of a doorway, and the body walks through it.
    const std::string arch = room + "wall -500 -200 500 -200\ndoorway 0 -200 300\n";
    assert(sceneError(arch + "furniture table -50 -240").find("occupied") != std::string::npos);
    Simulation through;
    assert(readScene(arch, through.world, step).empty());
    through.start(0, 0, 180);
    Command ahead;
    ahead.z = -1;
    ahead.aim = 180;
    for (int i = 0; i < 300; ++i)
        through.step(ahead);
    assert(through.player.z < -3.5f && through.check().empty());
    assert(sceneError(room + "paint 0 0 1000 500 cream").find("outside") != std::string::npos);
    Simulation rotated;
    Start pos;
    assert(readScene(stairs, rotated.world, pos).empty());
    takeStairs(rotated, Street, true);
    assert(rotated.player.x > 11 && rotated.player.x < 11.8f && fabsf(rotated.player.z + 1.5f) < .2f);
    takeStairs(rotated, Cellar, false);
    assert(rotated.player.x < 1 && rotated.player.x > .2f);
    // Off the treads, the railings hold the body in: walking across the flight never leaves it.
    rotated.start(2.5f, -1.5f, 0);
    Command across;
    across.z = 1;
    for (int i = 0; i < 240; ++i)
        rotated.step(across);
    assert(rotated.world.level == 0 && rotated.player.z < -1.1f && rotated.check().empty());
    assert(!sceneError("").empty() && !sceneError("room -500 -500 500 500\n").empty());
    for (auto bad : {"furniture taable 0 0", "furniture table", "furniture table 450 0", "furniture table 0 0 5", "furniture wall 0 0", "furniture table 5 0", "wall 0 0 100 100", "door 0 0",
                     "rotated wall 0 0 45", "floor 10 0 50 50 90", "floor 0 0 50 50 300", "start 900 0 0", "start 0 0 90",
                     "room 0 0 500 500", "furniture table 0 0 0 100 50 9", "abc"})
        assert(sceneError(room + bad).find("line 3") != std::string::npos);
    assert(sceneError(room + "furniture table 0 100\nfurniture table 50 120").find("line 4") != std::string::npos);
    // Routes: text and back, with exact values.
    Route route;
    assert(route.parse("start 1 2 90; 1.5s sd 200 run # note\n60 - 12.5").empty());
    assert(route.placed && route.x == 1 && route.steps() == 240 && route.legs[0].command.pace == Running);
    assert(route.parse("1s w 0 crouch wave guard").empty() && route.legs.back().command.ready &&
           route.legs.back().command.stance == Crouching);
    assert(route.legs.back().command.action == Waving);
    {
        Route armed, again;
        Route paired;
        assert(paired.parse("1 d 90 twoweapons").empty() && paired.legs[0].command.hold == TwoWeapons);
        assert(armed.parse("1 d 90 sprint bothhands").empty() && armed.legs[0].command.pace == Sprinting &&
               armed.legs[0].command.hold == BothHands);
        assert(again.parse(armed.write()).empty() && again.legs[0].command == armed.legs[0].command);
    }
    assert(route.parse("1 - 0 light").empty());
    Route replay;
    assert(replay.parse(route.write()).empty() && replay.legs.back().command.light);
    for (auto bad : {"abc", "1s", "1s q 0", "1s w 0 jump", "-1s w 0", "start 1", "start 1 2 3 extra", "0.001s w 90", "1000000s - 0; 1 - 0"})
        assert(!Route().parse(bad).empty());
    // Every seed, in every scene, keeps the rules and repeats exactly, also after being saved.
    for (auto &text : scenes)
        for (unsigned seed = 1; seed <= 25; seed++) {
            Route live = Route::random(seed, 120 * 60), saved;
            for (auto &leg : live.legs)
                leg.command.aim += .1f / 3;
            assert(saved.parse(live.write()).empty());
            Simulation a, b;
            Start start;
            readScene(text, a.world, start);
            readScene(text, b.world, start);
            a.start(start.x, start.z, start.aim);
            b.start(start.x, start.z, start.aim);
            Command c, d;
            for (int step = 0; live.next(c); step++) {
                assert(saved.next(d));
                a.step(c);
                b.step(d);
                std::string error = a.check();
                assert(a.player.feet[0].lift >= 0 && a.player.feet[1].lift >= 0);
                if (!error.empty()) {
                    printf("seed %u step %d x %.3f z %.3f: %s\n", seed, step, a.player.x, a.player.z, error.c_str());
                    return 1;
                }
            }
            assert(a.player.x == b.player.x && a.player.z == b.player.z && a.player.angle == b.player.angle);
        }
    // Stats: effects never accumulate and stay inside the limits.
    Effect tall{.25f}, injured{0, .5f, .4f};
    Stats hurt = resolve({}, {tall, injured}), healed = resolve({}, {});
    assert(fabsf(hurt.height - 2) < .001f && fabsf(hurt.walk - .925f) < .001f && fabsf(hurt.run - 1.84f) < .001f);
    assert(healed.height == Stats().height && healed.run == Stats().run);
    assert(resolve({}, {Effect{9, 9, .01f}}).height < 2.2f && resolve({}, {Effect{0, 1, .01f}}).run >= Stats().walk);
    // Everything may change in the middle of any movement, in both directions: no foot slides, the
    // speed never jumps and every body reaches its own top speed.
    for (auto &text : scenes)
        for (unsigned seed = 1; seed <= 25; seed++) {
            Simulation game;
            Start start;
            readScene(text, game.world, start);
            game.start(start.x, start.z, start.aim);
            Route route = Route::random(seed, 120 * 60);
            Command c;
            auto &p = game.player;
            for (int step = 0; route.next(c); step++) {
                if (step % 170 == 0) {
                    int k = step / 170 + seed;
                    p.stats = resolve({}, {Effect{k % 3 * .2f - .15f, 1 - k % 4 * .2f, 1.25f - k % 5 * .2f}});
                }
                Player old = p;
                game.step(c);
                assert(game.check().empty());
                assert(fabsf(p.scale - old.scale) * modelHeight < Player::growth * dt * 1.01f);
                for (int j : {0, 1})
                    if (old.feet[j].planted && p.feet[j].planted)
                        assert(hypotf(p.feet[j].x * p.scale - old.feet[j].x * old.scale,
                                      p.feet[j].z * p.scale - old.feet[j].z * old.scale) < .0001f);
            }
        }
    for (float height : {1.5f, 1.6f, 1.75f, 1.9f, 2.f, 2.1f})
        for (float run : {1.f, 2.5f, 4.6f, 7.f}) {
            Player p;
            p.stats.height = height;
            p.stats.run = run;
            p.stats.walk = std::min(run, 1.85f);
            for (int i = 0; i < 480; i++)
                p.step(0, 1, 0, true);
            assert(fabsf(p.speed - run) < .01f && fabsf(p.scale * modelHeight - height) < .001f);
            p.stats = {}; // Back to the default while running: gradual, then exact.
            float fastest = p.speed;
            for (int i = 0; i < 480; i++) {
                float speed = p.speed;
                p.step(0, 1, 0, true);
                assert(fabsf(p.speed - speed) < 14.6f * dt);
                fastest = std::max(fastest, p.speed);
            }
            assert(fabsf(p.speed - 4.6f) < .01f && fabsf(p.scale - bodyScale) < 1e-6f && fastest < std::max(run, 4.6f) + .01f);
        }
    // Paces: every character sprints at its own speed, without sliding a foot, and in the same movement.
    for (float height : {1.5f, 1.75f, 2.1f})
        for (float run : {2.8f, 4.6f, 7.f}) {
            Player p;
            p.stats.height = height;
            p.stats.run = run;
            p.stats.sprint = run * 1.31f;
            auto go = [&](int pace, int steps) {
                for (int i = 0; i < steps; i++) {
                    Player old = p;
                    p.step(0, 1, 0, pace);
                    assert(hypotf(p.vx - old.vx, p.vz - old.vz) < 14.6f * dt);
                    for (int j : {0, 1})
                        if (old.feet[j].planted && p.feet[j].planted)
                            assert(hypotf(p.feet[j].x * p.scale - old.feet[j].x * old.scale,
                                          p.feet[j].z * p.scale - old.feet[j].z * old.scale) < .0001f);
                }
            };
            go(Running, 480);
            assert(fabsf(p.speed - run) < .01f && p.run > .95f && p.dash < .01f);
            go(Sprinting, 480);
            assert(fabsf(p.speed - p.stats.sprint) < .01f && p.run > .95f && p.dash > .95f);
            go(Running, 240);
            assert(fabsf(p.speed - run) < .01f && p.dash < .01f);
            // An injury that forbids running: asking for more only walks.
            p.stats = resolve(p.stats, {Effect{0, .6f, 1, -1, Walking}, Effect{}});
            assert(p.stats.fastest == Walking);
            go(Sprinting, 480);
            assert(fabsf(p.speed - p.stats.walk) < .01f && p.run < .01f && p.dash < .01f && p.limp == -1);
        }
    // Stances: each has its own speed, running stands up, and everything eases back exactly.
    // Combat stance: Shift does nothing, the body faces the aim, and letting go runs again.
    {
        Player p;
        auto walk = [&](bool ready, Stance stance) {
            for (int i = 0; i < 240; i++)
                p.step(1, 0, 0, true, nullptr, {stance, NoAction, 0, ready});
        };
        walk(false, Standing);
        assert(p.speed > 4.5f && p.ready == 0);
        walk(true, Standing);
        assert(p.ready == 1 && p.speed < 1.5f * readyPace + .02f && fabsf(wrap(p.angle)) < .01f);
        walk(true, Crouching);
        assert(p.posture[Crouching] == 1);
        walk(false, Standing);
        assert(p.speed > 4.5f && p.ready == 0);
    }
    for (Stance stance : {Crouching, Crawling}) {
        Player p;
        for (int i = 0; i < 360; i++) {
            float old = p.posture[stance];
            p.step(0, 1, 0, false, nullptr, {stance, NoAction});
            assert(p.posture[stance] - old < .05f);
        }
        assert(fabsf(p.speed - 1.85f * stanceTable[stance].speed) < .01f && p.posture[stance] == 1);
        for (int i = 0; i < 480; i++)
            p.step(0, 1, 0, true, nullptr, {stance, NoAction});
        assert(p.posture[Standing] == 1 && fabsf(p.speed - 4.6f) < .01f);
    }
    // Waving does not stop the walk, and holding the key plays it once.
    {
        Player p;
        int played = 0;
        for (int i = 0; i < 480; i++) {
            p.step(0, 1, 0, false, nullptr, {Standing, i > 120 ? Waving : NoAction});
            played += p.action == Waving;
            if (i > 180)
                assert(p.speed > 1.8f);
            assert(p.actionBlend() >= 0 && p.actionBlend() <= 1);
        }
        assert(abs(played - int(actionTable[Waving].seconds * 120)) <= 2);
    }
    // The use key does nothing to the body away from doors, curtains and lifts.
    {
        Simulation plain, pressed;
        for (auto *game : {&plain, &pressed}) {
            game->world.limits = {-10, -8, 10, 8};
            game->start(0, -6, 0);
        }
        Command c;
        c.z = 1;
        for (int i = 0; i < 360; i++) {
            plain.step(c);
            c.use = i / 40 % 2;
            pressed.step(c);
            c.use = false;
            assert(plain.player.z == pressed.player.z && !pressed.player.action);
        }
    }
    // Limp: the injured leg spends less time on the ground, and no planted foot slides.
    for (float limp : {-1.f, 1.f}) {
        Player p;
        p.stats.limp = limp;
        p.stats.walk = 1.1f;
        int down[2] = {};
        for (int i = 0; i < 2400; i++) {
            Player old = p;
            p.step(0, 1, 0, false);
            for (int j : {0, 1}) {
                down[j] += i > 600 && p.feet[j].planted;
                if (old.feet[j].planted && p.feet[j].planted)
                    assert(hypotf(p.feet[j].x - old.feet[j].x, p.feet[j].z - old.feet[j].z) < .0001f);
            }
        }
        int hurt = limp > 0; // The second foot is the left one.
        assert(down[hurt] < down[1 - hurt] * .9f);
    }
    // Visual numbers: the reader understands the embedded file.
    Look look, fresh;
    assert(look.parse("\n" + file("src/look.def")).empty() && look.cutReach == fresh.cutReach);
    assert(look.parse("\nLOOK(sight, 100.f, 1, 2)").empty() && look.sight == 100);
    assert(!look.parse("\nLOOK(missing, 1.f, 1, 2)").empty() && look.sight == 100);
}
