#pragma once
#include "build.h"
#include "paints.h"

// Bits of Fixture::visual for walls, openings and jambs: the +X or +Z face looks outdoors. The two low bits of
// an opening keep the kind of its wall plus one, the other bits are reserved. Furniture: the low byte
// picks its colours among the variants of its kind (see readScene and the palettes in props.cpp).
enum : uint16_t { OutdoorX = 256, OutdoorZ = 512 };
// 3D shapes of walls, openings and furniture, made of boxes and octagons. Draws with the vision's solid
// shader active: each vertex carries the ground point whose visibility lights it (see shaders/solid.glsl).
struct Timber {
    unsigned body, trim;
};
// Every wooden part shares the same stain. Trim stays dark even in a light oak house.
inline Timber houseTimber(unsigned style) {
    constexpr Timber finishes[] = {
        {0xb88a5c, 0x583923}, {0x95613f, 0x492c1c}, {0x805739, 0x40291d},
        {0xc3996a, 0x59402a}, {0xa16b49, 0x503123}, {0x976f4b, 0x473122}
    };
    return finishes[style % 6];
}
// Shared by every piece in a frame. The eyes determine which side lights the top of a solid.
struct Pass {
    unsigned texture;
    float eyeX = 0, eyeZ = 0;
    Timber timber = houseTimber(0);
};
float modelHeightOf(const Fixture &o, float height);
// cut: highest point drawn in metres. glass: only the glass parts, otherwise only the rest.
void drawFixture(const Fixture &o, float cut, bool glass, Pass pass);
// Plain box for tests, lit by the same rules.
void drawBlock(Box b, float y0, float y1, unsigned color, Pass pass);
