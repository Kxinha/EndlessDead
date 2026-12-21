#undef NDEBUG
#include "../src/actor_sight.h"
#include <cassert>
static void actorSight() {
    World w;
    ActorEyes player{0, 1.65f, 0, 0}, enemy{0, 1.65f, -4, 0};
    assert(seesActor(w, enemy, player) && !seesActor(w, player, enemy));
    player.yaw = 3.14159265f;
    assert(seesActor(w, player, enemy));
    assert(seesActor(w, player, {1, 1.65f, .08f, 0}));
    assert(!seesActor(w, player, {1, 1.65f, .1f, 0}));
    auto id = w.add({{-1, -2.2f, 1, -1.8f}, 1.2f, Solid});
    assert(seesActor(w, player, enemy));
    enemy.y = .75f;
    assert(!seesActor(w, player, enemy) && !seesActor(w, enemy, player));
    w.remove(id);
    assert(addWall(w, Wall, -200, -200, 200, -200));
    assert(!seesActor(w, player, enemy));
    auto pane = addWindow(w, 0, -200);
    assert(pane && seesActor(w, player, enemy));
    auto open = w.get(pane), closed = open;
    closed.flags |= Opaque;
    w.replace(pane, closed);
    assert(!seesActor(w, player, enemy) && !seesActor(w, enemy, player));
    w.replace(pane, open);
    assert(seesActor(w, player, enemy) && seesActor(w, enemy, player));
    player.y = .8f;
    assert(!seesActor(w, player, enemy));
    player.y = enemy.y = 2.3f;
    assert(!seesActor(w, player, enemy));
}
int main() {
    actorSight();
    World w;
    assert(w.countChunks() == 0 && !w.tileAt(-1, 0));
    w.setTile(-1, 0, 5);
    w.setTile(-32, 0, 8);
    w.setTile(-33, 0, 2);
    w.setTile(0, 0, 1);
    assert(w.countChunks() == 3 && w.tileAt(-1, 0) == 5 && w.tileAt(-32, 0) == 8 &&
           w.tileAt(-33, 0) == 2);
    auto table = w.add({{15.75f, -.3f, 17.25f, .45f}, .6f, Solid | Cutaway});
    assert(!w.unload(1, 0));
    int visits = 0;
    w.visit({-20, -20, 20, 20}, [&](ObjectId id, const Fixture &) {
        assert(id == table);
        ++visits;
    });
    assert(visits == 1);
    float x = 16.4f, z = -.45f, vx = 1, vz = 1;
    w.collide(x, z, vx, vz, .32f);
    assert(z < -.61f && vz == 0 && vx == 1);
    assert(w.clearSight(0, 0, 300, 0) && !w.clearSight(0, 0, 300.1f, 0));
    w.remove(table);
    assert(w.unload(1, 0));
    auto far = w.add({{299.8f, -1, 301, 1}, 2, Opaque | StopsShot});
    assert(w.trace(0, 0, 320, 0, StopsShot).id == far);
    assert(!w.clearSight(0, 0, 300, 0));
    auto glass = w.add({{19, -1, 19.05f, 1}, 1, Solid | StopsShot});
    assert(w.trace(0, 0, 300, 0, StopsShot).id == glass);
    assert(w.trace(0, 0, 300, 0, Opaque).id == far);
    w.remove(glass);
    w.replace(far, {{301, -1, 302, 1}, 2, Opaque | StopsShot});
    assert(!w.trace(0, 0, 330, 0, StopsShot).id);
    assert(w.clearSight(0, 0, 300, 0));
    auto wall = w.add({{-181, -181, -180, -180}, 1, Opaque});
    assert(w.trace(0, 0, -200, -200, Opaque).id == wall);
    assert(w.trace(-180.5f, 0, -180.5f, -220, Opaque).id == wall);
    assert(!w.trace(0, 0, 0, -300, Opaque).id);
}
