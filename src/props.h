#pragma once
#include "build.h"

// Bits of Fixture::visual for walls, openings and jambs: the +X or +Z face looks outdoors. The low byte of
// an opening keeps the kind of its wall plus one.
enum : uint16_t { OutdoorX = 256, OutdoorZ = 512 };
// 3D shapes of walls, openings and furniture, made of boxes. Draws with the vision's solid shader
// active: each vertex carries the ground point whose visibility lights it (see shaders/solid.glsl).
// What every piece of one frame shares. texture: the explored memory of the vision, read by the shader.
struct Pass {
    unsigned texture;
};
float modelHeightOf(const Fixture &o, float height);
// cut: highest point drawn in metres. glass: only the glass parts, otherwise only the rest.
void drawFixture(const Fixture &o, float cut, bool glass, Pass pass);
// Plain box for tests, lit by the same rules.
void drawBlock(Box b, float y0, float y1, unsigned color, Pass pass);
