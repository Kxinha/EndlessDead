#pragma once
#include "build.h"
#include "joints.h"
#include "paints.h"
#include <vector>

// Bits of Fixture::visual for walls, openings and jambs: the +X or +Z face looks outdoors. The two low bits of
// an opening keep the kind of its wall plus one, bit 2 marks a sash window. Furniture: the low byte
// picks its colours among the variants of its kind. The high byte selects a showroom wood sample.
enum : uint16_t { OutdoorX = 256, OutdoorZ = 512 };
// One corner, as the graphics card reads it. u and v: the ground point whose visibility lights it (see
// shaders/solid.glsl). The alpha of the colour is the material.
struct Vertex {
    float x, y, z, u, v, nx, ny, nz;
    unsigned char color[4];
};
using Faces = std::vector<Vertex>; // Quads: four corners each.
// 3D shapes of walls, openings and furniture, made of boxes and octagons. Nothing here draws: the faces go to the
// list of the pass, on any thread, and src/solids.cpp sends them to the card.
// Shared by every piece in a frame. The eyes determine which side lights the top of a solid.
struct Pass {
    Faces *out = nullptr;
    float eyeX = 0, eyeZ = 0;
    Timber timber = houseTimber(0);
    unsigned curtain = curtainColor(0), stone = sillStone(0);
    const Joint *joints = nullptr; // Of this wall or opening.
    int jointCount = 0;
    const Skirt *skirts = nullptr; // Of this wall or window.
    int skirtCount = 0;
    bool bare = false; // Leave out the wall around a door or window: the cutaway drew a stub instead.
    bool tower = false; // A tall building: flush doors, metal windows.
    uint8_t cladding = 0; // Of the walls outdoors.
};
// Both fronts meet opaque neighbours. Look just beyond the inside corner, in the open aisle.
inline Ground cornerAisle(const Fixture &o) {
    bool west = o.turn == 0 || o.turn == 3;
    bool north = o.turn == 0 || o.turn == 1;
    return {west ? o.box.right + .15f : o.box.x - .15f, north ? o.box.front + .15f : o.box.z - .15f};
}
// The only thing the shape takes from the eyes: while it stays the same, so do the faces of the piece.
int eyeSide(const Fixture &o, Pass pass);
float modelHeightOf(const Fixture &o, float height);
// cut: highest point drawn in metres. glass: only the glass parts, otherwise only the rest.
void drawFixture(const Fixture &o, float cut, bool glass, Pass pass);
void drawSwitch(Ground center, bool turned, bool on, Pass pass);
// Plain box for tests, lit by the same rules.
void drawBlock(Box b, float y0, float y1, unsigned color, Pass pass, bool solid = true);
