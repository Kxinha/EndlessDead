#pragma once
// Internal to the shapes of walls and furniture: shared by props.cpp (houses) and props_city.cpp (buildings).
#include "props.h"
#include "raylib.h"

namespace shapes3d {
// The visible faces of solid pieces sample the floor this far outside them, where the shadow mask ends.
constexpr float probe = .06f;
constexpr unsigned cap = 0x4a4642, dark = 0x2a2624, steel = 0xb4b8ba, brass = 0xb8964a;
// Colour slots of a part, resolved by the variant of the piece. Anything else is 0xRRGGBB.
enum : unsigned { Main = 1, Second, Third, Handle };
struct Variant {
    unsigned main, second = 0, third = 0;
};
inline unsigned hash(unsigned v) {
    v = (v ^ (v >> 16)) * 0x45d9f3bu;
    v = (v ^ (v >> 16)) * 0x45d9f3bu;
    return v ^ (v >> 16);
}
inline unsigned shade(unsigned c, float f) {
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
inline Local frameOf(const Fixture &o) {
    if (o.turned())
        return {o.center(), o.halfW, o.halfD, o.c, o.s};
    return {o.center(), (o.box.right - o.box.x) / 2, (o.box.front - o.box.z) / 2, 1, 0};
}
inline Ground outside(const Light &l, Ground p, float nx, float nz) {
    Local f = frameOf(*l.o);
    Ground q = f.in(p), n = {nx * f.cs + nz * f.sn, nz * f.cs - nx * f.sn};
    auto exit = [](float v, float d, float half) {
        return d > 1e-4f ? (half - v) / d : d < -1e-4f ? (-half - v) / d : INFINITY;
    };
    float t = std::min(exit(q.x, n.x, f.hw), exit(q.z, n.z, f.hd));
    t = std::isfinite(t) ? std::max(0.f, t) : 0;
    return {p.x + nx * (t + probe), p.z + nz * (t + probe)};
}
inline Ground topOf(const Light &l, Ground p) {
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
// Everything topOf takes from the eye: which side of the piece it is on. Same number, same picture.
inline int sideOf(const Fixture &o, float eyeX, float eyeZ) {
    Local f = frameOf(o);
    Ground e = f.in({eyeX, eyeZ});
    float ox = fabsf(e.x) - f.hw, oz = fabsf(e.z) - f.hd;
    bool across = ox > 0 && (oz <= 0 || f.hd > f.hw || (f.hd == f.hw && ox > oz));
    if (ox <= 0 && oz <= 0)
        across = ox > oz;
    return across | std::signbit(across ? e.x : e.z) << 1;
}
inline Ground inset(const Light &l, Ground p) {
    Local f = frameOf(*l.o);
    Ground q = f.in(p);
    float mx = std::min(.08f, f.hw * .5f), mz = std::min(.08f, f.hd * .5f);
    return f.out({std::clamp(q.x, -f.hw + mx, f.hw - mx), std::clamp(q.z, -f.hd + mz, f.hd - mz)});
}
struct Face {
    unsigned color;
    Finish material = Plain;
};
// Four corners per face, straight into the list of the pass: no drawing here, so any thread can build it.
struct Quads {
    Faces &out;
    Vertex next{};
    void color(Face f, const Light &l) {
        const int wall = shadesWalls(l.o->piece) ? 128 : 0; // Also the plates on walls, which have no piece.
        next.color[0] = (f.color >> 16) & 255, next.color[1] = (f.color >> 8) & 255, next.color[2] = f.color & 255;
        next.color[3] = f.material + wall;
    }
    void normal(float x, float y, float z) { next.nx = x, next.ny = y, next.nz = z; }
    void add(float x, float y, float z, Ground lit) {
        next.x = x, next.y = y, next.z = z, next.u = lit.x, next.v = lit.z;
        out.push_back(next);
    }
};
// Upright prism over a convex ring of corners (4 or 8, ring order) with its own low and high point at each
// corner. Only the faces turned towards the camera, at +x +z, and the top are drawn: the others never show.
// The face shading and the detail of the material come from the shader. Quads only: one draw call.
inline void prism(const Ground *ring, int n, const float *lo, const float *hi, Face side, Face top, const Light &l,
           const Face *xFace = nullptr, const Face *zFace = nullptr) {
    bool any = false;
    for (int i = 0; i < n; i++)
        any |= hi[i] > lo[i] + 1e-4f;
    if (!any)
        return;
    Quads q{*l.pass.out};
    auto vertex = [&](Ground p, float y, Ground at) { q.add(p.x, y, p.z, l.fixed ? *l.fixed : at); };
    for (int i = 0; i < n; i++) {
        int k = (i + 1) % n;
        Ground a = ring[i], b = ring[k];
        float dx = b.x - a.x, dz = b.z - a.z, len = hypotf(dx, dz);
        if (len < 1e-5f)
            continue;
        float nx = dz / len, nz = -dx / len;
        if (nx + nz <= .001f)
            continue;
        q.color(nx > .7f && xFace ? *xFace : nz > .7f && zFace ? *zFace : side, l);
        q.normal(nx, 0, nz);
        Ground sa = l.solid ? outside(l, a, nx, nz) : inset(l, a), sb = l.solid ? outside(l, b, nx, nz) : inset(l, b);
        if (l.pass.jointCount && (l.o->turn ? nx : nz) > .7f) {
            // Long face of a wall: skip the ground inside what stands against it (src/joints.h).
            bool z = l.o->turn;
            if ((z ? a.z : a.x) > (z ? b.z : b.x))
                std::swap(a, b), std::swap(sa, sb);
            float from = z ? a.z : a.x, to = z ? b.z : b.x, top = std::max(lo[i], hi[i]);
            auto part = [&](float p, float r, Ground sp, Ground sq) {
                if (r - p < 1e-4f)
                    return;
                Ground c = z ? Ground{a.x, p} : Ground{p, a.z}, d = z ? Ground{a.x, r} : Ground{r, a.z};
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
                    float middle = std::clamp((joint.lo + joint.hi) / 2, p, q);
                    part(p, middle, joint.left, joint.left);
                    part(middle, q, joint.right, joint.right);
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
    q.color(top, l);
    q.normal(0, 1, 0);
    for (int i = 1; i + 1 < n; i += 2) // A fan of quads: (0 1 2 3), (0 3 4 5)...
        for (int j : {0, i, i + 1, std::min(i + 2, n - 1)})
            vertex(ring[j], hi[j], l.solid ? topOf(l, ring[j]) : inset(l, ring[j]));
}
// Model axes to the ground, for straight pieces in quarter turns and for free angles. u across the width,
// v from the back (0) to the front (1).
inline Ground toGround(const Fixture &o, float u, float v) {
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
inline void curtains(const Fixture &o, const Light &light, float cut, float wide, float overhang, float v,
              float bottom, float top) {
    bool closed = o.flags & Opaque;
    int strips = closed ? std::max(8, 2 * int(ceilf(wide / .14f))) : 8;
    float nx = o.turn ? 1.f : 0.f, nz = 1 - nx;
    float panel = closed ? .5f + overhang : std::min(.18f, .13f / wide) + overhang;
    Quads q{*light.pass.out};
    q.normal(nx, 0, nz);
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
            q.add(p.x, std::min(y, cut), p.z, sample);
        };
        for (int row = 0; row < 3; ++row) {
            for (int i = 0; i < strips; ++i) {
                bool tie = !closed && row == 1;
                Face ridge{tie ? 0xa17c48U : light.pass.curtain, Cloth};
                Face valley{tie ? 0x75522eU : shade(light.pass.curtain, .72f), Cloth};
                q.color(i % 2 ? ridge : valley, light);
                point(i, row);
                point(i, row + 1);
                q.color(i % 2 ? valley : ridge, light);
                point(i + 1, row + 1);
                point(i + 1, row);
            }
        }
    }
}

// Puts a ring in the order prism expects, whatever the turn did to it.
inline void order(Ground *ring, float *lo, float *hi, int n) {
    float area = 0;
    for (int i = 0; i < n; i++)
        area += ring[i].x * ring[(i + 1) % n].z - ring[(i + 1) % n].x * ring[i].z;
    if (area >= 0)
        return;
    std::reverse(ring + 1, ring + n);
    std::reverse(lo + 1, lo + n);
    std::reverse(hi + 1, hi + n);
}

// Walls and what is built with them, in fractions of the piece (u, v) and metres. xFace and zFace: what the sides
// that look at the camera are made of, brick outdoors and the paint of the room indoors.
struct Masonry {
    float cut;
    Light light;
    Face xFace, zFace;
    void block(const Fixture &f, float u0, float v0, float u1, float v1, float y0, float y1, Face side, Face top,
               bool walls = true) const {
        slope(f, u0, v0, u1, v1, y0, y0, y1, y1, side, top, walls);
    }
    // The bottom and the top go from the first height at v0 to the second one at v1.
    void slope(const Fixture &f, float u0, float v0, float u1, float v1, float low0, float low1, float high0, float high1,
               Face side, Face top, bool walls = false) const {
        const bool clipped = std::max(high0, high1) > cut;
        Ground ring[4] = {toGround(f, u0, v0), toGround(f, u1, v0), toGround(f, u1, v1), toGround(f, u0, v1)};
        float lo[4], hi[4];
        for (int i = 0; i < 4; i++) {
            lo[i] = std::min(i < 2 ? low0 : low1, cut);
            hi[i] = std::min(i < 2 ? high0 : high1, cut);
        }
        order(ring, lo, hi, 4);
        prism(ring, 4, lo, hi, side, clipped ? Face{cap, walls ? Section : Plain} : top, light, walls ? &xFace : nullptr, walls ? &zFace : nullptr);
    }
};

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
    // Material takes precedence over the local palette (upholstery, handles, worktops).
    Face finish(unsigned value, Finish material) const {
        if (material == Metal && applianceFinish(o.piece - 1))
            material = Enamel;
        return Face{material == Grain ? light.pass.timber.body : resolve(value), material};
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
        Face side = finish(color, m);
        Face up = clipped ? Face{cap, Plain} : (topColor ? finish(topColor, topMaterial) : side);
        if (o.turn & 1 && (up.material == Timbered || up.material == Upright)) // The grain turns with the piece.
            up.material = up.material == Upright ? Timbered : Upright;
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

// A disc standing up, facing the front (z) or the side (x): wheels, fans, dials.
inline void disc(Builder &b, float c, float y, float r, float from, float to, unsigned color, Finish m, bool side) {
    constexpr float edge[] = {-1, -.924f, -.707f, -.383f, 0, .383f, .707f, .924f, 1};
    for (int i = 0; i < 8; ++i) {
        float a = c + r * edge[i], e = c + r * edge[i + 1];
        float h = r * edge[8 - abs(4 - i)], k = r * edge[8 - abs(3 - i)];
        Ground ring[] = {{a, from}, {e, from}, {e, to}, {a, to}};
        float lo[] = {y - h, y - k, y - k, y - h}, hi[] = {y + h, y + k, y + k, y + h};
        if (side)
            for (Ground &g : ring)
                std::swap(g.x, g.z);
        b.shape(ring, 4, lo, hi, color, m);
    }
}

// What hangs on the walls and fills the corners of a room, src/props_decor.cpp. False when the kind is not there.
bool decorModel(Builder &b, int kind);
Variant decorColors(int kind, int style);
// The furniture of buildings, src/props_city.cpp. False when the kind is not there.
bool cityModel(Builder &b, int kind);
// Colours of a building piece for the low byte of its visual.
Variant cityColors(int kind, int style);
// Stairwells, lifts, glass fronts, glass doors and ramps for cars, src/props_shell.cpp. False when it is none of them.
bool shellPart(const Fixture &o, bool glass, const Masonry &build);
} // namespace shapes3d
