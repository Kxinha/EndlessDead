#include "props.h"
#include "raylib.h"
#include "rlgl.h"

namespace {
// The visible faces of solid pieces sample the floor this far outside them, where the shadow mask ends.
constexpr float probe = .06f;
constexpr unsigned cap = 0x4a4642, dark = 0x2a2624, steel = 0xb4b8ba, brass = 0xb8964a;
// Colour slots of a part, resolved by the variant of the piece. Anything else is 0xRRGGBB.
enum : unsigned { Main = 1, Second, Third, Handle };
struct Variant {
    unsigned main, second = 0, third = 0;
};
struct Palette {
    Kind kind;
    Variant variants[8];
    int count;
};
constexpr unsigned oak = 0xa98058, light = 0xc9a77a, walnut = 0x6b4a33, cherry = 0x8e5238, pine = 0xc49a62,
                   ebony = 0x3a302a, whitePaint = 0xe4e0d8, greyPaint = 0x8c908e, sagePaint = 0x9aa58c,
                   navyPaint = 0x3e4c62;
// Woods and paints of cabinets, tables and drawers: second is the handle, third the top.
#define CASES {oak, brass}, {walnut, brass}, {light, steel}, {whitePaint, steel}, {ebony, steel}, \
              {greyPaint, steel}, {cherry, brass}, {sagePaint, brass}
const Palette palettes[] = {
    {Table, {{oak, oak}, {walnut, walnut}, {light, whitePaint}, {whitePaint, light}, {ebony, ebony}, {pine, pine},
             {cherry, cherry}}, 7},
    {Dining, {{oak, oak}, {walnut, walnut}, {light, whitePaint}, {whitePaint, light}, {ebony, ebony}, {pine, pine},
              {cherry, cherry}}, 7},
    {Cabinet, {CASES}, 8},
    {Couch, {{0x4a5a6c, 0x56687c, ebony}, {0x6a6e48, 0x787c54, oak}, {0xb8a88a, 0xc8b89a, walnut},
             {0x4a4a4e, 0x58585c, ebony}, {0x6e2e34, 0x7c383e, walnut}, {0x2e6468, 0x387478, oak},
             {0x7a4a2e, 0x86543a, ebony}, {0xa8a8a4, 0xb6b6b2, light}}, 8},
    {Armchair, {{0x7c5d4e, 0x886858, walnut}, {0xc0963a, 0xcca448, ebony}, {0x4a5a6c, 0x56687c, oak},
                {0x6a6e48, 0x787c54, walnut}, {0xa0583a, 0xac6444, ebony}, {0xd0c6b0, 0xdcd2bc, light}}, 6},
    {Coffee, {{walnut, ebony}, {oak, oak}, {light, whitePaint}, {ebony, steel}, {whitePaint, light}}, 5},
    {Shelf, {{oak}, {walnut}, {whitePaint}, {ebony}, {pine}, {greyPaint}}, 6},
    {Fern, {{0xb4643c, 0x4f7a43}, {0xe8e4dc, 0x5a8a4a}, {0x2e2e30, 0x3e6a3a}, {0x5a7896, 0x6a9a52},
            {0xc8b89a, 0x4a7040}}, 5},
    {Bed, {{oak, 0x5a7896, 0xeeeeea}, {walnut, 0xd8d4c8, 0xeeeeea}, {0x8a8a8e, 0x8a4a4a, 0xe8e4dc},
           {whitePaint, 0x6a8a6a, 0xf0eee8}, {ebony, 0xc8b89a, 0xeeeeea}, {0x4a5a6c, 0xe0d6c0, 0xf4f2ec},
           {pine, 0xd8c070, 0xeeeeea}, {cherry, 0x9a9a9c, 0xeeeeea}}, 8},
    {Single, {{pine, 0x8a4a4a, 0xeeeeea}, {whitePaint, 0x5a7896, 0xeeeeea}, {oak, 0x6a8a6a, 0xeeeeea},
              {0x5a7896, 0xd8c070, 0xeeeeea}, {walnut, 0xc89a92, 0xf0eee8}, {greyPaint, 0x4a5a6c, 0xeeeeea}}, 6},
    {Wardrobe, {CASES}, 8},
    {Nightstand, {{oak, brass, 0xe8dcb8}, {walnut, brass, 0xf0eadc}, {whitePaint, steel, 0xd8c8a8},
                  {ebony, steel, 0xe8dcb8}, {light, brass, 0xc0963a}, {cherry, brass, 0xf0eadc}}, 6},
    {Desk, {CASES}, 8},
    {Chair, {{oak, oak}, {walnut, 0x6e2e34}, {ebony, 0x4a4a4e}, {whitePaint, light}, {pine, 0x5a7896},
             {0x9a3a30, 0x9a3a30}}, 6},
    // Kitchen and bathroom cabinets: fronts, handle, worktop.
    {Sink, {{0xe8e6e0, steel, 0xd8d6d0}, {0x5a6a5a, brass, 0x2c2c2e}, {oak, steel, 0xd8d6d0}, {0x3e4c62, brass, 0xe4e2dc},
            {0x8c908e, steel, 0xa07850}, {walnut, steel, 0x2c2c2e}, {0xd8d0c0, brass, 0x8a8a86}}, 7},
    {Counter, {{0xe8e6e0, steel, 0xd8d6d0}, {0x5a6a5a, brass, 0x2c2c2e}, {oak, steel, 0xd8d6d0}, {0x3e4c62, brass, 0xe4e2dc},
               {0x8c908e, steel, 0xa07850}, {walnut, steel, 0x2c2c2e}, {0xd8d0c0, brass, 0x8a8a86}}, 7},
    {Island, {{0xe8e6e0, steel, 0xd8d6d0}, {0x5a6a5a, brass, 0x2c2c2e}, {oak, steel, 0xd8d6d0}, {0x3e4c62, brass, 0xe4e2dc},
              {0x8c908e, steel, 0xa07850}, {walnut, steel, 0x2c2c2e}, {0xd8d0c0, brass, 0x8a8a86}}, 7},
    {Tub, {{0xfafaf8}}, 1},
    {Toilet, {{0xfafaf8, 0xf3f4f3}}, 1},
    {Basin, {{oak, steel}, {whitePaint, steel}, {walnut, brass}, {0x3e4c62, brass}, {greyPaint, steel}}, 5},
    {Bench, {{oak, 0x5a5e60}, {pine, 0x3a4a5a}, {0x9a7a52, 0x6a2e2a}}, 3},
    {Rack, {{0x6a7072}, {0x2e3032}, {0x3a5a7a}, {0xa8aca8}}, 4},
    {Crate, {{0x9a7a52}, {0xb89a68}, {0x7a6040}}, 3},
    {Hedge, {{0x3f6a36}, {0x4a7a3a}, {0x35602e}}, 3},
    {Flowers, {{0x6a4a34, 0x5f7f45, 0xc84a4a}, {0x6a4a34, 0x5a7a40, 0xd8c070}, {0x8a8a86, 0x5f7f45, 0xb87ab8},
               {0x6a4a34, 0x4f7040, 0xe8e8e0}, {0xa86d52, 0x5f7f45, 0xe08a4a}}, 5},
    {FloorLamp, {{0x2e2c2a, 0xe8dcb8}, {brass, 0xf0eadc}, {0xe0e0dc, 0xd8c8a8}, {0x2e2c2a, 0x3a3836},
                 {0x8a8f8c, 0xc0963a}}, 5},
    {Console, {CASES}, 8},
    {Stool, {{oak, 0x2e2c2a}, {0x2e2c2a, 0x8a8f8c}, {0x9a3a30, steel}, {whitePaint, light}}, 4},
    {SideTable, {{walnut, walnut}, {oak, oak}, {whitePaint, light}, {ebony, brass}, {light, light}}, 5},
    {Laundry, {{0xb8a078}, {0xa8a8a4}, {0xe8e4dc}, {0x5a7896}}, 4},
    {Dresser, {CASES}, 8},
    {ToolChest, {{0xa83a32, steel}, {0x2e4a7a, steel}, {0x2e3032, steel}}, 3},
};
#undef CASES
const Palette *paletteOf(int kind) {
    switch (kind) {
    case Wardrobe4: case Wardrobe6: kind = Wardrobe; break;
    case Couch2: case Couch4: kind = Couch; break;
    case UpperSink: kind = Sink; break;
    case CounterCorner: case UpperCorner: case UpperCounter: kind = Counter; break;
    case DoubleBasin: case BathCounter: case UpperBasin: kind = Basin; break;
    case Shelves: kind = Shelf; break;
    case OvalCoffee: kind = Coffee; break;
    case SquareSide: kind = SideTable; break;
    }
    for (const Palette &p : palettes)
        if (p.kind == kind)
            return &p;
    return nullptr;
}
unsigned hash(unsigned v) {
    v = (v ^ (v >> 16)) * 0x45d9f3bu;
    v = (v ^ (v >> 16)) * 0x45d9f3bu;
    return v ^ (v >> 16);
}
unsigned shade(unsigned c, float f) {
    auto ch = [&](int s) { return unsigned(std::clamp(float((c >> s) & 255) * f, 0.f, 255.f)) << s; };
    return ch(16) | ch(8) | ch(0);
}

// Who lights the corners of what is drawn. Solid pieces (opaque ones and masonry) cast the shadow they
// stand on: their faces look just outside along their normal and their tops at the floor on the side of the
// eye. Low pieces cast none: every corner looks at the floor a little inside the piece, never at the wall
// it may stand against.
struct Light {
    const Fixture *o;
    bool solid;
    Pass pass;
    const Ground *fixed = nullptr;
};
struct Local {
    Ground c;
    float hw, hd, cs, sn;
    Ground in(Ground p) const {
        float x = p.x - c.x, z = p.z - c.z;
        return {x * cs + z * sn, z * cs - x * sn};
    }
    Ground out(Ground l) const { return {c.x + l.x * cs - l.z * sn, c.z + l.x * sn + l.z * cs}; }
};
Local frameOf(const Fixture &o) {
    if (o.turned())
        return {o.center(), o.halfW, o.halfD, o.c, o.s};
    return {o.center(), (o.box.right - o.box.x) / 2, (o.box.front - o.box.z) / 2, 1, 0};
}
Ground outside(const Light &l, Ground p, float nx, float nz) {
    Local f = frameOf(*l.o);
    Ground q = f.in(p), n = {nx * f.cs + nz * f.sn, nz * f.cs - nx * f.sn};
    auto exit = [](float v, float d, float half) {
        return d > 1e-4f ? (half - v) / d : d < -1e-4f ? (-half - v) / d : INFINITY;
    };
    float t = std::min(exit(q.x, n.x, f.hw), exit(q.z, n.z, f.hd));
    t = std::isfinite(t) ? std::max(0.f, t) : 0;
    return {p.x + nx * (t + probe), p.z + nz * (t + probe)};
}
Ground topOf(const Light &l, Ground p) {
    Local f = frameOf(*l.o);
    Ground q = f.in(p), e = f.in({l.pass.eyeX, l.pass.eyeZ});
    float ox = fabsf(e.x) - f.hw, oz = fabsf(e.z) - f.hd;
    // Of the sides the eye can see, the longer one: a wall seen from its end still shows its long face.
    bool across = ox > 0 && (oz <= 0 || f.hd > f.hw || (f.hd == f.hw && ox > oz));
    if (ox <= 0 && oz <= 0)
        across = ox > oz;
    Ground r = across ? Ground{copysignf(f.hw + probe, e.x), std::clamp(q.z, -f.hd, f.hd)}
                      : Ground{std::clamp(q.x, -f.hw, f.hw), copysignf(f.hd + probe, e.z)};
    return f.out(r);
}
Ground inset(const Light &l, Ground p) {
    Local f = frameOf(*l.o);
    Ground q = f.in(p);
    float mx = std::min(.08f, f.hw * .5f), mz = std::min(.08f, f.hd * .5f);
    return f.out({std::clamp(q.x, -f.hw + mx, f.hw - mx), std::clamp(q.z, -f.hd + mz, f.hd - mz)});
}
struct Face {
    unsigned color;
    Finish material = Plain;
};
void paint(Face f) {
    rlColor4ub((f.color >> 16) & 255, (f.color >> 8) & 255, f.color & 255, f.material);
}
// Upright prism over a convex ring of corners (4 or 8, ring order) with its own low and high point at each
// corner. Only the faces turned towards the camera, at +x +z, and the top are drawn: the others never show.
// The face shading and the detail of the material come from the shader. Quads only: one draw call.
void prism(const Ground *ring, int n, const float *lo, const float *hi, Face side, Face top, const Light &l,
           const Face *xFace = nullptr, const Face *zFace = nullptr) {
    bool any = false;
    for (int i = 0; i < n; i++)
        any |= hi[i] > lo[i] + 1e-4f;
    if (!any)
        return;
    rlCheckRenderBatchLimit(4 * n + 2 * (n - 2));
    rlSetTexture(l.pass.texture);
    rlBegin(RL_QUADS);
    auto vertex = [&](Ground p, float y, Ground at) {
        if (l.fixed)
            at = *l.fixed;
        rlTexCoord2f(at.x, at.z);
        rlVertex3f(p.x, y, p.z);
    };
    for (int i = 0; i < n; i++) {
        int k = (i + 1) % n;
        Ground a = ring[i], b = ring[k];
        float dx = b.x - a.x, dz = b.z - a.z, len = hypotf(dx, dz);
        if (len < 1e-5f)
            continue;
        float nx = dz / len, nz = -dx / len;
        if (nx + nz <= .001f)
            continue;
        paint(nx > .7f && xFace ? *xFace : nz > .7f && zFace ? *zFace : side);
        rlNormal3f(nx, 0, nz);
        Ground sa = l.solid ? outside(l, a, nx, nz) : inset(l, a), sb = l.solid ? outside(l, b, nx, nz) : inset(l, b);
        if (l.pass.jointCount && (l.o->turn ? nx : nz) > .7f) {
            // Long face of a wall: skip the ground inside what stands against it (src/joints.h).
            bool z = l.o->turn;
            if ((z ? a.z : a.x) > (z ? b.z : b.x))
                std::swap(a, b), std::swap(sa, sb);
            float from = z ? a.z : a.x, to = z ? b.z : b.x, top = std::max(lo[i], hi[i]);
            auto part = [&](float p, float q, Ground sp, Ground sq) {
                if (q - p < 1e-4f)
                    return;
                Ground c = z ? Ground{a.x, p} : Ground{p, a.z}, d = z ? Ground{a.x, q} : Ground{q, a.z};
                rlCheckRenderBatchLimit(4);
                vertex(c, lo[i], sp);
                vertex(d, lo[i], sq);
                vertex(d, top, sq);
                vertex(c, top, sp);
            };
            float at = from, floor = -INFINITY;
            auto plain = [&](float q, float roof) {
                auto spot = [&](float t) {
                    t = floor < roof ? std::clamp(t, floor, roof) : (floor + roof) / 2;
                    return z ? Ground{sa.x, t} : Ground{t, sa.z};
                };
                part(at, q, spot(at), spot(q));
            };
            for (int j = 0; j < l.pass.jointCount; j++) {
                const Joint &joint = l.pass.joints[j];
                float p = std::max(from, joint.lo), q = std::min(to, joint.hi);
                if (joint.lo > at)
                    plain(std::min(to, joint.lo), joint.lo - joint.margin);
                if (q > p) {
                    if (joint.wall) {
                        float middle = std::clamp((joint.lo + joint.hi) / 2, p, q);
                        part(p, middle, joint.left, joint.left);
                        part(middle, q, joint.right, joint.right);
                    } else
                        part(p, q, joint.left, joint.right);
                }
                at = std::clamp(joint.hi, at, std::max(at, to));
                floor = joint.hi + joint.margin;
            }
            plain(to, INFINITY);
            continue;
        }
        // The end of a wall is often flush with the long face of the one it meets. 4 mm farther along the view
        // (30 degrees down the diagonal) it covers the same pixels but loses to that face instead of flickering.
        float down = 0;
        if (xFace && (l.o->turn ? nz : nx) > .7f) {
            down = .002f;
            for (Ground *p : {&a, &b})
                p->x -= .00245f, p->z -= .00245f;
        }
        vertex(a, lo[i] - down, sa);
        vertex(b, lo[k] - down, sb);
        vertex(b, std::max(lo[k], hi[k]) - down, sb);
        vertex(a, std::max(lo[i], hi[i]) - down, sa);
    }
    paint(top);
    rlNormal3f(0, 1, 0);
    for (int i = 1; i + 1 < n; i += 2) // A fan of quads: (0 1 2 3), (0 3 4 5)...
        for (int j : {0, i, i + 1, std::min(i + 2, n - 1)})
            vertex(ring[j], hi[j], l.solid ? topOf(l, ring[j]) : inset(l, ring[j]));
    rlEnd();
}
// Model axes to the ground, for straight pieces in quarter turns and for free angles. u across the width,
// v from the back (0) to the front (1).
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
// Two pleated sheets, gathered at the tiebacks when open. Vertex shading softens the folds
// without an extra texture or a separate shader. Both sides are visible through the pane.
void curtains(const Fixture &o, const Light &light, float cut, float wide, float overhang, float v,
              float bottom, float top) {
    bool closed = o.flags & Opaque;
    int strips = closed ? std::max(8, 2 * int(ceilf(wide / .14f))) : 8;
    float nx = o.turn ? 1.f : 0.f, nz = 1 - nx;
    float panel = closed ? .5f + overhang : std::min(.18f, .13f / wide) + overhang;
    rlCheckRenderBatchLimit(2 * 3 * strips * 4);
    rlSetTexture(light.pass.texture);
    rlBegin(RL_QUADS);
    rlNormal3f(nx, 0, nz);
    for (int side : {0, 1}) {
        auto point = [&](int i, int row) {
            constexpr float heights[] = {0, .38f, .42f, 1};
            constexpr float widths[] = {1.12f, .58f, .58f, 1.34f};
            float t = float(i) / strips;
            float u = panel * t * (closed ? 1 : widths[row]) - overhang;
            float y = bottom + (top - bottom) * heights[row];
            if (!row)
                y += i % 2 ? .016f : 0;
            auto p = toGround(o, side ? 1 - u : u, v + (i % 2 ? .065f : -.065f));
            auto sample = outside(light, p, nx, nz);
            for (int j = 0; j < light.pass.jointCount; j++) {
                const Joint &joint = light.pass.joints[j];
                float t = o.turn ? p.z : p.x;
                if (t > joint.lo - .08f && t < joint.hi + .08f)
                    sample = t < (joint.lo + joint.hi) / 2 ? joint.left : joint.right;
            }
            rlTexCoord2f(sample.x, sample.z);
            rlVertex3f(p.x, std::min(y, cut), p.z);
        };
        for (int row = 0; row < 3; ++row) {
            for (int i = 0; i < strips; ++i) {
                bool tie = !closed && row == 1;
                Face ridge{tie ? 0xa17c48U : light.pass.curtain, Cloth};
                Face valley{tie ? 0x75522eU : shade(light.pass.curtain, .72f), Cloth};
                paint(i % 2 ? ridge : valley);
                point(i, row);
                point(i, row + 1);
                paint(i % 2 ? valley : ridge);
                point(i + 1, row + 1);
                point(i + 1, row);
            }
        }
    }
    rlEnd();
}

// Puts a ring in the order prism expects, whatever the turn did to it.
void order(Ground *ring, float *lo, float *hi, int n) {
    float area = 0;
    for (int i = 0; i < n; i++)
        area += ring[i].x * ring[(i + 1) % n].z - ring[(i + 1) % n].x * ring[i].z;
    if (area >= 0)
        return;
    std::reverse(ring + 1, ring + n);
    std::reverse(lo + 1, lo + n);
    std::reverse(hi + 1, hi + n);
}

// Builds one piece from parts in centimetres of its catalog footprint: x across (0 to W), z from the back
// (0) to the front (D), y up. A piece placed larger stretches them. Measuring only records the top.
struct Builder {
    const Fixture &o;
    Light light;
    Variant colors;
    float W, D, realW, realD; // Catalog and real centimetres.
    float cut;               // Centimetres.
    bool measure = false;
    float top = 0;
    unsigned seed = 0;
    unsigned resolve(unsigned c) const {
        switch (c) {
        case Main: return colors.main;
        case Second: return colors.second ? colors.second : colors.main;
        case Third: return colors.third ? colors.third : colors.second ? colors.second : colors.main;
        case Handle: return colors.second && colors.second != colors.main ? colors.second : steel;
        }
        return c;
    }
    void shape(Ground *cm, int n, float *lo, float *hi, unsigned color, Finish m, unsigned topColor = 0,
               Finish topMaterial = Plain) {
        float high = 0;
        for (int i = 0; i < n; i++)
            high = std::max(high, hi[i]);
        if (measure) {
            top = std::max(top, high);
            return;
        }
        bool clipped = high > cut;
        Ground ring[8];
        for (int i = 0; i < n; i++) {
            ring[i] = toGround(o, cm[i].x / W, cm[i].z / D);
            lo[i] = std::min(lo[i], cut) * .01f;
            hi[i] = std::min(hi[i], cut) * .01f;
        }
        order(ring, lo, hi, n);
        // Material takes precedence over the local palette (upholstery, handles, worktops).
        auto finish = [&](unsigned value, Finish material) {
            if (material == Metal && applianceFinish(o.piece - 1))
                material = Enamel;
            return Face{material == Grain ? light.pass.timber.body : resolve(value), material};
        };
        Face side = finish(color, m);
        Face up = clipped ? Face{cap, Plain} : (topColor ? finish(topColor, topMaterial) : side);
        prism(ring, n, lo, hi, side, up, light);
    }
    void box(float x0, float z0, float x1, float z1, float y0, float y1, unsigned color, Finish m = Plain,
             unsigned topColor = 0, Finish topMaterial = Plain) {
        Ground r[4] = {{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}};
        float lo[4] = {y0, y0, y0, y0}, hi[4] = {y1, y1, y1, y1};
        shape(r, 4, lo, hi, color, m, topColor, topMaterial);
    }
    // Top going from yBack at z0 to yFront at z1: cushions, pillows, backrests.
    void slope(float x0, float z0, float x1, float z1, float y0, float yBack, float yFront, unsigned color,
               Finish m = Plain) {
        Ground r[4] = {{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}};
        float lo[4] = {y0, y0, y0, y0}, hi[4] = {yBack, yBack, yFront, yFront};
        shape(r, 4, lo, hi, color, m);
    }
    // Octagon inside the rectangle: pots, lamps, bowls, stools.
    void round(float x0, float z0, float x1, float z1, float y0, float y1, unsigned color, Finish m = Plain,
               unsigned topColor = 0, Finish topMaterial = Plain) {
        float cx = (x0 + x1) / 2, cz = (z0 + z1) / 2, rx = (x1 - x0) / 2, rz = (z1 - z0) / 2;
        Ground r[8];
        float lo[8], hi[8];
        for (int i = 0; i < 8; i++) {
            float a = (i + .5f) * PI / 4;
            r[i] = {cx + rx * cosf(a), cz + rz * sinf(a)};
            lo[i] = y0;
            hi[i] = y1;
        }
        shape(r, 8, lo, hi, color, m, topColor, topMaterial);
    }
    void legs(float x0, float z0, float x1, float z1, float size, float y0, float y1, unsigned color,
              Finish m = Grain) {
        box(x0, z0, x0 + size, z0 + size, y0, y1, color, m);
        box(x1 - size, z0, x1, z0 + size, y0, y1, color, m);
        box(x0, z1 - size, x0 + size, z1, y0, y1, color, m);
        box(x1 - size, z1 - size, x1, z1, y0, y1, color, m);
    }
    // Doors or drawers on the front face z, in a grid, with dark joints and handles.
    void fronts(float x0, float x1, float z, float y0, float y1, int cols, int rows, unsigned color, bool drawers,
                Finish m = Grain) {
        box(x0 + .5f, z - 2.6f, x1 - .5f, z - 1.4f, y0 + .5f, y1 - .5f, dark);
        float w = (x1 - x0) / cols, h = (y1 - y0) / rows;
        for (int r = 0; r < rows; r++)
            for (int c = 0; c < cols; c++) {
                float a = x0 + c * w + .3f, b = a + w - .6f, lo = y0 + r * h + .3f, hi = lo + h - .6f;
                box(a, z - 2, b, z, lo, hi, color, m);
                if (drawers)
                    box((a + b) / 2 - std::min(8.f, w / 4), z, (a + b) / 2 + std::min(8.f, w / 4), z + 1.5f,
                        hi - std::min(5.f, h / 3) - 1, hi - std::min(5.f, h / 3) + .5f, Handle, Metal);
                else {
                    float hx = cols == 1 ? b - 5 : c % 2 ? a + 3 : b - 5;
                    box(hx, z, hx + 2, z + 1.5f, (lo + hi) / 2 - std::min(10.f, h / 6), (lo + hi) / 2 + std::min(10.f, h / 6),
                        Handle, Metal);
                }
            }
    }
    // A row of books between x0 and x1, standing on y0, at most y1 tall.
    void books(float x0, float x1, float z0, float z1, float y0, float y1, unsigned salt) {
        static constexpr unsigned tones[] = {0x8a3a32, 0x2e4a6a, 0x3e5a3a, 0xc8a050, 0x5a3a5a, 0xd8d0c0,
                                             0x2a2a2a, 0x9a6a3a, 0x6a8aa0, 0xa84a2a, 0x4a4a5a, 0xc87a5a};
        float x = x0;
        for (int i = 0; x < x1 - 2; i++) {
            unsigned h = hash(seed * 31 + salt * 977 + i);
            float w = 2.5f + h % 5, tall = (y1 - y0) * (.62f + (h >> 4) % 35 * .01f);
            if ((h >> 12) % 9 == 0) { // A gap on the shelf.
                x += 6 + (h >> 16) % 10;
                continue;
            }
            w = std::min(w, x1 - x);
            box(x, z0 + (h >> 8) % 3, x + w - .3f, z1, y0, y0 + tall, tones[(h >> 20) % 12], Cloth);
            x += w;
        }
    }
};

// One function draws every kind of furniture. Real measures in centimetres, see the catalog in build.h.
void model(Builder &b, int kind) {
    const float W = b.W, D = b.D;
    switch (kind) {
    case Column:
        b.box(0, 0, W, D, 0, catalog[Column].height, 0x6b7577, Cement);
        break;
    case Table:
    case Dining:
        b.box(0, 0, W, D, 71, 75, Main, Grain);
        b.box(6, 6, W - 6, D - 6, 62, 71, Main, Grain);
        b.legs(5, 5, W - 5, D - 5, 6, 0, 71, Second);
        break;
    case Cabinet:
        b.box(0, 0, W, D - 2, 8, 186, Main, Grain);
        b.box(0, 0, W, D, 186, 190, Main, Grain);
        b.box(2, 0, W - 2, D - 5, 0, 8, dark);
        b.fronts(0, W, D, 9, 185, 2, 1, Main, false);
        break;
    case Couch2:
    case Couch4:
    case Couch:
    case Armchair: {
        float arm = kind == Armchair ? 14 : 18;
        int seats = kind == Couch4 ? 4 : kind == Couch2 ? 2 : kind == Couch ? 3 : 1;
        b.legs(6, 6, W - 6, D - 6, 5, 0, 10, Third);
        b.box(0, 0, W, 20, 10, 78, Main, Cloth);              // Back.
        b.box(arm, 20, W - arm, D, 10, 40, Main, Cloth);      // Seat base.
        b.box(0, 0, arm, D, 10, 62, Main, Cloth);             // Arms.
        b.box(W - arm, 0, W, D, 10, 62, Main, Cloth);
        b.box(1, 4, arm - 1, D - 1, 62, 65, shade(b.resolve(Main), 1.06f), Cloth);
        b.box(W - arm + 1, 4, W - 1, D - 1, 62, 65, shade(b.resolve(Main), 1.06f), Cloth);
        float w = (W - 2 * arm) / seats;
        for (int i = 0; i < seats; i++) {
            float x = arm + i * w;
            b.box(x + .6f, 21, x + w - .6f, D - 1, 40, 52, Second, Cloth);
            b.slope(x + .6f, 12, x + w - .6f, 32, 40, 84, 74, Second, Cloth);
        }
        break;
    }
    case Coffee:
        b.box(0, 0, W, D, 41, 45, Main, Grain);
        b.box(4, 4, W - 4, D - 4, 10, 13, Main, Grain);
        b.legs(3, 3, W - 3, D - 3, 4, 0, 41, Second);
        b.box(W * .2f, D * .25f, W * .2f + 24, D * .25f + 17, 13, 15, 0xa84a2a, Cloth);
        b.box(W * .2f + 2, D * .25f + 1, W * .2f + 22, D * .25f + 15, 15, 16.5f, 0xd8d0c0, Cloth);
        b.round(W * .62f, D * .3f, W * .62f + 9, D * .3f + 9, 45, 55, 0xe8e4dc, Glaze);
        break;
    case Television: // Always the same: a black screen on a low stand.
        b.box(4, 4, W - 4, D - 4, 0, 6, dark);
        b.box(0, 0, W, D - 2, 6, 48, 0x3a3532, Grain);
        b.fronts(0, W, D, 8, 46, 3, 1, 0x3a3532, false);
        b.box(W / 2 - 16, 10, W / 2 + 16, 26, 48, 50, 0x1a1a1c, Metal);
        b.box(W / 2 - 3, 16, W / 2 + 3, 21, 50, 60, 0x1a1a1c, Metal);
        b.box(W / 2 - 71, 15, W / 2 + 71, 21, 57, 120, 0x1a1c1e, Metal);
        b.box(W / 2 - 68, 21, W / 2 + 68, 21.6f, 60, 117, 0x10161c, Glaze);
        break;
    case Shelf: { // Bookcase.
        b.box(0, 0, 3, D, 0, 200, Main, Grain);
        b.box(W - 3, 0, W, D, 0, 200, Main, Grain);
        b.box(0, 0, W, D, 197, 200, Main, Grain);
        b.box(3, 0, W - 3, 2, 0, 197, shade(b.resolve(Main), .8f), Grain);
        b.box(3, 2, W - 3, D - 1, 0, 8, Main, Grain);
        const float boards[] = {8, 46, 84, 122, 160, 197};
        for (int i = 0; i < 5; i++) {
            if (i)
                b.box(3, 2, W - 3, D, boards[i], boards[i] + 2.5f, Main, Grain);
            float floor = boards[i] + (i ? 2.5f : 0);
            if ((b.seed + i) % 4 == 3) { // A box instead of books.
                b.box(10, 6, 42, D - 5, floor, floor + 22, 0xb08a5a, Cloth);
                b.books(48, W - 4, 4, D - 6, floor, boards[i + 1] - 3, i);
            } else
                b.books(4, W - 4, 4, D - 6, floor, boards[i + 1] - 3, i);
        }
        break;
    }
    case Fern: { // Potted plant: pot, soil and a few bunches of leaves.
        unsigned leaf = b.resolve(Second);
        b.round(12, 12, 38, 38, 0, 28, Main, Cement);
        b.round(10, 10, 40, 40, 26, 32, Main, Cement, 0x3a2a1e, Cement);
        // Narrow, folded leaves radiating out from a central stem.
        b.round(23, 23, 27, 27, 32, 86, 0x4a5a2a, Plain);
        for (int i = 0; i < 15; ++i) {
            float angle = i * 2.4f + (b.seed % 16) * .4f;
            float x = cosf(angle), z = sinf(angle);
            float radius = 24 - .8f * i, y = 34 + i * 3.5f;
            auto at = [&](float u, float v) { return Ground{25 + x * u - z * v, 25 + z * u + x * v}; };
            Ground r[] = {at(0, 0), at(radius * .55f, -5), at(radius, 0), at(radius * .55f, 5)};
            float tip = y + 7 + i, ridge = y + 16 + i * .4f;
            float hi[] = {y, ridge, tip, ridge}, lo[] = {y - 1, ridge - 2, tip - 1, ridge - 2};
            b.shape(r, 4, lo, hi, shade(leaf, .80f + (i % 4) * .13f), Cloth);
        }
        break;
    }
    case Bed:
    case Single: {
        bool twin = kind == Bed;
        b.legs(4, 6, W - 4, D - 4, 6, 0, 12, Main);
        b.box(0, 8, W, D, 12, 30, Main, Grain);
        b.box(0, 0, W, 8, 8, 100, Main, Grain);
        b.box(-1, -.5f, W + 1, 8.5f, 100, 104, shade(b.resolve(Main), .9f), Grain);
        b.box(3, 9, W - 3, D - 3, 30, 50, 0xece8e0, Cloth);
        b.box(2, 64, W - 2, D - 1, 46, 54, Second, Cloth);
        b.slope(2, 56, W - 2, 70, 46, 57, 55, shade(b.resolve(Second), 1.1f), Cloth);
        if (twin) {
            b.slope(9, 11, W / 2 - 4, 44, 50, 64, 58, Third, Cloth);
            b.slope(W / 2 + 4, 11, W - 9, 44, 50, 64, 58, Third, Cloth);
        } else
            b.slope(10, 11, W - 10, 44, 50, 64, 58, Third, Cloth);
        break;
    }
    case OvalCoffee:
        b.round(0, 0, W, D, 37, 42, Main, Grain);
        for (float x : {30.f, 90.f}) {
            b.round(x - 15, 15, x + 15, 45, 0, 4, dark, Metal);
            b.round(x - 8, 22, x + 8, 38, 4, 37, Main, Grain);
        }
        break;
    case SquareSide:
        b.legs(3, 3, W - 3, D - 3, 4, 0, 51, Main);
        b.box(4, 4, W - 4, D - 4, 9, 12, Main, Grain);
        b.box(0, 0, W, D, 51, 55, Main, Grain);
        break;
    case Shelves:
        b.legs(2, 2, W - 2, D - 2, 4, 0, 177, dark, Metal);
        for (int y = 5; y <= 177; y += 43)
            b.box(0, 0, W, D, y, y + 3, Main, Grain);
        b.books(10, 54, 6, 30, 51, 82, 12);
        b.books(67, 110, 6, 30, 137, 167, 27);
        break;
    case Wardrobe4:
    case Wardrobe6:
    case Wardrobe:
        b.box(0, 0, W, D - 2, 8, 216, Main, Grain);
        b.box(-1, -1, W + 1, D + 1, 216, 220, Main, Grain);
        b.box(2, 0, W - 2, D - 5, 0, 8, dark);
        b.fronts(0, W, D, 9, 215, kind == Wardrobe6 ? 6 : kind == Wardrobe4 ? 4 : 3, 1, Main, false);
        break;
    case Nightstand:
        b.legs(2, 2, W - 2, D - 4, 3, 0, 6, Main);
        b.box(0, 0, W, D - 2, 6, 55, Main, Grain);
        b.fronts(0, W, D, 8, 53, 1, 2, Main, true);
        b.round(18, 10, 32, 24, 55, 58, 0x8a8f8c, Metal);
        b.round(23.5f, 15.5f, 26.5f, 18.5f, 58, 72, 0x8a8f8c, Metal);
        b.round(12, 5, 38, 30, 72, 90, Third, Lampshade);
        break;
    case Desk:
        b.box(0, 0, W, D, 72, 75, Main, Grain);
        b.box(W - 44, 2, W - 2, D - 2, 4, 72, Main, Grain);
        b.fronts(W - 44, W - 2, D - 2, 6, 70, 1, 3, Main, true);
        b.box(3, 4, 8, 9, 0, 72, Main, Grain);
        b.box(3, D - 9, 8, D - 4, 0, 72, Main, Grain);
        b.box(8, 3, W - 44, 5, 42, 72, Main, Grain);
        b.box(W * .25f, D * .3f, W * .25f + 33, D * .3f + 23, 75, 76.8f, 0x3a3c3e, Metal);
        b.box(W * .25f + 2, D * .3f + 2, W * .25f + 31, D * .3f + 21, 76.8f, 77, 0x5a5e62, Metal);
        break;
    case Chair:
        b.legs(3, 3, W - 3, D - 3, 4, 0, 44, Main);
        b.box(1, 1, W - 1, D - 1, 44, 48, Main, Grain);
        b.box(4, 7, W - 4, D - 3, 48, 51, Second, Cloth);
        b.box(3, 1, 7, 5, 48, 90, Main, Grain);
        b.box(W - 7, 1, W - 3, 5, 48, 90, Main, Grain);
        b.box(5, 1.5f, W - 5, 4.5f, 62, 88, Main, Grain);
        break;
    case DoubleFridge:
        b.box(0, 0, W, D - 5, 4, 190, Main, Metal);
        b.box(3, 3, W - 3, D - 6, 0, 4, dark);
        b.box(1, D - 5, W - 1, D - 4, 5, 189, dark);
        for (float x : {0.f, 50.5f})
            b.box(x, D - 4, x + 49.5f, D, 5, 190, Main, Metal);
        for (float x : {44.f, 53.f})
            b.box(x, D, x + 3, D + 4, 75, 150, Second, Metal);
        b.box(10, D, 35, D + 1, 83, 116, dark, Metal);
        b.box(10, D, 35, D + 5, 83, 85, steel, Metal);
        b.box(18, D + 1, 27, D + 2, 111, 113, 0x78c2db);
        break;
    case Dishwasher:
        b.box(0, 0, W, D - 3, 0, 89, Main, Metal);
        b.box(0, D - 3, W, D, 9, 75, Main, Metal);
        b.box(0, D - 3, W, D, 76, 89, Second, Metal);
        b.box(14, D, 46, D + 1, 66, 72, dark);
        b.box(14, D, 46, D + 3, 71, 73, steel, Metal);
        b.box(6, D, 21, D + 1, 80, 85, dark);
        for (int x = 32; x < 55; x += 6)
            b.box(x, D, x + 3, D + 1, 81, 84, x == 32 ? 0x81cc91 : steel, Metal);
        b.box(0, 0, W, D, 89, 90, Main, Metal);
        break;
    case UpperCorner:
        // Two shallow returns share the same back corner.
        b.box(0, 0, W, 32, 142, 215, Main, Grain);
        b.box(0, 32, 32, D, 142, 215, Main, Grain);
        b.fronts(34, W, 34, 142, 215, 1, 1, Main, false);
        b.box(32, 32, 34, D, 142, 215, Main, Grain);
        b.box(34, 38, 36, 40, 148, 163, Handle, Metal);
        [[fallthrough]];
    case CounterCorner:
        b.box(2, 2, W, D, 0, 10, dark);
        b.box(0, 0, W, D, 10, 86, Main, Grain);
        b.box(0, 0, W, D, 86, 90, Third, Stone);
        break;
    case UpperCounter:
    case UpperSink:
    case UpperBasin: {
        bool bath = kind == UpperBasin;
        float base = bath ? 175 : 142, depth = bath ? 22 : 34;
        b.box(0, 0, W, depth - 2, base, 215, Main, Grain);
        b.fronts(0, W, depth, base, 215, 2, 1, Main, false);
        model(b, bath ? Basin : kind == UpperSink ? Sink : Counter);
        break;
    }
    case Fridge:
        b.box(0, 0, W, D - 3, 4, 180, Main, Metal);
        b.box(3, 0, W - 3, D - 6, 0, 4, dark);
        b.box(1, D - 3.6f, W - 1, D - 2.6f, 120, 126, dark);
        b.box(1, D - 3, W - 1, D, 124, 179, Main, Metal);
        b.box(1, D - 3, W - 1, D, 5, 122.5f, Main, Metal);
        b.box(W - 8, D, W - 5, D + 3, 70, 116, Second, Metal);
        b.box(W - 8, D, W - 5, D + 3, 130, 160, Second, Metal);
        break;
    case Sink:
    case Counter:
    case Island: {
        b.box(0, 0, W, D - 2, 10, 86, Main, Grain);
        b.box(2, 0, W - 2, D - 7, 0, 10, dark);
        int cols = W > 120 ? 3 : 2;
        if (kind == Sink)
            b.fronts(0, W, D, 11, 85, cols, 1, Main, false);
        else {
            b.fronts(0, W, D, 70, 85, cols, 1, Main, true);
            b.fronts(0, W, D, 11, 69, cols, 1, Main, false);
        }
        float lip = kind == Island ? 3 : 0;
        b.box(-lip, -lip, W + lip, D + lip, 86, 90, Third, Stone);
        if (kind == Sink) {
            float c = W / 2;
            b.box(c - 30, 12, c + 30, 48, 90, 90.4f, 0xfafaf8, Porcelain);
            b.box(c - 26, 15, c + 26, 45, 90.4f, 90.6f, 0xd7e1e5, Porcelain);
            b.round(c - 2.5f, 5, c + 2.5f, 10, 90, 108, steel, Metal);
            b.box(c - 1.5f, 6, c + 1.5f, 22, 104, 107, steel, Metal);
        } else if (b.seed % 3 == 0) // A kettle or a jar here and there.
            b.round(W * .7f, D * .2f, W * .7f + 16, D * .2f + 16, 90, 112, b.seed % 2 ? 0xb03a32 : steel, Metal);
        else if (b.seed % 3 == 1)
            b.box(W * .15f, 6, W * .15f + 30, 30, 90, 92, 0xb08a5a, Grain);
        break;
    }
    case Stove6:
    case Stove:
        b.box(0, 0, W, D - 2, 6, 88, Main, Metal);
        b.box(2, 0, W - 2, D - 7, 0, 6, dark);
        b.box(2, D - 2, W - 2, D, 10, 64, Main, Metal);
        b.box(8, D, W - 8, D + .5f, 22, 54, 0x1e2022, Glaze);
        b.box(6, D, W - 6, D + 3, 58, 61, steel, Metal);
        b.box(2, D - 2, W - 2, D, 66, 86, shade(b.resolve(Main), .92f), Metal);
        for (int i = 0; i < (kind == Stove6 ? 6 : 4); i++)
            b.round(8 + i * 12.5f, D, 13 + i * 12.5f, D + 2.5f, 73, 79, 0x3a3c3e, Metal);
        b.box(0, 0, W, D, 88, 90, 0x1e2022, Glaze);
        for (int x = 15; x < W; x += 30)
            for (int z : {18, 44}) {
                b.round(x - 10, z - 10, x + 10, z + 10, 90, 91, steel, Metal);
                b.round(x - 8, z - 8, x + 8, z + 8, 91, 92, dark, Metal);
            }
        b.box(0, 0, W, 4, 90, 100, Main, Metal);
        break;
    case Shower: {
        b.box(0, 0, W, D, 0, 7, Main, Porcelain);
        b.round(39, 39, 51, 51, 7, 7.5f, steel, Metal);
        for (int x : {1, 86}) {
            b.box(x, 1, x + 3, D - 1, 7, 12, Main, Porcelain);
            b.box(x, 1, x + 3, D - 1, 207, 210, steel, Metal);
            for (int z : {1, 86})
                b.box(x, z, x + 3, z + 3, 12, 207, steel, Metal);
        }
        for (int z : {1, 86}) {
            b.box(4, z, 86, z + 3, 7, 12, Main, Porcelain);
            b.box(4, z, 86, z + 3, 207, 210, steel, Metal);
        }
        b.box(44, 86, 46, 89, 12, 207, steel, Metal);
        b.box(49, 89, 51, 93, 95, 119, steel, Metal);
        b.round(43, 5, 47, 9, 98, 201, steel, Metal);
        b.box(35, 4, 55, 12, 98, 104, steel, Metal);
        b.box(43, 7, 47, 40, 197, 201, steel, Metal);
        b.round(33, 28, 57, 52, 194, 197, steel, Metal);
        b.round(34, 29, 56, 51, 193, 194, dark, Metal);
        break;
    }
    case Tub: {
        b.box(2, 2, W - 2, D - 2, 0, 6, 0xbac6cc, Porcelain);
        b.box(7, 7, W - 7, D - 7, 16, 17, 0xd9e4e8, Porcelain);
        // Sloped porcelain sides and a reclining end above the recessed foot.
        b.slope(7, 7, W - 7, 13, 16, 54, 17, Main, Porcelain);
        b.slope(7, D - 13, W - 7, D - 7, 16, 17, 54, Main, Porcelain);
        Ground rest[] = {{W - 27, 7}, {W - 7, 7}, {W - 7, D - 7}, {W - 27, D - 7}};
        float lo[] = {16, 16, 16, 16}, hi[] = {17, 54, 54, 17};
        b.shape(rest, 4, lo, hi, Main, Porcelain);
        b.round(18, 31, 26, 39, 17, 18, steel, Metal);
        b.round(20, 33, 24, 37, 18, 18.3f, dark, Metal);
        for (int z : {21, 49}) {
            b.round(1, z - 3, 7, z + 3, 55, 60, steel, Metal);
            b.round(2, z - 2, 6, z + 2, 60, 61, z == 21 ? 0xb6463b : 0x447aaf);
        }
        b.box(7, 29, 8, 41, 42, 46, steel, Metal);
        for (int x : {115, 121, 127, 133})
            b.box(x, 1, x + 5, D - 1, 55, 57, Main, Grain);
        b.round(119, 14, 128, 23, 57, 67, 0x508782);
        b.round(121, 16, 126, 21, 67, 70, steel, Metal);
        b.round(121, 39, 132, 55, 57, 60, 0xf1dfbe);
        b.box(0, 0, W, 7, 6, 55, Main, Porcelain);
        b.box(0, D - 7, W, D, 6, 55, Main, Porcelain);
        b.box(0, 7, 7, D - 7, 6, 55, Main, Porcelain);
        b.box(W - 7, 7, W, D - 7, 6, 55, Main, Porcelain);
        b.box(7, 7, W - 7, D - 7, 0, 16, shade(b.resolve(Main), .9f), Porcelain);
        b.round(2, D / 2 - 3, 6, D / 2 + 3, 55, 68, steel, Metal);
        b.box(2, D / 2 - 1.5f, 14, D / 2 + 1.5f, 64, 67, steel, Metal);
        break;
    }
    case Pedestal: {
        constexpr unsigned white = 0xf7f6f0;
        b.round(18, 10, 42, 36, 0, 5, white, Porcelain);
        b.round(20, 12, 40, 34, 5, 65, white, Porcelain);
        b.round(15, 9, 45, 39, 65, 71, white, Porcelain);
        b.round(8, 5, 52, 45, 71, 77, white, Porcelain);
        b.round(3, 2, 57, 48, 77, 82, white, Porcelain);
        b.box(9, 0, 51, 14, 79, 84.8f, white, Porcelain);
        b.round(-2, 0, 62, 51, 82, 85, white, Porcelain);
        b.round(4, 11, 56, 47, 85, 85.4f, 0xe3eaec, Porcelain);
        b.round(9, 14, 51, 43, 85.4f, 85.7f, 0xcddde4, Porcelain);
        b.round(27, 23, 33, 29, 85.7f, 86, dark, Metal);
        b.round(26, 4, 34, 12, 85, 88, steel, Metal);
        b.round(28, 6, 32, 10, 88, 107, steel, Metal);
        b.box(28.5f, 7, 31.5f, 21, 105, 108, steel, Metal);
        b.round(28, 18, 32, 22, 100, 106, steel, Metal);
        b.box(31, 7, 39, 10, 89, 92, steel, Metal);
        b.box(37, 6, 40, 11, 89, 96, steel, Metal);
        break;
    }
    case BathCounter:
    case DoubleBasin:
    case Basin: {
        int bowls = kind == DoubleBasin ? 2 : kind == BathCounter ? 0 : 1;
        b.box(2, 0, W - 2, D - 2, 8, 80, Main, Grain);
        b.box(4, 0, W - 4, D - 6, 0, 8, dark);
        b.fronts(2, W - 2, D - 2, 9, 79, bowls == 2 ? 4 : 2, 1, Main, false);
        b.box(0, 0, W, D, 80, 85, 0xf0f0ec, Porcelain);
        for (int i = 0; i < bowls; ++i) {
            float x = (i + .5f) * W / bowls;
            b.box(x - 21, 11, x + 21, D - 7, 85, 85.4f, 0xdfe6ea, Porcelain);
            b.box(x - 17, 14, x + 17, D - 10, 85.4f, 85.6f, 0xd0dde2, Porcelain);
            b.round(x - 2, 3, x + 2, 7, 85, 98, Second, Metal);
            b.box(x - 1, 3, x + 1, 14, 95, 97, Second, Metal);
            b.box(x - 24, 0, x + 24, 2, 100, 172, Second, Metal);
            b.box(x - 22, 2, x + 22, 2.4f, 102, 170, 0x91c8e3, Mirror);
        }
        break;
    }
    case Toilet:
        b.box(3, 0, W - 3, 18, 40, 80, Main, Porcelain);
        b.box(2, 0, W - 2, 19, 80, 82, Main, Porcelain);
        b.round(10, 20, 30, 56, 0, 30, Main, Porcelain);
        b.round(4, 17, W - 4, 68, 30, 40, Main, Porcelain);
        b.round(4, 17, W - 4, 68, 40, 43, Second, Porcelain);
        b.box(W / 2 - 3, 6, W / 2 + 3, 12, 82, 83, steel, Metal);
        break;
    case Washer: {
        b.box(2, 1, W - 2, D - 3, 0, 7, dark, Metal);
        b.box(1, 1, W - 1, D - 1, 73, 74, dark, Metal);
        b.box(0, 0, W, D, 7, 73, Main, Metal);
        b.box(0, 0, W, D, 74, 89, shade(b.resolve(Main), .93f), Metal);
        b.box(0, 0, W, D, 89, 90, Main, Metal);
        b.box(3, D, 20, D + 1, 76, 86, Main, Metal);
        b.box(5, D + 1, 18, D + 2, 83, 85, dark);
        b.box(37, D, 57, D + 1, 78, 86, dark);
        b.box(40, D + 1, 48, D + 1.5f, 81, 83, 0x72c6bc);
        for (int x : {40, 46, 52})
            b.box(x, D, x + 3, D + 1, 75, 77, steel, Metal);
        // Vertical discs made of adjoining prisms so the usual cut height still applies.
        auto disc = [&](float x, float y, float r, float z, unsigned color) {
            constexpr float edge[] = {-1, -.924f, -.707f, -.383f, 0, .383f, .707f, .924f, 1};
            for (int i = 0; i < 8; ++i) {
                float a = x + r * edge[i], c = x + r * edge[i + 1];
                float h = r * edge[8 - abs(4 - i)], k = r * edge[8 - abs(3 - i)];
                Ground ring[] = {{a, z}, {c, z}, {c, z + 1}, {a, z + 1}};
                float lo[] = {y - h, y - k, y - k, y - h}, hi[] = {y + h, y + k, y + k, y + h};
                b.shape(ring, 4, lo, hi, color, Metal);
            }
        };
        disc(29, 81, 5, D, dark);
        disc(29, 81, 4, D + 1, steel);
        disc(30, 40, 24, D, dark);
        disc(30, 40, 22, D + 1, steel);
        disc(30, 40, 18, D + 2, 0x18212a);
        disc(30, 40, 15, D + 3, 0x344957);
        b.box(49, D + 2, 52, D + 4, 34, 46, dark, Metal);
        break;
    }
    case Bench: // Workbench with a pegboard, tools, a vise and a toolbox below.
        b.box(0, 0, W, D, 84, 90, Main, Grain);
        b.legs(4, 4, W - 4, D - 4, 7, 0, 84, Second, Metal);
        b.box(4, 4, W - 4, D - 4, 18, 21, Main, Grain);
        b.box(0, 0, W, 2, 90, 170, 0xb89a70, Grain);
        for (int i = 0; i < 5; i++) {
            unsigned h = hash(b.seed + i);
            float x = 15 + i * (W - 30) / 5, tall = 18 + h % 20;
            b.box(x, 2, x + 3 + h % 4, 3.2f, 130 - tall / 2, 130 + tall / 2, h % 2 ? 0x3a3c3e : 0x8a2e2a, Metal);
        }
        b.box(W - 30, D - 14, W - 10, D + 2, 90, 100, 0x3a5a7a, Metal);
        b.box(20, 10, 62, 40, 21, 36, 0xa83a32, Metal);
        break;
    case Rack: { // Metal shelving with boxes and cans.
        b.legs(0, 0, W, D, 4, 0, 200, Main, Metal);
        const float levels[] = {6, 50, 94, 138, 182};
        for (int i = 0; i < 5; i++) {
            b.box(0, 0, W, D, levels[i], levels[i] + 3, Main, Metal);
            if (i == 4)
                break;
            float x = 6;
            for (int k = 0; x < W - 12; k++) {
                unsigned h = hash(b.seed * 7 + i * 13 + k);
                float w = 14 + h % 26, tall = std::min(levels[i + 1] - levels[i] - 8, 12.f + (h >> 6) % 26);
                if (h % 5 == 0)
                    b.round(x, 10, x + 16, 26, levels[i] + 3, levels[i] + 3 + std::min(tall, 20.f),
                            h % 2 ? 0x8a2e2a : 0x3a5a7a, Metal);
                else if (h % 5 != 1)
                    b.box(x, 6, x + w, D - 6, levels[i] + 3, levels[i] + 3 + tall, h % 3 ? 0xb08a5a : 0x9a7a52, Cloth);
                x += w + 3;
            }
        }
        break;
    }
    case Crate:
        b.box(1, 1, W - 1, D - 1, 0, 58, shade(b.resolve(Main), .45f), Grain);
        for (int i = 0; i < 4; i++)
            b.box(0, 0, W, D, i * 14.5f + 1, i * 14.5f + 13.5f, Main, Grain);
        b.box(0, 0, W, D, 58.5f, 60, Main, Grain);
        b.box(0, D / 3 - .4f, W, D / 3 + .4f, 60, 60.2f, shade(b.resolve(Main), .5f));
        b.box(0, 2 * D / 3 - .4f, W, 2 * D / 3 + .4f, 60, 60.2f, shade(b.resolve(Main), .5f));
        break;
    case Boiler:
        b.box(10, 10, 70, 60, 0, 10, dark);
        b.round(5, 5, 75, 65, 10, 174, Main, Metal);
        b.round(10, 10, 70, 60, 174, 180, shade(b.resolve(Main), .9f), Metal);
        b.round(20, 0, 26, 6, 150, 250, 0xb87a4a, Metal);
        b.round(52, 0, 58, 6, 150, 250, 0xb87a4a, Metal);
        b.round(36, 60, 46, 70, 110, 120, 0x2a2c2e, Metal);
        break;
    case Hedge: { // Bushes every 40 cm along a hedge of any length.
        unsigned leaf = b.resolve(Main);
        b.box(0, 2, W, D - 2, 0, 80, shade(leaf, .85f), Cloth);
        int count = std::max(1, int(b.realW / 40));
        for (int i = 0; i < count; i++) {
            unsigned h = hash(b.seed * 131 + i);
            float x = (i + .5f) * W / count, r = W / count * .75f;
            b.round(x - r, 0, x + r, D, 30, 88 + h % 13, shade(leaf, .92f + (h >> 5) % 16 * .012f), Cloth);
        }
        break;
    }
    case Flowers: { // Planter box with leaves and flowers every 25 cm.
        b.box(0, 0, W, D, 0, 25, Main, Grain);
        b.box(3, 3, W - 3, D - 3, 25, 27, 0x3a2a1e, Cement);
        int count = std::max(1, int(b.realW / 25));
        for (int i = 0; i < count; i++) {
            unsigned h = hash(b.seed * 77 + i);
            float x = (i + .5f) * W / count, r = W / count * .45f;
            b.round(x - r, 8, x + r, D - 8, 27, 34 + h % 8, shade(b.resolve(Second), .9f + h % 10 * .02f), Cloth);
            b.round(x - r * .4f, 16, x + r * .4f, 24, 34 + h % 8, 38 + h % 8, Third, Cloth);
        }
        break;
    }
    case FloorLamp:
        b.round(8, 8, 32, 32, 0, 3, Main, Metal);
        b.round(18.5f, 18.5f, 21.5f, 21.5f, 3, 128, Main, Metal);
        b.round(4, 4, 36, 36, 124, 160, Second, Lampshade);
        break;
    case Console: // Sideboard.
        b.legs(3, 3, W - 3, D - 3, 4, 0, 12, Second, Metal);
        b.box(0, 0, W, D - 2, 12, 78, Main, Grain);
        b.box(0, 0, W, D, 78, 80, Main, Grain);
        b.fronts(0, W, D - 2 + 2, 14, 76, 3, 1, Main, false);
        b.round(W - 28, 12, W - 16, 24, 80, 104, 0xc8b89a, Glaze);
        b.box(14, 3, 34, 5, 80, 104, 0x2e2c2a, Grain);
        b.box(16, 5, 32, 5.4f, 82, 102, 0xb8b0a0, Glaze);
        break;
    case Stool:
        b.legs(9, 9, W - 9, D - 9, 3, 0, 62, Second, Metal);
        for (int offset : {10, 29}) {
            b.box(12, offset, W - 12, offset + 2, 22, 24, Second, Metal);
            b.box(offset, 12, offset + 2, D - 12, 22, 24, Second, Metal);
        }
        b.round(4, 4, W - 4, D - 4, 62, 65, Second, Metal);
        b.round(-1, -1, W + 1, D + 1, 65, 70, Main, Grain);
        break;
    case SideTable:
        b.round(12, 12, 38, 38, 0, 3, Second, Metal);
        b.round(23, 23, 27, 27, 3, 46, Second, Metal);
        b.round(0, 0, W, D, 46, 50, Main, Grain);
        break;
    case Laundry:
        b.box(0, 0, W, D, 0, 56, Main, Cloth);
        b.box(1, 1, W - 1, D - 1, 56, 60, shade(b.resolve(Main), .9f), Cloth);
        b.box(10, 8, 26, 20, 60, 62, 0x5a7896, Cloth);
        break;
    case Dresser:
        b.legs(3, 3, W - 3, D - 3, 4, 0, 8, Main);
        b.box(0, 0, W, D - 2, 8, 88, Main, Grain);
        b.box(0, 0, W, D, 88, 90, Main, Grain);
        b.fronts(0, W, D, 10, 86, 2, 3, Main, true);
        b.box(14, 4, 30, 6, 90, 108, 0x2e2c2a, Grain);
        b.box(16, 6, 28, 6.4f, 92, 106, 0xc8b8a0, Glaze);
        b.box(W - 34, 12, W - 14, 26, 90, 97, 0x6a3a2a, Grain);
        break;
    case SquareBin:
        b.box(2, 2, W - 2, D - 2, 0, 3, dark, Metal);
        b.box(1, 1, W - 1, D - 1, 3, 44, Main, Metal);
        b.box(1, 1, W - 1, D - 1, 44, 45, dark, Metal);
        b.box(0, 0, W, D, 45, 49, Main, Metal);
        b.box(7, 3, W - 7, 6, 49, 50, steel, Metal);
        b.box(9, D - 3, W - 9, D, 2, 5, steel, Metal);
        break;
    case Bin:
        b.round(2, 2, 28, 28, 0, 46, Main, Metal);
        b.round(1, 1, 29, 29, 46, 50, shade(b.resolve(Main), .85f), Metal);
        break;
    case ToolChest:
        for (float x : {4.f, W - 10})
            for (float z : {4.f, D - 10})
                b.round(x, z, x + 6, z + 6, 0, 8, dark, Metal);
        b.box(0, 0, W, D - 1, 8, 96, Main, Metal);
        b.box(0, 0, W, D, 96, 100, 0x2a2c2e);
        b.fronts(0, W, D, 10, 94, 1, 5, Main, true, Metal);
        break;
    default: { // Anything without a model: a block of its colour with a darker top.
        unsigned c = catalog[kind].color, top = ((c >> 1) & 0x7f7f7f) + ((c >> 2) & 0x3f3f3f) + 0x101010;
        b.box(0, 0, W, D, 0, catalog[kind].height, c, Plain, top);
    }
    }
}
} // namespace

float modelHeightOf(const Fixture &o, float height) {
    // Measured once per kind: lamps on nightstands, pipes on boilers and mirrors rise above the catalog.
    static const auto tops = [] {
        std::array<float, KindCount> result{};
        for (int kind = Steps + 1; kind < Rail; ++kind) {
            Fixture probe = makePiece(Kind(kind), 0, 0);
            const Piece &p = catalog[kind];
            Builder b{probe, {&probe, false, {}}, {}, float(p.width), float(p.depth),
                      float(p.width), float(p.depth), 1e6f, true};
            model(b, kind);
            result[kind] = std::max(1.f, b.top / p.height);
        }
        return result;
    }();
    int kind = o.piece - 1;
    return kind > Steps && kind < Rail ? height * tops[kind] : height;
}

// Present the controls towards the isometric camera even on a lowered wall.
void drawSwitch(Ground center, bool turned, bool on, Pass pass) {
    float x = turned ? .025f : .07f, z = turned ? .07f : .025f;
    Fixture plate{{center.x - x, center.z - z, center.x + x, center.z + z}, 1.25f, 0};
    plate.turn = turned ? 3 : 0;
    Builder b{plate, {&plate, false, pass, &center}, {}, 14, 5, 14, 5, 125};
    // Porcelain-coloured rim, inset bezel and a two-position ivory rocker.
    b.box(0, 0, 14, 1.5f, 105, 124, 0xa39e92);
    b.box(.4f, 1.5f, 13.6f, 2, 105.4f, 123.6f, 0xf8f3e5);
    b.box(2, 2, 12, 2.4f, 108, 121, 0x3e3932);
    b.box(2.6f, 2.4f, 11.4f, 3, 108.6f, 120.4f, 0xd4cfc1);
    b.box(2.6f, 3, 11.4f, 4, on ? 108.6f : 114.5f, on ? 114.5f : 120.4f, 0xfff9e9);
    b.box(4, 2, 10, 2.3f, 121.5f, 123, 0x514438);
    b.box(4.5f, 2.3f, 9.5f, 2.6f, 121.75f, 122.75f, on ? 0xb35620 : 0xff7b13, Indicator);
}
void drawBlock(Box b, float y0, float y1, unsigned color, Pass pass, bool solid) {
    Fixture o{b, y1, Opaque};
    Ground ring[4] = {{b.x, b.z}, {b.right, b.z}, {b.right, b.front}, {b.x, b.front}};
    float lo[4] = {y0, y0, y0, y0}, hi[4] = {y1, y1, y1, y1};
    prism(ring, 4, lo, hi, {color}, {color}, {&o, solid, pass});
}
// The floor at the wall is inside an opaque cabinet. Light only the exposed band of
// actual masonry from the aisle, preserving the room paint and world-space tile pattern.
void drawWallBehind(const World &world, const Fixture &o, Pass pass) {
    int k = o.piece - 1;
    bool corner = k == UpperCorner || k == CounterCorner;
    bool kitchen = corner || k == UpperCounter || k == UpperSink || k == Counter || k == Sink ||
                   k == Stove || k == Stove6 || k == Dishwasher;
    if (!kitchen && k != UpperBasin && k != Fridge && k != DoubleFridge && k != Wardrobe &&
        k != Wardrobe4 && k != Wardrobe6 && k != Cabinet && k != Shelf && k != Shelves && k != Rack)
        return;
    Ground aisle = corner ? cornerAisle(o) : toGround(o, .5f, 1.25f);
    auto face = [&](int turn) {
        if (turn != 0 && turn != 3)
            return; // Only the +Z and +X faces point at the camera.
        bool alongX = turn == 0;
        Box b = o.box;
        if (alongX)
            b.front = b.z, b.z -= .04f;
        else
            b.right = b.x, b.x -= .04f;
        world.visit(b, [&](ObjectId, const Fixture &wall) {
            if (!isWall(wall.piece) || bool(wall.turn) == alongX)
                return;
            Box w = wall.box;
            float x = std::max(b.x, w.x), z = std::max(b.z, w.z);
            float right = std::min(b.right, w.right), front = std::min(b.front, w.front);
            if (alongX)
                z = front = w.front + .002f;
            else
                x = right = w.right + .002f;
            rlCheckRenderBatchLimit(4);
            rlSetTexture(pass.texture);
            rlBegin(RL_QUADS);
            paint({catalog[Wall].color, Wallpaint});
            rlNormal3f(alongX ? 0 : 1, 0, alongX ? 1 : 0);
            rlTexCoord2f(aisle.x, aisle.z);
            // The depth buffer hides the part behind a wall cabinet.
            float bottom = kitchen ? .90f : o.rise;
            rlVertex3f(x, bottom, front);
            rlVertex3f(right, bottom, z);
            rlVertex3f(right, wall.rise, z);
            rlVertex3f(x, wall.rise, front);
            rlEnd();
        });
    };
    // At a wall joint the side of the unit shadows the adjacent wall too.
    if (o.turn != 2 || corner)
        face(0);
    if (o.turn != 1 || corner)
        face(3);
}
void drawFixture(const Fixture &o, float cut, bool glass, Pass pass) {
    if (!o.piece)
        return;
    const int kind = o.piece - 1;
    const Piece &p = catalog[kind];
    const float wallTop = ceilingCm * .01f;
    // Walls and the frames of their openings: brick outside a facade, the paint of the room inside.
    const int wall = (o.visual & 3) ? (o.visual & 3) - 1 : kind;
    const bool masonry = isWall(o.piece) || kind == Jamb || kind == Door || kind == Pane || kind == Arch;
    const Face trim{pass.timber.trim, Grain};
    const Face plaster{catalog[Wall].color, Wallpaint};
    const Face brick{catalog[Facade].color, Brick};
    // The narrow end of an indoor wall only shows where the cutaway sliced it.
    const Face end{cap, Section};
    const Face xFace = wall == Facade && o.visual & OutdoorX ? brick : o.turn ? plaster : end;
    const Face zFace = wall == Facade && o.visual & OutdoorZ ? brick : o.turn ? end : plaster;
    if (kind > Steps && kind < Rail && (o.visual >> 8))
        pass.timber = houseTimber((o.visual >> 8) - 1);
    const Light light{&o, bool(o.flags & Opaque) || masonry || kind == Column, pass};
    // Masonry in fractions of the piece (u, v) and metres.
    auto block = [&](const Fixture &f, float u0, float v0, float u1, float v1, float y0, float y1, Face side,
                     Face top, bool walls = true) {
        bool clipped = y1 > cut;
        Ground ring[4] = {toGround(f, u0, v0), toGround(f, u1, v0), toGround(f, u1, v1), toGround(f, u0, v1)};
        float lo[4], hi[4];
        for (int i = 0; i < 4; i++)
            lo[i] = std::min(y0, cut), hi[i] = std::min(y1, cut);
        order(ring, lo, hi, 4);
        prism(ring, 4, lo, hi, side, clipped ? Face{cap, walls ? Section : Plain} : top, light, walls ? &xFace : nullptr, walls ? &zFace : nullptr);
    };
    // The skirting continues below the sill on the visible indoor face.
    if (!glass && (isWall(o.piece) || kind == Pane) && !(o.visual & (o.turn ? OutdoorX : OutdoorZ))) {
        float v = o.turn ? -.09f : 1.f;
        block(o, 0, v, 1, v + .09f, 0, .09f, trim, trim, false);
    }
    if (kind == Pane) { // Sill, frame, glass and lintel, as thick as the wall.
        const float sill = grid::sillCm * .01f, head = grid::windowTopCm * .01f;
        const float wide = o.turn ? o.box.front - o.box.z : o.box.right - o.box.x, post = .05f / std::max(.1f, wide);
        if (glass) {
            block(o, 0, .46f, 1, .54f, sill, head, {0xa8c8d8}, {0xa8c8d8}, false);
            return;
        }
        if (!pass.bare)
            block(o, 0, 0, 1, 1, 0, sill - .045f, plaster, {cap, Section});
        const Face stone{pass.stone, Stone};
        // The ledge projects 4 cm into the room, behind the folds.
        float thickness = o.turn ? o.box.right - o.box.x : o.box.front - o.box.z;
        float lip = .04f / thickness;
        // Omit the overhang when closed so it cannot peek around the fabric at oblique angles.
        float edge = o.flags & Opaque ? 0.f : .02f / wide;
        float extension = o.flags & Opaque ? 0.f : lip;
        block(o, -edge, -extension, 1 + edge, 1 + extension, sill - .045f, sill, stone, stone, false);
        if (!pass.bare)
            block(o, 0, 0, 1, 1, head, wallTop, plaster, {cap, Section});
        const Face frame = trim;
        block(o, 0, .36f, post, .64f, sill, head, frame, frame, false);
        block(o, 1 - post, .36f, 1, .64f, sill, head, frame, frame, false);
        block(o, 0, .36f, 1, .64f, sill, sill + .05f, frame, frame, false);
        block(o, 0, .36f, 1, .64f, head - .05f, head, frame, frame, false);
        if (o.visual & sashWindow) {
            float middle = (sill + head) * .5f;
            block(o, post, .27f, 1 - post, .73f, middle - .045f, middle + .045f, frame, frame, false);
            for (float u : {post, 1 - 1.5f * post})
                block(o, u, .29f, u + post * .5f, .71f, sill + .05f, middle, frame, frame, false);
            block(o, .5f - post, .2f, .5f + post, .8f, middle, middle + .035f, {brass, Metal}, {brass, Metal}, false);
        } else if (wide > 1.f)
            block(o, .5f - post / 2, .4f, .5f + post / 2, .6f, sill, head, frame, frame, false);
        // Place the rail and the two fabric panels on the room side of the glass.
        bool positive = !(o.visual & (o.turn ? OutdoorX : OutdoorZ));
        bool front = o.turn ? !positive : positive;
        float v = front ? 1.14f + lip : -.14f - lip;
        float overhang = std::min(.15f, .08f / wide);
        block(o, -overhang, v - .08f, 1 + overhang, v + .08f, head + .07f, head + .10f, trim, trim, false);
        if (cut > sill - .15f)
            curtains(o, light, cut, wide, overhang, v, sill - .15f, head + .07f);
        return;
    }
    if (glass && kind == Shower && cut > .12f) {
        Face pane{0xa8c8d8};
        for (float t : {.025f, .97f}) {
            block(o, t, .04f, t + .005f, .96f, .12f, 2.07f, pane, pane, false);
            block(o, .04f, t, .96f, t + .005f, .12f, 2.07f, pane, pane, false);
        }
    }
    if (glass)
        return;
    if (kind == Door) {
        // The lintel stays. Open, the leaf swings a quarter turn around its first edge. Cut down while closed,
        // a threshold keeps the doorway from reading as open floor.
        Fixture straight = o;
        straight.turn = o.turn ? 1 : 0;
        float wide = o.turn ? o.box.front - o.box.z : o.box.right - o.box.x;
        float deep = o.turn ? o.box.right - o.box.x : o.box.front - o.box.z;
        const Face wood{pass.timber.body, Grain}, knob{brass, Metal};
        block(o, 0, -.12f, 1, 1.12f, grid::doorCm * .01f, grid::doorCm * .01f + .1f, trim, trim, false);
        if (!pass.bare)
            block(o, 0, 0, 1, 1, grid::doorCm * .01f, wallTop, plaster, {cap, Section});
        const float h = std::min(grid::doorCm * .01f, cut);
        if (o.flags & Solid) {
            if (h < .05f) {
                block(straight, 0, 0, 1, 1, 0, .02f, wood, wood, false);
                return;
            }
            block(straight, 0, .15f, 1, .85f, 0, h, wood, wood, false);
            // Raised panels and a handle on both faces.
            for (float v : {.11f, .85f})
                for (float y : {.12f, 1.12f})
                    if (y + .85f < h)
                        block(straight, .14f, v, .86f, v + .04f, y, y + .85f, wood, wood, false);
            if (1.08f < h)
                block(straight, .82f, .06f, .88f, .94f, 1.0f, 1.06f, knob, knob, false);
        } else {
            float t = .04f / wide, reach = wide / deep;
            block(straight, 0, .5f, t, .5f + reach, 0, h, wood, wood, false);
        }
        return;
    }
    // Stairs: the flight between the railings. Each tread is as high as the body is in its middle
    // (Simulation::climb), so the feet stay on them.
    const float wide = o.turn & 1 ? o.box.front - o.box.z : o.box.right - o.box.x;
    const float side = railCm * .01f / std::max(wide, .01f);
    constexpr int treadCount = 16;
    const Face tread{pass.timber.body, Grain}, riser = trim, nosing{shade(pass.timber.body, 1.12f), Grain};
    if (kind == Stairs) {
        // Going down into the floor from the entry. The floor writes depth and has a hole here, so only the
        // opening shows the treads (Room::frame).
        for (int k = 0; k < treadCount; k++) {
            float v1 = 1 - float(k) / treadCount, v0 = v1 - 1.f / treadCount;
            float top = -flightRise * (k + .5f) / treadCount;
            block(o, side, v0, 1 - side, v1, -flightRise, top, riser, tread, false);
            block(o, side, v0, 1 - side, v0 + .012f, top, top + .006f, nosing, nosing, false);
        }
        return;
    }
    if (kind == Steps) { // The same flight seen from the basement, going up towards the back.
        for (int k = 0; k < treadCount; k++) {
            // Cut above the climbing body (Room::cutHeight), the treads ahead read as a landing.
            float v1 = 1 - float(k) / treadCount, v0 = v1 - 1.f / treadCount;
            float top = std::min(cut, flightRise * (k + .5f) / treadCount);
            // Over a stacked basement flight the treads float, so the way down under them stays open.
            float bottom = stacked(o) ? std::max(0.f, flightRise * (k + .5f) / treadCount - .25f) : 0.f;
            if (top <= bottom)
                continue;
            block(o, 0, v0, 1, v1, bottom, top, riser, tread, false);
            block(o, side, v1 - .012f, 1 - side, v1, top - .02f, top + .006f, nosing, nosing, false);
        }
        return;
    }
    if (kind == Rail) {
        // Railings of a flight: visual is the flight piece. Around the opening upstairs they stand on the floor
        // above the walls of the stairwell. Along the basement flight they follow the treads.
        const bool down = (o.visual & 255) == Stairs + 1;
        const float u = o.turn & 1 ? o.box.front - o.box.z : o.box.right - o.box.x;
        const float v = o.turn & 1 ? o.box.right - o.box.x : o.box.front - o.box.z;
        const bool along = v > u; // Side railings run along the flight, the back one across it.
        const Face post = trim, hand{pass.timber.body, Grain}, shaft{0x5e5850, Plaster};
        if (down)
            block(o, 0, 0, 1, 1, -flightRise, 0, shaft, shaft, false);
        if (down && o.visual >> 8)
            return; // Under a stacked flight going up: its own railings stand above (stackFlights).
        if (!along) {
            if (!down)
                return; // The top of the basement flight meets the floor above.
            int n = std::max(2, int(lroundf(u / .25f)));
            for (int i = 0; i <= n; i++) {
                float a = std::clamp(i / float(n), .03f / u, 1 - .03f / u);
                block(o, a - .02f / u, .3f, a + .02f / u, .7f, 0, .9f, post, post, false);
            }
            block(o, 0, .2f, 1, .8f, .9f, .96f, hand, hand, false);
            return;
        }
        if (down) {
            int n = std::max(2, int(lroundf(v / .3f)));
            for (int i = 0; i <= n; i++) {
                float a = std::clamp(i / float(n), .03f / v, 1 - .03f / v);
                block(o, .3f, a - .02f / v, .7f, a + .02f / v, 0, .9f, post, post, false);
            }
            block(o, .2f, 0, .8f, 1, .9f, .96f, hand, hand, false);
            return;
        }
        for (int k = 0; k < treadCount; k += 3) { // Fractions of the railing match those of its flight.
            float v1 = 1 - float(k) / treadCount, v0 = v1 - 1.f / treadCount;
            float top = flightRise * (k + .5f) / treadCount;
            block(o, .3f, (v0 + v1) / 2 - .02f / v, .7f, (v0 + v1) / 2 + .02f / v, top, top + .9f, post, post, false);
        }
        // One sloped handrail, 90 cm above the line of the treads.
        Ground ring[4] = {toGround(o, .2f, 0), toGround(o, .8f, 0), toGround(o, .8f, 1), toGround(o, .2f, 1)};
        float lo[4], hi[4];
        for (int i = 0; i < 4; i++) {
            float along = i < 2 ? 0.f : 1.f; // v of the corner: the back is the top of the flight.
            lo[i] = std::min(cut, flightRise * (1 - along) + .86f);
            hi[i] = std::min(cut, lo[i] + .06f);
        }
        order(ring, lo, hi, 4);
        prism(ring, 4, lo, hi, hand, hand, light);
        return;
    }
    if (kind == Arch) { // The lintel of an opening without a leaf, trimmed like the one of a door.
        const float head = grid::doorCm * .01f;
        if (cut <= head)
            return;
        block(o, 0, -.12f, 1, 1.12f, head, head + .1f, trim, trim, false);
        if (!pass.bare)
            block(o, 0, 0, 1, 1, head + .1f, wallTop, plaster, {cap, Section});
        return;
    }
    if (kind == Jamb) {
        block(o, 0, 0, 1, 1, 2.2f, wallTop, plaster, {cap, Section});
        block(o, 0, -.12f, 1, 1.12f, 0, 2.2f, trim, trim, false);
        return;
    }
    if (isWall(o.piece)) {
        block(o, 0, 0, 1, 1, 0, p.height * .01f, plaster, {cap, Section});
        return;
    }
    const Palette *palette = paletteOf(kind);
    Variant colors{p.color};
    if (applianceFinish(kind))
        colors = {applianceColors[(o.visual & 255) % 5], steel};
    else if (palette)
        colors = palette->variants[(o.visual & 255) % palette->count];
    float realW = (o.turned() ? 2 * o.halfW : o.turn & 1 ? o.box.front - o.box.z : o.box.right - o.box.x) * 100;
    float realD = (o.turned() ? 2 * o.halfD : o.turn & 1 ? o.box.right - o.box.x : o.box.front - o.box.z) * 100;
    Builder b{o, light, colors, float(p.width), float(p.depth), realW, realD, cut * 100};
    // Both faces of an L meet other modules. Sample the open aisle diagonally past their fronts.
    Ground aisle{};
    if (kind == UpperCorner || kind == CounterCorner) {
        aisle = cornerAisle(o);
        b.light.fixed = &aisle;
    }
    b.seed = hash(unsigned(lroundf(o.box.x * 100)) * 73856093u ^ unsigned(lroundf(o.box.z * 100)) * 19349663u ^ kind);
    model(b, kind);
}
