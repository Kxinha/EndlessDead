#include "props.h"
#include "room.h"

// Walls and furniture are 3D boxes now (src/props.cpp). Only the floors are baked, once per map.
void Room::closeDecor() {
    for (auto &tex : flooring) {
        if (tex.id)
            UnloadTexture(tex);
        tex = {};
    }
}
// Marks which faces of the masonry look outdoors: lawn, paving or no floor in front of them.
void Room::loadDecor() {
    closeDecor();
    for (int n = 0; n <= int(world.stairs[1] != 0); ++n) {
        flooring[n] = makeFloor(world.levels[n]);
        world.visit(world.levels[n], [&](ObjectId id, const Fixture &o) {
            if (!isWall(o.piece) && o.piece != Jamb + 1 && o.piece != Door + 1 && o.piece != Pane + 1)
                return;
            auto outdoor = [&](float x, float z) {
                int tone = world.tileAt(int(floorf(x / World::tile)), int(floorf(z / World::tile)));
                return !tone || tone == Lawn || tone == Paving || !(x > world.levels[n].x && x < world.levels[n].right &&
                                                                    z > world.levels[n].z && z < world.levels[n].front);
            };
            auto m = o.center();
            // Two steps away, so a doormat in front of the door does not count as indoors.
            bool x = outdoor(o.box.right + .2f, m.z) || outdoor(o.box.right + .8f, m.z);
            bool z = outdoor(m.x, o.box.front + .2f) || outdoor(m.x, o.box.front + .8f);
            world.setVisual(id, uint16_t((o.visual & 255) | (x ? OutdoorX : 0) | (z ? OutdoorZ : 0)));
        });
    }
}
