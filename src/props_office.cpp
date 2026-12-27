#include "forms.h"

// Offices, lobbies, washrooms and the shared rooms of the buildings. Workstations, chairs and lockers come by the
// dozen on a storey: they stay under some 150 quads each. Forms in forms.h, colours in props_city.cpp.
namespace shapes3d {
namespace {
constexpr unsigned black = 0x1e2022, chrome = 0xc0c4c6, plastic = 0xc9c5b8, paper = 0xe4dfd2, screen = 0x10161c, china = 0xf0efe8, red = 0x9e2c24;

// A flat screen on its foot, seen from the front.
void monitor(Builder &b, float x, float z, float y, float w = 54) {
    oval(b, x - 11, z - 7, x + 11, z + 8, y, y + 1.4f, .5f, black, Gloss, 0, 14), b.box(x - 2, z - 2, x + 2, z, y + 1, y + 16, black, Gloss);
    block(b, x - w / 2, z, x + w / 2, z + 3, y + 10, y + 42, .6f, 0x26282a, Gloss);
    flat(b, x - w / 2 + 1.6f, x + w / 2 - 1.6f, y + 12, y + 40.4f, z + 3.1f, screen, Gloss, 0x22303a);
    if (b.seed % 4 == 0) { // Still on.
        flat(b, x - w / 2 + 1.6f, x + w / 2 - 1.6f, y + 12, y + 40.4f, z + 3.2f, 0x2c4c66, Indicator, 0x3a6480);
        flat(b, x - w * .3f, x + w * .24f, y + 18, y + 35, z + 3.3f, 0xb8c0bc, Indicator);
    }
    flat(b, x + w / 2 - 5, x + w / 2 - 4, y + 10.6f, y + 11.4f, z + 3.1f, 0x6ab090, Indicator);
}
void keyboard(Builder &b, float x, float z, float y) {
    b.slope(x - 21, z, x + 21, z + 13, y, y + 2, y + 1.2f, 0x2c2e30);
    for (int i = 0; i < 4; ++i)
        b.slope(x - 19.6f, z + 1 + i * 3, x + (i ? 19.6f : 12), z + 3.4f + i * 3, y, y + 2.3f - i * .2f, y + 2.1f - i * .2f, 0x46494c);
    oval(b, x + 26, z + 2, x + 32, z + 12, y, y + 2.6f, .9f, 0x2c2e30, Gloss, 0, 10);
}
void papers(Builder &b, float x, float z, float y, unsigned salt) {
    const unsigned h = hash(b.seed + salt);
    const float skew = float(h % 5), t = y + 1 + skew * .6f;
    b.box(x, z, x + 21, z + 29, y, t, shade(paper, .94f), Cloth), b.box(x + 1 + skew * .5f, z + 2, x + 21 + skew * .5f, z + 30, t, t + .5f, paper);
    for (int i = 0; i < 5; ++i)
        b.box(x + 4 + skew * .5f, z + 6 + i * 4.4f, x + 10 + skew * .5f + (h >> i) % 8, z + 6.7f + i * 4.4f, t + .5f, t + .6f, 0x7a7c84);
}
void phone(Builder &b, float x, float z, float y) {
    b.slope(x - 9, z, x + 9, z + 18, y, y + 6, y + 2.6f, 0x34363a, Gloss), tube(b, {x - 6, y + 6.6f, z + 1.4f}, {x - 6, y + 4, z + 16}, 1.9f, 1.9f, 8, 0x26282a, Gloss);
    for (int i = 0; i < 3; ++i)
        b.box(x - 1, z + 5 + i * 3.6f, x + 7, z + 7 + i * 3.6f, y + 4.6f - i * .7f, y + 5.4f - i * .7f, 0x9a9c98);
}
void cup(Builder &b, float x, float z, float y, unsigned c) { drum(b, x, z, y, y + 8.6f, 3, 3.6f, c, Porcelain, 0x3a261a, 12); }
// Steel drawers with a frame, a label holder and a handle.
void fileDrawers(Builder &b, float x0, float x1, float z, float y0, float y1, int rows, unsigned c, Finish f = Plain) {
    const float h = (y1 - y0) / rows, x = (x0 + x1) / 2;
    b.box(x0, z - 1.6f, x1, z - 1, y0, y1, shade(c, .45f));
    for (int r = 0; r < rows; ++r) {
        const float lo = y0 + r * h, hi = lo + h - .6f;
        block(b, x0, z - 1.4f, x1, z, lo, hi, .4f, shade(c, 1.05f), f), flat(b, x0 + 2, x1 - 2, lo + 2, hi - 2, z + .1f, shade(c, .97f), f, shade(c, 1.03f));
        b.box(x - 6, z, x + 6, z + 1.6f, hi - h * .32f, hi - h * .32f + 1.2f, chrome, Brushed);
        if (h > 24)
            flat(b, x - 5, x + 5, hi - h * .32f + 3, hi - h * .32f + 7, z + .3f, paper);
    }
}
// A counter whose panelled front looks at the visitors, at the back of the piece.
void frontPanels(Builder &b, float x0, float x1, float y0, float y1, int n, unsigned c) {
    const float w = (x1 - x0) / n;
    const Point in{(x0 + x1) / 2, y1 / 2, 40};
    for (int i = 0; i < n; ++i) {
        const float a = x0 + i * w + 4, e = a + w - 8;
        face(b, {e, y0 + 6, -.2f}, {a, y0 + 6, -.2f}, {a, y1 - 6, -.2f}, {e, y1 - 6, -.2f}, &in, shade(c, 1.12f), Upright, shade(c, .5f));
        face(b, {e - 1.4f, y0 + 7.4f, -.35f}, {a + 1.4f, y0 + 7.4f, -.35f}, {a + 1.4f, y1 - 7.4f, -.35f}, {e - 1.4f, y1 - 7.4f, -.35f}, &in, shade(c, .93f), Upright);
    }
}
} // namespace

bool officeModel(Builder &b, int kind) {
    const float W = b.W, D = b.D;
    const unsigned seed = b.seed, m = b.resolve(Main), second = b.resolve(Second), wood = b.light.pass.timber.body, deep = shade(wood, .74f);
    switch (kind) {
    case Workstation: { // Its user sits in front: the screen turns to them, with a low screen behind it.
        b.box(0, .4f, W, 3.6f, 3, 117, shade(second, .9f), Weave), b.box(0, 0, W, 4, 117, 120, 0xaeb2b4, Brushed);
        for (float x : {0.f, W - 2.4f})
            b.box(x, -.1f, x + 2.4f, 4.1f, 0, 117, 0xaeb2b4, Brushed);
        b.box(0, 4, W, D - 1, 71, 74, shade(m, .97f), Plain), b.slope(0, D - 1, W, D, 71, 74, 73.2f, shade(m, .72f)); // Laminate with a dark edge.
        b.box(3, 8, 6, D - 6, 0, 71, 0x7e8486, Brushed), b.box(1.6f, 6, 7.6f, D - 4, 0, 2.4f, 0x6a7072, Brushed);
        b.box(W - 43, 8, W - 3, D - 7, 3, 69, shade(plastic, .94f), Plain), fileDrawers(b, W - 43, W - 3, D - 5.6f, 4, 68, 3, shade(plastic, .97f));
        const float x = W * .4f;
        monitor(b, x, 15, 74), keyboard(b, x, 43, 74);
        if (seed % 3)
            papers(b, W - 34, 28, 74, 1);
        if (seed % 4 == 1)
            cup(b, 12, 44, 74, seed % 8 > 3 ? 0x8a4a38 : 0xc8c0ae);
        if (seed % 5 == 2)
            b.box(6, 10, 22, 11.6f, 74, 92, deep, Timbered), flat(b, 7.6f, 20.4f, 75.6f, 90.4f, 11.8f, 0xc4bca6), flat(b, 9.6f, 18.4f, 78, 88, 11.9f, 0x6e695c, Plain, 0x9c9480);
        if (seed % 3 == 0) // Notes pinned to the screen.
            flat(b, W - 30, W - 18, 90, 103, 3.8f, 0xc8b85c, Cloth, 0xd4c468), flat(b, W - 50, W - 35, 88, 107, 3.8f, paper), flat(b, W - 14, W - 5, 94, 104, 3.8f, 0xb08890, Cloth);
        break;
    }
    case OfficeChair: { // Faces the front: the back is behind.
        const float c = W / 2;
        for (int i = 0; i < 5; ++i) {
            const float a = i * 1.2566f + .3f, x = cosf(a), z = sinf(a);
            tube(b, {c + x * 3, 9, c + z * 3}, {c + x * 25, 6, c + z * 25}, 2.4f, 1.5f, 4, 0x2c2e30, Gloss);
            tube(b, {c + x * 25 - z * 1.4f, 2.6f, c + z * 25 + x * 1.4f}, {c + x * 25 + z * 1.4f, 2.6f, c + z * 25 - x * 1.4f}, 2.6f, 2.6f, 8, black, Plain);
        }
        drum(b, c, c, 6, 24, 3.4f, 3, 0x2c2e30, Gloss, 0, 10), drum(b, c, c, 24, 41, 1.7f, 1.7f, chrome, Brushed, 0, 8), b.box(c - 9, c - 9, c + 9, c + 9, 40, 43, 0x2c2e30);
        Ground r[4][12]; // The seat falls at its front edge.
        softRing(r[0], 7, 9, 53, 55, 2.4f, 9), softRing(r[1], 7, 9, 53, 55, 0, 10), softRing(r[2], 7, 9, 53, 55, .6f, 10), softRing(r[3], 7, 9, 53, 55, 5, 10);
        const float y[] = {43, 45.4f, 49.6f, 52.4f};
        for (int i = 0; i < 3; ++i)
            loft(b, r[i], r[i + 1], 12, y[i], y[i + 1], shade(second, .78f + i * .13f), Weave, 0, i == 2);
        tube(b, {c, 43, 12}, {c, 72, 5}, 2.4f, 2, 4, 0x2c2e30, Gloss);
        // The back: rounded corners, hollow towards who sits.
        const Point behind{c, 78, -20}, ahead{c, 78, 60};
        static constexpr float px[] = {-17, -21.5f, -20, -14}, py[] = {59, 65, 94, 101};
        for (int i = 0; i < 3; ++i) {
            const float z0 = 8.6f - i * 1.4f, z1 = z0 - 1.4f;
            face(b, {c + px[i], py[i], z0}, {c - px[i], py[i], z0}, {c - px[i + 1], py[i + 1], z1}, {c + px[i + 1], py[i + 1], z1}, &behind, shade(second, .92f + i * .06f), Weave);
            face(b, {c + px[i], py[i], z0 - 4.4f}, {c - px[i], py[i], z0 - 4.4f}, {c - px[i + 1], py[i + 1], z1 - 4.4f}, {c + px[i + 1], py[i + 1], z1 - 4.4f}, &ahead, 0x2a2c2e, Plain);
            for (float s : {-1.f, 1.f}) {
                const Point in{c, 78, 4};
                face(b, {c + s * px[i], py[i], z0 - 4.4f}, {c + s * px[i], py[i], z0}, {c + s * px[i + 1], py[i + 1], z1}, {c + s * px[i + 1], py[i + 1], z1 - 4.4f}, &in, shade(second, .8f), Weave);
            }
        }
        b.box(c - 14, 0, c + 14, 4.4f, 99.4f, 101, shade(second, 1.04f), Weave);
        for (float x : {3.f, 53.f})
            b.box(x + .8f, 27, x + 3.2f, 31, 45, 63, 0x2c2e30, Gloss), block(b, x, 17, x + 4, 42, 63, 66, .8f, 0x303234, Plain);
        break;
    }
    case MeetingTable: {
        const unsigned c = m;
        Ground side[12], up[12], low[12];
        const float s = W / b.realW, k = 18; // Corners stay round when the table is longer.
        auto ring = [&](Ground *r, float in) {
            softRing(r, 0, 0, b.realW, D, in, k);
            for (int i = 0; i < 12; ++i)
                r[i].x *= s;
        };
        ring(low, 3), ring(side, 0), ring(up, 1.4f);
        loft(b, low, side, 12, 70, 71.6f, shade(c, .7f), Timbered, 0, false), loft(b, side, side, 12, 71.6f, 74, shade(c, .8f), Timbered, 0, false), loft(b, side, up, 12, 74, 75, shade(c, 1.08f), Timbered, c);
        for (float x : {W * .2f, W * .8f}) {
            block(b, x - 17, D * .24f, x + 17, D * .76f, 0, 4, 1.4f, second, Brushed), b.box(x - 5, D / 2 - 15, x + 5, D / 2 + 15, 4, 70, second, Brushed);
            b.box(x - 12, D / 2 - 26, x + 12, D / 2 + 26, 67, 70, shade(second, .8f), Brushed);
        }
        b.box(W / 2 - 13, D / 2 - 6, W / 2 + 13, D / 2 + 6, 75, 75.5f, 0x3a3c3e, Brushed); // Sockets.
        for (int i = 0; i < 3; ++i)
            b.box(W / 2 - 10 + i * 8, D / 2 - 2.4f, W / 2 - 5 + i * 8, D / 2 + 2.4f, 75.5f, 75.6f, black);
        for (int i = 0; i < 3; ++i) // The telephone for conferences has three feet.
            tube(b, {W / 2 - 38, 76.6f, D / 2}, {W / 2 - 38 + cosf(i * 2.094f) * 11, 75.8f, D / 2 + sinf(i * 2.094f) * 11}, 4, 2, 6, 0x2c2e30, Gloss);
        drum(b, W / 2 - 38, D / 2, 76, 79.4f, 5.4f, 3.4f, 0x2c2e30, Gloss, 0x4a4e50, 12);
        const int places = std::max(1, int(b.realW / 80));
        for (int i = 0; i < places; ++i) {
            const float x = (i + .5f) * W / places;
            if (hash(seed + i) % 2)
                papers(b, x - 10, D - 36, 75, i), b.box(x + 14, D - 32, x + 15, D - 18, 75, 75.9f, 0x2a3a5a);
            if (hash(seed + i + 9) % 3 == 0)
                drum(b, x + 17, 20, 75, 86, 2.6f, 3.2f, 0x9ab0b4, Gloss, 0x7a9298, 10);
            else if (hash(seed + i + 9) % 3 == 1)
                b.box(x - 12, 10, x + 8, 34, 75, 76.2f, 0x3a3c40, Leather);
        }
        break;
    }
    case Whiteboard:
        b.box(0, 0, W, 2, 90, 200, 0x9a9ea0, Brushed), moulding(b, 0, W, 90, 200, 2.6f, 1, 3.4f, 2.6f, 0xb0b4b6, Brushed), flat(b, 2.6f, W - 2.6f, 92.6f, 197.4f, 2.7f, 0xe6e8e4, Porcelain, 0xf0f1ee);
        {
            const float s = W / b.realW; // Something was being planned: a chart, boxes with arrows, a list.
            auto line = [&](float x0, float y0, float x1, float y1, unsigned c) {
                const float dx = x1 - x0, dy = y1 - y0, l = std::max(.1f, hypotf(dx, dy)), u = -dy / l * .6f, v = dx / l * .6f;
                art(b, 2.9f, {{(x0 - u) * s, y0 - v}, {(x1 - u) * s, y1 - v}, {(x1 + u) * s, y1 + v}, {(x0 + u) * s, y0 + v}}, c);
            };
            line(16, 118, 16, 158, 0x2c2e34), line(16, 118, 74, 118, 0x2c2e34);
            for (int i = 0; i < 4; ++i)
                line(18 + i * 13.f, 122 + hash(seed + i) % 26, 31 + i * 13.f, 122 + hash(seed + i + 1) % 26, i % 2 ? red : 0x2c4470);
            for (int i = 0; i < 5; ++i)
                line(16, 186 - i * 5.6f, 34 + hash(seed + i + 20) % 40, 186.6f - i * 5.6f, i == 0 ? red : 0x3a3e48);
            for (int i = 0; i < 2 && b.realW > 150; ++i) {
                const float x = 92 + i * 44.f, y = 150 - i * 14.f;
                line(x, y, x + 28, y, 0x2c4470), line(x, y + 18, x + 28, y + 18, 0x2c4470), line(x, y, x, y + 18, 0x2c4470), line(x + 28, y, x + 28, y + 18, 0x2c4470), line(x + 5, y + 9, x + 21, y + 10, 0x3a3e48);
                if (!i)
                    line(x + 30, y + 6, x + 42, y - 2, red);
            }
        }
        b.box(W * .28f, 2, W * .72f, 9, 87, 88.6f, 0xa8acae, Brushed), b.box(W * .28f, 8.4f, W * .72f, 9, 88.6f, 89.6f, 0xa8acae, Brushed), block(b, W * .32f, 3.4f, W * .32f + 12, 8, 88.6f, 91.6f, .5f, 0x3a4a6a, Weave);
        for (int i = 0; i < 3; ++i)
            tube(b, {W * .5f + i * 11, 89.4f, 6}, {W * .5f + 9 + i * 11, 89.4f, 6}, .8f, .8f, 6, i == 0 ? red : i == 1 ? 0x2c4470 : black, Gloss);
        break;
    case Copier: {
        const unsigned c = 0xc6c8c4;
        for (float x : {7.f, W - 7})
            for (float z : {8.f, D - 10})
                drum(b, x, z, 0, 4, 2.4f, 2.4f, black, Plain, 0, 8);
        b.box(1, 1, W - 1, D - 5, 4, 72, shade(c, .95f), Plain);
        for (float y : {6.f, 23.f, 40.f}) { // Trays.
            slab(b, 2, W - 2, y, y + 16, D - 5, D - 2.6f, .8f, c, Plain), b.box(W / 2 - 12, D - 2.6f, W / 2 + 12, D - 2.3f, y + 10.6f, y + 13.6f, 0x3a3c3e);
            flat(b, W - 14, W - 6, y + 11, y + 14, D - 2.4f, paper);
        }
        b.box(1, 1, W - 1, D - 5, 58, 72, 0x46494c, Plain), b.box(6, D - 14, W - 8, D - 3, 59, 60.4f, shade(c, .9f)), b.box(12, D - 13, 40, D - 4, 60.4f, 61.4f, paper);
        slab(b, 0, W, 72, 92, 0, D - 4, 1.4f, c, Plain);
        b.slope(6, D - 10, W - 4, D + 1, 80, 94.4f, 88, 0x34373a, Gloss), b.slope(34, D - 8.6f, 52, D - .8f, 81, 94.2f, 89.6f, 0x4a7288, Indicator);
        for (int i = 0; i < 6; ++i)
            drum(b, 12 + i % 3 * 6.f, D - 7.4f + i / 3 * 4.4f, 86, 93.2f - i / 3 * 2.4f, 1.5f, 1.4f, i == 5 ? 0x5a9a6a : 0x9a9e9c, Gloss, 0, 8);
        b.box(3, 3, W - 5, D - 12, 92, 93, black), block(b, 2, 2, W - 4, D - 11, 93, 98, 1.2f, shade(c, .97f), Plain); // Lid with a feeder.
        block(b, 6, 6, W - 26, D - 16, 98, 106, 2, c, Plain), b.slope(W - 28, 10, W - 6, D - 20, 98, 103, 101, 0x5a5e60, Plain), b.box(W - 27, 13, W - 8, D - 23, 103, 104, paper);
        break;
    }
    case FileCabinet: {
        b.box(2, 2, W - 2, D - 5, 0, 3, dark), b.box(0, 0, W, D - 2, 3, 128.6f, m, Worn), block(b, -.4f, 0, W + .4f, D - .6f, 128, 130, .5f, shade(m, 1.04f), Worn);
        fileDrawers(b, 1.4f, W - 1.4f, D - .6f, 5, 127.4f, 4, m, Worn), dial(b, W - 7, 123.6f, 1.1f, D - .6f, D, chrome, Brushed, 8);
        if (seed % 2) {
            const float h = 14 + seed % 10;
            b.box(6, 8, 42, 38, 130, 130 + h, 0xa08256, Cloth), b.box(5, 7, 43, 39, 130 + h - 5, 130 + h, 0xac8e60, Cloth), flat(b, 14, 32, 133, 139, 38.2f, paper);
        } else
            papers(b, 12, 12, 130, 3);
        break;
    }
    case WaterCooler: {
        const float c = W / 2;
        b.box(5, 5, W - 5, D - 7, 0, 3, black), slab(b, 3, W - 3, 3, 98, 4, D - 5, 2.4f, 0xd8dad6, Plain), slab(b, 5, W - 5, 6, 50, D - 6, D - 3.6f, 1, 0xccceca, Plain);
        b.box(7, D - 5, W - 7, D - 4.4f, 56, 88, 0x3a3e40), b.box(7, D - 6, W - 7, D + 2, 53, 56, 0xb4b8b8, Plain, 0x5a5e60);
        for (int i = 0; i < 2; ++i) {
            const float x = i ? 26 : 14;
            b.box(x - 2, D - 4.4f, x + 2, D - 1, 76, 82, 0xb4b8b8), drum(b, x, D - 1.8f, 72, 77, 1, 1.3f, 0xb4b8b8, Plain, 0, 8), b.box(x - 2.4f, D - 2.4f, x + 2.4f, D + 1.4f, 82, 83.6f, i ? red : 0x2c5a92, Gloss);
        }
        dial(b, 34, 92, .9f, D - 5, D - 4.4f, 0x5a9a6a, Indicator, 8), b.box(W - 3, 12, W + 3, 19, 58, 86, 0xb8bcbc, Gloss), drum(b, W, 15.5f, 50, 60, 2.6f, 3, china, Plain, 0, 10);
        drum(b, c, c, 98, 100, 12, 13, 0xb4b8b8, Plain, 0, 16), drum(b, c, c, 100, 104, 7, 15, 0x7a9fae, Gloss, 0, 18), drum(b, c, c, 104, 113, 15.6f, 15.6f, 0x84aaba, Gloss, 0, 18);
        drum(b, c, c, 113, 115, 14.6f, 14.6f, 0x7a9fae, Gloss, 0, 18), drum(b, c, c, 115, 125, 15.6f, 15.6f, 0x9abccb, Gloss, 0, 18), drum(b, c, c, 125, 130, 15.6f, 11, 0xa4c4d0, Gloss, 0, 18);
        break;
    }
    case Vending: {
        const unsigned c = m;
        b.box(3, 3, W - 3, D - 6, 0, 6, black), slab(b, 0, W, 6, 190, 0, D - 3, 2.4f, c, Enamel);
        moulding(b, 4, 71, 36, 182, 2.6f, D - 3.2f, D - 1.4f, D - 2.4f, 0x4a4e50, Brushed), flat(b, 6.6f, 68.4f, 38.6f, 179.4f, D - 2.6f, 0x1c2226, Plain, 0x2c343a);
        for (int r = 0; r < 5; ++r) { // Rows of drinks and snacks behind the glass.
            const float y = 45 + r * 27;
            b.box(7, D - 2.8f, 68, D - 2.2f, y - 3, y - .6f, 0x8a8e90, Brushed);
            for (int k = 0; k < 7; ++k) {
                static constexpr unsigned tones[] = {0x9e3a30, 0x3a628a, 0xb8923a, 0x4a7850, 0xc8c2b0, 0xb0683a};
                const unsigned h = hash(seed + r * 7 + k / 2), t = tones[h % 6];
                if (!(hash(seed + r * 31 + k) % 5))
                    continue;
                const float x = 11.6f + k * 8.4f;
                if (r < 3) // Cans and bottles.
                    flat(b, x - 2.6f, x + 2.6f, y, y + 11, D - 2.2f, shade(t, .7f), Gloss, t), flat(b, x - 1.6f, x + 1.6f, y + 11, y + 14 + h % 3, D - 2.2f, r == 2 ? shade(t, .8f) : 0xb0b4b4, Gloss), flat(b, x - 2.6f, x + 2.6f, y + 4, y + 7, D - 2.1f, 0xd8d2c0);
                else
                    flat(b, x - 3.4f, x + 3.4f, y, y + 15, D - 2.2f, shade(t, .8f), Gloss, shade(t, 1.1f)), flat(b, x - 2.4f, x + 2.4f, y + 6, y + 10, D - 2.1f, 0xd8c68a);
            }
        }
        flat(b, 74, W - 4, 60, 178, D - 2.9f, shade(second, .9f), Enamel), flat(b, 76, W - 6, 158, 172, D - 2.8f, black, Gloss), flat(b, 78, W - 9, 162, 168, D - 2.7f, 0x6ab090, Indicator);
        for (int i = 0; i < 12; ++i)
            b.box(77 + i % 3 * 6.f, D - 3, 81.4f + i % 3 * 6, D - 1.8f, 124 + i / 3 * 7.f, 129 + i / 3 * 7.f, 0xa8acac, Brushed);
        b.box(80, D - 3, 92, D - 1.8f, 108, 114, 0x5a5e60, Brushed), flat(b, 82, 90, 110.4f, 111.4f, D - 1.7f, black), b.box(77, D - 3, 95, D - 1.6f, 76, 90, 0x34383a, Gloss), dial(b, 88, 100, 1.4f, D - 3, D - 1.6f, chrome, Brushed, 8);
        moulding(b, 12, 63, 12, 31, 2, D - 3.2f, D - 1.4f, D - 2.4f, 0x4a4e50, Brushed), flat(b, 14, 61, 14, 29, D - 2.4f, 0x0c0e10, Gloss, 0x2a3034);
        for (int i = 0; i < 3; ++i)
            flat(b, 76, W - 6, 14 + i * 4.f, 16 + i * 4.f, D - 2.8f, shade(c, .4f));
        break;
    }
    case Reception: { // Visitors come to the back of the piece (z = 0): the clerk sits in front, at +z.
        const unsigned c = m;
        b.box(2, 2, W - 2, 12, 0, 8, dark), b.box(0, 0, W, 12, 8, 106, c, Upright), frontPanels(b, 0, W, 8, 106, 4, c);
        for (float x : {0.f, W - 12})
            b.box(x, 12, x + 12, D, 0, 106, c, Upright), block(b, x - 2, 18, x + 14, D + 1, 106, 110, 1.2f, second, Polished);
        block(b, -3, -5, W + 3, 24, 106, 110, 1.2f, second, Polished);
        b.box(12, 12, W - 12, D - 1, 70, 74, shade(c, .95f), Timbered), b.box(16, 14, 50, D - 6, 6, 70, shade(c, .85f), Upright);
        for (int i = 0; i < 3; ++i)
            panel(b, 16, 50, 7 + i * 21.f, 27 + i * 21.f, D - 4.6f, 2.4f, shade(c, .92f), Timbered), pull(b, 33, 17 + i * 21.f, D - 4.6f, 12, false, chrome);
        monitor(b, W * .32f, 30, 74), monitor(b, W * .68f, 30, 74, 48), keyboard(b, W * .32f, 55, 74), phone(b, W * .5f, 50, 74), papers(b, W * .8f, 44, 74, 2);
        b.box(W * .5f - 32, -1, W * .5f + 2, 3, 110, 111, brass, Brushed), b.slope(W * .5f - 30, 0, W * .5f, 2, 111, 121, 120, brass, Brushed); // Name plate.
        oval(b, 28, 3, 38, 13, 110, 111, .3f, black, Gloss, 0, 12), drum(b, 33, 8, 111, 114.6f, 4.4f, 2, brass, Brushed, 0, 12), drum(b, 33, 8, 114.6f, 116, .8f, .8f, brass, Brushed, 0, 6); // Bell.
        drum(b, W - 27, 11, 110, 116, 4, 7, 0x8a7a66, Porcelain, 0, 14), drum(b, W - 27, 11, 116, 122, 7, 5.6f, 0x8a7a66, Porcelain, 0x352a20, 14);
        for (int i = 0; i < 16; ++i)
            leaf(b, {W - 27, 122.f + i, 11}, i * 2.39996f, 14 - i * .4f, 5, 3.f - i % 4 * 2, shade(0x527a48, .74f + i * .03f));
        break;
    }
    case Turnstile:
        slab(b, 4, W - 4, 3, 92, 2, D - 2, 2, 0xb0b4b6, Brushed), b.box(6, 6, W - 6, D - 6, 0, 3, black), block(b, 2, -1, W - 2, D + 1, 92, 97, 1.4f, 0x2c3032, Gloss);
        b.box(8, D - 20, W - 8, D - 8, 97, 97.6f, 0x1a1c1e, Gloss), b.box(12, D - 17, W - 12, D - 11, 97.6f, 97.8f, 0x5a9a6a, Indicator), flat(b, 9, W - 9, 72, 84, D - 1.9f, black, Gloss), flat(b, 12, 18, 75, 81, D - 1.8f, 0x5a9a6a, Indicator);
        tube(b, {W - 5, 76, D / 2}, {W + 2, 76, D / 2}, 8, 7, 14, 0x5a5e62, Brushed), tube(b, {W, 77, D / 2}, {W + 27, 80, D / 2}, 1.7f, 1.7f, 8, chrome, Brushed); // Three arms.
        tube(b, {W, 74, D / 2 - 3}, {W + 13, 53, D / 2 - 15}, 1.7f, 1.7f, 8, chrome, Brushed), tube(b, {W, 74, D / 2 + 3}, {W + 13, 53, D / 2 + 15}, 1.7f, 1.7f, 8, chrome, Brushed);
        for (float y : {20.f, 60.f})
            b.box(W - 4, 10, W - 3.7f, D - 10, y, y + .5f, 0x6a6e70);
        break;
    case Seats: {
        const int count = std::max(1, int(b.realW / 50));
        const float s = W / b.realW;
        b.box(4 * s, 25, W - 4 * s, 30, 34, 38, second, Brushed);
        for (float x : {12 * s, W - 18 * s})
            b.box(x, 25, x + 5 * s, 30, 3, 34, second, Brushed), block(b, x - 1 * s, 6, x + 6 * s, D - 6, 0, 3.4f, 1, second, Brushed);
        for (int i = 0; i < count; ++i) {
            const float x = i * W / count, w = W / count;
            cushion(b, x + 3 * s, 12, x + w - 3 * s, D - 3, 38, 46, m, Leather);
            const Point behind{x + w / 2, 66, -30}, in{x + w / 2, 66, 7}, ahead{x + w / 2, 66, 60};
            const float a = x + 3.4f * s, e = x + w - 3.4f * s;
            for (int k = 0; k < 3; ++k) { // A back that curves.
                static constexpr float y[] = {48, 58, 78, 86}, z[] = {13, 11.4f, 7, 4};
                face(b, {a, y[k], z[k]}, {e, y[k], z[k]}, {e, y[k + 1], z[k + 1]}, {a, y[k + 1], z[k + 1]}, &behind, shade(m, .9f + k * .07f), Leather);
                face(b, {a, y[k], z[k] - 3.4f}, {e, y[k], z[k] - 3.4f}, {e, y[k + 1], z[k + 1] - 3.4f}, {a, y[k + 1], z[k + 1] - 3.4f}, &ahead, shade(m, .6f));
                for (float u : {a, e})
                    face(b, {u, y[k], z[k] - 3.4f}, {u, y[k], z[k]}, {u, y[k + 1], z[k + 1]}, {u, y[k + 1], z[k + 1] - 3.4f}, &in, shade(m, .78f), Leather);
            }
            face(b, {a, 86, .6f}, {a, 86, 4}, {e, 86, 4}, {e, 86, .6f}, &in, shade(m, 1.06f), Leather);
        }
        for (int i = 0; i <= count; ++i) { // Arm rests.
            const float x = std::clamp(i * W / count, 1.6f * s, W - 1.6f * s);
            b.box(x - .8f * s, 27, x + .8f * s, 30, 38, 60, second, Brushed), block(b, x - 1.6f * s, 14, x + 1.6f * s, 44, 60, 63, .8f, black, Plain);
        }
        break;
    }
    case ServerRack:
        b.box(2, 2, W - 2, D - 6, 0, 3, black), b.box(0, 0, W, D - 4, 3, 207, 0x24262a, Worn), block(b, -.4f, 0, W + .4f, D - 1, 207, 210, .6f, 0x303338, Worn);
        for (float x : {0.f, W - 4})
            b.box(x, D - 4, x + 4, D - 1, 3, 207, 0x303338, Worn);
        for (int r = 0; r < 15; ++r) {
            const float y = 6 + r * 13.3f;
            const unsigned h = hash(seed + r);
            if (h % 5 == 0) {
                flat(b, 4, W - 4, y, y + 12.6f, D - 3.8f, 0x121416);
                continue;
            }
            b.box(4, D - 4, W - 4, D - 2, y, y + 12.4f, h % 3 ? 0x3a3e44 : 0x2c3034, Brushed);
            for (int k = 0; k < 3; ++k)
                flat(b, 7 + k * 3.4f, 9 + k * 3.4f, y + 4.6f, y + 6.8f, D - 1.8f, (h >> k) % 3 ? 0x5aa070 : 0xc08a3a, Indicator);
            if (h % 3 == 0) // Discs, or a grille.
                for (int k = 0; k < 5; ++k)
                    flat(b, 20 + k * 6.6f, 25.6f + k * 6.6f, y + 1.6f, y + 10.8f, D - 1.8f, 0x4a4e54, Brushed, 0x5a5e64);
            else
                for (int k = 0; k < 3; ++k)
                    flat(b, 20, W - 8, y + 2 + k * 3, y + 3.4f + k * 3, D - 1.8f, 0x16181a);
        }
        for (int i = 0; i < 4; ++i)
            tube(b, {W - 6, 24.f + i * 42, D - 1.4f}, {W - 7 - i % 2 * 4.f, 48.f + i * 42, D + .4f}, .6f, .6f, 4, i % 2 ? 0x3a6288 : 0xb0903a);
        break;
    case Divider:
        b.box(0, 2, W, D - 2, 6, 126, shade(m, .92f), Weave), block(b, 0, 1, W, D - 1, 126, 130, .8f, second, Brushed), b.box(0, 1.6f, W, D - 1.6f, 4, 8, second, Brushed), b.box(0, 1.8f, W, D - 1.8f, 66, 67, shade(m, .6f));
        for (float x : {0.f, W - 4})
            b.box(x, 1, x + 4, D - 1, 0, 128, second, Brushed), b.box(x, -4, x + 4, D + 4, 0, 2.4f, second, Brushed);
        break;
    case Lectern: {
        block(b, 6, 8, W - 6, D - 6, 0, 6, 1.4f, shade(wood, .8f), Timbered), b.box(12, 14, W - 12, D - 10, 6, 94, wood, Upright), frontPanels(b, 12, W - 12, 6, 94, 1, wood);
        taper(b, 4, 6, W - 4, D - 2, 90, 97, 7, 0, shade(wood, .86f), Timbered), b.slope(0, 0, W, D, 97, 115, 102, wood, Timbered), b.box(3, D - 4, W - 3, D - 2, 102, 105.6f, shade(wood, .8f), Timbered);
        b.slope(16, 10, 44, D - 8, 108, 112.6f, 105.4f, paper, Cloth);
        const Point p[] = {{9, 112, 7}, {8, 126, 6}, {11, 136, 12}, {14, 139, 18}};
        for (int i = 0; i < 3; ++i)
            tube(b, p[i], p[i + 1], .7f, .7f, 6, black, Plain);
        tube(b, {13, 138, 16}, {16.4f, 140, 23}, 1.9f, 2.3f, 8, 0x34373a, Iron);
        break;
    }
    case Teller: { // The public at the back (z = 0) and the clerk at the front.
        const unsigned c = m;
        b.box(0, 8, W, 20, 0, 104, c, Upright);
        { // Panels on the side of the public.
            const Point in{W / 2, 50, 60};
            for (int i = 0; i < 2; ++i)
                face(b, {W / 2 * (i + 1) - 6, 10, 7.8f}, {W / 2 * i + 6, 10, 7.8f}, {W / 2 * i + 6, 96, 7.8f}, {W / 2 * (i + 1) - 6, 96, 7.8f}, &in, shade(c, 1.1f), Upright, shade(c, .6f));
        }
        block(b, 0, 0, W, 40, 104, 108, .8f, second, Polished), b.box(0, 40, W, D - 1, 70, 74, shade(c, .95f), Timbered);
        for (float x : {0.f, W - 5})
            b.box(x, 20, x + 5, D - 2, 0, 104, c, Upright), b.box(x, 18, x + 5, 22, 108, 190, 0xa8acae, Brushed);
        b.box(0, 17.6f, W, 22.4f, 186, 190, 0xa8acae, Brushed), b.box(0, 18, W, 22, 157, 173, 0x2a3c54, Plain), b.box(0, 17.8f, W, 22.2f, 155.6f, 157, 0xa8acae, Brushed); // Number of the window.
        flat(b, W / 2 - 9, W / 2 + 9, 159.4f, 170.6f, 22.2f, 0xd8d8d0), flat(b, W / 2 - 2, W / 2 + 1, 161, 169, 22.3f, 0x2a3c54);
        for (float x : {W * .5f})
            b.box(x - 1.4f, 18.6f, x + 1.4f, 21.4f, 108, 156, 0xa8acae, Brushed);
        b.box(W * .5f - 16, 12, W * .5f + 16, 28, 108, 108.6f, 0x8a8e90, Brushed), monitor(b, W * .3f, 48, 74, 48), keyboard(b, W * .3f, 65, 74), papers(b, W * .68f, 46, 74, 5), phone(b, W * .88f, 50, 74);
        fileDrawers(b, W - 46, W - 6, D - 2.4f, 6, 68, 3, 0xaeb0aa), b.box(W - 46, 30, W - 6, D - 4, 4, 69, 0xa4a6a0, Plain);
        break;
    }
    case Detector: // The gate to walk through, across the way.
        for (float x : {0.f, W - 9}) {
            slab(b, x, x + 9, 4, 206, 2, D - 2, 1.6f, 0xb8bcba, Plain), block(b, x - .6f, 0, x + 9.6f, D, 0, 5, 1, 0x3a3e40, Plain), b.box(x + 9, 8, x + 9.2f, D - 8, 14, 196, 0x9a9e9e);
            for (int i = 0; i < 6; ++i)
                flat(b, x + 3, x + 6, 60 + i * 22.f, 66 + i * 22.f, D - 1.9f, i % 3 ? 0x3a5a48 : 0x5a9a6a, Indicator);
        }
        block(b, 0, 3, W, D - 3, 206, 220, 1.4f, 0xa4a8a8, Plain), flat(b, W / 2 - 18, W / 2 + 18, 208.6f, 217, D - 2.8f, black, Gloss), flat(b, W / 2 - 14, W / 2 + 6, 211, 214.6f, D - 2.7f, 0x5a9a6a, Indicator);
        break;
    case Flag: {
        const float c = W / 2;
        drum(b, c, c, 0, 2, 16, 16, brass, Brushed, 0, 20), drum(b, c, c, 2, 7, 15, 3, brass, Brushed, 0, 20), drum(b, c, c, 7, 230, 1.5f, 1.4f, deep, Upright, 0, 8), drum(b, c, c, 230, 235, 2.4f, 1.2f, brass, Brushed, 0, 10), drum(b, c, c, 235, 240, 2.4f, .2f, brass, Brushed, 0, 8);
        // Cloth that falls in folds from the pole.
        constexpr int folds = 8;
        for (int i = 0; i < folds; ++i) {
            auto edge = [&](int k, bool top) {
                const float a = -1 + k * .42f, r = (top ? 3.4f : 9.5f) + (k % 2 ? (top ? 1.4f : 4.4f) : 0);
                return Point{c + 2 + cosf(a) * r, top ? 224.f - k * 1.4f : 98.f + (k * 7) % 5 * 3 + k * 2.f, c + 2 + sinf(a) * r};
            };
            const Point p = edge(i, false), q = edge(i + 1, false), r = edge(i + 1, true), s = edge(i, true);
            const unsigned t = i == 3 || i == 4 ? second : m;
            face(b, p, q, r, s, nullptr, shade(t, i % 2 ? .72f : .98f), Weave, shade(t, i % 2 ? .8f : 1.04f));
            const float w = .06f;
            auto mix = [&](Point u, Point v) { return Point{u.x + (v.x - u.x) * w, u.y + (v.y - u.y) * w, u.z + (v.z - u.z) * w}; };
            face(b, {p.x, p.y - 1, p.z}, {q.x, q.y - 1, q.z}, mix(q, r), mix(p, s), nullptr, 0xb0924a, Weave); // Fringe.
        }
        break;
    }
    case Archive: {
        for (float x : {0.f, W - 3.4f})
            for (float z : {0.f, D - 3.4f})
                b.box(x, z, x + 3.4f, z + 3.4f, 0, 220, m, Worn);
        for (int r = 0; r < 6; ++r) {
            const float y = 6 + r * 36;
            b.box(.4f, .4f, W - .4f, D - .4f, y, y + 2.4f, shade(m, .95f), Worn), b.box(0, D - 1, W, D + .2f, y - 1, y + 2.8f, m, Worn);
            if (r == 5)
                break;
            for (float x = 4; x < W - 12;) { // Boxes and binders.
                const unsigned h = hash(seed * 5 + r * 17 + unsigned(x));
                if (h % 6 == 0) {
                    x += 14;
                    continue;
                }
                static constexpr unsigned binders[] = {0x34404e, 0x6e302a, 0x445240, 0xb4aa96, 0x46464a};
                const bool box = h % 3 == 0;
                const float w = box ? 27 : 8, e = std::min(x + w - .6f, W - 4.4f), floor = y + 2.4f;
                if (box) {
                    b.box(x + .6f, 5, e - .6f, D - 4, floor, floor + 21, 0xa08256, Cloth), b.box(x, 4, e, D - 3.4f, floor + 19, floor + 25, 0xac8e60, Cloth);
                    if (e - x > 18)
                        flat(b, x + 7, e - 7, floor + 6, floor + 14, D - 3.8f, paper), flat(b, x + 9, e - 11, floor + 10, floor + 10.8f, D - 3.7f, 0x5a5c64);
                } else {
                    const unsigned t = binders[(h >> 5) % 5];
                    b.box(x, 5, e, D - 3, floor, floor + 29 + (h >> 9) % 3, t, Leather), flat(b, x + 1.4f, e - 1.4f, floor + 15, floor + 25, D - 2.9f, paper);
                }
                x += w + .4f;
            }
        }
        break;
    }
    case Dais: {
        const unsigned c = shade(wood, .82f);
        b.box(0, 0, W, D - 40, 0, 30, shade(c, .8f), Timbered), b.box(0, 0, W, 12, 0, 116, c, Upright), frontPanels(b, 0, W, 8, 112, 5, c), block(b, -4, -4, W + 4, 26, 116, 120, 1.4f, shade(c, 1.08f), Timbered);
        for (float x : {0.f, W - 10})
            b.box(x, 12, x + 10, D, 0, 116, c, Upright), block(b, x - 1, 24, x + 11, D + 1, 116, 120, 1.2f, shade(c, 1.08f), Timbered);
        b.box(10, 12, W - 10, 56, 92, 96, c, Timbered);
        for (int i = 0; i < 3; ++i) {
            const float x = (i + .5f) * W / 3;
            tube(b, {x + 18, 120, 18}, {x + 19, 134, 21}, .6f, .6f, 6, black, Plain), tube(b, {x + 19, 134, 21}, {x + 20, 140, 26}, .7f, 1.8f, 8, 0x34373a, Iron), drum(b, x + 18, 18, 120, 121.4f, 3.4f, 2.8f, black, Gloss, 0, 10);
            papers(b, x - 16, 20, 96, i), b.box(x - 34, 1, x - 8, 5, 120, 121, brass, Brushed), b.slope(x - 33, 2, x - 9, 4, 121, 128, 127, brass, Brushed);
        }
        oval(b, W / 2 - 8, 34, W / 2 + 4, 46, 96, 98.4f, .6f, 0x5a3522, Gloss, 0, 16), tube(b, {W / 2 + 7, 97.6f, 36}, {W / 2 + 27, 97.6f, 44}, .8f, .8f, 6, 0x5a3522, Gloss), tube(b, {W / 2 + 5, 99.4f, 38}, {W / 2 + 9, 99.4f, 33}, 2.6f, 2.6f, 10, 0x5a3522, Gloss); // The gavel.
        break;
    }
    case StallPanel:
        b.box(2, 0, W - 2, D, 15, 187, 0x7e8882, Plain), b.box(1, 0, W - 1, D, 187, 190, 0xa8acae, Brushed);
        for (float z : {6.f, D - 10})
            b.box(3.4f, z, W - 3.4f, z + 3, 2, 15, chrome, Brushed), b.box(2, z - 1, W - 2, z + 4, 0, 2, chrome, Brushed);
        b.box(1, D - 3, W - 1, D, 15, 187, 0x6e7872, Plain);
        if (seed % 3 == 0) // Someone had to write something.
            b.box(W - 2, D * .4f, W - 1.8f, D * .4f + 16, 120, 121, 0x3a3e48), b.box(W - 2, D * .4f + 2, W - 1.8f, D * .4f + 12, 115, 116, 0x3a3e48);
        break;
    case Urinal: {
        const float c = W / 2;
        slab(b, 5, W - 5, 44, 118, 0, 9, 3, china, Porcelain);
        Ground out[4][14], in[14], low[14];
        ovalRing(out[0], 14, c - 8, 2, c + 8, 18), ovalRing(out[1], 14, c - 14, 0, c + 14, 32), ovalRing(out[2], 14, c - 16, 0, c + 16, 37), ovalRing(out[3], 14, c - 15.4f, 0, c + 15.4f, 37.6f);
        const float y[] = {38, 48, 58, 63};
        for (int i = 0; i < 3; ++i)
            loft(b, out[i], out[i + 1], 14, y[i], y[i + 1], china, Porcelain, 0, false);
        ovalRing(in, 14, c - 12.4f, 6, c + 12.4f, 34), ovalRing(low, 14, c - 7, 9, c + 7, 24);
        rim(b, out[3], in, 14, 63, 0xf6f5ee, Porcelain), hollow(b, in, low, 14, 63, 47, 0xe2e6e4, Porcelain);
        flat(b, 9, W - 9, 64, 108, 9.1f, 0xdfe3e0, Porcelain, 0xf2f1ea), drum(b, c, 13, 47, 48, 3, 3, 0x5c86a0, Gloss, 0, 10);
        drum(b, c, 5, 118, 126, 1.4f, 1.4f, chrome, Brushed, 0, 8), drum(b, c, 5, 126, 131, 2.6f, 2.2f, chrome, Brushed, 0, 10), tube(b, {c, 128.6f, 6}, {c + 1, 129.6f, 14}, .8f, .6f, 6, chrome, Brushed);
        break;
    }
    case Mailboxes: {
        for (float x : {6.f, W - 10})
            for (float z : {5.f, D - 9})
                b.box(x, z, x + 4, z + 4, 0, 30, second, Brushed);
        b.box(0, 0, W, D - 2, 30, 166, m, Brushed), block(b, -1, -.4f, W + 1, D, 166, 170, .8f, second, Brushed);
        for (int r = 0; r < 6; ++r)
            for (int k = 0; k < 6; ++k) {
                const float w = (W - 4) / 6, x = 2 + k * w, y = 33 + r * 22;
                const bool ajar = hash(seed + r * 6 + k) % 11 == 0;
                b.box(x + .5f, D - 2, x + w - .5f, D - (ajar ? 1.7f : .8f), y, y + 21, ajar ? 0x1e2022 : m, Brushed);
                if (ajar) {
                    flat(b, x + 4, x + w - 6, y + 2, y + 6, D - 1.6f, paper), b.box(x + .6f, D - 2, x + 1.4f, D + 9, y, y + 21, shade(m, .85f), Brushed);
                    continue;
                }
                flat(b, x + 4, x + w - 4, y + 14.4f, y + 16.6f, D - .7f, 0x141618), flat(b, x + 7, x + w - 9, y + 9, y + 12, D - .7f, 0xd0c8b0), dial(b, x + w - 5, y + 6, 1.2f, D - .8f, D, brass, Brushed, 6);
            }
        break;
    }
    case Treadmill:
        block(b, 4, 28, W - 4, D, 5, 17, 2, 0x2c2e30, Plain), b.box(14, 36, W - 14, D - 5, 17, 17.6f, 0x16181a, Iron), tube(b, {14, 14, D - 4}, {W - 14, 14, D - 4}, 3.6f, 3.6f, 10, 0x3a3c3e, Plain);
        for (float x : {6.f, W - 12}) {
            b.box(x, 40, x + 6, D - 8, 17, 18, 0x8a8e90, Brushed), tube(b, {x + 3, 6, 34}, {x + 3, 126, 14}, 2.6f, 2.4f, 4, 0x6a6e72, Worn), tube(b, {x + 3, 92, 20}, {x + 3, 90, 78}, 1.8f, 1.8f, 8, 0x1c1e20, Leather);
            drum(b, x + 3, 38, 0, 5, 3, 3, black, Plain, 0, 8), drum(b, x + 3, D - 12, 0, 5, 3, 3, black, Plain, 0, 8);
        }
        block(b, 10, 28, W - 10, 48, 15, 25, 3, 0x3a3e42, Plain), b.box(5, 8, W - 5, 18, 112, 118, 0x2c2e30, Plain), b.slope(8, 6, W - 8, 26, 116, 141, 121, 0x2c2e30, Plain);
        {
            const Point in{W / 2, 110, 0};
            auto at = [](float y) { return 26.2f - (y - 121); };
            face(b, {18, 125, at(125)}, {W - 18, 125, at(125)}, {W - 18, 137, at(137)}, {18, 137, at(137)}, &in, 0x101416, Gloss), face(b, {22, 130, at(130) + .2f}, {44, 130, at(130) + .2f}, {44, 135, at(135) + .2f}, {22, 135, at(135) + .2f}, &in, 0x9a4634, Indicator);
            face(b, {W / 2 - 3, 122, at(122) + .3f}, {W / 2 + 3, 122, at(122) + .3f}, {W / 2 + 3, 124.4f, at(124.4f) + .3f}, {W / 2 - 3, 124.4f, at(124.4f) + .3f}, &in, red, Gloss);
        }
        break;
    case Weights: {
        for (float x : {30.f, 94.f}) {
            tube(b, {x + 3, 0, 26}, {x + 3, 106, 30}, 2.6f, 2.4f, 4, 0x34373a, Worn), b.box(x + .4f, 30, x + 5.6f, 40, 96, 99, 0x8a8e90, Brushed), b.box(x - 1, 10, x + 7, 56, 0, 4, 0x34373a, Worn);
        }
        b.box(33, 26, 97, 30, 42, 46, 0x34373a, Worn), b.box(62, 30, 68, 150, 30, 35, 0x34373a, Worn), b.box(44, 142, 86, 148, 0, 4, 0x34373a, Worn), b.box(62, 142, 68, 148, 4, 34, 0x34373a, Worn);
        cushion(b, 49, 36, 81, 158, 36, 48, 0x4a2826, Leather), b.box(49.4f, 82, 80.6f, 83, 47.6f, 48.1f, 0x2e1816);
        tube(b, {-4, 101.6f, 34}, {W + 4, 101.6f, 34}, 1.3f, 1.3f, 8, chrome, Brushed);
        for (float s : {-1.f, 1.f}) {
            const float x = W / 2 + s * 50;
            tube(b, {x, 101.6f, 34}, {x + s * 4, 101.6f, 34}, 21, 21, 20, 0x222426, Iron), tube(b, {x + s * 4.2f, 101.6f, 34}, {x + s * 8, 101.6f, 34}, 15, 15, 18, 0x2c2e30, Iron), tube(b, {x + s * 8, 101.6f, 34}, {x + s * 10, 101.6f, 34}, 3.4f, 3.4f, 10, chrome, Brushed);
        }
        for (int i = 0; i < 2; ++i) { // Dumbbells on the floor.
            const float z = 86 + i * 34.f;
            tube(b, {104, 7, z}, {120, 7, z}, 1.4f, 1.4f, 8, chrome, Brushed);
            for (float x : {101.f, 116.f})
                tube(b, {x, 7, z}, {x + 7, 7, z}, 7, 7, 8, 0x222426, Iron);
        }
        break;
    }
    case PoolTable: {
        const unsigned c = shade(wood, .7f);
        for (float x : {16.f, W - 34})
            for (float z : {14.f, D - 32})
                taper(b, x, z, x + 18, z + 18, 0, 8, 0, 1, shade(c, .8f), Upright), taper(b, x, z, x + 18, z + 18, 8, 58, 4.4f, .6f, c, Upright);
        b.box(6, 6, W - 6, D - 6, 54, 74, c, Timbered), b.box(10, 10, W - 10, D - 10, 74, 78.6f, m, Cloth);
        for (float z : {0.f, D - 9})
            b.box(0, z, W, z + 9, 68, 84, c, Timbered, shade(c, 1.16f), Timbered);
        for (float x : {0.f, W - 9})
            b.box(x, 9, x + 9, D - 9, 68, 84, c, Timbered, shade(c, 1.16f), Timbered);
        b.box(9, 9, W - 9, 13, 78, 83, shade(m, .9f), Cloth), b.box(9, D - 13, W - 9, D - 9, 78, 83, shade(m, .9f), Cloth), b.box(9, 13, 13, D - 13, 78, 83, shade(m, .9f), Cloth), b.box(W - 13, 13, W - 9, D - 13, 78, 83, shade(m, .9f), Cloth); // Cushions.
        for (float x : {11.f, W / 2, W - 11})
            for (float z : {10.f, D - 10})
                drum(b, x, z, 84, 84.5f, 7, 7, brass, Brushed, 0, 16), drum(b, x, z, 84.5f, 84.7f, 5.4f, 5.4f, 0x0c0c0c, Plain, 0, 14);
        for (int i = 0; i < 9; ++i) {
            static constexpr unsigned balls[] = {0xc0a030, 0x2c4488, 0xa83a30, 0x5a3a74, 0xc0683a, 0x3a6a4a, 0x6a2c2c, 0x1a1a1a, 0xe8e2d0};
            const unsigned h = hash(seed + i * 13), t = balls[i];
            const float x = 24 + h % 206, z = 22 + (h >> 9) % 92;
            drum(b, x, z, 78.6f, 80.4f, 1.5f, 2.9f, shade(t, .7f), Gloss, 0, 10), drum(b, x, z, 80.4f, 82.4f, 2.9f, 2.9f, t, Gloss, 0, 10), drum(b, x, z, 82.4f, 84.2f, 2.9f, 1.3f, shade(t, 1.12f), Gloss, 0, 10);
        }
        tube(b, {66, 82.6f, 58}, {150, 81, 44}, .6f, .9f, 6, 0xb89a68, Gloss), tube(b, {150, 81, 44}, {206, 80.4f, 34.6f}, .9f, 1.5f, 6, 0x3a2420, Gloss);
        break;
    }
    case Lounger:
        for (float x : {4.f, W - 8})
            for (float z : {62.f, D - 12})
                b.box(x, z, x + 4, z + 4, 0, 28, second, Upright);
        for (float x : {2.f, W - 7})
            b.box(x, 40, x + 5, D, 27, 32, second, Timbered);
        for (int i = 0; i < 9; ++i)
            b.box(4, 66 + i * 13.6f, W - 4, 74 + i * 13.6f, 31, 33, shade(second, .95f), Timbered);
        for (int i = 0; i < 3; ++i)
            cushion(b, 5, 62 + i * 42.f, W - 5, 103.4f + i * 42, 33, 42, i == 1 ? shade(m, .97f) : m);
        b.slope(5, 4, W - 5, 63, 28, 57, 37, shade(m, .86f), Weave), b.slope(5.6f, 5, W - 5.6f, 62.6f, 40, 61, 41.6f, m, Weave), b.slope(14, 7, W - 14, 26, 50, 66, 60, 0xd8d2c2, Weave);
        for (float x : {8.f, W - 11})
            tube(b, {x + 1, 0, 14}, {x + 1, 34, 34}, 1.6f, 1.6f, 4, second, Upright);
        break;
    case Grill: {
        const unsigned c = 0x2e3032;
        for (float x : {10.f, W - 10})
            for (float z : {12.f, D - 12})
                b.box(x - 1.6f, z - 1.6f, x + 1.6f, z + 1.6f, 5, 9, 0x7a7e80, Brushed), tube(b, {x - 1.6f, 4, z}, {x + 1.6f, 4, z}, 4, 4, 12, 0x232323, Iron, 0x6a6c6e);
        b.box(6, 6, W - 6, D - 6, 8, 74, c, Worn);
        for (int i = 0; i < 2; ++i)
            slab(b, 8 + i * 47.4f, 54.6f + i * 47.4f, 11, 70, D - 6, D - 4, .8f, 0x3a3d40, Enamel), pull(b, i ? 59 : 51, 58, D - 4, 16, true, chrome);
        block(b, 0, 2, W, D - 2, 80, 83, .8f, 0xa8acae, Brushed), b.slope(20, D - 6, W - 20, D, 70, 82, 80, 0xa8acae, Brushed);
        for (int i = 0; i < 4; ++i)
            dial(b, 32 + i * 15.4f, 76, 2.6f, D, D + 2.4f, black, Gloss, 10, 2.2f);
        b.box(20, 6, W - 20, D - 8, 83, 90, c, Enamel); // The hood is a third of a barrel.
        {
            constexpr int n = 7;
            const float z0 = 6, z1 = D - 8, mid = (z0 + z1) / 2, r = (z1 - z0) / 2;
            const Point in{W / 2, 88, mid};
            for (int i = 0; i < n; ++i) {
                const float a = i * PI / n, e = (i + 1) * PI / n;
                const Point p{20, 90 + sinf(a) * 20, mid + cosf(a) * r}, q{20, 90 + sinf(e) * 20, mid + cosf(e) * r};
                face(b, p, {W - 20, p.y, p.z}, {W - 20, q.y, q.z}, q, &in, 0x36393c, Enamel);
                for (float x : {20.f, W - 20})
                    face(b, {x, 90, mid}, {x, p.y, p.z}, {x, q.y, q.z}, {x, 90, mid}, &in, 0x2a2c2e, Enamel);
            }
            tube(b, {34, 98, z1 + 3}, {W - 34, 98, z1 + 3}, 1.1f, 1.1f, 8, chrome, Brushed);
            for (float x : {36.f, W - 37})
                b.box(x, z1 - 2, x + 1.6f, z1 + 3, 97, 99, chrome, Brushed);
            dial(b, W / 2, 104, 3.4f, z1 - 6, z1 - 1.4f, 0xc8c8c0, Brushed, 12), dial(b, W / 2, 104, 2.8f, z1 - 1.4f, z1 - 1.2f, 0xe0dccc, Plain, 12);
        }
        break;
    }
    case Extinguisher: {
        const unsigned c = red;
        b.box(1, 0, 19, 1.4f, 66, 98, shade(c, .85f), Plain), flat(b, 3, 17, 80, 96, 1.6f, 0xe0dccc), flat(b, 5, 15, 83, 93, 1.7f, red);
        drum(b, 10, 9, 20, 23, 5, 6.4f, shade(c, .8f), Enamel, 0, 16), drum(b, 10, 9, 23, 56, 6.4f, 6.4f, c, Enamel, 0, 16), drum(b, 10, 9, 56, 61, 6.4f, 2.4f, shade(c, 1.1f), Enamel, 0, 16);
        drum(b, 10, 9, 61, 65, 1.9f, 1.9f, 0x8a8e90, Brushed, 0, 8), b.box(8.4f, 6, 11.6f, 17, 65, 66.4f, black), b.slope(8.4f, 7, 11.6f, 18, 67, 70.6f, 69, black), dial(b, 13.4f, 63.4f, 1.6f, 9.6f, 12, 0xd8d2c0, Brushed, 10);
        flat(b, 6, 14, 34, 50, 15.5f, 0xd8d2c0), flat(b, 7, 13, 44, 48, 15.6f, red), tube(b, {5, 64, 9}, {2.4f, 54, 11}, .9f, .9f, 6, black, Plain), tube(b, {2.4f, 54, 11}, {2.8f, 32, 11}, .9f, 1.2f, 6, black, Plain);
        break;
    }
    case FireHose: {
        const unsigned c = red;
        b.box(0, 0, W, 15, 80, 160, c, Enamel), moulding(b, 0, W, 80, 160, 5, 14, 17, 15.6f, c, Enamel), flat(b, 5, W - 5, 85, 155, 15.4f, 0x2a2624, Plain, 0x1c1a18);
        const float x = W / 2, y = 122;
        dial(b, x, y, 27, 15.4f, 15.6f, 0xb8a884, Weave, 24), dial(b, x, y, 24, 15.6f, 15.7f, 0x9a8b68, Weave, 22), dial(b, x, y, 21, 15.7f, 15.8f, 0xb8a884, Weave, 20), dial(b, x, y, 18, 15.8f, 15.9f, 0x9a8b68, Weave, 18);
        dial(b, x, y, 15, 15.9f, 16, 0xb8a884, Weave, 16), dial(b, x, y, 11, 16, 16.4f, c, Enamel, 16), dial(b, x, y, 3, 16.4f, 17, chrome, Brushed, 8);
        tube(b, {x + 23, 116, 16}, {x + 24, 94, 16.4f}, 1.7f, 1.7f, 8, 0xb8a884, Weave), tube(b, {x + 24, 94, 16.4f}, {x + 24, 87, 16.4f}, 1.7f, 1, 8, brass, Brushed);
        art(b, 17.2f, {{10, 100}, {16, 96}, {58, 148}, {52, 150}}, 0x4a4a48, Gloss, 0x3a3836), b.box(W - 5, 16, W - 3, 18.6f, 112, 124, chrome, Brushed); // Glass, latch.
        tube(b, {x, 0, 9}, {x, 80, 9}, 4, 4, 12, c, Enamel);
        for (float q : {10.f, 66.f})
            tube(b, {x, q, 9}, {x, q + 4, 9}, 5, 5, 12, shade(c, .8f), Enamel);
        break;
    }
    case Lockers: {
        const int doors = std::max(1, int(b.realW / 40));
        const float s = W / b.realW;
        b.box(2, 2, W - 2, D - 5, 0, 8, dark), b.box(0, 0, W, D - 2, 8, 187, shade(m, .94f), Worn), block(b, 0, 0, W, D - .4f, 186, 190, .8f, shade(m, .9f), Worn);
        for (int i = 0; i < doors; ++i) {
            const float x = i * W / doors, w = W / doors, a = x + .6f * s, e = x + w - .6f * s;
            b.box(a, D - 2, e, D - .4f, 10, 185.6f, shade(m, 1.05f), Worn), flat(b, a + 2.4f * s, e - 2.4f * s, 13, 182.6f, D - .3f, shade(m, .98f), Worn, shade(m, 1.04f));
            for (int k = 0; k < 6; ++k) { // Slits to breathe.
                const float y = k < 3 ? 22 + k * 5.f : 156 + (k - 3) * 5.f;
                flat(b, x + 9 * s, x + w - 9 * s, y, y + 2, D - .2f, shade(m, .3f), Plain, shade(m, .6f));
            }
            flat(b, x + 13 * s, x + w - 13 * s, 141, 147, D - .2f, 0xc8c4b4), b.box(x + w - 9 * s, D - .4f, x + w - 5.6f * s, D + .4f, 88, 106, 0x5a5e60, Brushed), b.box(x + w - 8.2f * s, D + .4f, x + w - 6.6f * s, D + 1.8f, 93, 103, chrome, Brushed);
            if (hash(seed + i) % 3 == 0) // A padlock.
                b.box(x + w - 9.6f * s, D + .6f, x + w - 5 * s, D + 2.4f, 84, 89, brass, Brushed);
        }
        break;
    }
    case CleaningCart: {
        const unsigned c = 0xb8963a, grey = 0x6a6e70;
        for (float x : {7.f, W - 7})
            for (float z : {9.f, D - 9})
                b.box(x - 1.6f, z - 1.6f, x + 1.6f, z + 1.6f, 6, 10, 0x7a7e80, Brushed), tube(b, {x - 1.4f, 4.4f, z}, {x + 1.4f, 4.4f, z}, 4.4f, 4.4f, 12, 0x232323, Iron, 0x6a6c6e);
        block(b, 1, 1, W - 1, D - 1, 9, 14, 1.4f, grey, Plain);
        Ground up[12], in[12], low[12], foot[12]; // The bucket, half full, with its wringer.
        softRing(foot, 6, 5, W - 6, 44, 4, 5), softRing(up, 5, 4, W - 5, 45, 0, 7), softRing(in, 5, 4, W - 5, 45, 2, 6), softRing(low, 5, 4, W - 5, 45, 3.4f, 5);
        loft(b, foot, up, 12, 14, 48, c, Gloss, shade(c, 1.08f), false), rim(b, up, in, 12, 48, shade(c, 1.15f), Gloss), hollow(b, in, low, 12, 48, 36, shade(c, .8f), Gloss), b.box(9, 8, W - 9, 41, 36, 36.3f, 0x6a7a78, Gloss);
        b.box(8, 26, W - 8, 43, 46, 58, shade(c, .92f), Gloss), b.box(12, 30, W - 12, 40, 58, 58.2f, 0x3a3020), tube(b, {W - 7, 56, 34}, {W - 3, 78, 22}, 1, 1, 6, grey, Brushed);
        tube(b, {24, 40, 16}, {29, 138, 24}, 1.2f, 1.2f, 8, 0xa88a5a, Upright); // The mop.
        for (int i = 0; i < 7; ++i)
            tube(b, {24, 47, 16}, {24 + cosf(i * .9f) * 8, 36.6f, 16 + sinf(i * .9f) * 7}, 1.5f, 1, 5, i % 2 ? 0xb8b2a0 : 0xa49e8c, Weave);
        for (float x : {4.f, W - 6})
            for (float z : {50.f, D - 5})
                b.box(x, z, x + 2, z + 2, 14, 92, grey, Brushed);
        taper(b, 5, 51, W - 5, D - 4, 26, 90, 4, 0, 0x3a4a5e, Weave), b.box(3, 49, W - 3, D - 2, 89, 92, c, Gloss, 0x2a2c2e), b.box(4, D - 2, W - 4, D + 3, 86, 88, grey, Brushed);
        for (int i = 0; i < 3; ++i) { // Bottles and a cloth on the tray.
            static constexpr unsigned tones[] = {0x4a7a8a, 0x8a5a3a, 0x6a8a4a};
            drum(b, 13 + i * 11.f, 60, 92, 104, 3.4f, 3.2f, tones[i], Gloss, 0, 10), drum(b, 13 + i * 11.f, 60, 104, 107, 3.2f, 1.2f, tones[i], Gloss, 0, 10), b.box(12 + i * 11.f, 58.6f, 15.6f + i * 11, 62.8f, 107, 110, china);
        }
        cushion(b, 18, 72, 42, 90, 92, 96, 0xb09a6a);
        break;
    }
    default: return false;
    }
    return true;
}
} // namespace shapes3d
