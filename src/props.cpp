#include "props.h"
#include "raylib.h"
#include "rlgl.h"

namespace {
// The visible faces sample the floor this far outside them, where the shadow mask ends.
constexpr float probe = .06f;
// A box in the model axes of a piece: u across the width, v from the back (0) to the front (1), y as a
// fraction of the catalog height. Colour zero uses the piece colour.
struct Part {
    float u0, v0, u1, v1, y0, y1;
    unsigned color = 0;
    bool glass = false;
};
constexpr unsigned dark = 0x2a2624, white = 0xeeeeea, steel = 0x9aa2a6, wood = 0x7a5638, cap = 0x4a4642;
struct Assembly { // Parts of one piece.
    Kind kind;
    Part parts[8];
    int count;
};
// One line per piece that is more than a plain box. Heights are fractions of the catalog height.
const Assembly models[] = {
    {Table, {{0, 0, 1, 1, .94f, 1}, {.03f, .05f, .07f, .12f, 0, .94f}, {.93f, .05f, .97f, .12f, 0, .94f},
             {.03f, .88f, .07f, .95f, 0, .94f}, {.93f, .88f, .97f, .95f, 0, .94f}}, 5},
    {Dining, {{0, 0, 1, 1, .94f, 1}, {.03f, .05f, .07f, .12f, 0, .94f}, {.93f, .05f, .97f, .12f, 0, .94f},
              {.03f, .88f, .07f, .95f, 0, .94f}, {.93f, .88f, .97f, .95f, 0, .94f}}, 5},
    {Desk, {{0, 0, 1, 1, .94f, 1}, {0, .05f, .04f, .95f, 0, .94f}, {.62f, .05f, 1, .95f, 0, .94f, 0x9a7656}}, 3},
    {Coffee, {{0, 0, 1, 1, .85f, 1}, {.04f, .1f, .96f, .9f, 0, .85f, wood}}, 2},
    {Couch, {{0, .2f, 1, 1, 0, .5f}, {0, 0, 1, .25f, 0, 1}, {0, .2f, .08f, 1, 0, .7f}, {.92f, .2f, 1, 1, 0, .7f},
             {.09f, .26f, .91f, .98f, .5f, .58f, 0x6d808e}}, 5},
    {Armchair, {{0, .2f, 1, 1, 0, .5f}, {0, 0, 1, .25f, 0, 1}, {0, .2f, .15f, 1, 0, .7f},
                {.85f, .2f, 1, 1, 0, .7f}}, 4},
    {Television, {{0, 0, 1, 1, 0, .46f}, {.45f, .4f, .55f, .55f, .46f, .52f, dark},
                  {.1f, .42f, .9f, .52f, .52f, 1, 0x141618}}, 3},
    {Fern, {{.28f, .28f, .72f, .72f, 0, .35f, 0x9a5a3a}, {.05f, .05f, .95f, .95f, .35f, 1}}, 2},
    {Bed, {{0, 0, 1, 1, 0, .3f, wood}, {.02f, .05f, .98f, 1, .3f, .55f}, {.08f, .08f, .92f, .22f, .55f, .63f, white},
           {.02f, .36f, .98f, 1, .55f, .6f, 0x5a7896}, {0, 0, 1, .05f, 0, 1, wood}}, 5},
    {Single, {{0, 0, 1, 1, 0, .3f, wood}, {.03f, .05f, .97f, 1, .3f, .55f}, {.1f, .08f, .9f, .22f, .55f, .63f, white},
              {.03f, .36f, .97f, 1, .55f, .6f, 0x8a4a4a}, {0, 0, 1, .05f, 0, 1, wood}}, 5},
    {Nightstand, {{0, 0, 1, 1, 0, 1}, {.35f, .3f, .65f, .6f, 1, 1.15f, dark}, {.25f, .2f, .75f, .7f, 1.15f, 1.6f, 0xe8dcb8}}, 3},
    {Chair, {{0, 0, 1, 1, .5f, .55f}, {.05f, .05f, .15f, .15f, 0, .5f}, {.85f, .05f, .95f, .15f, 0, .5f},
             {.05f, .85f, .15f, .95f, 0, .5f}, {.85f, .85f, .95f, .95f, 0, .5f}, {0, 0, 1, .1f, .55f, 1}}, 6},
    {Stool, {{0, 0, 1, 1, .9f, 1}, {.4f, .4f, .6f, .6f, 0, .9f, dark}}, 2},
    {Sink, {{0, 0, 1, 1, 0, .95f}, {0, 0, 1, 1, .95f, 1, 0x6a6e70}, {.3f, .15f, .7f, .75f, 1, 1.01f, steel}}, 3},
    {Stove, {{0, 0, 1, 1, 0, .97f}, {0, 0, 1, 1, .97f, 1, dark}, {0, 0, 1, .12f, 1, 1.15f, dark}}, 3},
    {Counter, {{0, 0, 1, 1, 0, .95f}, {0, 0, 1, 1, .95f, 1, 0x6a6e70}}, 2},
    {Island, {{0, 0, 1, 1, 0, .95f}, {0, 0, 1, 1, .95f, 1, 0x6a6e70}}, 2},
    {Tub, {{0, 0, 1, 1, 0, 1}, {.06f, .1f, .94f, .9f, 1, 1.01f, 0xb8ccd6}}, 2},
    {Basin, {{.1f, .2f, .9f, 1, 0, .8f, 0xb0a890}, {0, 0, 1, 1, .8f, 1}, {.2f, .3f, .8f, .8f, 1, 1.01f, 0xb8ccd6}}, 3},
    {Toilet, {{.05f, 0, .95f, .28f, 0, 1}, {.15f, .28f, .85f, 1, 0, .5f}}, 2},
    {Bench, {{0, 0, 1, 1, .93f, 1}, {.02f, .05f, .06f, .95f, 0, .93f, wood}, {.94f, .05f, .98f, .95f, 0, .93f, wood},
             {.06f, .05f, .94f, .95f, .15f, .2f, wood}}, 4},
    {Rack, {{0, 0, .04f, 1, 0, 1, dark}, {.96f, 0, 1, 1, 0, 1, dark}, {0, 0, 1, 1, .05f, .08f}, {0, 0, 1, 1, .35f, .38f},
            {0, 0, 1, 1, .65f, .68f}, {0, 0, 1, 1, .96f, 1}}, 6},
    {FloorLamp, {{.2f, .2f, .8f, .8f, 0, .03f}, {.45f, .45f, .55f, .55f, .03f, .8f}, {.05f, .05f, .95f, .95f, .8f, 1, 0xe8dcb8}}, 3},
    {Flowers, {{0, 0, 1, 1, 0, .6f}, {.06f, .1f, .94f, .9f, .6f, 1, 0x5f7f45}, {.2f, .3f, .4f, .7f, 1, 1.15f, 0xc88a5a},
               {.6f, .25f, .8f, .65f, 1, 1.1f, 0xd8c070}}, 4},
    {Laundry, {{0, 0, 1, 1, 0, 1}, {.08f, .08f, .92f, .92f, 1, 1.01f, 0x8a7a5a}}, 2},
    {Bin, {{0, 0, 1, 1, 0, 1}, {.1f, .1f, .9f, .9f, 1, 1.01f, dark}}, 2},
};
const Assembly *modelOf(int kind) {
    for (const Assembly &m : models)
        if (m.kind == kind)
            return &m;
    return nullptr;
}
unsigned char channel(unsigned c, int shift, float shade) {
    return (unsigned char)std::min(255.f, float((c >> shift) & 255) * shade);
}
// Four ground corners in ring order (clockwise on screen) and two heights. Only the faces that turn
// towards the camera, at +x +z, are drawn: the others never show. push: how far a top face looks for
// open floor towards the eye, for tops that sit on a shadow core. eyeward: the sides do the same from
// their own foot instead of looking just outside, for low pieces that cast no shadow. Their back
// against a wall would otherwise read the wall and turn black when the wall is cut down.
void prism(const Ground ring[4], float y0, float y1, unsigned color, unsigned top, float push, Pass pass,
           unsigned xColor = 0, unsigned zColor = 0, bool eyeward = false) {
    const unsigned char reach = (unsigned char)(255 - std::clamp(int(push * 100), 0, 254));
    if (y1 <= y0)
        return;
    rlCheckRenderBatchLimit(16);
    rlSetTexture(pass.texture);
    rlBegin(RL_QUADS);
    for (int i = 0; i < 4; i++) {
        Ground a = ring[i], b = ring[(i + 1) % 4];
        float dx = b.x - a.x, dz = b.z - a.z, len = hypotf(dx, dz);
        if (len < 1e-5f)
            continue;
        float nx = dz / len, nz = -dx / len;
        if (nx + nz <= .001f)
            continue;
        float shade = .7f + .1f * nx - .1f * nz;
        unsigned c = nx > .7f && xColor ? xColor : nz > .7f && zColor ? zColor : color;
        rlColor4ub(channel(c, 16, shade), channel(c, 8, shade), channel(c, 0, shade), eyeward ? reach : 255);
        float ox = eyeward ? 0 : nx * probe, oz = eyeward ? 0 : nz * probe;
        rlTexCoord2f(a.x + ox, a.z + oz);
        rlVertex3f(a.x, y0, a.z);
        rlTexCoord2f(b.x + ox, b.z + oz);
        rlVertex3f(b.x, y0, b.z);
        rlTexCoord2f(b.x + ox, b.z + oz);
        rlVertex3f(b.x, y1, b.z);
        rlTexCoord2f(a.x + ox, a.z + oz);
        rlVertex3f(a.x, y1, a.z);
    }
    unsigned t = top ? top : color;
    rlColor4ub(channel(t, 16, 1), channel(t, 8, 1), channel(t, 0, 1), reach);
    for (int i = 0; i < 4; i++) {
        rlTexCoord2f(ring[i].x, ring[i].z);
        rlVertex3f(ring[i].x, y1, ring[i].z);
    }
    rlEnd();
}
// Only the top, for openings in the floor.
void flat(const Ground ring[4], float y, unsigned color, Pass pass) {
    rlCheckRenderBatchLimit(4);
    rlSetTexture(pass.texture);
    rlBegin(RL_QUADS);
    rlColor4ub(channel(color, 16, 1), channel(color, 8, 1), channel(color, 0, 1), 255);
    for (int i = 0; i < 4; i++) {
        rlTexCoord2f(ring[i].x, ring[i].z);
        rlVertex3f(ring[i].x, y, ring[i].z);
    }
    rlEnd();
}
// Model axes to the ground, for straight pieces in quarter turns and for free angles.
Ground toGround(const Fixture &o, float u, float v) {
    if (o.turned()) {
        auto m = o.center();
        auto p = o.outward((u - .5f) * 2 * o.halfW, (v - .5f) * 2 * o.halfD);
        return {m.x + p.x, m.z + p.z};
    }
    float fx = u, fz = v;
    switch (o.turn & 3) {
    case 1: fx = 1 - v, fz = u; break;
    case 2: fx = 1 - u, fz = 1 - v; break;
    case 3: fx = v, fz = 1 - u; break;
    }
    const Box &b = o.box;
    return {b.x + (b.right - b.x) * fx, b.z + (b.front - b.z) * fz};
}
void part(const Fixture &o, float u0, float v0, float u1, float v1, float y0, float y1, unsigned color,
          unsigned top, float cut, float push, Pass pass, unsigned xColor = 0, unsigned zColor = 0,
          bool eyeward = false) {
    Ground ring[4] = {toGround(o, u0, v0), toGround(o, u1, v0), toGround(o, u1, v1), toGround(o, u0, v1)};
    // Quarter turns keep the ring order. Re-order it by area sign in case a mapping mirrors it.
    float area = 0;
    for (int i = 0; i < 4; i++)
        area += ring[i].x * ring[(i + 1) % 4].z - ring[(i + 1) % 4].x * ring[i].z;
    if (area < 0)
        std::swap(ring[1], ring[3]);
    bool clipped = y1 > cut;
    prism(ring, y0, std::min(y1, cut), color, clipped ? cap : top, push, pass, xColor, zColor, eyeward);
}
} // namespace

float modelHeightOf(const Fixture &o, float height) {
    if (const Assembly *model = modelOf(o.piece - 1)) {
        float scale = 1;
        for (int i = 0; i < model->count; ++i)
            scale = std::max(scale, model->parts[i].y1);
        return height * scale;
    }
    return height;
}

void drawBlock(Box b, float y0, float y1, unsigned color, Pass pass) {
    Ground ring[4] = {{b.x, b.z}, {b.right, b.z}, {b.right, b.front}, {b.x, b.front}};
    prism(ring, y0, y1, color, 0, 0, pass);
}
void drawFixture(const Fixture &o, float cut, bool glass, Pass pass) {
    if (!o.piece)
        return;
    const int kind = o.piece - 1;
    const Piece &p = catalog[kind];
    const float h = p.height * .01f, wallTop = ceilingCm * .01f;
    // Walls and the frames of their openings: brick outside a facade, plaster everywhere else.
    const int wall = (o.visual & 255) ? (o.visual & 255) - 1 : kind;
    const unsigned plaster = catalog[Wall].color;
    const unsigned xFace = wall == Facade && o.visual & OutdoorX ? catalog[Facade].color : plaster;
    const unsigned zFace = wall == Facade && o.visual & OutdoorZ ? catalog[Facade].color : plaster;
    // Tops of opaque pieces sit on their own shadow core: look past it, towards the eye.
    float thin = std::min(o.box.right - o.box.x, o.box.front - o.box.z);
    const bool opaque = o.flags & Opaque;
    float push = (o.turned() ? 2 * std::max(o.halfW, o.halfD) : opaque ? thin : std::max(thin, .3f)) + probe;
    auto box = [&](float u0, float v0, float u1, float v1, float y0, float y1, unsigned color, unsigned top = 0) {
        part(o, u0, v0, u1, v1, y0, y1, color, top, cut, push, pass, 0, 0, !opaque);
    };
    auto masonry = [&](float u0, float v0, float u1, float v1, float y0, float y1, unsigned top) {
        part(o, u0, v0, u1, v1, y0, y1, plaster, top, cut, push, pass, xFace, zFace);
    };
    if (kind == Pane) { // Sill, glass and lintel, as thick as the wall.
        if (glass)
            box(0, .42f, 1, .58f, grid::sillCm * .01f, grid::windowTopCm * .01f, 0xa8c8d8);
        else {
            masonry(0, 0, 1, 1, 0, grid::sillCm * .01f, 0xe8e2d6);
            masonry(0, 0, 1, 1, grid::windowTopCm * .01f, wallTop, cap);
        }
        return;
    }
    if (glass)
        return;
    if (kind == Door) {
        // The lintel stays. Open, the leaf swings a quarter turn around its first edge.
        Fixture straight = o;
        straight.turn = o.turn ? 1 : 0;
        float wide = o.turn ? o.box.front - o.box.z : o.box.right - o.box.x;
        float deep = o.turn ? o.box.right - o.box.x : o.box.front - o.box.z;
        auto leaf = [&](float u0, float v0, float u1, float v1) {
            part(straight, u0, v0, u1, v1, 0, grid::doorCm * .01f, p.color, 0, cut, 0, pass);
        };
        part(o, 0, 0, 1, 1, grid::doorCm * .01f, wallTop, plaster, cap, cut, push, pass, xFace, zFace);
        if (o.flags & Solid)
            leaf(0, .15f, 1, .85f);
        else {
            float t = .04f / wide, reach = wide / deep;
            leaf(0, .5f, t, .5f + reach);
        }
        return;
    }
    if (kind == Stairs) {
        // Keep the opening within its footprint. Deep geometry would show through
        // the single-sided floor. Dark stringers and a lit lip separate each tread.
        auto strip = [&](float u0, float v0, float u1, float v1, float y, unsigned tone) {
            Ground ring[4] = {toGround(o, u0, v0), toGround(o, u1, v0), toGround(o, u1, v1), toGround(o, u0, v1)};
            flat(ring, y, tone, pass);
        };
        strip(0, 0, 1, 1, 0, 0x271e19);
        for (int k = 0; k < 10; k++) {
            float front = 1 - k * .1f;
            unsigned depth = 0x0d0b08 * unsigned(k);
            strip(.05f, front - .087f, .95f, front - .014f, .003f, 0x997956 - depth);
            strip(.05f, front - .014f, .95f, front, .003f, 0xc6a17a - depth);
        }
        return;
    }
    if (kind == Steps) { // The same flight going up towards the back.
        for (int k = 0; k < 10; k++)
            box(0, 1 - (k + 1) * .1f, 1, 1 - k * .1f, 0, (k + 1) * .27f, 0x6a5848, 0x8a7258);
        return;
    }
    if (isWall(o.piece) || kind == Jamb || kind == Column) {
        if (kind == Column)
            box(0, 0, 1, 1, 0, h, p.color, cap);
        else
            masonry(0, 0, 1, 1, 0, h, cap);
        return;
    }
    if (const Assembly *m = modelOf(kind)) {
        for (int i = 0; i < m->count; i++) {
            const Part &q = m->parts[i];
            unsigned c = q.color ? q.color : p.color;
            box(q.u0, q.v0, q.u1, q.v1, q.y0 * h, q.y1 * h, c);
        }
        return;
    }
    // Plain cabinets and boxes: body and a slightly darker top.
    unsigned top = ((p.color >> 1) & 0x7f7f7f) + ((p.color >> 2) & 0x3f3f3f) + 0x101010;
    box(0, 0, 1, 1, 0, h, p.color, top);
}
