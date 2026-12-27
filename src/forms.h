#pragma once
#include "builder.h"

// Finer forms for the furniture of props_decor.cpp and props_room.cpp: chamfers, cones, tubes in any direction and
// colours that fade from one edge to the other. Same centimetres as Builder: x across, y up, z from back to front.
namespace shapes3d {
struct Point {
    float x, y, z;
};
inline float chance(const Builder &b, unsigned i) { return (hash(b.seed * 7 + i * 131) & 1023) / 1023.f; }
// One face of four corners in order. inside is any point behind it; without it, the face shows from both sides.
// low colours the first two corners and high the last two.
inline void face(Builder &b, Point p0, Point p1, Point p2, Point p3, const Point *inside, unsigned low, Finish m = Plain, unsigned high = 0) {
    Point p[] = {p0, p1, p2, p3};
    if (b.measure) {
        for (auto &q : p)
            b.top = std::max(b.top, q.y);
        return;
    }
    if (std::min({p0.y, p1.y, p2.y, p3.y}) >= b.cut + .01f) // A lid may lie exactly at the height of the piece.
        return;
    auto world = [&](Point q) {
        const Ground g = toGround(b.o, q.x / b.W, q.z / b.D);
        return Point{g.x, std::min(q.y, b.cut) * .01f, g.z};
    };
    for (auto &q : p)
        q = world(q);
    auto minus = [](Point a, Point c) { return Point{a.x - c.x, a.y - c.y, a.z - c.z}; };
    const Point u = minus(p[2], p[0]), v = minus(p[3], p[1]); // The diagonals: also right when two corners meet.
    Point n{u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
    const float size = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
    if (size < 1e-8f)
        return;
    n = {n.x / size, n.y / size, n.z / size};
    float toEye = n.x * .612f + n.y * .5f + n.z * .612f;
    bool turn = toEye < 0;
    if (inside) {
        const Point i = world(*inside), middle{(p[0].x + p[2].x) / 2, (p[0].y + p[2].y) / 2, (p[0].z + p[2].z) / 2}, d = minus(middle, i);
        const float away = n.x * d.x + n.y * d.y + n.z * d.z;
        turn = away < 0;
        toEye = away < 0 ? -toEye : toEye;
        if (toEye <= .001f)
            return;
    }
    if (turn)
        n = {-n.x, -n.y, -n.z};
    const Light &l = b.light;
    Face a = b.finish(low, m), c = high ? b.finish(high, m) : a;
    if (n.y > .5f && b.o.turn & 1 && (m == Timbered || m == Upright))
        a.material = c.material = m == Upright ? Timbered : Upright;
    Quads q{*l.pass.out};
    q.normal(n.x, n.y, n.z);
    const float flat = hypotf(n.x, n.z);
    auto add = [&](int i) {
        const Ground g{p[i].x, p[i].z};
        q.color(i < 2 ? a : c, l);
        q.add(g.x, p[i].y, g.z, l.fixed ? *l.fixed : !l.solid ? inset(l, g) : flat < .3f ? topOf(l, g) : outside(l, g, n.x / flat, n.z / flat));
    };
    // The same winding as prism.
    if (turn)
        add(0), add(1), add(2), add(3);
    else
        add(3), add(2), add(1), add(0);
}
// Two rings of the same number of corners at two heights, and the lid on the upper one.
inline void loft(Builder &b, const Ground *low, const Ground *up, int n, float y0, float y1, unsigned color, Finish m = Plain, unsigned high = 0, bool lid = true) {
    Point middle{0, (y0 + y1) / 2, 0};
    for (int i = 0; i < n; ++i)
        middle.x += (low[i].x + up[i].x) / (2 * n), middle.z += (low[i].z + up[i].z) / (2 * n);
    for (int i = 0; i < n; ++i) {
        const int k = (i + 1) % n;
        face(b, {low[i].x, y0, low[i].z}, {low[k].x, y0, low[k].z}, {up[k].x, y1, up[k].z}, {up[i].x, y1, up[i].z}, &middle, color, m, high);
    }
    if (lid) {
        const unsigned c = high ? high : color;
        for (int i = 1; i + 1 < n; i += 2) {
            const int k = std::min(i + 2, n - 1);
            face(b, {up[0].x, y1, up[0].z}, {up[i].x, y1, up[i].z}, {up[i + 1].x, y1, up[i + 1].z}, {up[k].x, y1, up[k].z}, &middle, c, m);
        }
    }
}
// A box narrower at one end: in0 and in1 are how much its bottom and its top draw in from the rectangle.
inline void taper(Builder &b, float x0, float z0, float x1, float z1, float y0, float y1, float in0, float in1, unsigned color, Finish m = Plain, unsigned high = 0, bool lid = true) {
    auto ring = [&](Ground *r, float i) { r[0] = {x0 + i, z0 + i}, r[1] = {x1 - i, z0 + i}, r[2] = {x1 - i, z1 - i}, r[3] = {x0 + i, z1 - i}; };
    Ground low[4], up[4];
    ring(low, in0), ring(up, in1);
    loft(b, low, up, 4, y0, y1, color, m, high, lid);
}
// A box with its upper edges chamfered: worktops, seats, cabinets.
inline void block(Builder &b, float x0, float z0, float x1, float z1, float y0, float y1, float edge, unsigned color, Finish m = Plain, unsigned high = 0) {
    taper(b, x0, z0, x1, z1, y0, y1 - edge, 0, 0, color, m, high, false);
    taper(b, x0, z0, x1, z1, y1 - edge, y1, 0, edge, high ? high : color, m);
}
// Soft and stuffed: rounded below and above.
inline void cushion(Builder &b, float x0, float z0, float x1, float z1, float y0, float y1, unsigned color, Finish m = Weave) {
    const float h = y1 - y0, r = std::min(h * .4f, 4.f);
    taper(b, x0, z0, x1, z1, y0, y0 + h * .3f, r * .5f, 0, shade(b.resolve(color), .8f), m, color, false);
    taper(b, x0, z0, x1, z1, y0 + h * .3f, y0 + h * .65f, 0, 0, color, m, 0, false);
    taper(b, x0, z0, x1, z1, y0 + h * .65f, y0 + h * .9f, 0, r, color, m, 0, false);
    taper(b, x0, z0, x1, z1, y0 + h * .9f, y1, r, r * 2.6f, shade(b.resolve(color), 1.06f), m);
}
// A round bar, cone or disc from one point to another, with both ends closed. Four sides make a square bar.
inline void tube(Builder &b, Point a, Point c, float r0, float r1, int n, unsigned color, Finish m = Plain, unsigned end = 0) {
    Point d{c.x - a.x, c.y - a.y, c.z - a.z};
    const float len = std::max(.001f, sqrtf(d.x * d.x + d.y * d.y + d.z * d.z));
    d = {d.x / len, d.y / len, d.z / len};
    Point u = fabsf(d.y) > .9f ? Point{1, 0, 0} : Point{-d.z, 0, d.x};
    const float s = sqrtf(u.x * u.x + u.z * u.z);
    u.x /= s, u.z /= s;
    const Point v{d.y * u.z - d.z * u.y, d.z * u.x - d.x * u.z, d.x * u.y - d.y * u.x};
    if (n == 4)
        r0 *= 1.414f, r1 *= 1.414f; // Half of its side, as in a box.
    auto at = [&](const Point &o, float r, int i) {
        const float t = (i + .5f) * 2 * PI / n, p = cosf(t) * r, q = sinf(t) * r;
        return Point{o.x + u.x * p + v.x * q, o.y + u.y * p + v.y * q, o.z + u.z * p + v.z * q};
    };
    const Point middle{(a.x + c.x) / 2, (a.y + c.y) / 2, (a.z + c.z) / 2};
    for (int i = 0; i < n; ++i)
        face(b, at(a, r0, i), at(a, r0, i + 1), at(c, r1, i + 1), at(c, r1, i), &middle, color, m);
    for (int e = 0; e < 2; ++e) {
        const Point &o = e ? c : a;
        const float r = e ? r1 : r0;
        if (r < .2f)
            continue;
        for (int i = 1; i + 1 < n; i += 2)
            face(b, at(o, r, 0), at(o, r, i), at(o, r, i + 1), at(o, r, std::min(i + 2, n - 1)), &middle, end ? end : color, m);
    }
}
// The same upright: pots, lids, bottles.
inline void drum(Builder &b, float x, float z, float y0, float y1, float r0, float r1, unsigned color, Finish m = Plain, unsigned end = 0, int n = 12) {
    tube(b, {x, y0, z}, {x, y1, z}, r0, r1, n, color, m, end);
}
// A disc that looks at the front: clocks, knobs, wheels.
inline void dial(Builder &b, float x, float y, float r, float z0, float z1, unsigned color, Finish m = Plain, int n = 16, float r1 = -1) {
    tube(b, {x, y, z0}, {x, y, z1}, r, r1 < 0 ? r : r1, n, color, m);
}
// Flat shapes that look at the front, from the colour of the bottom to the one of the top.
inline void art(Builder &b, float z, std::initializer_list<Ground> p, unsigned color, Finish m = Plain, unsigned high = 0) {
    const Ground *q = p.begin();
    const Point behind{q[0].x, q[0].z, z - 5};
    face(b, {q[0].x, q[0].z, z}, {q[1].x, q[1].z, z}, {q[2].x, q[2].z, z}, {q[3].x, q[3].z, z}, &behind, color, m, high);
}
inline void flat(Builder &b, float x0, float x1, float y0, float y1, float z, unsigned color, Finish m = Plain, unsigned high = 0) {
    art(b, z, {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}, color, m, high);
}
// A door or drawer with a sunk panel: the light catches its lower edge and leaves the upper one in shadow.
inline void panel(Builder &b, float x0, float x1, float y0, float y1, float z, float rail, unsigned color, Finish m = Upright) {
    const unsigned c = m == Grain ? b.light.pass.timber.body : b.resolve(color);
    b.box(x0, z - 1.5f, x1, z, y0, y1, c, m);
    flat(b, x0 + rail, x1 - rail, y0 + rail, y1 - rail, z + .15f, shade(c, 1.12f), m, shade(c, .5f));
    flat(b, x0 + rail + 1.2f, x1 - rail - 1.2f, y0 + rail + 1.2f, y1 - rail - 1.2f, z + .3f, shade(c, .93f), m);
}
// The four mitred sides of a frame, higher outside.
inline void moulding(Builder &b, float x0, float x1, float y0, float y1, float w, float back, float out, float in, unsigned color, Finish m) {
    const Point o[] = {{x0, y0, out}, {x1, y0, out}, {x1, y1, out}, {x0, y1, out}};
    const Point i[] = {{x0 + w, y0 + w, in}, {x1 - w, y0 + w, in}, {x1 - w, y1 - w, in}, {x0 + w, y1 - w, in}};
    const Point behind{(x0 + x1) / 2, (y0 + y1) / 2, back - 60};
    const unsigned c = b.resolve(color);
    static constexpr float tone[] = {1.12f, .92f, .8f, 1.05f};
    for (int k = 0; k < 4; ++k)
        face(b, o[k], o[(k + 1) % 4], i[(k + 1) % 4], i[k], &behind, shade(c, tone[k]), m);
    const Point middle{(x0 + x1) / 2, (y0 + y1) / 2, (back + out) / 2};
    face(b, {x1, y0, back}, {x1, y0, out}, {x1, y1, out}, {x1, y1, back}, &middle, shade(c, .85f), m);
    face(b, {x0, y1, back}, {x1, y1, back}, {x1, y1, out}, {x0, y1, out}, &middle, c, m);
    face(b, {x0, y0, back}, {x0, y0, out}, {x0, y1, out}, {x0, y1, back}, &middle, shade(c, .85f), m);
}
// Corners of an oval in a rectangle drawn in by inset, and of a rectangle with rounded corners: rings for loft.
inline void ovalRing(Ground *r, int n, float x0, float z0, float x1, float z1, float in = 0) {
    for (int i = 0; i < n; ++i) {
        const float a = (i + .5f) * 2 * PI / n;
        r[i] = {(x0 + x1) / 2 + ((x1 - x0) / 2 - in) * cosf(a), (z0 + z1) / 2 + ((z1 - z0) / 2 - in) * sinf(a)};
    }
}
inline void softRing(Ground *r, float x0, float z0, float x1, float z1, float in, float radius) { // 12 corners.
    static constexpr float cx[] = {1, -1, -1, 1}, cz[] = {1, 1, -1, -1};
    for (int k = 0; k < 4; ++k)
        for (int i = 0; i < 3; ++i) {
            const float a = k * PI / 2 + i * PI / 4, q = std::max(.1f, radius - in);
            r[k * 3 + i] = {(cx[k] > 0 ? x1 - in - q : x0 + in + q) + q * cosf(a), (cz[k] > 0 ? z1 - in - q : z0 + in + q) + q * sinf(a)};
        }
}
// A round or oval top whose edge is soft above and below: tables, stools, lids.
inline void oval(Builder &b, float x0, float z0, float x1, float z1, float y0, float y1, float edge, unsigned color, Finish m = Plain, unsigned high = 0, int n = 24) {
    Ground under[32], side[32], mid[32], up[32];
    ovalRing(under, n, x0, z0, x1, z1, edge), ovalRing(side, n, x0, z0, x1, z1), ovalRing(mid, n, x0, z0, x1, z1, edge * .4f), ovalRing(up, n, x0, z0, x1, z1, edge * 1.3f);
    const unsigned c = m == Grain ? b.light.pass.timber.body : b.resolve(color), t = high ? high : c;
    const float h = std::min(edge, (y1 - y0) * .4f);
    loft(b, under, side, n, y0, y0 + h, shade(c, .8f), m, c, false), loft(b, side, side, n, y0 + h, y1 - h, c, m, 0, false);
    loft(b, side, mid, n, y1 - h, y1 - h * .35f, c, m, shade(t, 1.06f), false), loft(b, mid, up, n, y1 - h * .35f, y1, shade(t, 1.08f), m, t, true);
}
// The front of a machine or a cabinet: a slab whose standing edges and upper edge are rounded off.
inline void slab(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1, float edge, unsigned color, Finish m = Plain, unsigned high = 0) {
    auto ring = [&](Ground *r, float in) { r[0] = {x0 + in, z0}, r[1] = {x1 - in, z0}, r[2] = {x1 - in, z1 - edge}, r[3] = {x1 - edge, z1 - in}, r[4] = {x0 + edge, z1 - in}, r[5] = {x0 + in, z1 - edge}; };
    Ground side[6], up[6];
    ring(side, 0), ring(up, edge * .5f);
    loft(b, side, side, 6, y0, y1 - edge * .5f, color, m, high, false), loft(b, side, up, 6, y1 - edge * .5f, y1, high ? high : color, m);
}
// What lies between two rings at one height: the rim of a bowl.
inline void rim(Builder &b, const Ground *out, const Ground *in, int n, float y, unsigned color, Finish m, float yIn = -1) {
    const float q = yIn < 0 ? y : yIn;
    const Point below{in[0].x, y - 60, in[0].z};
    for (int i = 0; i < n; ++i) {
        const int k = (i + 1) % n;
        face(b, {out[i].x, y, out[i].z}, {out[k].x, y, out[k].z}, {in[k].x, q, in[k].z}, {in[i].x, q, in[i].z}, &below, color, m);
    }
}
// The inside of a bowl from its rim down to its floor, darker below.
inline void hollow(Builder &b, const Ground *up, const Ground *low, int n, float y1, float y0, unsigned color, Finish m) {
    Ground c{};
    for (int i = 0; i < n; ++i)
        c.x += up[i].x / n, c.z += up[i].z / n;
    for (int i = 0; i < n; ++i) {
        const int k = (i + 1) % n;
        const Point behind{up[i].x + up[k].x - c.x, (y0 + y1) / 2 - 4, up[i].z + up[k].z - c.z};
        face(b, {low[i].x, y0, low[i].z}, {low[k].x, y0, low[k].z}, {up[k].x, y1, up[k].z}, {up[i].x, y1, up[i].z}, &behind, shade(color, .84f), m, shade(color, .97f));
    }
    const Point below{c.x, y0 - 20, c.z};
    for (int i = 1; i + 1 < n; i += 2) {
        const int k = std::min(i + 2, n - 1);
        face(b, {low[0].x, y0, low[0].z}, {low[i].x, y0, low[i].z}, {low[i + 1].x, y0, low[i + 1].z}, {low[k].x, y0, low[k].z}, &below, shade(color, .88f), m);
    }
}
// A flat top with a square hole in it.
inline void pierced(Builder &b, float x0, float z0, float x1, float z1, float a0, float c0, float a1, float c1, float y0, float y1, unsigned color, Finish m) {
    b.box(x0, z0, x1, c0, y0, y1, color, m), b.box(x0, c1, x1, z1, y0, y1, color, m);
    b.box(x0, c0, a0, c1, y0, y1, color, m), b.box(a1, c0, x1, c1, y0, y1, color, m);
}
// A handle: a bar on two posts, lying or standing.
inline void pull(Builder &b, float x, float y, float z, float length, bool standing, unsigned color = Handle) {
    const float h = length / 2;
    if (standing) {
        b.box(x - .6f, z + 1.4f, x + .6f, z + 2.6f, y - h, y + h, color, Brushed);
        for (float s : {-1.f, 1.f})
            b.box(x - .5f, z, x + .5f, z + 1.4f, y + s * (h - 1.5f) - .5f, y + s * (h - 1.5f) + .5f, color, Brushed);
    } else {
        b.box(x - h, z + 1.4f, x + h, z + 2.6f, y - .6f, y + .6f, color, Brushed);
        for (float s : {-1.f, 1.f})
            b.box(x + s * (h - 1.5f) - .5f, z, x + s * (h - 1.5f) + .5f, z + 1.4f, y - .5f, y + .5f, color, Brushed);
    }
}
// A small knob of a door or drawer.
inline void button(Builder &b, float x, float y, float z, unsigned color = Handle, float r = 1.5f) { dial(b, x, y, r, z, z + 2.2f, color, Brushed, 8, r * .8f); }
// Books of different heights with labels on their spines, some gaps, one leaning at the end.
void volumes(Builder &b, float x0, float x1, float z0, float z1, float y0, float y1, unsigned salt);
// A drooping leaf from a point, in a direction around the plant.
void leaf(Builder &b, Point from, float angle, float length, float width, float drop, unsigned color);
// What fills the floor and the yard, src/props_room.cpp.
bool roomModel(Builder &b, int kind);
// The basic furniture of a house: living room, bedrooms and storage in src/props_home.cpp, kitchen, bathroom and
// laundry in src/props_kitchen.cpp.
bool homeModel(Builder &b, int kind);
bool kitchenModel(Builder &b, int kind);
// Offices, lobbies, washrooms, gym and club of the buildings, in src/props_office.cpp.
bool officeModel(Builder &b, int kind);
// Windows, doors and the timber around them, in src/props_openings.cpp.
void skirting(const Fixture &o, const Light &light, float cut);
void doorCasing(const Fixture &o, const Light &light, float cut); // Jambs, and what lies over a door or an archway.
void doorLeaf(const Fixture &o, const Light &light, float cut);
void window(const Fixture &o, const Light &light, float cut); // Without the wall, the glass and the curtains.
} // namespace shapes3d
