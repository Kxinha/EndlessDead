#undef NDEBUG
#include "../src/build.h"
#include "../src/order.h"
#include <cassert>
#include <random>
// Random turned boxes are compared with independent brute-force geometry.
static float crossing(Ground a, Ground b, Ground p, Ground q) { // Distance along a-b to segment p-q.
    float rx = b.x - a.x, rz = b.z - a.z, sx = q.x - p.x, sz = q.z - p.z, den = rx * sz - rz * sx;
    if (fabsf(den) < 1e-9f)
        return INFINITY;
    float t = ((p.x - a.x) * sz - (p.z - a.z) * sx) / den, u = ((p.x - a.x) * rz - (p.z - a.z) * rx) / den;
    return t >= 0 && t <= 1 && u >= 0 && u <= 1 ? t * hypotf(rx, rz) : INFINITY;
}
static bool inside(const Fixture &o, Ground p) {
    Ground c[4];
    o.corners(c);
    for (int i = 0; i < 4; i++) {
        Ground a = c[i], b = c[(i + 1) % 4];
        if ((b.x - a.x) * (p.z - a.z) - (b.z - a.z) * (p.x - a.x) < 0)
            return false;
    }
    return true;
}
int main() {
    std::mt19937 random(7);
    auto pick = [&](float lo, float hi) { return lo + (hi - lo) * (random() % 100001) / 100000.f; };
    World w;
    std::vector<ObjectId> all;
    for (int i = 0; i < 300; i++)
        all.push_back(w.add(turnedBox(pick(-40, 40), pick(-40, 40), pick(.05f, i % 10 ? 3 : 30),
                                      pick(.05f, 2), i % 5 ? pick(-400, 400) : 0, 1, Solid | Opaque)));
    for (int n = 0; n < 3000; n++) {
        Ground a{pick(-45, 45), pick(-45, 45)}, b{pick(-45, 45), pick(-45, 45)};
        float best = INFINITY;
        for (auto id : all) {
            Ground c[4];
            w.get(id).corners(c);
            if (inside(w.get(id), a))
                best = 0;
            for (int i = 0; i < 4; i++)
                best = std::min(best, crossing(a, b, c[i], c[(i + 1) % 4]));
        }
        auto hit = w.trace(a.x, a.z, b.x, b.z, Opaque);
        assert(!hit.id == (best == INFINITY));
        assert(!hit.id || fabsf(hit.distance - best) < .01f);
        // Every object containing a point is visited exactly once.
        std::vector<int> seen(all.size() + 2);
        w.visit({a.x - 3, a.z - 2, a.x + 3, a.z + 2}, [&](ObjectId id, const Fixture &) { seen[id]++; });
        for (auto id : all) {
            assert(seen[id] <= 1);
            for (float u : {-3.f, 0.f, 3.f})
                for (float v : {-2.f, 0.f, 2.f})
                    assert(!inside(w.get(id), {a.x + u, a.z + v}) || seen[id]);
        }
    }
    for (auto id : all)
        w.remove(id);
    w.visit({-60, -60, 60, 60}, [](ObjectId, const Fixture &) { assert(false); });
    // A full-speed runner never enters a thin diagonal box and slides along it.
    for (int degrees = 5; degrees < 180; degrees += 10) {
        World t;
        auto id = t.add(turnedBox(0, 3, 12, .05f, degrees, 1, Solid));
        float x = 0, z = 0, vx = 0, vz = 4.6f;
        if (degrees > 60 && degrees < 120)
            x = -1, z = 3, vx = 4.6f, vz = 0;
        float side = t.get(id).local(x, z).z;
        for (int i = 0; i < 60; i++) {
            x += vx / 120, z += vz / 120;
            t.collide(x, z, vx, vz, .32f);
            float now = t.get(id).local(x, z).z;
            assert(now * side > 0 && fabsf(now) > .34f);
        }
    }
    // Diagonal storage follows the footprint instead of filling its bounding square.
    World d;
    d.add(turnedBox(100, 100, 120, .2f, 45, 1, Solid));
    assert(d.countChunks() < 20);
    // Placement: right angles stay on the fast path, walls refuse other angles.
    World p;
    auto table = placeAngled(p, Table, 0, 0, 30);
    assert(table && p.get(table).turned());
    assert(!placeAngled(p, Wall, 500, 500, 45));
    auto straight = placeAngled(p, Cabinet, 500, 0, -90);
    assert(straight && !p.get(straight).turned());
    assert(fabsf(p.get(straight).box.right - p.get(straight).box.x - .5f) < 1e-4f);
    assert(!placeAngled(p, Cabinet, 40, 20, 10));
    // Inside the bounding box of the table, outside the table itself.
    assert(place(p, Cabinet, 62, -52, 0, 10, 10));
    // A wide turned box whose front edge is lower, but which lies behind the small one.
    World o;
    auto wide = o.add(turnedBox(0, 0, 6, .2f, 45, 1, Solid));
    auto small = o.add({{-2, -.5f, -1.5f, 0}, 1, Solid});
    DrawOrder order;
    order.ids = {wide, small};
    order.sort(o);
    assert(order.ids[0] == wide && order.ids[1] == small);
}
