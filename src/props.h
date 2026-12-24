#pragma once
#include "build.h"
#include "joints.h"
#include "paints.h"

// Bits of Fixture::visual for walls, openings and jambs: the +X or +Z face looks outdoors. The two low bits of
// an opening keep the kind of its wall plus one, bit 2 marks a sash window. Furniture: the low byte
// picks its colours among the variants of its kind. The high byte selects a showroom wood sample.
enum : uint16_t { OutdoorX = 256, OutdoorZ = 512 };
// 3D shapes of walls, openings and furniture, made of boxes and octagons. Draws with the vision's solid
// shader active: each vertex carries the ground point whose visibility lights it (see shaders/solid.glsl).
// Shared by every piece in a frame. The eyes determine which side lights the top of a solid.
struct Pass {
    unsigned texture;
    float eyeX = 0, eyeZ = 0;
    Timber timber = houseTimber(0);
    unsigned curtain = curtainColor(0), stone = sillStone(0);
    const Joint *joints = nullptr; // Of this wall or opening.
    int jointCount = 0;
    bool bare = false; // Leave out the wall around a door or window: the cutaway drew a stub instead.
};
// Both fronts meet opaque neighbours. Look just beyond the inside corner, in the open aisle.
inline Ground cornerAisle(const Fixture &o) {
    bool west = o.turn == 0 || o.turn == 3;
    bool north = o.turn == 0 || o.turn == 1;
    return {west ? o.box.right + .15f : o.box.x - .15f, north ? o.box.front + .15f : o.box.z - .15f};
}
float modelHeightOf(const Fixture &o, float height);
// cut: highest point drawn in metres. glass: only the glass parts, otherwise only the rest.
void drawFixture(const Fixture &o, float cut, bool glass, Pass pass);
void drawSwitch(Ground center, bool turned, bool on, Pass pass);
void drawWallBehind(const World &world, const Fixture &o, Pass pass);
// Plain box for tests, lit by the same rules.
void drawBlock(Box b, float y0, float y1, unsigned color, Pass pass, bool solid = true);
