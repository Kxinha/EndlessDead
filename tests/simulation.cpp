#undef NDEBUG
#include "../src/look.h"
#include "../src/scene.h"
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
static void checkAccess(Simulation &game) {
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
    std::vector<ObjectId> doors, containers;
    world.visit(b, [&](ObjectId id, const Fixture &o) {
        if (o.piece == Door + 1)
            doors.push_back(id);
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
        stairs |= game.interaction() == world.stairs[world.level];
        containers.erase(
            std::remove_if(containers.begin(), containers.end(),
                           [&](ObjectId id) { return c.reaches(game.items, world, Place::furniture(id)); }),
            containers.end());
        tryStep(i - 1, j);
        tryStep(i + 1, j);
        tryStep(i, j - 1);
        tryStep(i, j + 1);
    }
    for (auto id : containers)
        fprintf(stderr, "out of reach: %s at %.2f %.2f\n", catalog[world.get(id).piece - 1].name,
                world.get(id).box.x, world.get(id).box.z);
    assert(stairs && containers.empty());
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
    // Bedroom door in the wall at x = -2, kitchen window in the facade at z = -6.
    assert(!world.clearSight(-1.2f, -1.8f, -2.8f, -1.8f));
    assert(world.clearSight(4.5f, -5, 4.5f, -7) && !world.clearReach(4.5f, -5, 4.5f, -7));
    assert(world.trace(4.5f, -5, 4.5f, -7, Solid).id);
    assert(!world.clearSight(7, -5.5f, 7, -7));
    Command use;
    use.action = PickUp;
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
    game.start(7.3f, 2.9f, 180);
    game.step({});
    auto boots = game.items.worn(Feet, 0);
    assert(boots);
    for (int i = 0; i < 12; ++i)
        game.step(use);
    assert(world.level == 1 && game.check().empty());
    assert(game.interaction() == world.stairs[1]);
    game.step({});
    game.step(use);
    assert(world.level == 0 && game.check().empty() && game.items.worn(Feet, 0) == boots);
    assert(world.get(door).flags & Opaque);
    game.start(entry.x, entry.z, entry.aim);
    checkAccess(game);
    game.start(7.3f, 2.9f, 180);
    game.step({});
    game.step(use);
    assert(world.level == 1);
    checkAccess(game);
}
int main() {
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
    Simulation rotated;
    Start pos;
    assert(readScene(stairs, rotated.world, pos).empty());
    rotated.start(.33f, -1.5f, 90);
    rotated.interact(rotated.interaction());
    assert(rotated.world.level == 1 && fabsf(rotated.player.x - 11.67f) < .001f && rotated.check().empty());
    rotated.interact(rotated.interaction());
    assert(rotated.world.level == 0 && fabsf(rotated.player.x - .33f) < .001f && rotated.check().empty());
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
