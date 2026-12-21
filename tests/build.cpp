#undef NDEBUG
#include "../src/build.h"
#include <cassert>
static bool near(float a, float b) { return fabsf(a - b) < 1e-4f; }
int main() {
    // Project a metre at the same scale as the orthographic body pass.
    assert(near(groundTilt * groundTilt + cameraBack * cameraBack, 1.f));
    assert(near(catalog[Door].rise * groundTilt, 2.10f * cameraBack));
    assert(near(catalog[Plaster].rise * groundTilt, 2.60f * cameraBack));
    assert(near(catalog[Table].rise * groundTilt, .75f * cameraBack));
    for (int turn : {0, 1}) {
        World room;
        auto leaf = place(room, Door, 0, 0, turn);
        assert(leaf && room.countObjects() == 3);
        auto door = room.get(leaf);
        assert(near(turn ? door.box.z : door.box.x, .10f));
        assert(near(turn ? door.box.front : door.box.right, .90f));
        // The opening spans exactly two 50 cm tiles including both posts.
        auto ray = [&](float x) {
            return turn ? room.trace(-1, x, 1, x, Solid | Opaque).id
                        : room.trace(x, -1, x, 1, Solid | Opaque).id;
        };
        assert(ray(.5f) == leaf);
        door.flags = Cutaway;
        room.replace(leaf, door);
        assert(!ray(.101f) && !ray(.899f) && !ray(-.001f) && !ray(2 * World::tile + .001f));
        for (float x : {.05f, .95f}) {
            auto post = ray(x);
            assert(post && room.get(post).piece == Jamb + 1);
            assert((room.get(post).flags & (Solid | Opaque)) == (Solid | Opaque));
        }
        assert(!place(room, Door, 0, 0, turn) && room.countObjects() == 3);
    }
    World w;
    auto table = place(w, Table, -75, 50);
    auto b = w.get(table).box;
    assert(table && near(b.x, -.75f) && near(b.z, .5f) && near(b.right, .75f) && near(b.front, 1.25f));
    assert(!place(w, Cabinet, 0, 80));       // Overlap.
    auto side = place(w, Cabinet, 75, 50, 1); // Touching, rotated.
    b = w.get(side).box;
    assert(side && near(b.right - b.x, .5f) && near(b.front - b.z, 1));
    // One 40 m wall crosses chunks and keeps a single identity.
    auto wall = place(w, Wall, -2000, -500, 0, 4000);
    int visits = 0;
    w.visit({-30, -6, 30, -4}, [&](ObjectId id, const Fixture &) {
        assert(id == wall);
        ++visits;
    });
    assert(visits == 1);
    assert(!w.clearSight(0, 0, 0, -10) && w.clearSight(0, 0, 0, 10)); // Tables do not block sight.
    w.remove(table);
    assert(place(w, Table, -75, 50));
    // Any thickness at any centimetre blocks sight, shots and a full-speed runner.
    for (int thick : {5, 7, 10, 20}) {
        World t;
        auto id = place(t, Wall, -137, 203, 0, 311, thick);
        b = t.get(id).box;
        assert(id && near(b.x, -1.37f) && near(b.z, 2.03f) && near(b.front - b.z, thick * .01f));
        assert(!t.clearSight(0, 0, 0, 4) && t.trace(0, 0, 0, 4, StopsShot).id == id);
        float x = 0, z = 0, vx = 0, vz = 4.6f;
        for (int i = 0; i < 240; i++) {
            z += vz / 120;
            t.collide(x, z, vx, vz, .32f);
        }
        assert(z < b.z);
        assert(!place(t, Cabinet, 0, 203 + thick - 1)); // One centimetre inside.
        assert(place(t, Cabinet, 0, 203 + thick));
    }
    assert(snap(37, 25) == 25 && snap(38, 25) == 50 && snap(-38, 25) == -50 && snap(37, 1) == 37);
}
