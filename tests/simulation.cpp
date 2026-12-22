#undef NDEBUG
#include "../src/housegen.h"
#include "../src/look.h"
#include "../src/scene.h"
#include "../src/rooms.h"
#include "../src/paints.h"
#include "../src/simulation.h"
#include <cassert>
#include <cstdio>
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
// Walkable grid for the house only. Check with the player radius, not just the tile centre.
static void checkAccess(Simulation &game, bool needStairs = true, const std::string &scene = "house") {
    auto &world = game.world;
    Box b = world.limits;
    int width = lroundf((b.right - b.x) * 10), depth = lroundf((b.front - b.z) * 10);
    std::vector<char> visited(width * depth);
    std::vector<int> queue;
    auto tryStep = [&](int i, int j) {
        int index = i + width * j;
        if (i < 4 || j < 4 || i > width - 4 || j > depth - 4 || visited[index])
            return;
        visited[index] = 1;
        float x = b.x + i * .1f, z = b.z + j * .1f, a = x, c = z, vx = 0, vz = 0;
        world.collide(a, c, vx, vz, stanceTable[Standing].radius);
        if (fabsf(x - a) + fabsf(z - c) < .001f)
            queue.push_back(index);
    };
    auto &floor = game.rooms[world.level];
    std::vector<bool> switches(floor.lamps.size(), false);
    std::vector<ObjectId> doors, containers, curtains;
    world.visit(b, [&](ObjectId id, const Fixture &o) {
        if (o.piece == Door + 1)
            doors.push_back(id);
        if (o.piece == Pane + 1)
            curtains.push_back(id);
        if (Carrier::storage(world, Place::furniture(id)).litres)
            containers.push_back(id);
    });
    for (auto id : doors)
        game.interact(id);
    tryStep(lroundf((game.player.x - b.x) * 10), lroundf((game.player.z - b.z) * 10));
    bool stairs = false;
    for (size_t n = 0; n < queue.size(); ++n) {
        int i = queue[n] % width, j = queue[n] / width;
        auto &c = game.carrier;
        c.x = game.player.x = b.x + i * .1f;
        c.z = game.player.z = b.z + j * .1f;
        if (int room = game.nearbySwitch())
            switches[room] = true;
        stairs |= world.stairs[world.level] &&
                  flightDepth(world.get(world.stairs[world.level]), game.player.x, game.player.z) >= 0;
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
    for (int room : floor.labels)
        if (room && !switches[room]) {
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
    if (!stairs && needStairs)
        fprintf(stderr, "%s, floor %d: stairs out of reach\n", scene.c_str(), world.level);
    assert((stairs || !needStairs) && containers.empty());
}
// Walks along the flight from the landing of the ground floor (down) or of the basement (up) until the
// body leaves the stairs on the other floor. The height of the feet never jumps, also where the floor changes.
static void takeStairs(Simulation &game, bool down) {
    auto &world = game.world;
    const Fixture &from = world.get(world.stairs[down ? 0 : 1]);
    Ground at = landing(from);
    // The flight goes down along local -Z of the ground piece: towards -Z, +X, +Z or -X.
    const Ground ways[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    Ground way = ways[world.get(world.stairs[0]).turn & 3];
    if (!down)
        way = {-way.x, -way.z};
    game.start(at.x, at.z, atan2f(way.x, way.z) * 180 / pi);
    assert(world.level == (down ? 0 : 1) && game.player.lift == 0);
    Command walk;
    walk.x = way.x;
    walk.z = way.z;
    walk.aim = atan2f(way.x, way.z) * 180 / pi;
    float height = game.player.lift - flightRise * world.level;
    bool on = false;
    for (int i = 0; i < 120 * 8; ++i) {
        game.step(walk);
        float now = game.player.lift - flightRise * world.level;
        assert(fabsf(now - height) < .05f && game.check().empty());
        height = now;
        on |= game.player.lift != 0;
        if (on && game.player.lift == 0)
            break;
    }
    assert(on && world.level == (down ? 1 : 0) && game.player.lift == 0);
}
// Test the finished map, including adjacent bedrooms and bathrooms separated by doors.
static void checkRugs(const World &world) {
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
    use.action = PickUp;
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
    assert(game.player.z < 5.6f);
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
    takeStairs(game, true);
    takeStairs(game, false);
    assert(game.items.worn(Feet, 0) == boots && world.get(door).flags & Opaque);
    game.start(entry.x, entry.z, entry.aim);
    checkAccess(game);
    takeStairs(game, true);
    checkAccess(game);
}
// Random houses (src/housegen.cpp) load as they are, the same seed gives the same text, and from the start
// every container, both floors and the stairs can be reached.
static void randomHouses() {
    bool curtains[5]{}, finishesSeen[5]{}, roundBin = false, squareBin = false;
    int carpeted = 0, loadedWashers = 0, mixedWindows = 0;
    bool stoneSeen[10]{};
    int basements = 0, rooms = 0, tables = 0;
    for (unsigned seed = 1; seed <= 80; ++seed) {
        std::string text = generateHouse(seed);
        assert(text == generateHouse(seed));
        Simulation game;
        Start entry;
        auto error = readScene(text, game.world, entry, &game.items);
        if (!error.empty())
            fprintf(stderr, "seed %u: %s\n", seed, error.c_str());
        assert(error.empty() && text.find("furniture") != std::string::npos);
        for (auto key : {"furniture fridge ", "furniture stove ", "furniture toilet ", "furniture sofa ",
                         "furniture bed ", "furniture sink ", "inside "})
            assert(text.find(key) != std::string::npos);
        assert(text.find("furniture stove ") == text.rfind("furniture stove "));
        for (int i = 0; i < 5; ++i)
            if (curtainColor(game.world.style) == curtainColors[i])
                curtains[i] = true;
        carpeted += text.find(" fitted_carpet\n") != std::string::npos;
        mixedWindows += text.find("\nsash ") != std::string::npos && text.find("\nwindow ") != std::string::npos;
        for (int i = 0; i < 10; ++i)
            if (sillStone(game.world.style) == sillStones[i])
                stoneSeen[i] = true;
        int finish = -1;
        for (auto bounds : game.world.levels)
            game.world.visit(bounds, [&](ObjectId id, const Fixture &o) {
                if (o.piece == Washer + 1 && game.items.held(Place::furniture(id)) > 0)
                    ++loadedWashers;
                roundBin |= o.piece == Bin + 1;
                squareBin |= o.piece == SquareBin + 1;
                if (!applianceFinish(o.piece - 1))
                    return;
                int tone = (o.visual & 255) % 5;
                assert(finish == -1 || finish == tone);
                finish = tone;
                finishesSeen[tone] = true;
            });
        checkRugs(game.world);
        tables += text.find("furniture coffee_table ") != std::string::npos;
        game.start(entry.x, entry.z, entry.aim);
        assert(game.check().empty() && game.items.check().empty());
        bool below = game.world.stairs[1];
        const std::string name = "random:" + std::to_string(seed);
        checkAccess(game, below, name);
        if (below) {
            takeStairs(game, true);
            checkAccess(game, true, name);
            basements++;
        }
        for (size_t at = 0; (at = text.find("\npaint ", at)) != std::string::npos; ++at)
            rooms++;
    }
    assert(carpeted > 20 && loadedWashers > 0);
    assert(mixedWindows > 0);
    for (bool seen : stoneSeen)
        assert(seen);
    assert(roundBin && squareBin);
    for (bool seen : finishesSeen)
        assert(seen);
    for (bool seen : curtains)
        assert(seen);
    assert(tables > 20);
    assert(basements > 20 && basements < 70 && rooms > 80 * 6);
    unsigned seed = 0;
    assert(!randomScene("random:12x", seed) && !randomScene("random:-1", seed));
    assert(!randomScene("random:4294967296", seed) && randomScene("random:0", seed) && seed == 0);
    assert(randomScene("random:42", seed) && seed == 42 && randomScene("random", seed) && !randomScene("house", seed));
}
static void showroom() {
    Simulation game;
    World &w = game.world;
    Start start;
    std::string error = readScene(file("assets/showroom.txt"), w, start, &game.items);
    if (!error.empty())
        fprintf(stderr, "%s\n", error.c_str());
    assert(error.empty() && w.showroom);
    bool pieces[KindCount]{}, floors[SurfaceEnd]{}, wood[timberCount]{};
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
    for (bool present : pieces)
        assert(present);
    for (bool present : floors)
        assert(present);
    for (bool present : wood)
        assert(present);
    game.start(start.x, start.z, start.aim);
    checkAccess(game, true, "showroom");
    takeStairs(game, true);
    takeStairs(game, false);
}
int main() {
    showroom();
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
    run.run = true;
    for (int i = 0; i < 180; i++) {
        corner.step(run);
        assert(corner.world.fits(corner.player.x, corner.player.z, .32f, corner.world.limits));
    }
    randomHouses();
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
    assert(sceneError(room + "paint 0 0 1000 500 cream").find("outside") != std::string::npos);
    Simulation rotated;
    Start pos;
    assert(readScene(stairs, rotated.world, pos).empty());
    takeStairs(rotated, true);
    assert(rotated.player.x > 11 && rotated.player.x < 11.8f && fabsf(rotated.player.z + 1.5f) < .2f);
    takeStairs(rotated, false);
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
    assert(route.placed && route.x == 1 && route.steps() == 240 && route.legs[0].command.run);
    assert(route.parse("1s w 0 crouch wave guard").empty() && route.legs.back().command.ready &&
           route.legs.back().command.stance == Crouching);
    assert(route.legs.back().command.action == Waving);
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
        for (float run : {1.f, 2.5f, 4.6f, 6.f}) {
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
    // Actions: only the ones for the whole body stop the walk, and holding the key plays once.
    for (int action : {Waving, PickUp}) {
        Player p;
        int played = 0;
        for (int i = 0; i < 480; i++) {
            p.step(0, 1, 0, false, nullptr, {Standing, i > 120 ? action : NoAction});
            played += p.action == action;
            if (i == 240)
                assert(actionTable[action].whole ? p.speed < .01f : p.speed > 1.8f);
            assert(p.actionBlend() >= 0 && p.actionBlend() <= 1);
        }
        assert(abs(played - int(actionTable[action].seconds * 120)) <= 2 && p.speed > 1.8f);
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
