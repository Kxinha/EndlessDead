#pragma once
#include "build.h"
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
};
float modelHeightOf(const Fixture &o, float height);
// cut: highest point drawn in metres. glass: only the glass parts, otherwise only the rest.
void drawFixture(const Fixture &o, float cut, bool glass, Pass pass);
// Plain box for tests, lit by the same rules.
void drawBlock(Box b, float y0, float y1, unsigned color, Pass pass, bool solid = true);
