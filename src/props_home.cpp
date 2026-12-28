#include "forms.h"

// Living room, bedrooms, study and storage. Timber is the wood of the house (Pass::timber), cloth and metal come from
// the variant of the piece. Forms in forms.h.
namespace shapes3d {
namespace {
constexpr unsigned black = 0x1e2022, chrome = 0xc0c4c6, iron = 0x2c2d2f, cream = 0xe6e0d0;

// Legs that narrow to the floor, square or turned.
void feet(Builder &b, float x0, float z0, float x1, float z1, float y, float r, unsigned c, bool turned = false, Finish m = Upright) {
    for (float x : {x0, x1})
        for (float z : {z0, z1}) {
            const float u = x + (x == x0 ? r : -r), v = z + (z == z0 ? r : -r);
            if (turned) {
                drum(b, u, v, 0, y * .1f, r * .5f, r * .75f, shade(c, .8f), m, 0, 10), drum(b, u, v, y * .1f, y * .7f, r * .6f, r, c, m, 0, 10);
                drum(b, u, v, y * .7f, y * .76f, r * 1.2f, r * 1.2f, shade(c, .85f), m, 0, 10), b.box(u - r, v - r, u + r, v + r, y * .76f, y, c, m);
            } else
                tube(b, {u, 0, v}, {u, y, v}, r * .62f, r, 4, c, m);
        }
}
// Fronts with a sunk panel. Doors open in pairs, drawers have a knob or a bar in the middle.
void doors(Builder &b, float x0, float x1, float z, float y0, float y1, int n, unsigned c, bool split) {
    const float w = (x1 - x0) / n;
    b.box(x0 + .4f, z - 2, x1 - .4f, z - 1.2f, y0 + .4f, y1 - .4f, dark);
    for (int i = 0; i < n; ++i) {
        const float a = x0 + i * w + (i ? .4f : 0), e = x0 + (i + 1) * w - (i + 1 < n ? .4f : 0), lo = y0, hi = y1;
        if (split) { // A tall door: two panels.
            const float at = lo + (hi - lo) * .36f;
            b.box(a, z - 1.5f, e, z, lo, hi, c, Upright);
            for (int k = 0; k < 2; ++k) {
                const float p = k ? at + 3 : lo + 7, q = k ? hi - 7 : at - 3;
                flat(b, a + 6, e - 6, p, q, z + .15f, shade(c, 1.12f), Upright, shade(c, .5f)), flat(b, a + 7.2f, e - 7.2f, p + 1.2f, q - 1.2f, z + .3f, shade(c, .93f), Upright);
            }
            pull(b, i % 2 || n == 1 ? a + 3 : e - 3, at + 8, z, 14, true);
        } else
            panel(b, a, e, lo, hi, z, 5, c), button(b, i % 2 || n == 1 ? a + 2.6f : e - 2.6f, (lo + hi) / 2, z);
    }
}
void drawers(Builder &b, float x0, float x1, float z, float y0, float y1, int cols, int rows, unsigned c, bool bar) {
    const float w = (x1 - x0) / cols, h = (y1 - y0) / rows;
    b.box(x0 + .4f, z - 2, x1 - .4f, z - 1.2f, y0 + .4f, y1 - .4f, dark);
    for (int r = 0; r < rows; ++r)
        for (int i = 0; i < cols; ++i) {
            const float a = x0 + i * w + (i ? .4f : 0), e = x0 + (i + 1) * w - (i + 1 < cols ? .4f : 0), lo = y0 + r * h + (r ? .4f : 0), hi = y0 + (r + 1) * h - (r + 1 < rows ? .4f : 0), y = (lo + hi) / 2;
            panel(b, a, e, lo, hi, z, 2.6f, c, Timbered);
            if (bar)
                pull(b, (a + e) / 2, y, z, std::min(14.f, w * .4f), false);
            else if (w < 40)
                button(b, (a + e) / 2, y, z);
            else
                button(b, a + w * .25f, y, z), button(b, a + w * .75f, y, z);
        }
}
// Something stuffed that leans back: from (z0, z1) at the bottom to (z2, z3) at the top.
void lean(Builder &b, float x0, float x1, float y0, float y1, float z0, float z1, float z2, float z3, unsigned c, Finish m) {
    auto ring = [&](Ground *r, float t, float in) {
        const float a = z0 + (z2 - z0) * t + in * .6f, e = z1 + (z3 - z1) * t - in * .6f;
        r[0] = {x0 + in, a}, r[1] = {x1 - in, a}, r[2] = {x1 - in, e}, r[3] = {x0 + in, e};
    };
    Ground r[5][4];
    static constexpr float t[] = {0, .16f, .78f, .94f, 1}, in[] = {1.6f, 0, 0, 1.8f, 4.6f}, tone[] = {.82f, 1, 1.02f, 1.07f};
    for (int i = 0; i < 5; ++i)
        ring(r[i], t[i], in[i]);
    for (int i = 0; i < 4; ++i)
        loft(b, r[i], r[i + 1], 4, y0 + (y1 - y0) * t[i], y0 + (y1 - y0) * t[i + 1], shade(b.resolve(c), tone[i]), m, 0, i == 3);
}
// A pillow: thick in the middle, thin at its seam.
void pillow(Builder &b, float x0, float z0, float x1, float z1, float y0, float y1, unsigned c, Finish m = Weave) {
    const float w = x1 - x0, d = z1 - z0, y = y0 + (y1 - y0) * .4f;
    Ground r[4][12];
    softRing(r[0], x0, z0, x1, z1, 2, 3), softRing(r[1], x0, z0, x1, z1, 0, 4), softRing(r[2], x0, z0, x1, z1, d * .12f, 5), softRing(r[3], x0, z0, x1, z1, std::min(w, d) * .27f, 5);
    const float h[] = {y0, y, y0 + (y1 - y0) * .82f, y1};
    for (int i = 0; i < 3; ++i)
        loft(b, r[i], r[i + 1], 12, h[i], h[i + 1], shade(b.resolve(c), .86f + i * .1f), m, 0, i == 2);
}
// A carton with its tape and a label.
void carton(Builder &b, float x0, float z0, float x1, float z1, float y0, float y1, unsigned c) {
    b.box(x0, z0, x1, z1, y0, y1, c, Cloth), b.box((x0 + x1) / 2 - 1.6f, z0, (x0 + x1) / 2 + 1.6f, z1 + .1f, y1 - (y1 - y0) * .22f, y1 + .1f, shade(c, 1.24f), Cloth);
    if (x1 - x0 > 16)
        flat(b, x0 + 2, x0 + 9, y0 + 2, y0 + 7, z1 + .2f, 0xd8d2c2);
}
// A lamp shade open above, with its two hoops.
void lampshade(Builder &b, float x, float z, float y0, float y1, float r0, float r1, unsigned c) {
    drum(b, x, z, y0, y1, r0, r1, c, Lampshade, shade(b.resolve(c), 1.1f), 20);
    drum(b, x, z, y0 - .3f, y0 + .9f, r0 + .3f, r0 + .2f, shade(b.resolve(c), .7f), Cloth, 0, 20), drum(b, x, z, y1 - .7f, y1 + .2f, r1 + .3f, r1 + .3f, shade(b.resolve(c), .7f), Cloth, shade(b.resolve(c), 1.1f), 20);
}
void mug(Builder &b, float x, float z, float y, unsigned c) {
    drum(b, x, z, y, y + 8.4f, 3.2f, 3.6f, c, Porcelain, 0x3a261a, 12), b.box(x + 3, z - .6f, x + 5.6f, z + .6f, y + 2, y + 6.6f, c, Porcelain);
}
void magazines(Builder &b, float x, float z, float y, int n = 3) {
    static constexpr unsigned covers[] = {0x8a3e34, 0x3c5a72, 0xc0a050, 0x4c6a50, 0xc4bcaa};
    for (int i = 0; i < n; ++i) {
        const float s = i % 2 * 2.4f - i * .5f;
        b.box(x + s, z + s * .6f, x + s + 21, z + s * .6f + 15, y + i * 1.1f, y + i * 1.1f + 1, 0xd8d2c4, Cloth, covers[(b.seed + i) % 5], Gloss);
    }
    const float s = (n - 1) % 2 * 2.4f - (n - 1) * .5f, t = y + n * 1.1f;
    b.box(x + s + 2, z + s * .6f + 2, x + s + 19, z + s * .6f + 5, t, t + .1f, 0xe4dcc4);
}
// A table top of boards with a rounded edge.
void boards(Builder &b, float x0, float z0, float x1, float z1, float y0, float y1, unsigned c, int n) {
    block(b, x0, z0, x1, z1, y0, y1, 1.1f, c, Timbered, shade(c, 1.05f));
    for (int i = 1; i < n; ++i) {
        const float z = z0 + (z1 - z0) * i / n;
        b.box(x0 + 1.4f, z - .35f, x1 - 1.4f, z + .35f, y1, y1 + .06f, shade(c, .74f));
    }
}
} // namespace

bool homeModel(Builder &b, int kind) {
    const float W = b.W, D = b.D;
    const unsigned wood = b.light.pass.timber.body, deep = shade(wood, .74f), m = b.resolve(Main);
    const int style = b.o.visual & 255;
    switch (kind) {
    case Table: // A plain kitchen table.
    case Dining: {
        const bool fine = kind == Dining;
        boards(b, 0, 0, W, D, 71, 75, wood, fine ? 5 : 4);
        for (float z : {7.f, D - 9})
            b.box(8, z, W - 8, z + 2, 61, 71, deep, Timbered);
        for (float x : {7.f, W - 9})
            b.box(x, 8, x + 2, D - 8, 61, 71, deep, Timbered);
        feet(b, 5, 5, W - 5, D - 5, 71, fine ? 4 : 3.4f, shade(wood, .9f), fine);
        if (fine && b.seed % 2 == 0) { // A runner and a bowl of fruit.
            b.box(W * .28f, D / 2 - 15, W * .72f, D / 2 + 15, 75, 75.4f, 0x8c7f66, Weave), b.box(W * .28f + 2, D / 2 - 12, W * .72f - 2, D / 2 + 12, 75.4f, 75.5f, 0xa8997c, Weave);
            Ground low[16], up[16], in[16], pit[16];
            const float x = W / 2, z = D / 2;
            ovalRing(low, 16, x - 7, z - 7, x + 7, z + 7), ovalRing(up, 16, x - 14, z - 14, x + 14, z + 14), ovalRing(in, 16, x - 13, z - 13, x + 13, z + 13), ovalRing(pit, 16, x - 7, z - 7, x + 7, z + 7);
            loft(b, low, up, 16, 75.4f, 82, 0x6a4a30, Timbered, 0x80593a, false), rim(b, up, in, 16, 82, 0x946a46, Timbered), hollow(b, in, pit, 16, 82, 77, 0x6a4a30, Timbered);
            static constexpr unsigned fruit[] = {0xa8402c, 0xc89a3a, 0x7a8c3c, 0xb8602c, 0x9a3a2a};
            for (int i = 0; i < 5; ++i) {
                const float u = x + (i ? cosf(i * 1.571f) * 5.6f : 0), v = z + (i ? sinf(i * 1.571f) * 5.6f : 0), y = i ? 78 : 80.6f;
                drum(b, u, v, y, y + 2.4f, 2.4f, 3.8f, fruit[i], Gloss, 0, 8), drum(b, u, v, y + 2.4f, y + 5, 3.8f, 1.6f, shade(fruit[i], 1.1f), Gloss, 0, 8);
            }
        }
        break;
    }
    case Cabinet: { // China cabinet: doors below, glass above.
        block(b, 0, 0, W, D - 1, 0, 7, 1, deep, Timbered), b.box(1.5f, 0, W - 1.5f, D - 2, 7, 80, wood, Upright);
        doors(b, 1.5f, W - 1.5f, D - .4f, 9, 60, 2, wood, false), drawers(b, 1.5f, W - 1.5f, D - .4f, 61, 77, 2, 1, wood, false);
        block(b, -.6f, 0, W + .6f, D + .6f, 78, 82, 1.2f, shade(wood, .9f), Timbered);
        b.box(2, 0, W - 2, D - 10, 82, 180, wood, Upright), flat(b, 5, W - 5, 85, 177, D - 9.8f, 0x2a221c, Plain, 0x1c1612);
        for (int i = 0; i < 3; ++i) { // What stands behind the glass.
            const float y = 86 + i * 30.f;
            b.box(5, D - 9.8f, W - 5, D - 9, y - 1.4f, y, deep, Timbered);
            for (int k = 0; k < 5; ++k) {
                const float x = 13 + k * 18.5f;
                if (i == 1 || (i == 2 && k % 2))
                    dial(b, x, y + 9, 7.6f, D - 9.6f, D - 9.2f, 0xcfc9ba, Porcelain, 14), dial(b, x, y + 9, 5, D - 9.2f, D - 9, k % 2 ? 0xb8b2a2 : 0x8a9ca8, Porcelain, 12);
                else
                    flat(b, x - 4, x + 4, y, y + 7 + (k + i) % 3 * 3, D - 9.2f, k % 2 ? 0xb9ae98 : 0x8c9a94, Porcelain), flat(b, x - 2, x + 2, y + 7 + (k + i) % 3 * 3, y + 9 + (k + i) % 3 * 3, D - 9.2f, 0x9a9080, Porcelain);
            }
        }
        for (int i = 0; i < 2; ++i) {
            const float a = 2.4f + i * (W / 2 - 2), e = a + W / 2 - 2.8f;
            moulding(b, a, e, 83, 179, 4.4f, D - 9, D - 7, D - 7.6f, wood, Upright), b.box((a + e) / 2 - .6f, D - 9, (a + e) / 2 + .6f, D - 7.4f, 87, 175, wood, Upright);
            b.box(a + 4, D - 9, e - 4, D - 7.5f, 132, 133.2f, wood, Timbered), button(b, i ? a + 2.2f : e - 2.2f, 124, D - 7);
        }
        taper(b, -1, -1, W + 1, D - 5, 180, 185, 3, 0, shade(wood, .9f), Timbered, 0, false), block(b, -1.6f, -1, W + 1.6f, D - 4.4f, 185, 190, 1.4f, shade(wood, .9f), Timbered);
        break;
    }
    case Couch2:
    case Couch4:
    case Couch:
    case Armchair: {
        const bool single = kind == Armchair;
        const float arm = single ? 14 : 18;
        const int seats = kind == Couch4 ? 4 : kind == Couch2 ? 2 : kind == Couch ? 3 : 1;
        const Finish f = (single ? style % 6 == 0 || style % 6 == 4 : style % 8 == 4 || style % 8 == 6) ? Leather : Weave;
        const unsigned c = shade(m, .92f), soft = shade(b.resolve(Second), .96f);
        const bool rolled = f == Leather || style % 2;
        feet(b, 4, 5, W - 4, D - 4, 9, 2.4f, 0x3a2a20);
        b.box(2, 3, W - 2, D - 3, 8, 22, shade(c, .84f), f);
        lean(b, 1, W - 1, 14, 79, 1, 20, 0, 13, c, f); // Back.
        for (float x : {0.f, W - arm}) { // Arms, rolled or square.
            if (rolled) {
                const float r = arm * .52f, y = 54;
                b.box(x + 1.6f, 3, x + arm - 1.6f, D - 1.4f, 9, y, c, f), tube(b, {x + arm / 2, y, 2}, {x + arm / 2, y, D - .6f}, r, r, 14, c, f, shade(c, .94f));
                dial(b, x + arm / 2, y, r * .3f, D - .6f, D + .4f, shade(c, .6f), f, 8);
            } else
                cushion(b, x, 2, x + arm, D - .6f, 9, 61, c, f);
        }
        const float w = (W - 2 * arm) / seats;
        for (int i = 0; i < seats; ++i) {
            const float x = arm + i * w;
            cushion(b, x + .3f, 18, x + w - .3f, D + .6f, 24, 37, shade(c, .97f), f), cushion(b, x + .3f, 18, x + w - .3f, D, 36, 51, soft, f);
            lean(b, x + .8f, x + w - .8f, 48, 84, 17, 36, 7, 23, soft, f);
        }
        if (b.seed % 3 && !single) { // Someone left a cushion or two.
            static constexpr unsigned tones[] = {0xa88a52, 0x8a4a3c, 0x5c7466, 0xc4b89c, 0x4e5a70};
            const unsigned t = tones[b.seed / 3 % 5];
            lean(b, arm + 2, arm + 36, 51, 78, 36, 45, 25, 33, t, Weave);
            if (b.seed & 8)
                lean(b, W - arm - 34, W - arm - 2, 51, 76, 36, 45, 25, 33, tones[(b.seed / 3 + 2) % 5], Weave);
        } else if (single && b.seed % 3 == 1)
            lean(b, W / 2 - 16, W / 2 + 16, 51, 74, 36, 44, 25, 32, 0xb09a6c, Weave);
        break;
    }
    case Coffee:
        boards(b, 0, 0, W, D, 41, 45, wood, 3);
        b.box(5, 5, W - 5, 7, 34, 41, deep, Timbered), b.box(5, D - 7, W - 5, D - 5, 34, 41, deep, Timbered), b.box(W - 7, 6, W - 5, D - 6, 34, 41, deep, Timbered), b.box(5, 6, 7, D - 6, 34, 41, deep, Timbered);
        feet(b, 3, 3, W - 3, D - 3, 41, 2.7f, shade(wood, .9f), style % 2);
        block(b, 5, 5, W - 5, D - 5, 11, 13.4f, .6f, shade(wood, .86f), Timbered);
        magazines(b, 16, 14, 13.4f), magazines(b, W * .16f, D * .3f, 45, 2);
        mug(b, W * .7f, D * .42f, 45.4f, b.seed % 2 ? 0xc8beaa : 0x5a7484), oval(b, W * .7f - 5, D * .42f - 5, W * .7f + 5, D * .42f + 5, 45, 45.5f, .1f, 0x6a5038, Timbered, 0, 14);
        break;
    case Television: { // Always the same: a black screen on a low stand.
        constexpr unsigned w = 0x4a4038;
        block(b, 3, 4, W - 3, D - 4, 0, 6, .6f, dark), b.box(0, 0, W, D - 2, 6, 45, w, Upright), block(b, -.6f, 0, W + .6f, D, 45, 48, .9f, shade(w, 1.1f), Timbered);
        for (float x : {0.f, W - 48})
            panel(b, x + 1, x + 47, 8, 44, D - .4f, 4, w), button(b, x ? x + 4 : x + 44, 27, D - .4f, chrome);
        b.box(49, D - 2, W - 49, D - 1.4f, 8, 44, 0x181614), b.box(49, D - 2, W - 49, D - .8f, 25, 26.6f, w, Timbered); // Open middle: a player and tapes.
        b.box(56, D - 2, W - 58, D - .6f, 27, 34, 0x2e3032, Gloss), flat(b, 61, 80, 29.6f, 31.4f, D - .5f, 0x101214), flat(b, 84, 95, 29.6f, 31.6f, D - .5f, 0x5a9a80, Indicator);
        volumes(b, 53, W - 56, D - 6, D - .8f, 9, 23, 5);
        oval(b, W / 2 - 24, 9, W / 2 + 24, 29, 48, 49.6f, .6f, black, Gloss, 0, 20), b.box(W / 2 - 4, 15, W / 2 + 4, 19, 49, 62, black, Gloss);
        b.box(W / 2 - 40, 11, W / 2 + 40, 15, 66, 108, black, Gloss), block(b, W / 2 - 71, 15, W / 2 + 71, 20, 57, 120, .8f, 0x1a1c1e, Gloss);
        moulding(b, W / 2 - 71, W / 2 + 71, 57, 120, 2.4f, 19, 21.4f, 20.6f, 0x26282a, Gloss), flat(b, W / 2 - 68.6f, W / 2 + 68.6f, 59.4f, 117.6f, 20.7f, 0x0c1014, Gloss, 0x1c2630);
        flat(b, W / 2 - 4, W / 2 + 4, 57.7f, 58.7f, 21.5f, 0x8a8e90, Brushed);
        break;
    }
    case Shelf: { // Bookcase.
        for (float x : {0.f, W - 3})
            b.box(x, 0, x + 3, D, 0, 197, wood, Upright);
        b.box(3, 0, W - 3, 2, 0, 197, deep, Upright), b.box(3, 2, W - 3, D - 1, 0, 8, shade(wood, .85f), Timbered);
        taper(b, -1, -1, W + 1, D + 1, 194, 197, 1, 0, wood, Timbered, 0, false), block(b, -1.4f, -1, W + 1.4f, D + 1.4f, 197, 200, .8f, wood, Timbered);
        const float at[] = {8, 46, 84, 122, 160, 196};
        for (int i = 0; i < 5; ++i) {
            if (i)
                b.box(3, 2, W - 3, D - .4f, at[i], at[i] + 2.4f, wood, Timbered);
            const float y = at[i] + (i ? 2.4f : 0), up = at[i + 1] - 3;
            switch ((b.seed + i * 3) % 5) {
            case 0: // A box and a few books.
                carton(b, 9, 8, 41, D - 5, y, y + 21, 0xa08256), volumes(b, 48, W - 4, 6, D - 7, y, up, i);
                break;
            case 1: // A vase and a portrait.
                volumes(b, 4, 50, 6, D - 7, y, up, i), drum(b, 62, 20, y, y + 10, 3, 5.4f, 0x7a8c88, Porcelain, 0, 12), drum(b, 62, 20, y + 10, y + 19, 5.4f, 2, 0x7a8c88, Porcelain, 0x2a2622, 12);
                b.box(74, 14, 93, 16, y, y + 23, deep, Timbered), flat(b, 76, 91, y + 2, y + 21, 16.2f, 0xc8beaa), flat(b, 78.6f, 88.4f, y + 5, y + 18, 16.4f, 0x7a7466, Plain, 0xa8a08c);
                break;
            default: volumes(b, 4, W - 4, 6, D - 7, y, up, i);
            }
        }
        break;
    }
    case Fern: { // Potted plant: arching leaves around a short stem.
        const unsigned green = b.resolve(Second);
        const float c = W / 2;
        drum(b, c, c, 0, 2, 15.4f, 15.4f, shade(m, .7f), Cement, 0, 16), drum(b, c, c, 1, 24, 10.6f, 14, m, Porcelain, 0, 16), drum(b, c, c, 24, 29, 15.4f, 15.6f, shade(m, 1.05f), Porcelain, 0, 16), drum(b, c, c, 29, 29.3f, 13.6f, 13.6f, 0x352a20, Iron, 0, 12);
        for (int i = 0; i < 26; ++i) {
            const float a = i * 2.39996f + b.seed % 7, up = i / 26.f, far = 24 - up * 13 + chance(b, i) * 4, y = 32 + up * 34 + chance(b, i + 60) * 5, bend = y + 15 + up * 16;
            const float s = sinf(a), k = cosf(a), w = 2.6f + chance(b, i + 90) * 1.6f;
            auto at = [&](float r, float side, float h) { return Point{c + k * r - s * side, h, c + s * r + k * side}; };
            const unsigned t = shade(green, .72f + up * .3f + chance(b, i + 30) * .2f);
            face(b, at(1, -.5f, 29), at(1, .5f, 29), at(far * .45f, w * .8f, bend - 4), at(far * .45f, -w * .8f, bend - 4), nullptr, shade(t, .7f), Cloth, t);
            face(b, at(far * .45f, -w * .8f, bend - 4), at(far * .45f, w * .8f, bend - 4), at(far * .8f, w, bend), at(far * .8f, -w, bend), nullptr, t, Cloth, shade(t, 1.08f));
            face(b, at(far * .8f, -w, bend), at(far * .8f, w, bend), at(far * 1.12f, .4f, bend - 9), at(far * 1.12f, -.4f, bend - 9), nullptr, shade(t, 1.08f), Cloth, shade(t, .85f));
        }
        break;
    }
    case Bed:
    case Single: {
        const bool twin = kind == Bed;
        const unsigned cover = shade(b.resolve(Second), .92f), sheet = shade(b.resolve(Third), .94f);
        feet(b, 1, 9, W - 1, D - 5, 14, 3, deep);
        for (float x : {0.f, W - 6}) // Headboard: posts, a rail and panels.
            b.box(x, 0, x + 6, 7, 0, 100, wood, Upright), taper(b, x - .6f, -.6f, x + 6.6f, 7.6f, 100, 103, 0, 2.4f, deep, Timbered);
        b.box(6, 1.6f, W - 6, 5.4f, 26, 93, wood, Upright), block(b, 6, .4f, W - 6, 6.6f, 90, 98, 1.2f, shade(wood, .92f), Timbered);
        for (int i = 0, n = twin ? 3 : 2; i < n; ++i) {
            const float w = (W - 16) / n, x = 8 + i * w;
            flat(b, x + 2, x + w - 2, 60, 87, 5.6f, shade(wood, 1.12f), Upright, shade(wood, .5f)), flat(b, x + 3.2f, x + w - 3.2f, 61.2f, 85.8f, 5.8f, shade(wood, .93f), Upright);
        }
        b.box(.6f, 7, W - .6f, D - 4, 14, 30, shade(wood, .94f), Timbered); // Rails.
        block(b, 0, D - 5, W, D, 6, 44, 1.2f, wood, Timbered), flat(b, 7, W - 7, 18, 38, D + .15f, shade(wood, 1.12f), Timbered, shade(wood, .5f)), flat(b, 8.2f, W - 8.2f, 19.2f, 36.8f, D + .3f, shade(wood, .93f), Timbered);
        cushion(b, 2, 7, W - 2, D - 6, 28, 49, 0xdcd6c8), b.box(1.6f, 68, W - 1.6f, D - 5.6f, 29, 46, shade(cover, .86f), Weave); // Mattress and the blanket over its sides.
        taper(b, .6f, 62, W - .6f, D - 5, 30, 50, 0, .8f, cover, Weave, 0, false), taper(b, .6f, 62, W - .6f, D - 5, 50, 54, .8f, 5, shade(cover, 1.05f), Weave);
        block(b, .2f, 50, W - .2f, 69, 44, 55, 2.4f, sheet, Weave); // The sheet turned down.
        for (int i = 0; i < 3; ++i) // Bands woven across.
            b.box(5.6f, 104 + i * 27.f, W - 5.6f, 107 + i * 27.f, 54, 54.1f, shade(cover, b.seed % 2 ? .78f : 1.2f), Weave);
        if (twin)
            pillow(b, 7, 10, W / 2 - 2, 48, 48, 62, sheet), pillow(b, W / 2 + 2, 10, W - 7, 48, 48, 62, sheet);
        else
            pillow(b, 12, 10, W - 12, 48, 48, 62, sheet);
        if (b.seed % 3 == 0) // A spare blanket at the foot.
            cushion(b, -.4f, D - 44, W + .4f, D - 14, 50, 58, 0x8a7a62);
        break;
    }
    case OvalCoffee:
        oval(b, 0, 0, W, D, 37, 42, 1.8f, wood, Timbered, shade(wood, 1.06f), 30), oval(b, 22, 14, W - 22, D - 14, 12, 14.4f, .8f, shade(wood, .86f), Timbered, 0, 24);
        for (float x : {-1.f, 1.f})
            for (float z : {-1.f, 1.f})
                tube(b, {W / 2 + x * 42, 0, D / 2 + z * 19}, {W / 2 + x * 32, 37.6f, D / 2 + z * 13}, 1.5f, 2.7f, 10, shade(wood, .84f), Upright);
        magazines(b, 34, 20, 42), drum(b, 82, 29, 42, 44, 5, 6.4f, 0x6a7c78, Porcelain, 0, 14), drum(b, 82, 29, 44, 50, 6.4f, 3, 0x6a7c78, Porcelain, 0x2a2622, 14);
        magazines(b, 50, 22, 14.4f, 2);
        break;
    case SquareSide:
        feet(b, 2, 2, W - 2, D - 2, 51, 2.2f, wood);
        b.box(4, 4, W - 4, D - 3, 39, 51, wood, Timbered), drawers(b, 5, W - 5, D - 1.6f, 40, 50, 1, 1, wood, false);
        block(b, 4, 4, W - 4, D - 4, 11, 13.4f, .6f, shade(wood, .88f), Timbered), block(b, 0, 0, W, D, 51, 55, 1.1f, wood, Timbered);
        magazines(b, 12, 15, 13.4f), magazines(b, 8, 12, 55, 1), mug(b, 34, 32, 55, 0xb8a890);
        break;
    case Shelves: { // Iron frame and boards.
        for (float x : {2.f, W - 5})
            for (float z : {2.f, D - 5})
                b.box(x, z, x + 3, z + 3, 0, 180, iron, Iron);
        for (float x : {2.f, W - 5})
            for (float y : {12.f, 96.f})
                tube(b, {x + 1.5f, y, 4}, {x + 1.5f, y + 72, D - 4}, .6f, .6f, 4, iron, Iron);
        for (int i = 0; i < 5; ++i)
            b.box(1, 1, W - 1, D - 1, 3 + i * 43.f, 5 + i * 43.f, iron, Iron), block(b, 0, 0, W, D, 5 + i * 43.f, 8 + i * 43.f, .7f, wood, Timbered);
        volumes(b, 10, 54, 6, 30, 51, 82, 12), volumes(b, 67, 110, 6, 30, 137, 167, 27);
        carton(b, 12, 6, 46, 32, 8, 33, 0xa08256), carton(b, 60, 8, 86, 30, 8, 26, 0x94764e);
        drum(b, 90, 20, 51, 60, 4, 7, 0x8a6a54, Porcelain, 0, 14), drum(b, 90, 20, 60, 70, 7, 2.6f, 0x8a6a54, Porcelain, 0x2a2622, 14);
        b.box(24, 8, 58, 28, 94, 112, 0x6a7a72, Weave), b.box(23.4f, 7.4f, 58.6f, 28.6f, 110, 114, shade(0x6a7a72, .85f), Weave), b.box(37, 28.6f, 45, 28.8f, 101, 106, cream);
        drum(b, 22, 20, 137, 146, 4.6f, 6, 0xb09a80, Porcelain, 0x352a20, 14);
        for (int i = 0; i < 9; ++i) // A plant that hangs.
            leaf(b, {22, 147, 20}, i * .7f + .2f, 13, 6, 5.f + i % 3 * 4, shade(0x5a7a48, .8f + i % 3 * .14f));
        break;
    }
    case Wardrobe2:
    case Wardrobe4:
    case Wardrobe6:
    case Wardrobe: {
        const int n = kind == Wardrobe6 ? 6 : kind == Wardrobe4 ? 4 : kind == Wardrobe2 ? 2 : 3;
        block(b, 1, 0, W - 1, D - 1, 0, 9, 1, deep, Timbered), b.box(0, 0, W, D - 2, 9, 211, wood, Upright);
        doors(b, 0, W, D, 36, 211, n, wood, true), drawers(b, 0, W, D, 9, 35.2f, n == 3 ? 3 : (n + 1) / 2, 1, wood, true);
        if (style % 3 == 1) { // One of the doors has a mirror.
            const float w = W / n, x = w * (n / 2);
            moulding(b, x + 5, x + w - 5, 44, 204, 1.4f, D, D + .8f, D + .4f, shade(wood, .8f), Upright), flat(b, x + 6.4f, x + w - 6.4f, 45.4f, 202.6f, D + .5f, 0x9ab6c0, Mirror);
        }
        taper(b, -1.4f, -1, W + 1.4f, D + 1.4f, 211, 216, 1.8f, 0, shade(wood, .9f), Timbered, 0, false), block(b, -1.6f, -1, W + 1.6f, D + 1.6f, 216, 220, 1, shade(wood, .9f), Timbered);
        break;
    }
    case Nightstand: {
        feet(b, 1.6f, 1.6f, W - 1.6f, D - 3, 14, 2, deep);
        b.box(1, 0, W - 1, D - 2, 12, 52, wood, Upright), drawers(b, 1, W - 1, D - .6f, 13, 51, 1, 2, wood, false), block(b, -.4f, 0, W + .4f, D, 52, 55, .9f, shade(wood, .94f), Timbered);
        const unsigned pot = style % 2 ? 0x7c8a86 : 0xa8927a; // Lamp on a ceramic foot.
        drum(b, 25, 17, 55, 56.4f, 5.4f, 5.2f, brass, Brushed, 0, 14), drum(b, 25, 17, 56.4f, 61, 3, 5.6f, pot, Porcelain, 0, 14), drum(b, 25, 17, 61, 67, 5.6f, 1.8f, pot, Porcelain, 0, 14), drum(b, 25, 17, 67, 74, .7f, .7f, brass, Brushed, 0, 6);
        lampshade(b, 25, 17, 71, 90, 13, 8.4f, Third);
        if (b.seed % 2) // A clock, or the book of the moment.
            block(b, 4, 27, 15, 33, 55, 61, .8f, 0x2c2a28, Gloss), flat(b, 5.4f, 13.6f, 56.4f, 59.6f, 33.1f, 0x9a3428, Indicator);
        else
            b.box(4, 22, 17, 36, 55, 57.6f, 0xd4ccb8, Cloth, 0x6a3a34, Cloth);
        break;
    }
    case Desk: {
        boards(b, 0, 0, W, D, 71.6f, 75, wood, 3);
        b.box(W - 43, 2, W - 2, D - 3, 5, 71.6f, wood, Upright), b.box(W - 41, 3, W - 4, D - 6, 0, 5, dark), drawers(b, W - 43, W - 2, D - 1.4f, 6, 70, 1, 3, wood, true);
        b.box(3, 3, 6, D - 4, 0, 71.6f, wood, Upright), b.box(6, 3, W - 43, 5, 38, 71.6f, deep, Timbered), drawers(b, 7, W - 44, D - 3, 62, 71, 1, 1, wood, true);
        const float x = 16;
        if (b.seed % 2 == 0) { // An old laptop, or papers under a lamp.
            b.box(x, 16, x + 33, 40, 75, 77, 0x4a4c4e, Plain, 0x3e4042, Plain);
            for (int i = 0; i < 4; ++i)
                b.box(x + 3, 19 + i * 3.2f, x + 30, 21.4f + i * 3.2f, 77, 77.3f, 0x1e2022);
            b.box(x + 12, 33, x + 21, 38.4f, 77, 77.2f, 0x5a5c5e);
            const Point in{x + 16, 85, 6};
            face(b, {x, 77, 16}, {x + 33, 77, 16}, {x + 33, 99, 10}, {x, 99, 10}, &in, 0x3a3c3e), face(b, {x + 1.6f, 79, 15.7f}, {x + 31.4f, 79, 15.7f}, {x + 31.4f, 97.6f, 10.7f}, {x + 1.6f, 97.6f, 10.7f}, &in, 0x10161a, Gloss, 0x26323a);
        } else {
            b.box(x, 24, x + 40, 52, 75, 75.5f, 0x3e4a42, Leather), b.box(x + 6, 27, x + 21, 48, 75.5f, 75.8f, 0xe0dac8), b.box(x + 24, 30, x + 38, 49, 75.5f, 76.4f, 0xd8d0bc), b.box(x + 9, 46, x + 21, 46.8f, 75.8f, 76.5f, 0x2a3a5a);
            for (int i = 0; i < 6; ++i)
                b.box(x + 8, 30 + i * 2.4f, x + 14 + (b.seed >> i) % 6, 30.5f + i * 2.4f, 75.8f, 75.9f, 0x6a6a70);
            drum(b, x, 11, 75, 77, 6, 5.4f, 0x3a5548, Gloss, 0, 14), tube(b, {x, 77, 11}, {x + 3, 94, 9}, .7f, .7f, 6, brass, Brushed), tube(b, {x + 3, 94, 9}, {x + 14, 102, 15}, .7f, .7f, 6, brass, Brushed), tube(b, {x + 12, 104, 13}, {x + 17, 97, 18}, 2.4f, 6, 14, 0x3a5548, Gloss, 0xe8d8a0);
        }
        drum(b, W - 34, 12, 75, 85, 3.4f, 3.6f, 0x5a4a3c, Leather, 0x2a2622, 10);
        for (int i = 0; i < 4; ++i)
            tube(b, {W - 34 + (i % 2 ? 1.4f : -1.4f), 80, 12 + (i / 2 ? 1.4f : -1.4f)}, {W - 34 + (i % 2 ? 3.f : -3.f), 91.f + i, 12 + (i / 2 ? 2.f : -2.f)}, .4f, .4f, 4, i == 0 ? 0xc0983a : i == 1 ? 0x2a3a6a : i == 2 ? 0x8a3028 : 0x2a2a2a);
        b.box(W - 24, 10, W - 6, 34, 75, 75.4f + b.seed % 5, 0xdcd6c6, Cloth), b.box(W - 22, 13, W - 9, 15, 75.4f + b.seed % 5, 75.5f + b.seed % 5, 0x6a6a70);
        break;
    }
    case Chair: {
        const unsigned w = wood, soft = shade(b.resolve(Second), .92f);
        for (float x : {4.f, W - 4}) { // Front legs narrow, back legs run up into the back.
            tube(b, {x, 0, D - 5}, {x, 43, D - 5}, 1.3f, 2, 4, w, Upright), tube(b, {x, 0, 2.6f}, {x, 44, 5}, 1.5f, 2, 4, w, Upright), tube(b, {x, 44, 5}, {x, 90, 2}, 2, 1.5f, 4, w, Upright);
            b.box(x - .8f, 6, x + .8f, D - 6, 18, 20, shade(w, .85f), Timbered);
        }
        b.box(4, D / 2 - 1, W - 4, D / 2 + 1, 18, 20, shade(w, .85f), Timbered), b.box(3, 4, W - 3, D - 3.4f, 39, 44, deep, Timbered);
        block(b, 1.4f, 3, W - 1.4f, D - 1, 43.6f, 46.4f, .8f, w, Timbered);
        if (style % 3 != 1)
            cushion(b, 4, 7, W - 4, D - 3, 46, 51, soft);
        b.box(4, .6f, W - 4, 4, 82, 90, w, Timbered);
        if (style % 2)
            for (int i = 0; i < 4; ++i) // Bars that stand, or lie.
                b.box(11.4f + i * 8, 2.4f, 14 + i * 8, 4.4f, 47, 82, shade(w, .92f), Upright);
        else
            b.box(5, 1.8f, W - 5, 4, 56, 62, shade(w, .94f), Timbered), b.box(5, 1.4f, W - 5, 3.8f, 69, 75, shade(w, .94f), Timbered);
        break;
    }
    case Bench: { // Workbench with a pegboard, a vise, tools and a toolbox below.
        for (float x : {5.f, W - 13}) {
            for (float z : {4.f, D - 12})
                b.box(x, z, x + 8, z + 8, 0, 83, shade(m, .82f), Upright);
            b.box(x + 1, 12, x + 7, D - 12, 12, 19, shade(m, .74f), Timbered);
        }
        b.box(6, 6, W - 6, 9, 72, 83, shade(m, .74f), Timbered), b.box(13, D - 9, W - 13, D - 6, 72, 83, shade(m, .8f), Timbered);
        for (int i = 0; i < 3; ++i)
            b.box(5, 6 + i * 16.4f, W - 5, 21.6f + i * 16.4f, 19, 22, shade(m, .8f + i % 2 * .08f), Timbered);
        for (int i = 0; i < 4; ++i) // The top: four thick planks, stained.
            block(b, 0, i * 15.f, W, i * 15 + 14.8f, 83, 90, .6f, shade(m, .92f + i % 3 * .07f), Timbered);
        b.box(70, 24, 96, 44, 90, 90.1f, shade(m, .62f), Iron), b.box(0, 0, W, 2, 90, 170, 0x9c7c54, Cloth), moulding(b, 0, W, 90, 170, 2.4f, 1.6f, 3, 2.4f, shade(m, .8f), Timbered);
        for (int i = 0; i < 13; ++i)
            for (int k = 0; k < 4; ++k)
                flat(b, 13 + i * 14.4f, 14 + i * 14.4f, 103 + k * 17.f, 104 + k * 17.f, 2.1f, 0x4a3826);
        const float z = 2.6f;
        b.box(20, z, 23, z + 2, 112, 144, 0x8a5c34, Upright), b.box(13, z - .2f, 30, z + 3, 143, 149, 0x5a5e62, Iron); // Hammer.
        art(b, z + .6f, {{42, 128}, {80, 118}, {80, 124}, {42, 142}}, 0xa4a8aa, Brushed), b.box(36, z, 45, z + 1.6f, 126, 144, 0x6a4028, Upright); // Saw.
        for (int i = 0; i < 4; ++i) { // Spanners by size.
            const float x = 92 + i * 9.f, h = 30 - i * 4.f;
            b.box(x - 1, z, x + 1, z + .8f, 150 - h, 148, 0x8a8e90, Brushed), dial(b, x, 150, 2.8f, z, z + .9f, 0x8a8e90, Brushed, 8), dial(b, x, 150 - h, 2.6f, z, z + .9f, 0x8a8e90, Brushed, 8);
        }
        for (int i = 0; i < 4; ++i) { // Screwdrivers.
            const float x = 136 + i * 8.f;
            b.box(x - .5f, z, x + .5f, z + 1, 122 + i % 2 * 4.f, 138, 0xa4a8aa, Brushed), b.box(x - 1.6f, z - .2f, x + 1.6f, z + 2.6f, 138, 149, i % 2 ? 0x9a3a2c : 0xb8903a, Gloss);
        }
        // Vise: a fixed jaw, the moving one and its bar.
        b.box(W - 34, D - 18, W - 12, D - 4, 90, 94, 0x34506a, Iron), b.box(W - 32, D - 12, W - 14, D - 7, 94, 104, 0x34506a, Iron), b.box(W - 32, D - 3, W - 14, D + 2, 92, 104, 0x34506a, Iron), b.box(W - 32, D - 7, W - 14, D - 5.6f, 100, 104.4f, 0x9a9ea0, Brushed), b.box(W - 32, D - 4.4f, W - 14, D - 3, 100, 104.4f, 0x9a9ea0, Brushed);
        tube(b, {W - 23, 95.6f, D - 6}, {W - 23, 95.6f, D + 7}, 1.5f, 1.5f, 8, 0x9a9ea0, Brushed), tube(b, {W - 30, 95.6f, D + 6}, {W - 16, 95.6f, D + 6}, .7f, .7f, 6, 0x9a9ea0, Brushed);
        for (int i = 0; i < 3; ++i) // Jars of screws.
            drum(b, 14 + i * 9.f, 14, 90, 99, 3.6f, 3.6f, 0x9a9c90, Gloss, 0, 10), drum(b, 14 + i * 9.f, 14, 99, 101, 3.8f, 3.8f, i % 2 ? 0x7a4a3a : 0x4a5a66, Brushed, 0, 10);
        block(b, 22, 14, 64, 36, 22, 36, 1, 0x96382e, Enamel), taper(b, 22, 14, 64, 36, 36, 42, .2f, 5, 0x96382e, Enamel), b.box(34, 23.6f, 52, 26, 42, 46, black), b.box(40, 36, 46, 36.8f, 32, 37, chrome, Brushed);
        drum(b, 90, 26, 22, 44, 9, 10.6f, 0x5e6264, Worn, 0x2a2c2c, 14), drum(b, 90, 26, 42.6f, 44.4f, 11.2f, 11.2f, 0x7e8284, Brushed, 0x2a2c2c, 14), carton(b, 118, 12, 152, 42, 22, 46, 0xa08256);
        break;
    }
    case Rack: { // Steel shelving with boxes and tins.
        const unsigned c = m;
        for (float x : {0.f, W - 4})
            for (float z : {0.f, D - 4})
                b.box(x, z, x + 4, z + 4, 0, 200, c, Worn);
        for (int i = 0; i < 10; ++i) // Holes for the bolts.
            flat(b, 1.3f, 2.7f, 12 + i * 19.f, 15 + i * 19.f, D + .1f, 0x24272a), flat(b, W - 2.7f, W - 1.3f, 12 + i * 19.f, 15 + i * 19.f, D + .1f, 0x24272a);
        const float at[] = {6, 50, 94, 138, 182};
        static constexpr unsigned box[] = {0xa08256, 0x8e7048, 0xac9068, 0x96784e}, tin[] = {0x7a342c, 0x3a5468, 0x4c6048, 0xa8883e, 0x8a8e90};
        for (int i = 0; i < 5; ++i) {
            b.box(.4f, .4f, W - .4f, D - .4f, at[i] + 1, at[i] + 3, shade(c, .92f), Worn), b.box(0, D - 1.4f, W, D + .2f, at[i] - 1, at[i] + 3.4f, c, Worn);
            if (i == 4)
                break;
            float x = 6;
            for (int k = 0; x < W - 14; ++k) {
                const unsigned h = hash(b.seed * 7 + i * 13 + k);
                const float w = std::min(16.f + h % 24, W - 5 - x), y = at[i] + 3, tall = 13 + (h >> 6) % 22;
                if (h % 6 == 0) { // Two tins, one on the other.
                    for (int j = 0; j < 2; ++j)
                        drum(b, x + 7, 28, y + j * 13.f, y + j * 13 + 12.4f, 6.4f, 6.4f, tin[(h >> 3) % 5], Gloss, 0x9a9ea0, 10);
                    x += 17;
                } else if (h % 6 == 1) { // A bucket of paint.
                    drum(b, x + 9, 27, y, y + 19, 8, 8.6f, tin[(h >> 3) % 5], Worn, 0, 12), drum(b, x + 9, 27, y + 19, y + 21, 9, 9, 0xb0b4b4, Brushed, 0, 12);
                    x += 21;
                } else if (h % 6 == 2)
                    x += 10;
                else {
                    carton(b, x, 7 + (h >> 9) % 5, x + w, D - 5 - (h >> 5) % 6, y, y + tall, box[(h >> 4) % 4]);
                    x += w + 3;
                }
            }
        }
        break;
    }
    case Crate: {
        const unsigned c = m;
        b.box(2, 2, W - 2, D - 2, 1, 57, shade(c, .35f));
        for (int i = 0; i < 4; ++i) {
            const float y = i * 14.6f + 1;
            b.box(1.4f, 1.4f, W - 1.4f, D - 1.4f, y, y + 13, shade(c, .9f + hash(b.seed + i) % 5 * .05f), Timbered);
        }
        for (float x : {0.f, W - 8}) // Battens at the corners, with nails.
            b.box(x, D - 1.4f, x + 8, D, 0, 58, shade(c, 1.06f), Upright);
        for (float z : {0.f, D - 8})
            b.box(W - 1.4f, z, W, z + 8, 0, 58, shade(c, 1.02f), Upright), b.box(0, z, 1.4f, z + 8, 0, 58, shade(c, 1.02f), Upright);
        for (float x : {0.f, W - 8})
            b.box(x, 0, x + 8, 1.4f, 0, 58, shade(c, 1.06f), Upright);
        for (float x : {4.f, W - 4})
            for (int i = 0; i < 4; ++i)
                flat(b, x - .6f, x + .6f, 7 + i * 14.6f, 8.2f + i * 14.6f, D + .1f, 0x4a4238);
        for (int i = 0; i < 4; ++i)
            b.box(0, i * D / 4 + .3f, W, (i + 1) * D / 4 - .3f, 57.6f, 60, shade(c, .94f + hash(b.seed * 3 + i) % 5 * .04f), Timbered);
        flat(b, W / 2 - 17, W / 2 + 17, 24, 25.6f, D - 1.2f, 0x3a3228), flat(b, W / 2 - 17, W / 2 + 6, 30, 36, D - 1.2f, 0x3a3228), flat(b, W / 2 + 9, W / 2 + 17, 30, 36, D - 1.2f, 0x3a3228); // Stencil.
        break;
    }
    case Hedge: { // A clipped hedge of any length: an uneven skin every 40 cm, with leaves lying on it.
        const int count = std::max(2, int(b.realW / 40)), sides = 8;
        const float step = W / count, s = W / b.realW; // The hedge may be stretched: the leaves keep their size.
        static constexpr float across[] = {5, 2, 3, 11, 25, 39, 47, 48, 45}, up[] = {0, 34, 72, 90, 96, 90, 72, 34, 0};
        const auto skin = [&](int i, int k) {
            const unsigned h = hash(b.seed * 131 + i * 16 + k);
            const float in = k == 0 || k == sides ? 0 : h % 16 * .2f; // Bumps go inwards: the piece keeps its size.
            const float x = i == 0 ? 0 : i == count ? W : i * step + ((h >> 5) % 13 - 6.f) * s;
            return Point{x, up[k] * (1 - (h >> 9) % 8 * .008f), (across[k] + (k < 4 ? in : k > 4 ? -in : 0)) * D / 50};
        };
        for (int i = 0; i < count; ++i) {
            const Point core{(i + .5f) * step, 40, D / 2};
            for (int k = 0; k < sides; ++k) {
                const bool back = k >= sides / 2;
                const int lo = back ? k + 1 : k, hi = back ? k : k + 1;
                const unsigned h = hash(b.seed * 77 + i * 16 + k);
                const float rise = std::min(lo, sides - lo) * .1f, tone = .6f + rise + h % 8 * .012f;
                const Point p0 = skin(i, lo), p1 = skin(i + 1, lo), p2 = skin(i + 1, hi), p3 = skin(i, hi);
                face(b, p0, p1, p2, p3, &core, shade(m, tone), Cloth, shade(m, tone + .1f));
                for (int n = 0; n < 3; ++n) { // Leaves catching the light.
                    const unsigned g = hash(h + n * 7);
                    const float u = .12f + g % 60 * .01f, v = .1f + (g >> 7) % 60 * .01f, du = 5 * s / step, dv = .16f;
                    const auto at = [&](float a, float c) {
                        const auto mix = [&](float q0, float q1, float q2, float q3) {
                            return (q0 * (1 - a) + q1 * a) * (1 - c) + (q3 * (1 - a) + q2 * a) * c;
                        };
                        const float z = mix(p0.z, p1.z, p2.z, p3.z), y = mix(p0.y, p1.y, p2.y, p3.y);
                        return Point{mix(p0.x, p1.x, p2.x, p3.x), y + (k == 3 || k == 4 ? .5f : 0), z + (back ? .5f : -.5f)};
                    };
                    const float lean = (g >> 13) % 5 * .02f;
                    face(b, at(u, v), at(u + du, v + lean), at(u + du * .8f, v + dv + lean), at(u - du * .2f, v + dv), &core,
                         shade(m, tone + (n ? .2f : -.12f)), Cloth, shade(m, tone + (n ? .3f : -.06f)));
                }
            }
        }
        for (int e : {0, count}) {
            const Point core{W / 2, 40, D / 2};
            for (int k = 0; k < sides / 2; ++k)
                face(b, skin(e, k), skin(e, sides - k), skin(e, sides - k - 1), skin(e, k + 1), &core, shade(m, .62f + k * .1f), Cloth, shade(m, .72f + k * .1f));
        }
        break;
    }
    case Flowers: { // Planter box with leaves and flowers every 25 cm.
        for (int i = 0; i < 2; ++i)
            b.box(.6f * i, .6f * i, W - .6f * i, D - .6f * i, i * 12.4f, i * 12.4f + 12, shade(m, .94f + i * .1f), Timbered);
        b.box(0, 0, W, D, 24, 26, shade(m, 1.1f), Timbered), b.box(3, 3, W - 3, D - 3, 26, 27, 0x3a2a1e, Iron);
        const int count = std::max(1, int(b.realW / 25));
        const float s = W / b.realW; // The box may be stretched: the leaves keep their size.
        for (int i = 0; i < count; ++i) {
            const unsigned h = hash(b.seed * 77 + i);
            const float x = (i + .5f) * W / count, z = D * (.32f + h % 4 * .12f), y = 35 + h % 7;
            for (int k = 0; k < 7; ++k) {
                const float a = k * .9f + h % 6, l = 11 + (h >> k) % 4;
                face(b, {x, 27, z}, {x + (cosf(a) * l * .55f - sinf(a) * 2.6f) * s, 33, z + sinf(a) * l * .55f + cosf(a) * 2.6f}, {x + cosf(a) * l * s, 30.f + k % 3 * 2, z + sinf(a) * l}, {x + (cosf(a) * l * .55f + sinf(a) * 2.6f) * s, 33, z + sinf(a) * l * .55f - cosf(a) * 2.6f},
                     nullptr, shade(b.resolve(Second), .7f), Cloth, shade(b.resolve(Second), .9f + k % 3 * .1f));
            }
            for (int k = 0; k < 3; ++k) {
                const float u = x + (k - 1) * 5.6f * s, v = z + (k == 1 ? 7 : -2), e = y + k % 2 * 3;
                b.box(u - .4f * s, v - .4f, u + .4f * s, v + .4f, 28, e, 0x4a6a3a);
                Ground low[8], up[8];
                ovalRing(low, 8, u - 1.2f * s, v - 1.2f, u + 1.2f * s, v + 1.2f), ovalRing(up, 8, u - 3.4f * s, v - 3.4f, u + 3.4f * s, v + 3.4f);
                loft(b, low, up, 8, e, e + 2, shade(b.resolve(Third), .8f), Cloth, b.resolve(Third)), b.box(u - 1 * s, v - 1, u + 1 * s, v + 1, e + 2, e + 2.6f, 0xc89a3a, Cloth);
            }
        }
        break;
    }
    case FloorLamp: {
        const float c = W / 2;
        drum(b, c, c, 0, 1.8f, 13, 12.6f, Main, Brushed, 0, 20), drum(b, c, c, 1.8f, 4, 12.6f, 3, Main, Brushed, 0, 20), drum(b, c, c, 4, 126, 1.2f, 1.1f, Main, Brushed, 0, 8);
        for (float y : {42.f, 84.f})
            drum(b, c, c, y, y + 2.4f, 1.9f, 1.9f, Main, Brushed, 0, 10);
        lampshade(b, c, c, 127, 159, 18, 11, Second), tube(b, {c + 5, 112, c + 5}, {c + 5, 128, c + 5}, .25f, .25f, 4, brass, Brushed), drum(b, c + 5, c + 5, 110, 112.6f, .9f, .6f, brass, Brushed, 0, 6);
        break;
    }
    case Console: { // Sideboard on slim legs.
        feet(b, 5, 4, W - 5, D - 4, 17, 2, deep, true);
        b.box(0, 0, W, D - 2, 16, 77, wood, Upright), block(b, -.8f, 0, W + .8f, D + .6f, 77, 80, .9f, shade(wood, .95f), Timbered);
        doors(b, 1, 40, D - .4f, 18, 76, 1, wood, false), doors(b, W - 40, W - 1, D - .4f, 18, 76, 1, wood, false), drawers(b, 40, W - 40, D - .4f, 18, 76, 1, 3, wood, false);
        const float x = W - 22; // A vase with dry branches, a portrait, a dish for the keys.
        drum(b, x, 18, 80, 88, 3.4f, 6.4f, 0x8a7a66, Porcelain, 0, 16), drum(b, x, 18, 88, 97, 6.4f, 2.8f, 0x8a7a66, Porcelain, 0, 16), drum(b, x, 18, 97, 100, 2.8f, 3.6f, 0x9a8a74, Porcelain, 0x2a2622, 16);
        for (int i = 0; i < 6; ++i) {
            const float a = i * 1.05f + b.seed % 5;
            tube(b, {x, 98, 18}, {x + cosf(a) * (4 + i % 3 * 2), 110.f + i % 3 * 4, 18 + sinf(a) * (4 + i % 3 * 2)}, .3f, .2f, 4, 0x6a5238), leaf(b, {x + cosf(a) * (3 + i % 3 * 2), 107.f + i % 3 * 4, 18 + sinf(a) * (3 + i % 3 * 2)}, a, 5, 3, -3, 0xa88a5a);
        }
        b.box(15, 5, 35, 6.4f, 80, 105, deep, Timbered), moulding(b, 15, 35, 80, 105, 1.8f, 6, 7.4f, 6.8f, deep, Timbered), flat(b, 16.8f, 33.2f, 81.8f, 103.2f, 6.9f, 0xcfc6b2), flat(b, 19.4f, 30.6f, 85, 100, 7, 0x6e695c, Plain, 0xa49c88);
        oval(b, 50, 14, 66, 25, 80, 82, .8f, 0x5a7278, Porcelain, 0x3e5258, 16), b.box(55, 18, 60, 19.4f, 82, 82.6f, brass, Brushed);
        break;
    }
    case Stool: {
        const unsigned c = b.resolve(Second);
        const float r = W / 2;
        for (float x : {-1.f, 1.f})
            for (float z : {-1.f, 1.f})
                tube(b, {r + x * 14.4f, 0, r + z * 14.4f}, {r + x * 9, 62, r + z * 9}, 1.4f, 1.4f, 8, c, Brushed);
        for (int i = 0; i < 12; ++i) { // A hoop for the feet.
            const float a = i * PI / 6, e = a + PI / 6, h = 17.2f;
            tube(b, {r + cosf(a) * h, 22, r + sinf(a) * h}, {r + cosf(e) * h, 22, r + sinf(e) * h}, .9f, .9f, 6, c, Brushed);
        }
        drum(b, r, r, 60, 62.4f, 14, 15, c, Brushed, 0, 20);
        if (style % 2)
            oval(b, 0, 0, W, D, 62.4f, 70, 3, 0x4a2e26, Leather, 0, 20), drum(b, r, r, 65.6f, 66.4f, r + .3f, r + .3f, 0x2e1c18, Leather, 0, 20);
        else
            oval(b, 0, 0, W, D, 62.4f, 68.4f, 1.6f, wood, Timbered, 0, 24);
        break;
    }
    case SideTable: {
        const float c = W / 2;
        for (int i = 0; i < 3; ++i) { // Three curved feet and a turned column.
            const float a = i * 2.0944f + .5f, s = sinf(a), k = cosf(a);
            tube(b, {c + k * 2, 14, c + s * 2}, {c + k * 10, 8, c + s * 10}, 1.9f, 1.7f, 6, deep, Timbered), tube(b, {c + k * 10, 8, c + s * 10}, {c + k * 17, 1.2f, c + s * 17}, 1.7f, 1.3f, 6, deep, Timbered);
        }
        drum(b, c, c, 9, 15, 2, 3.4f, wood, Upright, 0, 12), drum(b, c, c, 15, 24, 3.4f, 1.9f, wood, Upright, 0, 12), drum(b, c, c, 24, 38, 1.9f, 2.3f, wood, Upright, 0, 12), drum(b, c, c, 38, 40, 3.4f, 3.4f, deep, Upright, 0, 12), drum(b, c, c, 40, 46, 2.4f, 6, wood, Upright, 0, 12);
        oval(b, 0, 0, W, D, 45.6f, 50, 1.6f, wood, Timbered, shade(wood, 1.06f), 28);
        if (b.seed % 2)
            magazines(b, 12, 10, 50, 2), mug(b, 32, 35, 50, 0x7a8c88);
        else
            oval(b, c - 11, c - 11, c + 11, c + 11, 50, 50.4f, .1f, 0xd8d0bc, Weave, 0, 20), drum(b, c, c, 50.4f, 55, 3, 5, 0x9a7a5c, Porcelain, 0, 14), drum(b, c, c, 55, 60, 5, 2.4f, 0x9a7a5c, Porcelain, 0x2a2622, 14);
        break;
    }
    case Dresser: {
        feet(b, 1.4f, 1.4f, W - 1.4f, D - 2.4f, 10, 2.6f, deep);
        b.box(0, 0, W, D - 2, 8, 87, wood, Upright), drawers(b, 1, W - 1, D - .4f, 9, 62, 1, 2, wood, style % 2), drawers(b, 1, W - 1, D - .4f, 62.4f, 86, 2, 1, wood, style % 2);
        block(b, -1, 0, W + 1, D + .8f, 87, 90, 1, shade(wood, .95f), Timbered);
        b.box(14, 5, 31, 6.4f, 90, 109, deep, Timbered), moulding(b, 14, 31, 90, 109, 1.6f, 6, 7.2f, 6.8f, deep, Timbered), flat(b, 15.6f, 29.4f, 91.6f, 107.4f, 6.9f, 0xcfc6b2), flat(b, 18, 27, 94, 105, 7, 0x7a7466, Plain, 0xaca48e);
        // A jewel box on a doily, a brush.
        oval(b, W - 42, 9, W - 10, 31, 90, 90.3f, .1f, 0xd8d0bc, Weave, 0, 20), block(b, W - 36, 13, W - 16, 26, 90.3f, 95, .4f, 0x6a3c2a, Gloss), block(b, W - 36.4f, 12.6f, W - 15.6f, 26.4f, 95.2f, 98, 1, 0x7a4732, Gloss), b.box(W - 27.4f, 26.4f, W - 24.6f, 27, 93.6f, 96, brass, Brushed);
        b.box(36, 28, 49, 30, 90, 91, 0x4a2c1c, Gloss), oval(b, 48, 26, 57, 32, 90, 92, .7f, 0x4a2c1c, Gloss, 0, 12);
        break;
    }
    case ToolChest: {
        for (float x : {7.f, W - 7})
            for (float z : {7.f, D - 7})
                b.box(x - 2, z - 2, x + 2, z + 2, 5, 9, 0x7a7e80, Brushed), tube(b, {x - 1.6f, 3.4f, z}, {x + 1.6f, 3.4f, z}, 3.4f, 3.4f, 12, 0x232323, Iron, 0x6a6c6e);
        b.box(0, 0, W, D - 2, 9, 95, m, Worn), block(b, -.6f, 0, W + .6f, D, 95, 99, .8f, shade(m, .9f), Worn), b.box(2, 2, W - 2, D - 2, 99, 99.6f, 0x26282a, Iron);
        const float at[] = {11, 34, 53, 66, 76, 85, 94};
        for (int i = 0; i < 6; ++i) {
            slab(b, 2, W - 2, at[i] + .4f, at[i + 1] - .4f, D - 2, D - .4f, .4f, shade(m, 1.04f), Worn), b.box(7, D - .4f, W - 7, D + 1.4f, at[i + 1] - 3.6f, at[i + 1] - 1.6f, chrome, Brushed);
        }
        tube(b, {W + 2.6f, 84, 10}, {W + 2.6f, 84, D - 12}, 1.1f, 1.1f, 8, chrome, Brushed);
        for (float z : {11.f, D - 14})
            b.box(W, z, W + 3, z + 1.6f, 83.2f, 84.8f, chrome, Brushed);
        b.box(12, 14, 34, 16, 99.6f, 100.4f, 0x9a9ea0, Brushed), b.box(16, 22, 40, 24.6f, 99.6f, 101.4f, 0x9a9ea0, Brushed), b.box(12, 20.6f, 17, 26, 99.6f, 102, 0x9a9ea0, Brushed);
        b.box(46, 12, 62, 30, 99.6f, 101, 0x8a4a3a, Weave); // A rag.
        break;
    }
    default: return false;
    }
    return true;
}
} // namespace shapes3d
