#include "forms.h"

// Kitchen, bathroom and laundry. Fronts stay on the same line and worktops go from side to side without a gap,
// because counters, sinks and corners stand against each other. Forms in forms.h.
namespace shapes3d {
namespace {
constexpr unsigned black = 0x1e2022, chrome = 0xc4c8ca, china = 0xf0efe8, screen = 0x1a2422;

// Cabinet with its plinth, open above where a bowl hangs in it.
void carcass(Builder &b, float W, float D, float y0, float y1, unsigned c, bool open) {
    b.box(1, 0, W - 1, D - 6, 0, y0, dark);
    b.box(0, 0, W, D, y0, open ? 66 : y1, c, Upright);
    if (open)
        b.box(0, 0, W, 2, 66, y1, c, Upright), b.box(0, D - 2, W, D, 66, y1, c, Upright), b.box(0, 2, 2, D - 2, 66, y1, c, Upright), b.box(W - 2, 2, W, D - 2, 66, y1, c, Upright);
}
// A row of doors with a sunk panel, hinged in pairs. low: the handle sits near the bottom, as in a wall cabinet.
void doors(Builder &b, float x0, float x1, float z, float y0, float y1, int n, unsigned c, bool low = false) {
    const float w = (x1 - x0) / n;
    b.box(x0 + .4f, z - 2, x1 - .4f, z - 1.2f, y0 + .4f, y1 - .4f, dark);
    for (int i = 0; i < n; ++i) {
        const float a = x0 + i * w + (i ? .35f : 0), e = x0 + (i + 1) * w - (i + 1 < n ? .35f : 0), h = std::min(14.f, (y1 - y0) * .3f), y = low ? y0 + h / 2 + 5 : y1 - h / 2 - 5;
        panel(b, a, e, y0 + .3f, y1 - .3f, z, 5, c);
        pull(b, i % 2 || n == 1 ? a + 3 : e - 3, y, z, h, true);
    }
}
void drawers(Builder &b, float x0, float x1, float z, float y0, float y1, int n, unsigned c) {
    const float w = (x1 - x0) / n;
    b.box(x0 + .4f, z - 2, x1 - .4f, z - 1.2f, y0 + .4f, y1 - .4f, dark);
    for (int i = 0; i < n; ++i) {
        const float a = x0 + i * w + (i ? .35f : 0), e = x0 + (i + 1) * w - (i + 1 < n ? .35f : 0);
        panel(b, a, e, y0 + .3f, y1 - .3f, z, 2.6f, c, Timbered);
        pull(b, (a + e) / 2, (y0 + y1) / 2, z, std::min(14.f, w * .4f), false);
    }
}
// The worktop turns down at the front.
void worktop(Builder &b, float x0, float x1, float D, float y0, float y1, unsigned c, Finish m) {
    b.box(x0, 0, x1, D - 1.2f, y0, y1, c, m), b.slope(x0, D - 1.2f, x1, D, y0, y1, y1 - 1.1f, c, m);
}
// A tap: a neck that bends over the bowl, with its two levers.
void tap(Builder &b, float x, float z, float y, float h, float reach, unsigned c) {
    drum(b, x, z, y, y + 2, 2.8f, 2.2f, c, Brushed, 0, 10), drum(b, x, z, y + 2, y + h * .7f, 1.2f, 1.1f, c, Brushed, 0, 8);
    const Point p[] = {{x, y + h * .7f, z}, {x, y + h * .94f, z + reach * .22f}, {x, y + h, z + reach * .58f}, {x, y + h * .86f, z + reach * .95f}, {x, y + h * .7f, z + reach}};
    for (int i = 0; i < 4; ++i)
        tube(b, p[i], p[i + 1], 1.1f, 1.1f, 8, c, Brushed);
    for (float s : {-1.f, 1.f})
        drum(b, x + s * 7, z, y, y + 3.4f, 1.8f, 1.4f, c, Brushed, 0, 8), tube(b, {x + s * 7, y + 3.8f, z - .6f}, {x + s * 11, y + 4.6f, z + 1.6f}, .7f, .5f, 6, c, Brushed);
}
void ringOf(Ground *r, float x0, float z0, float x1, float z1) { r[0] = {x0, z0}, r[1] = {x1, z0}, r[2] = {x1, z1}, r[3] = {x0, z1}; }
// Taps, mirror and bowl of a bathroom cabinet, around x.
void washPlace(Builder &b, float x, float D, unsigned metal) {
    Ground up[12], low[12], edge[12], hole[12];
    softRing(up, x - 21, 11, x + 21, D - 5, 0, 7), softRing(low, x - 21, 11, x + 21, D - 5, 7, 7), softRing(edge, x - 21, 11, x + 21, D - 5, 0, .2f);
    softRing(hole, x - 21, 11, x + 21, D - 5, 0, 7);
    rim(b, edge, hole, 12, 85, china, Porcelain), hollow(b, up, low, 12, 85, 72, 0xe4e8e6, Porcelain);
    drum(b, x, D / 2 + 3, 72, 72.3f, 2, 2, 0x8a8e90, Brushed, 0x3a3c3e, 10);
    tap(b, x, 6, 85, 15, 12, metal);
    b.box(x - 24, 0, x + 24, 1.4f, 100, 172, shade(b.resolve(metal), .7f), Brushed);
    moulding(b, x - 24, x + 24, 100, 172, 2, 1.4f, 2.4f, 1.8f, metal, Brushed), flat(b, x - 22, x + 22, 102, 170, 1.9f, 0x9ab6c0, Mirror);
}
// An iron grate over a flame, with its burner.
void burner(Builder &b, float x, float z, float r) {
    drum(b, x, z, 90, 90.5f, r + 2.6f, r + 2.6f, 0x3a3c3e, Gloss, 0, 14), drum(b, x, z, 90.5f, 91.8f, r * .62f, r * .56f, 0x9a9ea0, Brushed, 0, 12), drum(b, x, z, 91.8f, 92.6f, r * .5f, r * .42f, black, Iron, 0, 12);
}
void knobs(Builder &b, float x, float y, float z, unsigned c) {
    dial(b, x, y, 2.9f, z, z + .5f, 0xb0b4b6, Brushed, 12), dial(b, x, y, 2.3f, z + .5f, z + 2.4f, c, Gloss, 10, 1.9f), flat(b, x - .3f, x + .3f, y, y + 1.8f, z + 2.6f, 0xe8e6e0);
}
} // namespace

bool kitchenModel(Builder &b, int kind) {
    const float W = b.W, D = b.D;
    const unsigned wood = b.light.pass.timber.body, m = b.resolve(Main);
    switch (kind) {
    case UpperCounter:
    case UpperSink:
    case UpperBasin: {
        const bool bath = kind == UpperBasin;
        const float base = bath ? 175 : 142, depth = bath ? 22 : 34;
        b.box(0, 0, W, depth - 2, base, 213, wood, Upright);
        doors(b, 0, W, depth, base, 212, 2, wood, true);
        b.box(0, 0, W, depth + .6f, 212, 215, shade(wood, .88f), Timbered);
        if (!bath)
            b.box(0, depth - 5, W, depth - 3, base - 2.4f, base, shade(wood, .7f), Timbered);
        return kitchenModel(b, bath ? Basin : kind == UpperSink ? Sink : Counter);
    }
    case UpperCorner: {
        // Two shallow returns share the same back corner.
        b.box(0, 0, W, 32, 142, 213, wood, Upright), b.box(0, 32, 32, D, 142, 213, wood, Upright);
        doors(b, 34, W, 34, 142, 212, 1, wood, true);
        b.box(32, 34, 33.4f, D, 142.4f, 211.6f, shade(wood, .95f), Upright), b.box(33.4f, 39, 33.6f, D - 5, 147.4f, 206.6f, shade(wood, .88f), Upright);
        b.box(33.4f, 36.4f, 35.8f, 37.6f, 149, 162, Handle, Brushed);
        b.box(0, 0, W, 34.6f, 212, 215, shade(wood, .88f), Timbered), b.box(0, 34.6f, 34.6f, D, 212, 215, shade(wood, .88f), Timbered);
        return kitchenModel(b, CounterCorner);
    }
    case CounterCorner:
        b.box(2, 2, W, D, 0, 10, dark), b.box(0, 0, W, D, 10, 86, wood, Upright), b.box(0, 0, W, D, 86, 90, Third, Stone);
        break;
    case Sink:
    case Counter:
    case Island: {
        const bool sink = kind == Sink;
        const int cols = W > 120 ? 3 : 2;
        const unsigned top = b.resolve(Third);
        carcass(b, W, D - 2, 10, 86, wood, sink);
        if (sink)
            doors(b, 0, W, D, 11, 85, cols, wood);
        else
            drawers(b, 0, W, D, 70, 85, cols, wood), doors(b, 0, W, D, 11, 69, cols, wood);
        if (sink) {
            const float c = W / 2;
            pierced(b, 0, 0, W, D - 1.2f, c - 27, 13, c + 27, 47, 86, 90, top, Stone), b.slope(0, D - 1.2f, W, D, 86, 90, 88.9f, top, Stone);
            Ground out[12], in[12], low[12];
            softRing(out, c - 29, 11, c + 29, 49, 0, 5), softRing(in, c - 29, 11, c + 29, 49, 2.6f, 6), softRing(low, c - 29, 11, c + 29, 49, 7, 8);
            loft(b, out, out, 12, 90, 90.6f, 0xb8bcbe, Brushed, 0, false), rim(b, out, in, 12, 90.6f, 0xd0d4d6, Brushed), hollow(b, in, low, 12, 90.6f, 73, 0xb4b8ba, Brushed);
            drum(b, c, 30, 73, 73.4f, 3.4f, 3, 0x8a8e90, Brushed, 0x4a4c4e, 12);
            tap(b, c, 7, 90, 21, 17, chrome);
            // Soap, a sponge and what is left of the dishes.
            drum(b, c - 38, 9, 90, 101, 2.8f, 2.6f, 0x6a8a5a, Gloss, 0, 10), drum(b, c - 38, 9, 101, 104, 1, 1, china, Plain, 0, 6), b.box(c - 38.6f, 9, c - 37.4f, 13, 103.4f, 104.4f, china);
            b.box(c + 34, 8, c + 44, 14, 90, 92.6f, 0xc8a848, Weave), b.box(c + 34, 8, c + 44, 14, 92.6f, 93.6f, 0x4f6a48, Weave);
            break;
        }
        if (kind == Island)
            block(b, -3, -3, W + 3, D + 3, 86, 90, 1, top, Stone);
        else
            worktop(b, 0, W, D, 86, 90, top, Stone);
        const float x = W * .7f + 8, z = D * .2f + 8;
        if (b.seed % 3 == 0) { // A kettle here and there.
            const unsigned c = b.seed % 2 ? 0x8a3a32 : 0xb4b8ba;
            drum(b, x, z, 90, 92, 6.6f, 7.4f, shade(c, .8f), Gloss, 0, 14), drum(b, x, z, 92, 99, 7.4f, 6.4f, c, Gloss, 0, 14), drum(b, x, z, 99, 103, 6.4f, 3, c, Gloss, shade(c, 1.1f), 14);
            drum(b, x, z, 103, 104.6f, 1.2f, .8f, black, Gloss, 0, 8), tube(b, {x + 5, 97, z + 2}, {x + 8.6f, 102, z + 4}, 1.4f, .8f, 6, c, Gloss);
            const Point p[] = {{x - 6, 100, z}, {x - 5, 108, z}, {x, 111, z}, {x + 5, 108, z}, {x + 6, 100, z}};
            for (int i = 0; i < 4; ++i)
                tube(b, p[i], p[i + 1], .8f, .8f, 6, black, Plain);
        } else if (b.seed % 3 == 1) { // A board, a loaf and the knife.
            const float a = W * .15f;
            block(b, a, 6, a + 32, 28, 90, 92, .6f, 0xa9814f, Timbered), b.box(a + 2, 24, a + 20, 25.6f, 92, 92.3f, 0xb8bcbe, Brushed), b.box(a + 20, 23.6f, a + 30, 26, 92, 93.4f, 0x2c2420);
            cushion(b, a + 5, 9, a + 24, 19, 92, 100, 0xa87842, Cloth);
            for (int i = 0; i < 3; ++i)
                b.box(a + 9 + i * 5, 11, a + 10 + i * 5, 17, 100, 100.3f, 0xd0a870, Cloth);
        } else // Jars for flour, sugar and coffee.
            for (int i = 0; i < 3; ++i) {
                const float r = 5 - i * .7f, h = 15 - i * 3.f, u = W * .15f + i * 11.5f;
                drum(b, u, 10, 90, 90 + h, r, r, 0xcfc4ac, Porcelain, 0, 12), drum(b, u, 10, 90 + h, 92 + h, r + .4f, r - .3f, 0x8a6440, Timbered, 0, 12), drum(b, u, 10, 92 + h, 93.4f + h, 1, .7f, 0x8a6440, Timbered, 0, 6);
            }
        break;
    }
    case Stove6:
    case Stove: {
        const unsigned c = m;
        const int cols = kind == Stove6 ? 3 : 2;
        b.box(2, 2, W - 2, D - 8, 0, 6, black), b.box(0, 0, W, D - 3, 6, 87, shade(c, .96f), Enamel);
        slab(b, .6f, W - .6f, 7, 20, D - 3, D - .6f, 1, c, Enamel), b.box(W / 2 - 10, D - .6f, W / 2 + 10, D - .2f, 16, 18, shade(c, .55f)); // Drawer for the pans.
        slab(b, .6f, W - .6f, 21, 69, D - 3, D, 1.2f, c, Enamel);
        moulding(b, 9, W - 9, 28, 57, 2.4f, D, D + .8f, D + .3f, 0x8e9294, Brushed), flat(b, 11.4f, W - 11.4f, 30.4f, 54.6f, D + .4f, 0x0f1214, Gloss, 0x2a3034);
        for (float y : {36.f, 45.f}) // The racks, seen through the glass.
            flat(b, 13, W - 13, y, y + .5f, D + .6f, 0x5a6064, Brushed);
        tube(b, {6, 63.6f, D + 3.4f}, {W - 6, 63.6f, D + 3.4f}, 1.1f, 1.1f, 8, chrome, Brushed);
        for (float x : {8.f, W - 10})
            b.box(x, D, x + 2, D + 3, 62.8f, 64.4f, chrome, Brushed);
        b.slope(0, D - 6, W, D, 70, 88.6f, 87, c, Enamel), flat(b, 1.4f, W - 1.4f, 72, 85.4f, D + .1f, shade(c, .86f), Brushed);
        for (int i = 0; i < cols * 2; ++i)
            knobs(b, 7 + i * (W - 14) / (cols * 2 - 1), 78.6f, D + .2f, black);
        b.box(0, 0, W, D - 1, 87, 89.4f, c, Enamel), block(b, 2, 5, W - 2, D - 3, 89.4f, 90, .4f, 0x34373a, Gloss);
        for (int i = 0; i < cols; ++i) {
            const float x = W / cols * (i + .5f), h = W / cols / 2 - 2.4f;
            burner(b, x, 18, i % 2 ? 6.4f : 5), burner(b, x, 44, i % 2 ? 5 : 7);
            for (float u : {x - h, x + h - 1.2f}) // One grate for the front and the back.
                b.box(u, 7, u + 1.2f, 55, 92.6f, 93.8f, black, Iron);
            for (float z : {7.f, 30.4f, 53.8f})
                b.box(x - h, z, x + h, z + 1.2f, 92.6f, 93.8f, black, Iron);
            for (float z : {18.f, 44.f})
                b.box(x - h, z - .5f, x - 2.4f, z + .5f, 92.6f, 94.2f, black, Iron), b.box(x + 2.4f, z - .5f, x + h, z + .5f, 92.6f, 94.2f, black, Iron),
                    b.box(x - .5f, z - 10, x + .5f, z - 2.4f, 92.6f, 94.2f, black, Iron), b.box(x - .5f, z + 2.4f, x + .5f, z + 9, 92.6f, 94.2f, black, Iron);
        }
        block(b, 0, 0, W, 5, 89, 100, 1.4f, c, Enamel); // The back, with a clock.
        flat(b, W / 2 - 9, W / 2 + 9, 92, 97.4f, 5.1f, black, Gloss), flat(b, W / 2 - 5, W / 2 + 1, 93.6f, 96, 5.2f, 0x6ab090, Indicator);
        for (int i = 0; i < 2; ++i)
            dial(b, W / 2 + 4 + i * 3, 94.8f, .9f, 5.1f, 5.8f, 0xb0b4b6, Brushed, 8);
        break;
    }
    case Fridge: {
        const unsigned c = m;
        b.box(2, 2, W - 2, D - 7, 0, 5, black), block(b, 0, 0, W, D - 7, 4, 179, 1, shade(c, .94f), Enamel);
        for (int i = 0; i < 6; ++i) // Air for the motor.
            b.box(6 + i * 10.f, D - 7, 13 + i * 10.f, D - 6.4f, 2, 4, 0x4a4c4e);
        b.box(1.4f, D - 7, W - 1.4f, D - 5.6f, 6, 178.6f, 0x4a4e50); // The seals.
        slab(b, 0, W, 125, 180, D - 5.6f, D, 2, c, Enamel), slab(b, 0, W, 6, 123.6f, D - 5.6f, D, 2, c, Enamel);
        for (float y : {99.f, 146.f}) {
            const float h = y < 120 ? 20 : 13;
            tube(b, {W - 6, y - h, D + 3}, {W - 6, y + h, D + 3}, 1.2f, 1.2f, 8, chrome, Brushed);
            for (float s : {-1.f, 1.f})
                b.box(W - 7, D, W - 5, D + 3, y + s * (h - 2) - .9f, y + s * (h - 2) + .9f, chrome, Brushed);
        }
        flat(b, 6, 19, 170, 172.4f, D + .1f, 0x9a9ea0, Brushed);
        if (b.seed % 4) { // Life on the door: notes, a drawing, magnets.
            const float x = 9 + b.seed % 9;
            flat(b, x, x + 15, 88, 107, D + .2f, 0xe6e0cc), dial(b, x + 7.5f, 105, 1.3f, D + .2f, D + 1, 0xa83a30, Gloss, 8);
            for (int i = 0; i < 5; ++i)
                flat(b, x + 2, x + 8 + (b.seed >> i) % 6, 101 - i * 2.4f, 101.5f - i * 2.4f, D + .3f, 0x6a6e78);
            if (b.seed & 16)
                flat(b, x + 20, x + 33, 95, 104, D + .2f, 0xc8b46a), flat(b, x + 22, x + 31, 97, 102, D + .3f, 0x6a92a8, Plain, 0xb0c4c8), dial(b, x + 26.5f, 103, 1, D + .3f, D + 1, 0x3a6a4a, Gloss, 8);
            flat(b, x + 4, x + 10, 134, 142, D + .2f, 0xd8b04a), dial(b, x + 7, 141, 1, D + .2f, D + 1, 0x2c4a7a, Gloss, 8);
        }
        break;
    }
    case DoubleFridge: {
        const unsigned c = m;
        b.box(3, 3, W - 3, D - 8, 0, 5, black), block(b, 0, 0, W, D - 7, 4, 188, 1, shade(c, .94f), Enamel);
        for (int i = 0; i < 8; ++i)
            b.box(8 + i * 11.f, D - 7, 16 + i * 11.f, D - 6.4f, 2, 4, 0x4a4c4e);
        b.box(1.4f, D - 7, W - 1.4f, D - 5.6f, 6, 188, 0x4a4e50);
        slab(b, 0, 43, 6, 190, D - 5.6f, D, 2, c, Enamel), slab(b, 44, W, 6, 190, D - 5.6f, D, 2, c, Enamel);
        for (float x : {39.5f, 47.5f}) {
            tube(b, {x, 66, D + 3.2f}, {x, 156, D + 3.2f}, 1.3f, 1.3f, 8, chrome, Brushed);
            for (float y : {70.f, 152.f})
                b.box(x - 1, D, x + 1, D + 3, y - 1, y + 1, chrome, Brushed);
        }
        // Water and ice in the freezer door.
        moulding(b, 7, 32, 92, 134, 1.4f, D, D + 1, D + .4f, 0x6a6e70, Brushed), flat(b, 8.4f, 30.6f, 93.4f, 119, D + .3f, 0x101214, Gloss, 0x24282a);
        flat(b, 8.4f, 30.6f, 120, 132.6f, D + .4f, 0x23272a, Gloss), flat(b, 14, 25, 125, 130, D + .5f, 0x78b2c0, Indicator);
        for (int i = 0; i < 3; ++i)
            dial(b, 13.5f + i * 6, 122.6f, .9f, D + .4f, D + .9f, 0xb0b4b6, Brushed, 8);
        b.box(9, D, 30, D + 3, 92.6f, 94, 0x8a8e90, Brushed);
        for (float x : {15.f, 24.f})
            b.box(x - 1.4f, D, x + 1.4f, D + 1.6f, 107, 116, 0x4a4e50);
        flat(b, 58, 74, 180, 182.6f, D + .1f, 0x9a9ea0, Brushed);
        if (b.seed % 3)
            flat(b, 62, 78, 120, 140, D + .2f, 0xe6e0cc), flat(b, 64, 76, 128, 138, D + .3f, 0x8aa8b0, Plain, 0xc8c0a0), dial(b, 70, 139, 1.2f, D + .2f, D + 1, 0xa83a30, Gloss, 8);
        break;
    }
    case Dishwasher: {
        const unsigned c = m;
        b.box(2, 2, W - 2, D - 8, 0, 9, black), b.box(0, 0, W, D - 3, 9, 86, shade(c, .95f), Enamel);
        slab(b, .5f, W - .5f, 10, 73, D - 3, D, 1.2f, c, Enamel), slab(b, .5f, W - .5f, 74, 86, D - 3, D, 1, shade(c, .9f), Enamel);
        b.box(14, D, W - 14, D + .3f, 76, 79, 0x24282a), b.box(13, D, W - 13, D + 1.8f, 79, 80.4f, chrome, Brushed); // Recessed grip.
        flat(b, 6, 18, 81.4f, 84.6f, D + .2f, black, Gloss), flat(b, 8, 13, 82.2f, 83.8f, D + .3f, 0x6ab090, Indicator);
        for (int i = 0; i < 4; ++i)
            dial(b, 34 + i * 5.f, 83, 1, D, D + .8f, i ? 0xa8acae : 0x5a7a64, Brushed, 8);
        for (int i = 0; i < 5; ++i)
            flat(b, W / 2 - 7, W / 2 + 7, 13.4f + i * 1.7f, 14.2f + i * 1.7f, D + .1f, shade(c, .6f));
        worktop(b, 0, W, D, 86, 90, shade(c, 1.04f), Enamel);
        break;
    }
    case Washer: {
        const unsigned c = m;
        const float x = W / 2, y = 41;
        b.box(3, 3, W - 3, D - 5, 0, 4, black), slab(b, 0, W, 4, 87, 0, D - 1, 2, c, Enamel), block(b, -.3f, 0, W + .3f, D - .4f, 86.6f, 90, 1, shade(c, 1.03f), Enamel);
        flat(b, 2.4f, W - 2.4f, 72, 72.4f, D - .8f, shade(c, .55f)), flat(b, 2.4f, W - 2.4f, 73, 85.4f, D - .8f, shade(c, .9f), Enamel);
        slab(b, 3.4f, 21, 74.4f, 84.4f, D - 1, D + .4f, .5f, c, Enamel), b.box(6, D + .4f, 18, D + .6f, 81.4f, 83.4f, shade(c, .4f)); // Soap drawer.
        dial(b, 29, 79.2f, 4.4f, D - 1, D - .2f, 0x9a9ea0, Brushed, 16), dial(b, 29, 79.2f, 3.6f, D - .2f, D + 1.8f, shade(c, .92f), Gloss, 14, 3), flat(b, 28.7f, 29.3f, 79.4f, 82, D + 2, black);
        flat(b, 38, 56, 78, 84, D - .6f, black, Gloss), flat(b, 40, 48, 79.6f, 82.4f, D - .5f, 0x6ab090, Indicator);
        for (int i = 0; i < 4; ++i)
            dial(b, 40 + i * 4.6f, 75.4f, 1, D - .8f, D, i ? 0xa8acae : 0x9a4a3a, Brushed, 8);
        dial(b, x, y, 23.4f, D - 1, D + .4f, shade(c, .8f), Enamel, 24, 22.8f), dial(b, x, y, 21.6f, D + .4f, D + 2, 0xb8bcbe, Brushed, 24, 19.6f);
        dial(b, x, y, 16.8f, D + 2, D + 2.2f, 0x2c3032, Plain, 20), dial(b, x, y, 15, D + 2.2f, D + 2.9f, 0x16202a, Gloss, 20, 12);
        art(b, D + 3.1f, {{x - 9, y + 2}, {x - 6, y + 1}, {x + 1, y + 9}, {x - 2, y + 9.6f}}, 0x5a7282, Gloss, 0x7a929e); // A gleam on the glass.
        b.box(x + 17.6f, D + 1, x + 20, D + 3.4f, y - 5, y + 5, 0x8a8e90, Brushed);
        flat(b, W - 15, W - 5, 8, 14, D - .7f, shade(c, .8f)), flat(b, 6, 16, 8, 9, D - .7f, 0x7a7e80);
        break;
    }
    case BathCounter:
    case DoubleBasin:
    case Basin: {
        const int bowls = kind == DoubleBasin ? 2 : kind == BathCounter ? 0 : 1;
        const unsigned c = china;
        b.box(3, 0, W - 3, D - 7, 0, 8, dark), b.box(1.5f, 0, W - 1.5f, D - 4, 8, 70, wood, Upright);
        b.box(1.5f, 0, W - 1.5f, 2, 70, 80, wood, Upright), b.box(1.5f, D - 6, W - 1.5f, D - 4, 70, 80, wood, Upright), b.box(1.5f, 2, 3.5f, D - 6, 70, 80, wood, Upright), b.box(W - 3.5f, 2, W - 1.5f, D - 6, 70, 80, wood, Upright);
        doors(b, 2, W - 2, D - 2, 9, 79, bowls == 2 ? 4 : 2, wood);
        if (!bowls) {
            worktop(b, 0, W, D, 80, 85, c, Porcelain);
            // Folded towels and a soap dispenser.
            for (int i = 0; i < 3; ++i)
                cushion(b, W * .2f + i % 2, 9, W * .2f + 28 + i % 2, 29, 85 + i * 4.4f, 89.4f + i * 4.4f, i == 1 ? 0xb8aa90 : 0x8a9a92, Weave);
            drum(b, W * .72f, 14, 85, 96, 3.2f, 2.8f, 0xb8a48c, Porcelain, 0, 12), drum(b, W * .72f, 14, 96, 99, .9f, .9f, chrome, Brushed, 0, 6), b.box(W * .72f - .6f, 14, W * .72f + .6f, 18, 98.4f, 99.6f, chrome, Brushed);
        }
        for (int i = 0; i < bowls; ++i) {
            const float x0 = i * W / bowls, x1 = (i + 1) * W / bowls, x = (x0 + x1) / 2;
            pierced(b, x0, 0, x1, D - 1.2f, x - 21, 11, x + 21, D - 5, 80, 85, c, Porcelain), b.slope(x0, D - 1.2f, x1, D, 80, 85, 83.9f, c, Porcelain);
            washPlace(b, x, D, b.resolve(Second));
            if (W / bowls > 58) { // A glass with brushes and a bar of soap.
                drum(b, x - 25, 7, 85, 94, 2.2f, 2.6f, 0x9ab0b0, Gloss, 0x5a6a6a, 10), tube(b, {x - 25, 88, 7}, {x - 26.4f, 101, 8}, .5f, .5f, 4, 0xa84a42), tube(b, {x - 24.6f, 88, 7}, {x - 23, 100, 6}, .5f, .5f, 4, 0x4a6a92);
                oval(b, x + 21, 4, x + 29, 10, 85, 86, .4f, 0xb0b4b0, Porcelain, 0, 12), oval(b, x + 22.4f, 5, x + 27.6f, 9, 86, 88, .6f, 0xc8b48a, Gloss, 0, 12);
            }
        }
        break;
    }
    case Pedestal: {
        constexpr int n = 20;
        Ground r[7][n], in[n], low[n];
        static constexpr float y[] = {0, 4, 12, 58, 68, 79, 84}, wide[] = {13, 12.4f, 9.4f, 9, 13, 26, 30}, deep[] = {14, 13.4f, 10.4f, 10, 14, 22, 25}, z[] = {24, 24, 23, 22, 23, 25, 25.4f};
        for (int i = 0; i < 7; ++i)
            ovalRing(r[i], n, W / 2 - wide[i], z[i] - deep[i], W / 2 + wide[i], z[i] + deep[i]);
        for (int i = 0; i < 6; ++i)
            loft(b, r[i], r[i + 1], n, y[i], y[i + 1], shade(china, i == 4 ? .92f : 1), Porcelain, 0, false);
        b.box(8, 0, W - 8, 12, 76, 86, china, Porcelain);
        ovalRing(in, n, 5, 13, W - 5, 47), ovalRing(low, n, 17, 20, W - 17, 40);
        rim(b, r[6], in, n, 84, 0xf6f5ee, Porcelain), hollow(b, in, low, n, 84, 71, 0xe6eae8, Porcelain);
        drum(b, W / 2, 30, 71, 71.4f, 2, 2, 0x8a8e90, Brushed, 0x3a3c3e, 10), tap(b, W / 2, 6.6f, 86, 14, 13, chrome);
        break;
    }
    case Toilet: {
        constexpr int n = 18;
        const float c = W / 2;
        // Narrow at the back, round at the front.
        auto egg = [&](Ground *r, float w, float z0, float z1) {
            ovalRing(r, n, c - w, z0, c + w, z1);
            for (int i = 0; i < n; ++i)
                r[i].x = c + (r[i].x - c) * (.86f + .14f * (r[i].z - z0) / (z1 - z0));
        };
        static constexpr float y[] = {0, 3, 14, 27, 36, 40}, w[] = {11.5f, 11, 9.4f, 13, 17.4f, 18.2f}, front[] = {52, 51, 49, 57, 66, 67.6f}, back[] = {14, 15, 17, 17, 16, 15};
        Ground a[n], q[n];
        for (int i = 0; i < 5; ++i)
            egg(a, w[i], back[i], front[i]), egg(q, w[i + 1], back[i + 1], front[i + 1]), loft(b, a, q, n, y[i], y[i + 1], china, Porcelain, 0, i == 4);
        slab(b, 2.4f, W - 2.4f, 38, 76, 0, 17, 3, china, Porcelain), slab(b, 1.4f, W - 1.4f, 76.4f, 81, 0, 18.4f, 3, 0xf6f5ee, Porcelain); // The tank and its lid.
        dial(b, 8, 71, 1.4f, 17, 18, chrome, Brushed, 8), tube(b, {8, 71, 18.4f}, {14, 70, 18.8f}, .8f, .6f, 6, chrome, Brushed);
        egg(a, 18.4f, 18, 68), egg(q, 17.6f, 19, 67);
        loft(b, a, a, n, 40.4f, 41.8f, 0xe2e0d6, Gloss, 0, true);
        egg(a, 18.2f, 18, 67.6f), egg(q, 16.4f, 20, 65), loft(b, a, a, n, 42.2f, 43.2f, 0xf0efe8, Gloss, 0, false), loft(b, a, q, n, 43.2f, 44.4f, 0xf4f3ec, Gloss);
        for (float x : {c - 8, c + 8})
            tube(b, {x - 2.4f, 43, 18.6f}, {x + 2.4f, 43, 18.6f}, 1.4f, 1.4f, 8, china, Porcelain);
        for (float x : {c - 10.6f, c + 10.6f})
            drum(b, x, 34, 0, 4.6f, 1.6f, 1.2f, china, Porcelain, 0, 8); // Bolts under their caps.
        break;
    }
    case Tub: {
        const unsigned c = china;
        Ground foot[12], out[12], lip[12], in[12], low[12];
        softRing(foot, 0, 0, W, D, 4, 6), softRing(out, 0, 0, W, D, 1.6f, 7), softRing(lip, 0, 0, W, D, 0, 8), softRing(in, 6, 6, W - 6, D - 6, 0, 14);
        softRing(low, 14, 13, W - 32, D - 13, 0, 12); // The far end leans back.
        loft(b, foot, foot, 12, 0, 6, 0xb0b6b4, Porcelain, 0, false), loft(b, foot, out, 12, 6, 9, c, Porcelain, 0, false), loft(b, out, out, 12, 9, 49, c, Porcelain, 0, false);
        loft(b, out, lip, 12, 49, 51.4f, shade(c, .86f), Porcelain, 0, false), loft(b, lip, lip, 12, 51.4f, 54, c, Porcelain, 0, false);
        rim(b, lip, in, 12, 54, 0xf8f7f0, Porcelain, 55), hollow(b, in, low, 12, 55, 15, 0xe8ecea, Porcelain);
        drum(b, 24, D / 2, 15, 15.4f, 2.6f, 2.6f, chrome, Brushed, 0x4a4c4e, 10);
        for (float z : {22.f, 48.f}) // Taps at the foot, one for the hot water.
            drum(b, 3.4f, z, 55, 59, 1.8f, 1.6f, chrome, Brushed, 0, 8), drum(b, 3.4f, z, 59, 61, 2.8f, 2.6f, chrome, Brushed, z < 30 ? 0xa8483a : 0x3e6a92, 8);
        drum(b, 3.4f, D / 2, 55, 66, 1.6f, 1.6f, chrome, Brushed, 0, 8), tube(b, {3.4f, 66, D / 2}, {14, 65, D / 2}, 1.7f, 1.5f, 8, chrome, Brushed), drum(b, 13.6f, D / 2, 61.6f, 65, 1.4f, 1.4f, chrome, Brushed, 0, 8);
        // A board across, with soap, a candle and a bottle.
        for (int i = 0; i < 4; ++i)
            b.box(114 + i * 5.4f, 1, 118.6f + i * 5.4f, D - 1, 55.4f, 57.2f, shade(wood, .92f + i % 2 * .1f), Upright);
        drum(b, 124, 17, 57.2f, 66, 3.6f, 3.4f, 0x4a7470, Gloss, 0, 12), drum(b, 124, 17, 66, 69, 1.4f, 1.4f, china, Plain, 0, 8), oval(b, 118, 40, 130, 49, 57.2f, 59.8f, .8f, 0xd8c8a4, Gloss, 0, 14);
        cushion(b, 143, 4, 158, D - 4, 55, 58, 0x8a9a92, Weave), b.box(143, D - 4, 158, D + .8f, 34, 57, 0x82928a, Weave); // A towel over the edge.
        break;
    }
    case Shower: {
        const unsigned c = china;
        block(b, 0, 0, W, D, 0, 7, 1, c, Porcelain), drum(b, 45, 45, 7, 7.4f, 5, 5, chrome, Brushed, 0x6a6e70, 14);
        for (float z : {1.f, 86.f}) {
            b.box(4, z, 86, z + 3, 7, 12, c, Porcelain), b.box(4, z, 86, z + 3, 207, 210, chrome, Brushed);
            b.box(z, 1, z + 3, D - 1, 7, 12, c, Porcelain), b.box(z, 1, z + 3, D - 1, 207, 210, chrome, Brushed);
            for (float x : {1.f, 86.f})
                b.box(x, z, x + 3, z + 3, 12, 207, chrome, Brushed);
        }
        b.box(44, 86, 46, 89, 12, 207, chrome, Brushed), pull(b, 50, 107, 89, 26, true, chrome);
        // Mixer, riser and a wide head.
        block(b, 34, 4, 56, 9, 98, 103, 1, chrome, Brushed);
        for (float x : {32.f, 58.f})
            tube(b, {x - 2, 100.5f, 6.5f}, {x + 2, 100.5f, 6.5f}, 2.6f, 2.6f, 10, x < 40 ? 0xb8928a : 0x8a9cb0, Brushed);
        drum(b, 45, 6, 103, 196, 1.1f, 1.1f, chrome, Brushed, 0, 8), tube(b, {45, 196, 6}, {45, 200, 12}, 1.1f, 1.1f, 8, chrome, Brushed), tube(b, {45, 200, 12}, {45, 199, 38}, 1.1f, 1.1f, 8, chrome, Brushed);
        drum(b, 45, 40, 193, 195, 11, 11.6f, chrome, Brushed, 0, 18), drum(b, 45, 40, 195, 199, 11.6f, 2, chrome, Brushed, 0, 18);
        b.box(62, 4, 84, 13, 118, 119.2f, chrome, Brushed); // Shampoo on a rack.
        drum(b, 67, 8.4f, 119.2f, 134, 2.8f, 2.4f, 0x8a5a48, Gloss, 0, 10), drum(b, 67, 8.4f, 134, 137, 1.3f, 1.3f, china, Plain, 0, 8), b.box(73, 6, 80, 11, 119.2f, 135, 0x4a7470, Gloss), b.box(75, 7, 78, 10, 135, 137.6f, china);
        break;
    }
    case Boiler: {
        const unsigned c = m, copper = 0xa8683e;
        for (float x : {20.f, 60.f})
            for (float z : {18.f, 52.f})
                drum(b, x, z, 0, 12, 2.4f, 2.8f, black, Iron, 0, 8);
        const float x = W / 2, z = D / 2;
        drum(b, x, z, 11, 14, 28, 31, shade(c, .8f), Enamel, 0, 20), drum(b, x, z, 14, 160, 31, 31, c, Enamel, 0, 20), drum(b, x, z, 160, 170, 31, 25, c, Enamel, 0, 20), drum(b, x, z, 170, 176, 25, 10, shade(c, 1.04f), Enamel, 0, 20);
        for (float y : {48.f, 118.f}) // Straps around the jacket.
            drum(b, x, z, y, y + 3, 32.4f, 32.4f, 0x9a9ea0, Brushed, 0, 20);
        for (float p : {23.f, 55.f}) {
            drum(b, p, 4, 150, 250, 1.9f, 1.9f, copper, Brushed, 0, 8), tube(b, {p, 150, 4}, {p + (p < x ? 6 : -4), 164, z - 12}, 1.9f, 1.9f, 8, copper, Brushed);
            drum(b, p, 4, 196, 201, 3, 3, brass, Brushed, 0, 8), tube(b, {p, 198.6f, 4}, {p, 198.6f, 9}, .8f, .8f, 6, brass, Brushed), dial(b, p, 198.6f, 3, 9, 10, 0x9a3a30, Gloss, 10);
        }
        // Burner door, thermostat, gauge, the label nobody reads.
        const float f = z + 31;
        b.box(x - 13, f - 6, x + 13, f - .4f, 20, 42, shade(c, .86f), Enamel);
        moulding(b, x - 13, x + 13, 20, 42, 1.4f, f - 1, f + .4f, f - .2f, shade(c, .7f), Enamel), flat(b, x - 9, x + 9, 25, 37, f - .1f, 0x1a1c1e);
        for (int i = 0; i < 4; ++i)
            flat(b, x - 8, x + 8, 26.4f + i * 2.8f, 27.6f + i * 2.8f, f + .1f, 0x5a5e60, Brushed);
        b.box(x - 9, f - 4, x + 9, f + 1, 60, 76, 0x3a3e42, Gloss), dial(b, x - 3, 68, 4, f + 1, f + 2.6f, 0xb0b4b6, Brushed, 12), dial(b, x + 5.6f, 71, 1, f + 1, f + 1.6f, 0xc05a2a, Indicator, 8);
        dial(b, x, 136, 5.4f, f - 2, f + 1, 0x8a8e90, Brushed, 14), dial(b, x, 136, 4.6f, f + 1, f + 1.2f, 0xe6e2d4, Plain, 14), art(b, f + 1.4f, {{x - .5f, 135}, {x + .5f, 135}, {x + 2.4f, 139}, {x + 2, 139.4f}}, 0x9a2c24);
        flat(b, x - 8, x + 8, 88, 108, f + .1f, 0xd8c84a), flat(b, x - 6.4f, x + 6.4f, 101, 106, f + .2f, 0x9a2c24);
        for (int i = 0; i < 4; ++i)
            flat(b, x - 6.4f, x + 5 - i % 2 * 3, 91 + i * 2.2f, 92 + i * 2.2f, f + .2f, 0x3a3a34);
        break;
    }
    case SquareBin: { // Swing lid.
        const unsigned c = m;
        block(b, 2, 2, W - 2, D - 2, 0, 3, .6f, shade(c, .5f), Enamel);
        taper(b, 0, 0, W, D, 2, 37, 3, 1, c, Enamel, shade(c, 1.03f), false), taper(b, 0, 0, W, D, 37, 39.6f, .2f, 0, shade(c, .84f), Gloss, 0, false);
        taper(b, 0, 0, W, D, 39.6f, 50, 0, 5, shade(c, .84f), Gloss);
        const Point in{W / 2, 40, D / 2};
        face(b, {5.4f, 41.4f, D - .4f}, {W - 5.4f, 41.4f, D - .4f}, {W - 7.4f, 49, D - 4}, {7.4f, 49, D - 4}, &in, shade(c, .5f), Gloss), face(b, {6.2f, 42.2f, D - .2f}, {W - 6.2f, 42.2f, D - .2f}, {W - 8, 48.4f, D - 3.2f}, {8, 48.4f, D - 3.2f}, &in, c, Gloss, shade(c, 1.1f));
        b.box(3, D - 1.8f, W - 3, D - .6f, 35.6f, 37.4f, 0xd4d0c4, Cloth); // The bag folded over.
        flat(b, 11, W - 11, 20, 27, D - 1.3f, shade(c, .8f), Enamel);
        break;
    }
    case Bin: { // Pedal bin: a round body, a domed lid and the pedal.
        const unsigned c = m;
        const float x = W / 2;
        drum(b, x, x, 0, 3.4f, 13.4f, 13.4f, black, Plain, 0, 20), drum(b, x, x, 3.4f, 38, 12.6f, 13, c, Enamel, 0, 20), drum(b, x, x, 38, 40, 13.6f, 13.6f, 0xa8acae, Brushed, 0, 20);
        drum(b, x, x, 40, 43, 13.4f, 12.6f, shade(c, .9f), Gloss, 0, 20), drum(b, x, x, 43, 46.4f, 12.6f, 8.6f, shade(c, .94f), Gloss, 0, 20), drum(b, x, x, 46.4f, 48, 8.6f, 2.4f, c, Gloss, 0, 20);
        b.box(x - 5, D - 3, x + 5, D + 1, 1.4f, 2.6f, black, Iron), b.box(x - 4, 0, x + 4, 3, 36, 43, black);
        break;
    }
    case Laundry: { // A wicker basket, full.
        const unsigned c = m;
        for (int i = 0; i < 7; ++i) {
            const float in = 3.4f - i * .5f;
            taper(b, 0, 0, W, D, i * 7.f, i * 7.f + 6.2f, in, in - .5f, shade(c, i % 2 ? .9f : 1), Weave, 0, false), taper(b, 0, 0, W, D, i * 7.f + 6.2f, i * 7.f + 7, in + .3f, in + .3f, shade(c, .55f), Weave, 0, false);
        }
        Ground out[12], in[12];
        softRing(out, 0, 0, W, D, 0, 3), softRing(in, 0, 0, W, D, 2.4f, 4);
        loft(b, out, out, 12, 48.6f, 52, shade(c, .84f), Weave, 0, false), rim(b, out, in, 12, 52, shade(c, 1.06f), Weave);
        cushion(b, 4, 4, W - 8, D - 6, 46, 57, 0x8a8e94), cushion(b, 14, 10, W - 5, D - 4, 49, 60, 0x9a7464), cushion(b, 5, 16, 28, D - 3, 48, 57, 0x5c7082);
        b.box(8, D - 3, 22, D + .7f, 36, 55, 0x566a7c, Weave), b.box(8, D + .7f, 22, D + .8f, 38, 39.4f, 0xc8c0a8, Weave); // A sleeve that hangs out.
        break;
    }
    default: return false;
    }
    return true;
}
} // namespace shapes3d
