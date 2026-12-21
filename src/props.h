#pragma once
#include "build.h"
#include "paints.h"

// Bits of Fixture::visual for walls, openings and jambs: the +X or +Z face looks outdoors. The two low bits of
// an opening keep the kind of its wall plus one, the next three the leaf of a door. Furniture: the low byte
// picks its colours among the variants of its kind (see readScene and the palettes in props.cpp).
enum : uint16_t { OutdoorX = 256, OutdoorZ = 512 };
// 3D shapes of walls, openings and furniture, made of boxes and octagons. Draws with the vision's solid
// shader active: each vertex carries the ground point whose visibility lights it (see shaders/solid.glsl).
// What every piece of one frame shares. texture: the explored memory of the vision, read by the shader.
// eye: where the character looks from. The top of a solid piece is lit by the floor on that side of it.
struct Pass {
    unsigned texture;
    float eyeX = 0, eyeZ = 0;
};
float modelHeightOf(const Fixture &o, float height);
// cut: highest point drawn in metres. glass: only the glass parts, otherwise only the rest.
void drawFixture(const Fixture &o, float cut, bool glass, Pass pass);
// Plain box for tests, lit by the same rules.
void drawBlock(Box b, float y0, float y1, unsigned color, Pass pass);
