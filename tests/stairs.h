#pragma once
#include "../src/simulation.h"
#include <cassert>

// Walks along a flight from its landing on a floor, down or up, until the body leaves the stairs on the other
// one. The height of the feet never jumps, also where the floor changes.
inline void takeStairs(Simulation &game, int floor, bool down) {
    auto &world = game.world;
    const int to = down ? game.world.below(floor) : game.world.above(floor);
    const Fixture &from = world.get(down ? world.down[floor] : world.up[floor]);
    Ground at = landing(from);
    // The body leaves the landing along local -Z of the piece: towards -Z, +X, +Z or -X.
    const Ground ways[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    Ground way = ways[from.turn & 3];
    game.start(at.x, at.z, atan2f(way.x, way.z) * 180 / pi);
    assert(world.level == floor && game.player.lift == 0);
    Command walk;
    walk.x = way.x;
    walk.z = way.z;
    walk.aim = atan2f(way.x, way.z) * 180 / pi;
    auto height = [&] { return game.player.lift + flightRise * world.heights[world.level]; };
    float before = height();
    bool on = false;
    for (int i = 0; i < 120 * 8; ++i) {
        game.step(walk);
        assert(fabsf(height() - before) < .05f && game.check().empty());
        before = height();
        on |= game.player.lift != 0;
        if (on && game.player.lift == 0)
            break;
    }
    assert(on && world.level == to && game.player.lift == 0);
}
