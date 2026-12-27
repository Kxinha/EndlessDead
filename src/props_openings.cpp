#include "forms.h"

// Windows, doors and the timber around them: casings, skirting, sashes, leaves. Real centimetres: x along the wall, z
// through it, and the front (z = D) is always the face that looks at the camera. The back never shows, so only the
// front gets details.
namespace shapes3d {
namespace {
constexpr float sill = grid::sillCm, head = grid::windowTopCm, door = grid::doorCm;
constexpr unsigned glassTone = 0x26343e, steelDark = 0x5c6166;

struct Opening {
    Fixture placed; // Turned so that its front looks at the camera: quarter turns 0 and 3.
    Builder b;
    bool indoors;   // What the front looks at.
    unsigned trim, body;
    Opening(const Fixture &o, const Light &light, float cut)
        : placed(o), b{placed, light, {}, across(o), through(o), across(o), through(o), cut * 100},
          indoors(!(o.visual & (o.turn ? OutdoorX : OutdoorZ))), trim(shade(light.pass.timber.trim, 1.35f)), body(light.pass.timber.body) {
        placed.turn = o.turn ? 3 : 0;
    }
    Opening(const Opening &) = delete;
    static float across(const Fixture &o) { return std::max(1.f, (o.turn ? o.box.front - o.box.z : o.box.right - o.box.x) * 100); }
    static float through(const Fixture &o) { return std::max(1.f, (o.turn ? o.box.right - o.box.x : o.box.front - o.box.z) * 100); }
};
// A board against the wall with a raised middle and two grooves, standing or lying.
void casing(Builder &b, float x0, float x1, float y0, float y1, float z, bool standing, unsigned c) {
    const Finish m = standing ? Upright : Timbered;
    const float in = 1.3f, sx = standing ? in : 0, sy = standing ? 0 : in;
    b.box(x0, z, x1, z + 1.3f, y0, y1, shade(c, .86f), m);
    b.box(x0 + sx, z + 1.3f, x1 - sx, z + 2.1f, y0 + sy, y1 - sy, c, m);
    const float size = standing ? x1 - x0 : y1 - y0;
    for (float t : {.3f, .62f})
        standing ? flat(b, x0 + size * t, x0 + size * (t + .08f), y0, y1, z + 2.15f, shade(c, .62f), m)
                 : flat(b, x0, x1, y0 + size * t, y0 + size * (t + .08f), z + 2.15f, shade(c, .62f), m);
}
// Four rails around a pane, with the bead that holds the glass and its shadow under the upper one.
void sash(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1, float wide, float foot, unsigned c, Finish across, Finish up) {
    b.box(x0, z0, x0 + wide, z1, y0, y1, c, up), b.box(x1 - wide, z0, x1, z1, y0, y1, c, up);
    b.box(x0 + wide, z0, x1 - wide, z1, y0, y0 + foot, c, across), b.box(x0 + wide, z0, x1 - wide, z1, y1 - wide, y1, c, across);
    const float in = z1 - 1.2f;
    flat(b, x0 + wide, x1 - wide, y0 + foot, y0 + foot + .9f, in, shade(c, 1.15f), across);
    flat(b, x0 + wide, x1 - wide, y1 - wide - .9f, y1 - wide, in, shade(c, .5f), across);
    flat(b, x0 + wide, x0 + wide + .8f, y0 + foot, y1 - wide, in, shade(c, .6f), up);
    flat(b, x1 - wide - .8f, x1 - wide, y0 + foot, y1 - wide, in, shade(c, 1.1f), up);
}
// A lever or a knob on its plate, with the keyhole. side: where the leaf goes on from the lock, -1 or 1.
void handle(Builder &b, float x, float y, float z, float side, bool lever, unsigned c) {
    b.box(x - 2.2f, z, x + 2.2f, z + .6f, y - 11, y + 6, shade(c, .82f), Brushed);
    if (lever) {
        dial(b, x, y, 1.5f, z + .6f, z + 4, c, Brushed, 8);
        b.box(std::min(x - 1.2f, x + side * 12), z + 3.4f, std::max(x + 1.2f, x + side * 12), z + 5.2f, y - .9f, y + .9f, c, Brushed);
    } else {
        dial(b, x, y, 1.3f, z + .6f, z + 3, shade(c, .8f), Brushed, 8);
        dial(b, x, y, 2, z + 3, z + 4.2f, c, Brushed, 10, 3), dial(b, x, y, 3, z + 4.2f, z + 6, shade(c, 1.1f), Brushed, 10, 1.8f);
    }
    flat(b, x - .5f, x + .5f, y - 8.6f, y - 5.8f, z + .65f, 0x181410);
}
struct Field {
    float x0, x1, y0, y1;
};
// Stiles and rails around sunk fields, each with a raised middle. The core lies 1.4 cm behind the front.
void panelled(Builder &b, float W, float T, const Field *f, int n, unsigned c) {
    b.box(0, 0, W, T - 1.4f, 0, door, shade(c, .8f), Upright);
    for (int i = 0; i < n; ++i) {
        const auto [x0, x1, y0, y1] = f[i];
        flat(b, x0, x1, y1 - 1.8f, y1, T - 1.3f, shade(c, .45f), Timbered, shade(c, .38f)); // Under the upper rail.
        taper(b, x0 + 2, T - 6, x1 - 2, T - 1.3f, y0 + 2.2f, y1 - 2.6f, 0, 0, shade(c, .94f), Upright);
        block(b, x0 + 4.2f, T - 6, x1 - 4.2f, T - .5f, y0 + 4.6f, y1 - 5, .8f, shade(c, 1.03f), Upright);
    }
}
void rail(Builder &b, float x0, float x1, float T, float y0, float y1, unsigned c, bool standing) {
    b.box(x0, T - 1.4f, x1, T, y0, y1, c, standing ? Upright : Timbered);
}
void houseLeaf(Builder &b, float W, float T, float lock, unsigned c, int style) {
    static constexpr float two[] = {0, 22, 92, 106, 198}, three[] = {0, 20, 78, 90, 152, 162, 200}, five[] = {0, 16, 47, 55, 86, 94, 125, 133, 164, 172, 200};
    const float *y = style == 0 ? three : style == 1 ? two : five;
    const int rows = style == 0 ? 3 : style == 1 ? 2 : 5;
    const float edge = 11;
    Field f[6];
    int n = 0;
    for (int r = 0; r < rows; ++r) {
        const float y0 = y[r * 2 + 1], y1 = y[r * 2 + 2];
        if (style == 0) // Six panels, in pairs.
            f[n++] = {edge, W / 2 - 4.5f, y0, y1}, f[n++] = {W / 2 + 4.5f, W - edge, y0, y1};
        else
            f[n++] = {edge, W - edge, y0, y1};
    }
    panelled(b, W, T, f, n, c);
    for (float x : {0.f, W - edge})
        rail(b, x, x + edge, T, 0, door, c, true);
    for (int r = 0; r <= rows; ++r)
        rail(b, edge, W - edge, T, r ? y[r * 2] : 0, r < rows ? y[r * 2 + 1] : door, shade(c, r % 2 ? .97f : 1.02f), false);
    if (style == 0)
        for (int r = 0; r < rows; ++r)
            rail(b, W / 2 - 4.5f, W / 2 + 4.5f, T, y[r * 2 + 1], y[r * 2 + 2], c, true);
    handle(b, lock, 98, T, lock < W / 2 ? 1 : -1, style == 2, style == 2 ? steel : brass);
}
// The way in from the street: heavier, painted, with three small panes, a letter slot and a kick plate.
void streetLeaf(Builder &b, float W, float T, float lock, unsigned c) {
    const float edge = 11, third = (W - 2 * edge - 10) / 3;
    const Field f[] = {{edge, W / 2 - 4.5f, 30, 90}, {W / 2 + 4.5f, W - edge, 30, 90}, {edge, W / 2 - 4.5f, 108, 154}, {W / 2 + 4.5f, W - edge, 108, 154}};
    panelled(b, W, T, f, 4, c);
    for (float x : {0.f, W - edge})
        rail(b, x, x + edge, T, 0, door, c, true);
    rail(b, edge, W - edge, T, 0, 30, c, false), rail(b, edge, W - edge, T, 90, 108, c, false);
    rail(b, edge, W - edge, T, 154, 166, c, false), rail(b, edge, W - edge, T, 194, door, c, false);
    rail(b, W / 2 - 4.5f, W / 2 + 4.5f, T, 30, 90, c, true), rail(b, W / 2 - 4.5f, W / 2 + 4.5f, T, 108, 154, c, true);
    for (int i = 0; i < 3; ++i) {
        const float x = edge + i * (third + 5);
        flat(b, x, x + third, 166, 194, T - 1.2f, glassTone, Gloss, 0x4a6070);
        flat(b, x, x + third, 192.4f, 194, T - 1.1f, shade(c, .4f), Timbered);
        if (i)
            rail(b, x - 5, x, T, 166, 194, c, true);
    }
    flat(b, 5, W - 5, 4, 22, T + .15f, shade(brass, .8f), Brushed, brass); // Kick plate.
    b.box(W / 2 - 14, T, W / 2 + 14, T + .7f, 95.5f, 102.5f, brass, Brushed), flat(b, W / 2 - 11, W / 2 + 11, 97.6f, 100.4f, T + .75f, 0x2a2018);
    handle(b, lock, 98, T, lock < W / 2 ? 1 : -1, false, brass);
    dial(b, lock, 122, 2.4f, T, T + 1.4f, brass, Brushed, 10); // Deadbolt.
}
// Offices and flats: a smooth veneered leaf with steel fittings.
void flushLeaf(Builder &b, float W, float T, float lock, unsigned c) {
    b.box(0, 0, W, T, 0, door, c, Upright);
    for (float x : {.8f, W - 1.6f})
        flat(b, x, x + .8f, 1, door - 1, T + .1f, shade(c, .6f), Upright);
    flat(b, 1, W - 1, door - 2, door - 1.2f, T + .1f, shade(c, .6f), Timbered);
    for (float y : {70.f, 140.f}) // Inlaid steel lines.
        flat(b, 1.6f, W - 1.6f, y, y + .9f, T + .1f, 0x9a9ea0, Brushed);
    flat(b, 4, W - 4, 3, 20, T + .15f, 0x8e9294, Brushed, 0xa8acae);
    handle(b, lock, 100, T, lock < W / 2 ? 1 : -1, true, steel);
}
// Stairwells: painted steel with a narrow wired pane, a push bar and a closer.
void fireLeaf(Builder &b, float W, float T, float lock) {
    const unsigned c = 0x8a4038;
    b.box(0, 0, W, T, 0, door, c, Enamel);
    flat(b, 1.2f, W - 1.2f, 1, 2, T + .1f, shade(c, .55f)), flat(b, 1.2f, W - 1.2f, door - 2, door - 1, T + .1f, shade(c, .55f));
    const float x = lock < W / 2 ? 16 : W - 34;
    moulding(b, x - 2, x + 20, 124, 184, 2, T, T + 1, T + .3f, steelDark, Brushed);
    flat(b, x, x + 18, 126, 182, T + .2f, glassTone, Gloss, 0x4a6070);
    for (int i = 1; i < 3; ++i)
        flat(b, x + i * 6 - .2f, x + i * 6 + .2f, 126, 182, T + .25f, 0x6a767c);
    for (int i = 1; i < 9; ++i)
        flat(b, x, x + 18, 126 + i * 6.2f, 126.4f + i * 6.2f, T + .25f, 0x6a767c);
    b.box(7, T, 13, T + 5, 97, 105, steelDark, Brushed), b.box(W - 13, T, W - 7, T + 5, 97, 105, steelDark, Brushed);
    b.box(10, T + 3, W - 10, T + 6, 99, 103, 0xb8bcbe, Brushed);
    flat(b, 4, W - 4, 3, 24, T + .15f, 0x8e9294, Brushed, 0xa8acae);
    b.box(lock < W / 2 ? W - 34 : 6, T, lock < W / 2 ? W - 6 : 34, T + 5, door - 12, door - 6, 0x8a8e90, Brushed); // Closer.
}
void leaf(const Fixture &o, const Light &light, float cut, bool outdoors) {
    // Closed it fills the opening. Open, it has swung a quarter turn around its first edge, into the wall's +Z or -X.
    constexpr float T = 4.5f, thick = T * .01f;
    const bool closed = o.flags & Solid, alongZ = o.turn;
    const Ground c = o.center();
    const float wide = alongZ ? o.box.front - o.box.z : o.box.right - o.box.x;
    Fixture at = o;
    if (closed && alongZ)
        at.box = {c.x - thick / 2, o.box.z, c.x + thick / 2, o.box.front};
    else if (closed)
        at.box = {o.box.x, c.z - thick / 2, o.box.right, c.z + thick / 2};
    else if (alongZ)
        at.box = {c.x - wide, o.box.z, c.x, o.box.z + thick};
    else
        at.box = {o.box.x, c.z, o.box.x + thick, c.z + wide};
    at.turn = closed == alongZ ? 3 : 0;
    Light own = light;
    if (!closed) // It stands out of the wall: lit by the floor beside it.
        own.o = &at, own.pass.jointCount = 0;
    const float W = wide * 100;
    Builder b{at, own, {}, W, T, W, T, cut * 100};
    const bool hingeFirst = closed && !alongZ;
    const float lock = hingeFirst ? W - 6 : 6;
    const Timber &timber = light.pass.timber;
    if (o.visual & fireDoor)
        fireLeaf(b, W, T, lock);
    else if (light.pass.tower)
        flushLeaf(b, W, T, lock, timber.body);
    else if (outdoors) {
        const unsigned paints[] = {timber.body, 0x35503f, 0x7a2f2a, 0x33475c};
        streetLeaf(b, W, T, lock, paints[hash(timber.body) % 4]);
    } else
        houseLeaf(b, W, T, lock, timber.body, hash(timber.body * 7) % 3);
    for (float y : {24.f, 104.f, 184.f}) { // Knuckles of the hinges.
        const float x = hingeFirst ? .2f : W - 1.4f;
        b.box(x, T, x + 1.2f, T + 1.1f, y, y + 9, light.pass.tower ? 0x9a9ea0 : shade(brass, .85f), Brushed);
    }
}
} // namespace

void skirting(const Fixture &o, const Light &light, float cut) {
    Opening w(o, light, cut);
    if (!w.indoors)
        return;
    Builder &b = w.b;
    const unsigned c = w.trim;
    constexpr unsigned pvc = 0xe9e8e4;
    const float start = o.turn ? o.box.z : o.box.x;
    for (int i = 0; i < light.pass.skirtCount; ++i) { // The part of the wall may be shorter than the stretch.
        const Skirt &s = light.pass.skirts[i];
        float x0 = std::max(0.f, (s.lo - start) * 100), x1 = std::min(b.W, (s.hi - start) * 100);
        if (x1 - x0 < .1f)
            continue;
        if (o.turn) // Seen from the front, a turned wall runs the other way.
            x0 = b.W - x0, x1 = b.W - x1, std::swap(x0, x1);
        if (s.white) { // One smooth piece. Its top is thinner than a pixel: with the tone of the front it does not sparkle.
            b.box(x0, b.D, x1, b.D + 1.2f, 0, 7.5f, pvc, Porcelain, shade(pvc, .74f), Porcelain);
            continue;
        }
        b.box(x0, b.D, x1, b.D + 1.5f, 0, 9, c, Timbered);
        b.box(x0, b.D, x1, b.D + .9f, 9, 11, shade(c, 1.18f), Timbered); // Its moulded edge.
        b.box(x0, b.D + 1.5f, x1, b.D + 2.4f, 0, 1.8f, shade(c, .8f), Timbered); // Shoe.
    }
}
void doorCasing(const Fixture &o, const Light &light, float cut) {
    Opening w(o, light, cut);
    Builder &b = w.b;
    const unsigned c = w.trim;
    const float D = b.D;
    if (o.piece == Jamb + 1) {
        b.box(0, -1.8f, b.W, D, 0, 220, shade(c, .9f), Upright);
        casing(b, 0, b.W, 0, 220, D, true, c);
        b.box(-.3f, D, b.W + .3f, D + 2.9f, 0, 15, shade(c, 1.04f), Upright); // Plinth.
        b.box(-1.2f, D, b.W + 1.2f, D + 3.4f, 219.4f, 222.6f, shade(c, 1.1f), Timbered);
        return;
    }
    b.box(0, -1.8f, b.W, D, door, 220, shade(c, .9f), Timbered);
    casing(b, 0, b.W, door, 220, D, false, c);
    b.box(1.2f, D, b.W - 1.2f, D + 3.4f, 219.4f, 222.6f, shade(c, 1.1f), Timbered);
}
void doorLeaf(const Fixture &o, const Light &light, float cut) {
    const bool outdoors = o.visual & (OutdoorX | OutdoorZ) || (o.visual & 3) == Facade + 1;
    if (cut < .05f) { // Cut down while closed, a threshold keeps the doorway from reading as open floor.
        if (o.flags & Solid) {
            Opening w(o, light, 1);
            w.b.box(0, 0, w.b.W, w.b.D, 0, 2, w.body, Timbered);
        }
        return;
    }
    if (outdoors && !light.pass.bare) {
        Opening w(o, light, cut);
        w.b.box(0, 1, w.b.W, w.b.D - 1, 0, 1.4f, 0x8a8478, Brushed);
    }
    leaf(o, light, cut, outdoors);
}
void window(const Fixture &o, const Light &light, float cut) {
    Opening w(o, light, cut);
    Builder &b = w.b;
    const float W = b.W, D = b.D;
    const bool bare = light.pass.bare, metal = light.pass.tower || o.visual & barredWindow;
    const unsigned c = metal ? 0x6c7276 : w.trim, stone = light.pass.stone;
    const Finish across = metal ? Brushed : Timbered, up = metal ? Brushed : Upright;
    // The ledge: a slab with a thinner lip over it, on both faces. With the curtains closed it cannot peek around them.
    const float out = o.flags & Opaque ? 0 : 4, side = o.flags & Opaque ? 0 : 3;
    b.box(-side * .5f, -out * .6f, W + side * .5f, D + out * .6f, sill - 5, sill - 2.4f, shade(stone, .86f), Polished);
    b.box(-side, -out, W + side, D + out, sill - 2.4f, sill, stone, Polished);
    // The reveal, over the sliced ends of the wall.
    b.box(0, .5f, 1.4f, D - .5f, sill, head, shade(c, 1.05f), up), b.box(W - 1.4f, .5f, W, D - .5f, sill, head, shade(c, .9f), up);
    if (!bare && w.indoors) {
        for (float x : {-6.f, W - .8f})
            casing(b, x, x + 6.8f, sill, head + 7, D, true, c);
        casing(b, .8f, W - .8f, head - .4f, head + 7, D, false, c);
        b.box(-4, D, W + 4, D + 1.6f, sill - 12, sill - 5, c, across); // Apron.
    } else if (!bare && !metal) { // Outside: a stone lintel with its keystone.
        const unsigned pale = ((stone >> 1) & 0x7f7f7f) + 0x5a564c; // Weathered, whatever the sill is made of.
        b.box(-9, D, W + 9, D + 1.6f, head, head + 13, shade(pale, .92f), Cement);
        b.box(W / 2 - 6, D, W / 2 + 6, D + 2.8f, head, head + 15, pale, Cement);
    }
    const float z0 = D * .34f, z1 = D * .64f, mid = (z0 + z1) / 2, x0 = 1.4f, x1 = W - 1.4f;
    if (o.visual & sashWindow) { // Two sashes that slide up and down: the lower one runs nearer to the room.
        const float meet = (sill + head) / 2 + 2;
        const float upper0 = w.indoors ? z0 : mid, upper1 = w.indoors ? mid : z1, lower0 = w.indoors ? mid : z0, lower1 = w.indoors ? z1 : mid;
        for (float x : {x0, x1 - 1.6f}) // Tracks.
            b.box(x, z0, x + 1.6f, z1 + 1, sill, head, shade(c, .72f), up);
        sash(b, x0 + 1.6f, x1 - 1.6f, meet - 3, head - 1, upper0, upper1, 4.2f, 4, c, across, up);
        sash(b, x0 + 1.6f, x1 - 1.6f, sill, meet + 1, lower0, lower1, 4.2f, 7, shade(c, 1.06f), across, up);
        const float zu = (upper0 + upper1) / 2, y0 = meet + 1, y1 = head - 5.2f;
        const int cols = std::max(2, int(lroundf(W / 40)));
        for (int i = 1; i < cols; ++i) { // Bars of the small panes, only above.
            const float x = x0 + (x1 - x0) * i / cols;
            b.box(x - .9f, zu - .9f, x + .9f, zu + .9f, y0, y1, c, up);
        }
        b.box(x0 + 5, zu - .8f, x1 - 5, zu + .8f, (y0 + y1) / 2 - .9f, (y0 + y1) / 2 + .9f, c, across);
        if (w.indoors) {
            b.box(W / 2 - 3.4f, lower0, W / 2 + 3.4f, lower1 - .6f, meet + 1, meet + 2.2f, brass, Brushed); // The lock.
            b.box(W / 2 - .8f, lower1 - 2, W / 2 + 4.6f, lower1 - .8f, meet + 2.2f, meet + 3.4f, shade(brass, 1.15f), Brushed);
            for (float x : {W * .28f, W * .72f}) // Lifts.
                b.box(x - 4, lower1, x + 4, lower1 + 1.6f, sill + 2.6f, sill + 4.6f, brass, Brushed);
        }
    } else if (o.visual & barredWindow) {
        sash(b, x0, x1, sill, head, z0, z1, 4.5f, 4.5f, c, across, up);
        const float z = D * .84f;
        const int bars = std::max(2, int(lroundf(W / 13)));
        for (int i = 1; i < bars; ++i)
            tube(b, {W * i / bars, sill, z}, {W * i / bars, head, z}, 1.1f, 1.1f, 8, 0x565a5e, Iron);
        for (float y : {sill + 22, head - 24})
            b.box(0, z - .7f, W, z + 1.6f, y, y + 2.6f, 0x4a4e52, Iron);
    } else { // Casements: two leaves, or one when narrow, each with a bar across its upper third.
        const int leaves = W > 100 ? 2 : 1;
        b.box(x0, z0, x1, z1 - 1, sill, sill + 1.6f, shade(c, .8f), across), b.box(x0, z0, x1, z1 - 1, head - 1.6f, head, shade(c, .8f), across);
        const float each = (x1 - x0) / leaves, bar = sill + (head - sill) * .68f;
        for (int i = 0; i < leaves; ++i) {
            const float a = x0 + i * each + .3f, e = a + each - .6f;
            sash(b, a, e, sill + 1.6f, head - 1.6f, z0, z1, 5, 6.5f, shade(c, i ? 1.05f : 1), across, up);
            if (!metal)
                b.box(a + 5, mid - 1, e - 5, mid + 1, bar - 1, bar + 1, c, across), b.box((a + e) / 2 - 1, mid - 1, (a + e) / 2 + 1, mid + 1, bar + 1, head - 6.6f, c, up);
        }
        if (leaves == 2)
            b.box(W / 2 - 1.8f, z1, W / 2 + 1.8f, z1 + .8f, sill + 2, head - 2, shade(c, .92f), up); // Covers the joint.
        if (w.indoors) {
            const float x = leaves == 2 ? W / 2 : x1 - 3, y = sill + 46, z = z1 + (leaves == 2 ? .8f : 0);
            b.box(x - 1.1f, z, x + 1.1f, z + .8f, y - 5, y + 5, metal ? steel : brass, Brushed);
            b.box(x - .8f, z + .8f, x + .8f, z + 2.4f, y - 9, y + 1.4f, metal ? 0xc8ccce : shade(brass, 1.12f), Brushed);
        }
    }
}
} // namespace shapes3d
