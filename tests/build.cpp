#undef NDEBUG
#include "../src/wallcuts.h"
#include "../src/build.h"
#include <cassert>
static bool near(float a, float b) { return fabsf(a - b) < 1e-4f; }
int main() {
    {
        World plan;
        for (int x = -6; x < 6; ++x)
            for (int z = -6; z < 6; ++z)
                plan.setTile(x, z, 1);
        for (int i : {-200, 200}) {
            addWall(plan, Wall, i, -200, i, 200);
            addWall(plan, Wall, -200, i, 200, i);
        }
        addWall(plan, Wall, 0, -200, 0, 200);
        assert(addDoor(plan, 0, 0) && addWindow(plan, 100, 200, 100));
        Rooms rooms;
        rooms.build(plan, {-3, -3, 3, 3});
        assert(!rooms.at(-2.5f, 0) && rooms.at(-1, 0) && rooms.at(1, 0));
        assert(rooms.at(-1, 0) != rooms.at(1, 0));
        plan.visit({0, 1, 0, 1}, [&](ObjectId, const Fixture &partition) {
            assert(rooms.front(partition, rooms.at(-1, 0)));
            assert(!rooms.front(partition, rooms.at(1, 0)));
        });
    }
    {
        World plan;
        plan.levels[0] = {-10, -10, 10, 10};
        auto id = addWall(plan, Wall, -800, 100, 800, 100);
        WallCuts cuts;
        cuts.prepare(plan);
        auto check = [&](float time, float x, bool expected) {
            cuts.step(time);
            float total = 0, down = 0;
            cuts.draw(id, plan.get(id), {}, 0, Bubble(x, 0), 1, false, [&](const Fixture &o) {
                float length = o.box.right - o.box.x;
                total += length;
                down += length * o.open;
            });
            assert(near(total, 16.15f) && down < 3 && (down > 0) == expected);
        };
        // No isolated notches in the back wall near a joint.
        cuts.step(0);
        cuts.draw(id, plan.get(id), {}, 0, Bubble(.1f, 1.35f), 1, true,
                  [](const Fixture &o) { assert(o.open == 0); });
        check(0, 0, true);
        check(.2f, 0, true);
        check(.4f, 20, false); // After the wait to close.
        cuts.step(.2f);
        WallCuts::State state;
        assert(cuts.update(state, true, 1, true) == 1);
        cuts.step(.29f);
        assert(cuts.update(state, false, 1, false) == 1);
        cuts.step(.02f);
        assert(cuts.update(state, false, 1, false) == 0);
        assert(plan.countObjects() == 1 && !plan.clearSight(0, 0, 0, 2));
    }
    // Real heights: 2.70 m ceiling, 2.10 m doors, 75 cm tables.
    assert(near(catalog[Wall].height * .01f, 2.7f) && near(catalog[Door].height * .01f, 2.1f));
    assert(near(catalog[Table].height * .01f, .75f));
    for (int k = 0; k < KindCount; k++) // Footprints on the grid, walls in 5 cm steps. Heights are real.
        assert(grid::on(catalog[k].width) &&
               (k <= Pane || k == Arch ? catalog[k].depth % 5 == 0 : grid::on(catalog[k].depth)));
    // Walls are centred on the line and close their corners.
    // A narrow window can be thinner than the wall. The glass still follows the wall axis.
    for (int turn : {0, 1}) {
        World narrow;
        assert(addWall(narrow, Wall, 0, 0, turn ? 0 : 300, turn ? 300 : 0, 40));
        ObjectId pane = addWindow(narrow, turn ? 0 : 150, turn ? 150 : 0, 10);
        assert(pane && narrow.get(pane).turn == turn);
    }
    World w;
    auto wall = addWall(w, Wall, 0, 0, 400, 0);
    auto b = w.get(wall).box;
    assert(wall && near(b.x, -.075f) && near(b.right, 4.075f) && near(b.z, -.075f) && near(b.front, .075f));
    assert(addWall(w, Facade, 0, 0, 0, 300) && w.get(wall).turn == 0);
    assert(!addWall(w, Wall, 0, 0, 100, 100) && !addWall(w, Table, 0, 0, 100, 0) && !addWall(w, Wall, 5, 5, 5, 5));
    // A door: two 10 cm jambs and an 80 cm leaf, all in the line of the wall.
    auto leaf = addDoor(w, 200, 0);
    assert(leaf && w.countObjects() == 6); // Two wall halves, the facade, two jambs and the leaf.
    auto door = w.get(leaf);
    assert(near(door.box.x, 1.6f) && near(door.box.right, 2.4f) && near(door.rise, 2.1f));
    auto ray = [&](float x) { return w.trace(x, -1, x, 1, Solid | Opaque).id; };
    assert(ray(2) == leaf && ray(1.55f) && w.get(ray(1.55f)).piece == Jamb + 1);
    assert(isWall(w.get(ray(1.4f)).piece) && isWall(w.get(ray(2.6f)).piece));
    assert(!addDoor(w, 200, 0));           // The wall is no longer there.
    assert(!place(w, Door, 0, 200) && !place(w, Pane, 0, 200));
    // A window lets sight through and stops motion.
    World v;
    addWall(v, Facade, -300, 0, 300, 0);
    auto pane = addWindow(v, 0, 0);
    assert(pane && near(v.get(pane).box.right - v.get(pane).box.x, 1.2f));
    assert(v.clearSight(0, -1, 0, 1) && !v.clearSight(2, -1, 2, 1));
    float x = 0, z = -1, vx = 0, vz = 4.6f;
    for (int i = 0; i < 120; i++) {
        z += vz / 120;
        v.collide(x, z, vx, vz, .32f);
    }
    assert(z < 0);
    // Furniture: minimum corner, rotation, no overlap.
    World f;
    auto table = place(f, Table, -80, 50);
    b = f.get(table).box;
    assert(table && near(b.x, -.8f) && near(b.z, .5f) && near(b.right, .8f) && near(b.front, 1.4f));
    assert(!place(f, Cabinet, 0, 80));
    auto side = place(f, Cabinet, 80, 50, 1);
    b = f.get(side).box;
    assert(side && near(b.right - b.x, .5f) && near(b.front - b.z, 1));
    assert(!addWall(f, Wall, -200, 100, 200, 100)); // Through the table.
    // One 40 m wall crosses chunks and keeps a single identity.
    auto longWall = addWall(f, Wall, -2000, -500, 2000, -500);
    int visits = 0;
    f.visit({-30, -6, 30, -4}, [&](ObjectId id, const Fixture &) {
        assert(id == longWall);
        ++visits;
    });
    assert(visits == 1);
    assert(!f.clearSight(0, 0, 0, -10) && f.clearSight(0, 0, 0, 10)); // Tables do not block sight.
    // Any thickness blocks sight, shots and a full-speed runner.
    for (int thick : {5, 10, 20, 40}) {
        World t;
        auto id = addWall(t, Wall, -300, 200, 300, 200, thick);
        b = t.get(id).box;
        assert(id && near(b.front - b.z, thick * .01f));
        assert(!t.clearSight(0, 0, 0, 4) && t.trace(0, 0, 0, 4, StopsShot).id == id);
        x = 0, z = 0, vx = 0, vz = 4.6f;
        for (int i = 0; i < 240; i++) {
            z += vz / 120;
            t.collide(x, z, vx, vz, .32f);
        }
        assert(z < b.z);
    }
    assert(snap(37, 25) == 25 && snap(38, 25) == 50 && snap(-38, 25) == -50 && snap(37, 1) == 37);
}
