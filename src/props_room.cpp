#include "forms.h"

// The larger pieces of props_decor.cpp: what stands on the floor of a room, a shop or a hospital, and in the yard.
// Same measures and forms (forms.h). Colours are worn and muted: nobody has dusted here for a while.
namespace shapes3d {
namespace {
constexpr unsigned black = 0x1e2022, chrome = 0xc0c4c6, iron = 0x2c2d2f, rubber = 0x232323, cream = 0xe6e0d0;

// A turned leg: foot, bulb and neck.
void turned(Builder &b, float x, float z, float y, float r, unsigned c) {
    drum(b, x, z, 0, y * .12f, r * .55f, r * .7f, shade(c, .8f), Upright, 0, 8);
    drum(b, x, z, y * .12f, y * .62f, r * .6f, r, c, Upright, 0, 8), drum(b, x, z, y * .62f, y * .7f, r * 1.25f, r * 1.25f, shade(c, .85f), Upright, 0, 8);
    drum(b, x, z, y * .7f, y, r * .8f, r * 1.1f, c, Upright, 0, 8);
}
// A knob that catches the light.
void knob(Builder &b, float x, float y, float z, unsigned c = brass, float r = 1.3f) {
    dial(b, x, y, r * .5f, z, z + 1.2f, shade(b.resolve(c), .7f), Brushed, 6), dial(b, x, y, r, z + 1.2f, z + 2.4f, c, Brushed, 8, r * .7f);
}
// A wheel that rolls along z, with its hub.
void wheel(Builder &b, float x, float y, float z, float r, float w, unsigned hub = 0x8a8e90) {
    tube(b, {x, y, z}, {x + w, y, z}, r, r, 12, rubber, Iron);
    tube(b, {x + w, y, z}, {x + w + .5f, y, z}, r * .55f, r * .5f, 10, hub, Brushed);
}
void caster(Builder &b, float x, float z, float r) {
    b.box(x - 1.4f, z - 1.4f, x + 1.4f, z + 1.4f, r * 1.6f, r * 2.4f, 0x7a7e80, Brushed);
    tube(b, {x - 1.2f, r, z}, {x + 1.2f, r, z}, r, r, 10, rubber, Iron, 0x6a6c6e);
}
} // namespace

bool roomModel(Builder &b, int kind) {
    const float W = b.W, D = b.D;
    const unsigned wood = b.light.pass.timber.body, trim = b.light.pass.timber.trim, deep = shade(wood, .72f), m = b.resolve(Main);
    switch (kind) {
    case GrandfatherClock: {
        const float c = W / 2;
        const unsigned w = shade(wood, .82f);
        block(b, 0, 0, W, D, 0, 6, 1, deep, Timbered);
        b.box(2, 1, W - 2, D - 2, 6, 34, w, Upright), panel(b, 5, W - 5, 9, 32, D - 1, 3, w);
        taper(b, 0, 0, W, D, 34, 38, 1, 5, deep, Timbered);
        b.box(8, 2, W - 8, D - 6, 38, 148, w, Upright);
        flat(b, 12, W - 12, 43, 143, D - 5.9f, deep, Upright), flat(b, 14, W - 14, 45, 141, D - 5.8f, 0x17120f, Gloss, 0x2a221c);
        for (float x : {9.4f, W - 9.4f}) // Slim columns beside the glass.
            tube(b, {x, 42, D - 6}, {x, 144, D - 6}, 1.2f, 1.2f, 8, w, Upright);
        b.box(c - .5f, D - 5.8f, c + .5f, D - 5.4f, 64, 140, brass, Brushed), dial(b, c, 62, 6, D - 5.8f, D - 4.6f, brass, Brushed, 16, 5);
        for (float x : {18.f, W - 18}) {
            tube(b, {x, 96, D - 5}, {x, 140, D - 5}, .25f, .25f, 4, brass, Brushed);
            drum(b, x, D - 5, x < c ? 84 : 98, x < c ? 104 : 118, 1.9f, 1.9f, brass, Brushed, 0, 8);
        }
        taper(b, 0, 0, W, D, 148, 153, 5, 0, deep, Timbered);
        b.box(1, 0, W - 1, D - 1, 153, 197, w, Upright);
        dial(b, c, 175, 19, D - 1, D, deep, Upright, 20), dial(b, c, 175, 17.6f, D, D + .5f, brass, Brushed, 20), dial(b, c, 175, 16, D + .5f, D + .7f, 0xe8dfc6, Plain, 20);
        for (int i = 0; i < 12; ++i) {
            const float a = i * PI / 6, s = sinf(a), k = cosf(a);
            art(b, D + .9f, {{c + s * 11 - k * .5f, 175 + k * 11 + s * .5f}, {c + s * 11 + k * .5f, 175 + k * 11 - s * .5f},
                             {c + s * 14.4f + k * .8f, 175 + k * 14.4f - s * .8f}, {c + s * 14.4f - k * .8f, 175 + k * 14.4f + s * .8f}}, black);
        }
        for (int i = 0; i < 2; ++i) {
            const float a = i ? b.seed % 60 * PI / 30 : (b.seed >> 7) % 12 * PI / 6 + b.seed % 60 * PI / 360, s = sinf(a), k = cosf(a), r = i ? 12.f : 8.f;
            art(b, D + 1.1f + i * .2f, {{c - k, 175 + s}, {c + k, 175 - s}, {c + s * r, 175 + k * r}, {c + s * r, 175 + k * r}}, black);
        }
        taper(b, -1, -1, W + 1, D + 1, 197, 201, 1.5f, 0, deep, Timbered);
        { // The swan neck.
            const Point back{c, 200, 4};
            art(b, D - 1, {{2, 201}, {c - 4, 201}, {c - 6, 212}, {2, 204}}, w, Timbered), art(b, D - 1, {{c + 4, 201}, {W - 2, 201}, {W - 2, 204}, {c + 6, 212}}, w, Timbered);
            face(b, {2, 204, 3}, {2, 204, D - 1}, {c - 6, 212, D - 1}, {c - 6, 212, 3}, &back, deep, Timbered);
            face(b, {c + 6, 212, 3}, {c + 6, 212, D - 1}, {W - 2, 204, D - 1}, {W - 2, 204, 3}, &back, deep, Timbered);
            drum(b, c, D - 6, 201, 207, 1.6f, 2.4f, brass, Brushed, 0, 8), drum(b, c, D - 6, 207, 212, 2.4f, .4f, brass, Brushed, 0, 8);
        }
        break;
    }
    case Piano: {
        const unsigned hi = shade(m, 1.35f);
        b.box(0, 0, W, 28, 0, 114, m, Gloss);
        block(b, -1.5f, -1, W + 1.5f, 31, 114, 119, 1, hi, Gloss);
        block(b, 6, 28, W - 6, 29.5f, 8, 56, .4f, shade(m, 1.12f), Gloss); // The lower door.
        flat(b, 11, W - 11, 13, 51, 29.7f, m, Gloss);
        for (float x : {0.f, W - 7}) { // Cheeks and legs.
            block(b, x, 28, x + 7, 56, 60, 80, 1.6f, m, Gloss);
            taper(b, x + .5f, 48, x + 6.5f, 54, 6, 60, .8f, 0, m, Gloss), b.box(x, 28, x + 7, 57, 0, 6, m, Gloss);
        }
        b.box(7, 28, W - 7, 55, 61, 70, m, Gloss), b.box(7, 54, W - 7, 56, 66, 73, hi, Gloss);
        b.box(8, 34, W - 8, 53.6f, 70, 73, 0xe9e4d6, Gloss);
        for (int i = 1; i < 34; ++i) { // The gaps of the white keys, and the black ones on top.
            const float x = 8 + i * (W - 16) / 34;
            face(b, {x - .15f, 73.1f, 34}, {x + .15f, 73.1f, 34}, {x + .15f, 73.1f, 53.6f}, {x - .15f, 73.1f, 53.6f}, nullptr, 0x8a867c);
            if (i % 7 != 3 && i % 7 != 0)
                taper(b, x - 1.1f, 34, x + 1.1f, 45.6f, 73, 75, 0, .3f, 0x141414, Gloss);
        }
        b.slope(7, 28, W - 7, 34, 73, 90, 76, hi, Gloss); // The open fallboard.
        flat(b, W / 2 - 9, W / 2 + 9, 80, 82, 34.4f, 0xb09448);
        b.box(W / 2 - 27, 28, W / 2 + 27, 31, 88, 90, hi, Gloss), flat(b, W / 2 - 26, W / 2 + 26, 90, 110, 28.4f, shade(m, 1.2f), Gloss);
        for (int side : {0, 1}) {
            const float x = W / 2 - 17 + side * 17.4f;
            flat(b, x, x + 17, 90, 111, 29.4f, 0xe4dfd0, Plain, 0xd2ccba);
            for (int i = 0; i < 4; ++i)
                flat(b, x + 2, x + 15, 94 + i * 4, 95.4f + i * 4, 29.5f, 0x9c988c);
        }
        for (float x : {-8.f, -.5f, 7.f})
            taper(b, W / 2 + x - 1.5f, 28, W / 2 + x + 1.5f, 38, 3.4f, 4.8f, 0, .4f, brass, Brushed);
        // A metronome.
        taper(b, 18, 8, 28, 18, 119, 136, 0, 3, 0x5a3420, Timbered), tube(b, {23, 121, 17.6f}, {26, 134, 15.6f}, .3f, .3f, 4, brass, Brushed);
        break;
    }
    case Fireplace: { // Chest of brick, a hearth, a timber mantel. The ashes are cold.
        const Finish skin = b.o.visual % 3 == 0 ? Brick : b.o.visual % 3 == 1 ? Iron : Plaster;
        const unsigned second = b.resolve(Second);
        block(b, -3, 0, W + 3, D, 0, 6, 1, second, Iron);
        for (float x : {0.f, W - 28}) {
            b.box(x, 0, x + 28, 34, 6, 104, m, skin), block(b, x - 1, 0, x + 29, 35.5f, 6, 16, 1.4f, shade(m, .85f), skin);
            if (skin != Brick)
                moulding(b, x + 5, x + 23, 24, 92, 2, 33, 34.6f, 34.1f, shade(m, 1.04f), skin);
        }
        b.box(28, 0, W - 28, 34, 72, 104, m, skin);
        for (int i = 0; i < 9; ++i) { // The arch of standing bricks over the mouth.
            const float x = 28 + i * (W - 56) / 9, w = (W - 56) / 9 - .8f;
            b.box(x + .4f, 34, x + .4f + w, 35.2f, 70, 82 + (4 - abs(i - 4)) * .9f, shade(second, .8f + (hash(b.seed + i) % 7) * .06f), Iron);
        }
        flat(b, 28, W - 28, 6, 72, 8, 0x141110, Iron, 0x2c2521); // Soot.
        face(b, {28, 6.2f, 8}, {W - 28, 6.2f, 8}, {W - 28, 6.2f, 34}, {28, 6.2f, 34}, nullptr, 0x4a4540, Iron, 0x332e2a);
        face(b, {28, 6, 8}, {28, 6, 34}, {28, 72, 34}, {28, 72, 8}, nullptr, 0x2a221e, Iron, 0x1a1513);
        for (float x : {42.f, W - 42}) // Andirons.
            b.box(x - 1, 12, x + 1, 32, 10, 12, iron, Iron), tube(b, {x, 6, 32}, {x, 24, 32}, 1.1f, .9f, 6, iron, Iron), drum(b, x, 32, 24, 28, 1.8f, 1.2f, brass, Brushed, 0, 8);
        tube(b, {34, 14.6f, 16}, {W - 34, 14.6f, 18}, 4, 3.4f, 8, 0x3c2c22, Iron, 0x8a6a48), tube(b, {36, 14.4f, 26}, {W - 38, 14.4f, 24}, 3.4f, 3.8f, 8, 0x2a201a, Iron, 0x9a7650);
        tube(b, {40, 20.6f, 24}, {W - 36, 21, 17}, 3.2f, 3, 8, 0x4a3628, Iron, 0x9a7650);
        block(b, -5, -2, W + 5, 42, 108, 114, 1.2f, trim, Timbered), taper(b, -3, 0, W + 3, 39, 104, 108, 3, 0, shade(trim, .85f), Timbered);
        for (float x : {6.f, W - 14}) // Corbels.
            b.slope(x, 34, x + 8, 40, 92, 104, 104, shade(trim, .9f), Timbered);
        // On the mantel: candlesticks, a clock, a photograph.
        for (float x : {8.f, 18.f}) {
            drum(b, x, 20, 114, 115.4f, 3.4f, 3, brass, Brushed), drum(b, x, 20, 115.4f, 124, .9f, .9f, brass, Brushed, 0, 6), drum(b, x, 20, 124, 125.4f, 2.4f, 2.4f, brass, Brushed);
            drum(b, x, 20, 125.4f, x < 10 ? 138 : 132, 1.3f, 1.2f, 0xe4dcc6, Plain, 0, 8);
        }
        taper(b, W / 2 - 13, 14, W / 2 + 13, 24, 114, 118, 0, 1, deep, Gloss), b.box(W / 2 - 9, 15, W / 2 + 9, 23, 118, 128, wood, Timbered);
        dial(b, W / 2, 128, 9, 15, 23, wood, Timbered, 16), dial(b, W / 2, 127.6f, 7, 23, 23.6f, brass, Brushed, 16), dial(b, W / 2, 127.6f, 6, 23.6f, 23.8f, cream, Plain, 16);
        art(b, 24, {{W / 2 - .4f, 127.6f}, {W / 2 + .4f, 127.6f}, {W / 2, 132.4f}, {W / 2, 132.4f}}, black), art(b, 24.1f, {{W / 2, 127.2f}, {W / 2 + 3, 126}, {W / 2 + 3, 126.6f}, {W / 2, 128}}, black);
        b.slope(W - 30, 14, W - 12, 20, 114, 134, 133, 0x3a2c22, Timbered), flat(b, W - 28, W - 14, 116, 131, 20.2f, 0x8a8474, Plain, 0xb8b09c), art(b, 20.4f, {{W - 25, 116}, {W - 17, 116}, {W - 19, 122}, {W - 23, 122}}, 0x3a3a3c), dial(b, W - 21, 124.4f, 2.2f, 20.2f, 20.5f, 0xb88c70, Plain, 8);
        // Poker and shovel on their stand.
        for (int i = 0; i < 2; ++i)
            tube(b, {W - 8.f - i * 6, 8, 38}, {W - 7.f - i * 6, 62, 36}, .7f, .7f, 6, iron, Iron), drum(b, W - 7.f - i * 6, 36, 62, 68, .9f, 1.4f, brass, Brushed, 0, 6);
        break;
    }
    case WoodStove: {
        const float c = W / 2;
        block(b, -2, -2, W + 2, D, 0, 2, .5f, 0x6e6a64, Iron); // The stone it stands on.
        for (float x : {9.f, W - 9})
            for (float z : {9.f, D - 13})
                tube(b, {x + (x < c ? -3 : 3), 2, z}, {x, 18, z}, 1.8f, 3, 6, iron, Iron);
        taper(b, 6, 5, W - 6, D - 8, 16, 21, 3, 0, shade(iron, .85f), Iron, 0, false);
        b.box(6, 5, W - 6, D - 8, 21, 74, 0x323335, Iron), taper(b, 3, 2, W - 3, D - 5, 74, 77, 2, 0, iron, Iron);
        block(b, 2, 1, W - 2, D - 4, 77, 81, 1, 0x3a3b3d, Iron);
        for (int i = 0; i < 4; ++i) // Ribs on the side.
            b.box(W - 6, 12 + i * 9, W - 5, 15 + i * 9, 26, 70, 0x3c3d3f, Iron);
        moulding(b, 15, W - 15, 30, 68, 4, D - 9, D - 5.4f, D - 6.6f, 0x3e3f41, Iron);
        flat(b, 19, W - 19, 34, 64, D - 6.8f, 0x3a1c10, Gloss, 0x15100e);
        for (float y : {34.f, 60.f})
            tube(b, {15.4f, y, D - 5.4f}, {15.4f, y + 5, D - 5.4f}, 1.1f, 1.1f, 6, iron, Iron);
        tube(b, {W - 17, 49, D - 6}, {W - 17, 49, D - 2.6f}, .8f, .8f, 6, steel, Brushed), tube(b, {W - 17, 42, D - 2.6f}, {W - 17, 51, D - 2.6f}, 1, 1, 6, 0x9a9ea0, Brushed);
        block(b, 13, D - 8, W - 13, D - 1, 22, 26, .8f, 0x3a3b3d, Iron), flat(b, 24, W - 24, 23, 25, D - .8f, 0x1a1a1a);
        drum(b, c, 17, 81, 84, 10, 9, iron, Iron), drum(b, c, 17, 84, 262, 7.4f, 7.4f, 0x36383a, Brushed, 0, 14);
        for (float y : {128.f, 196.f, 258.f})
            drum(b, c, 17, y, y + 3, 8.1f, 8.1f, 0x46484a, Brushed, 0, 14);
        tube(b, {c, 112, 24}, {c, 112, 28}, .6f, .6f, 6, steel, Brushed), dial(b, c, 112, 1.8f, 27, 28.4f, 0x8a6a40, Upright, 8);
        // An enamelled kettle, chipped.
        drum(b, 18, 34, 81, 90, 8.4f, 8, 0x6e2e2a, Porcelain), drum(b, 18, 34, 90, 95, 8, 3.6f, 0x7a3530, Porcelain), drum(b, 18, 34, 95, 97.4f, 1, 1.4f, black, Plain, 0, 6);
        tube(b, {25, 86, 36}, {32, 95, 39}, 1.8f, 1, 6, 0x6e2e2a, Porcelain);
        tube(b, {12, 92, 34}, {13, 103, 34}, .5f, .5f, 4, iron, Metal), tube(b, {13, 103, 34}, {23, 103, 34}, .9f, .9f, 6, 0x4a3020, Upright), tube(b, {23, 103, 34}, {24, 92, 34}, .5f, .5f, 4, iron, Metal);
        break;
    }
    case Jukebox: {
        const float c = W / 2, top = 104;
        const unsigned lit = b.resolve(Second), body = shade(m, .95f);
        b.box(2, 4, W - 2, D - 8, 0, 8, dark, Iron), b.box(0, 2, W, D - 6, 8, top, body, Gloss);
        dial(b, c, top, c, 2, D - 6, body, Gloss, 28);
        auto arch = [&](float r, float q, float z, unsigned color, Finish f) {
            for (int i = 0; i < 10; ++i) {
                const float a = i * PI / 10, e = a + PI / 10;
                art(b, z, {{c + cosf(a) * q, top + sinf(a) * q}, {c + cosf(a) * r, top + sinf(a) * r}, {c + cosf(e) * r, top + sinf(e) * r}, {c + cosf(e) * q, top + sinf(e) * q}}, color, f);
            }
            for (int s : {-1, 1})
                flat(b, std::min(c + s * r, c + s * q), std::max(c + s * r, c + s * q), 12, top, z, color, f);
        };
        arch(43.6f, 42, D - 5.6f, chrome, Brushed), arch(42, 36, D - 5.7f, lit, Indicator), arch(36, 34.6f, D - 5.5f, chrome, Brushed), arch(34.6f, 30, D - 5.8f, shade(lit, .55f), Indicator);
        for (float y : {30.f, 52.f, 74.f, 96.f}) // Bands over the lit columns.
            for (float x : {2.6f, W - 9})
                flat(b, x, x + 6.4f, y, y + 1.6f, D - 5.3f, chrome, Brushed);
        dial(b, c, top, 29.6f, D - 6, D - 5.7f, 0x1a1512, Gloss, 24);
        for (int i = 0; i < 9; ++i) // The records waiting in their carousel.
            b.box(c - 20 + i * 4.8f, D - 5.8f, c - 18.4f + i * 4.8f, D - 5.2f, 106, 122 + (4 - abs(i - 4)) * 1.4f, i % 3 ? 0x2a2624 : 0x7a4632);
        dial(b, c + 2, 104, 10, D - 5.5f, D - 4.9f, 0x141414, Gloss, 18), dial(b, c + 2, 104, 3.4f, D - 4.9f, D - 4.7f, 0xa03a2e, Plain, 10);
        tube(b, {c + 14, 112, D - 4.6f}, {c + 6, 102, D - 4.4f}, .6f, .5f, 4, chrome, Brushed);
        b.slope(13, D - 6, W - 13, D, 72, 88, 75, 0x3a3634, Gloss);
        for (int r = 0; r < 2; ++r) // Titles on their cards.
            for (int i = 0; i < 6; ++i)
                art(b, D - 5 + (1 - r) * 3.4f, {{17.f + i * 9.6f, 76.6f + r * 5}, {25.f + i * 9.6f, 76.6f + r * 5}, {25.f + i * 9.6f, 80.f + r * 5}, {17.f + i * 9.6f, 80.f + r * 5}}, i % 3 == 1 ? 0xd8b0a0 : cream);
        for (int i = 0; i < 10; ++i)
            b.box(18 + i * 5.6f, D - 6, 21.6f + i * 5.6f, D - .4f, 68.6f, 71, i % 4 == 0 ? 0xa03a2e : 0xd8d2c2, Gloss);
        flat(b, 15, W - 15, 14, 66, D - 5.7f, 0x5a4a34, Weave, 0x6e5c40); // The cloth of the speaker, and its grille.
        for (int i = 0; i < 7; ++i) {
            const float x = 18 + i * 9;
            tube(b, {x, 15, D - 5}, {x + (c - x) * .3f, 65, D - 5}, .7f, .7f, 4, chrome, Brushed);
        }
        dial(b, c, 40, 9, D - 5.4f, D - 4, chrome, Brushed, 16), dial(b, c, 40, 6.6f, D - 4, D - 3.7f, lit, Indicator, 14);
        break;
    }
    case Arcade: { // The sides are one shape: base, controls, screen and marquee.
        const unsigned lit = b.resolve(Second), edge = 0x1a1a1c;
        const Point middle{W / 2, 90, 30};
        for (float x : {W - 2.6f, 0.f}) {
            const float e = x + 2.6f;
            const Ground p[] = {{6, 0}, {D - 14, 0}, {D - 4, 88}, {D - 4, 98}, {54, 110}, {44, 152}, {60, 160}, {60, 180}, {6, 180}};
            for (float s : {x, e}) {
                const Point in{s == e ? x - 5 : e + 5, 90, 30};
                auto side = [&](int i, int j, int k, int l) { face(b, {s, p[i].z, p[i].x}, {s, p[j].z, p[j].x}, {s, p[k].z, p[k].x}, {s, p[l].z, p[l].x}, &in, m, Iron, shade(m, 1.1f)); };
                side(0, 1, 2, 2), side(0, 2, 3, 8), side(3, 4, 5, 8), side(5, 6, 7, 8);
            }
            const Point in{(x + e) / 2, 90, 20};
            for (int i = 1; i < 8; ++i) // Its rubber edge.
                if (i != 5)
                    face(b, {x, p[i].z, p[i].x}, {e, p[i].z, p[i].x}, {e, p[i + 1].z, p[i + 1].x}, {x, p[i + 1].z, p[i + 1].x}, i == 4 ? nullptr : &in, edge);
        }
        for (int i = 0; i < 3; ++i) { // Stripes down the side.
            const float z = 12 + i * 5, x = W + .15f;
            const Point in{0, 90, 30};
            face(b, {x, 20, z}, {x, 20, z + 3}, {x, 120.f - i * 8, z + 3}, {x, 124.f - i * 8, z}, &in, shade(lit, 1 - i * .22f));
        }
        const Point in{W / 2, 60, 10};
        face(b, {2.6f, 6, D - 17}, {W - 2.6f, 6, D - 17}, {W - 2.6f, 86, D - 8}, {2.6f, 86, D - 8}, &in, 0x2c2c2e, Iron, 0x38383a);
        b.box(2.6f, 8, W - 2.6f, D - 20, 0, 6, black);
        b.box(20, D - 16, 50, D - 10.4f, 26, 56, 0x3e4042, Brushed), flat(b, 21.4f, 48.6f, 27.4f, 54.6f, D - 10.2f, 0x2a2b2d, Iron);
        for (float x : {26.f, 38.f})
            b.box(x, D - 10.4f, x + 6, D - 9.4f, 42, 51, 0x8c8f90, Brushed), flat(b, x + 1.4f, x + 4.6f, 44, 48.4f, D - 9.2f, 0xb8402e, Indicator);
        face(b, {2.6f, 88, D - 4.6f}, {W - 2.6f, 88, D - 4.6f}, {W - 2.6f, 97, D - 4.6f}, {2.6f, 97, D - 4.6f}, &in, shade(m, .8f), Gloss);
        const Point under{W / 2, 40, 40};
        face(b, {2.6f, 97, D - 4.6f}, {W - 2.6f, 97, D - 4.6f}, {W - 2.6f, 108.4f, 54}, {2.6f, 108.4f, 54}, &under, 0x343436, Gloss, 0x242426);
        for (float at : {18.f, 47.f}) { // Two players: a stick and three buttons each.
            drum(b, at - 7, D - 11, 98, 100.6f, 2.6f, 2, black), tube(b, {at - 7, 100, D - 11}, {at - 7, 108, D - 11.6f}, .6f, .6f, 6, chrome, Brushed);
            drum(b, at - 7, D - 11.6f, 107, 111.6f, 2, 1.6f, at < 30 ? 0xa8342a : 0x2e5a8a, Gloss, 0, 8);
            for (int i = 0; i < 3; ++i)
                drum(b, at + 1 + i * 4.4f, D - 11 - i % 2 * 2.4f, 98, 101.6f + i % 2, 1.7f, 1.5f, i == 1 ? 0xc8a43a : at < 30 ? 0xa8342a : 0x2e5a8a, Gloss, 0, 8);
        }
        const Point behind{W / 2, 125, 10};
        face(b, {2.6f, 108.4f, 53}, {W - 2.6f, 108.4f, 53}, {W - 2.6f, 154, 42}, {2.6f, 154, 42}, &behind, 0x1c1c1e, Gloss);
        auto glass = [&](float x0, float x1, float y0, float y1, unsigned c, Finish f, float up, unsigned high = 0) { // On the slanted screen.
            auto z = [&](float y) { return 53 - (y - 108.4f) * .241f + up; };
            face(b, {x0, y0, z(y0)}, {x1, y0, z(y0)}, {x1, y1, z(y1)}, {x0, y1, z(y1)}, &behind, c, f, high);
        };
        glass(9, W - 9, 113, 150, 0x101c26, Indicator, .3f, 0x1c2e3c);
        for (int i = 0; i < 12; ++i) // Rows of invaders, shields and the ship.
            glass(14 + i % 4 * 10.6f, 19 + i % 4 * 10.6f, 134 + i / 4 * 4.6f, 136.6f + i / 4 * 4.6f, i / 4 == 0 ? 0x6ac07a : i / 4 == 1 ? 0xd0b050 : 0xc0605a, Indicator, .5f);
        for (float x : {15.f, 32.f, 49.f})
            glass(x, x + 6, 122, 125, 0x5aa86a, Indicator, .5f);
        glass(38, 43, 116, 118, 0x9ac8d8, Indicator, .5f), glass(40.1f, 40.9f, 126, 130, 0xe8e4d0, Indicator, .5f);
        b.box(2.6f, 8, W - 2.6f, 59, 155, 178, 0x222224), b.box(0, 6, W, 60, 178, 180, edge);
        flat(b, 5, W - 5, 158, 176, 59.2f, shade(lit, .75f), Indicator, lit);
        art(b, 59.4f, {{11, 162}, {23, 162}, {27, 172}, {15, 172}}, m), art(b, 59.4f, {{26, 162}, {42, 162}, {46, 172}, {30, 172}}, m), art(b, 59.4f, {{45, 162}, {57, 162}, {61, 172}, {49, 172}}, m);
        break;
    }
    case PopcornMachine: {
        const float f = D - 12;
        for (float x : {3.f, W - 6}) { // Spoked wheels at the sides.
            tube(b, {x, 16, 30}, {x + 3, 16, 30}, 16, 16, 18, 0x2a2624, Iron, 0x4a3a30), tube(b, {x + 3, 16, 30}, {x + 3.2f, 16, 30}, 13.6f, 13.6f, 16, 0x3a302a, Iron);
            for (int i = 0; i < 4; ++i)
                tube(b, {x + 3.4f, 16 + sinf(i * PI / 4) * 14, 30 + cosf(i * PI / 4) * 14}, {x + 3.4f, 16 - sinf(i * PI / 4) * 14, 30 - cosf(i * PI / 4) * 14}, .8f, .8f, 4, 0xb08c40, Iron);
            tube(b, {x + 3, 16, 30}, {x + 5, 16, 30}, 2.6f, 2, 8, 0xb08c40, Brushed);
        }
        b.box(7, 6, W - 7, f - 2, 18, 82, m, Enamel), panel(b, 9, W - 9, 22, 78, f - 1, 5, m, Enamel);
        flat(b, 17, W - 17, 56, 66, f - .5f, 0xc0a050), flat(b, 22, W - 22, 40, 44, f - .5f, cream), flat(b, 19, W - 19, 34, 38, f - .5f, cream);
        block(b, 1, 2, W - 1, f + 2, 82, 87, 1, chrome, Brushed);
        b.box(5, 6, W - 5, 8, 87, 142, 0x5c5a56, Brushed), taper(b, 6, 8, W - 6, f - 2, 87, 100, 0, 6, 0xd8c27e, Iron, 0xe8d8a0);
        for (int i = 0; i < 26; ++i) { // Loose popcorn.
            const float x = 9 + chance(b, i) * (W - 20), z = 12 + chance(b, i + 40) * (f - 18), y = 97 + chance(b, i + 80) * 4;
            taper(b, x, z, x + 2.6f, z + 2.6f, y, y + 2, 0, .8f, i % 4 ? 0xeee2b8 : 0xd8b868);
        }
        for (float x : {3.f, W - 6})
            for (float z : {4.f, f - 3})
                tube(b, {x + 1.5f, 87, z + 1.5f}, {x + 1.5f, 143, z + 1.5f}, 1.3f, 1.3f, 6, brass, Brushed);
        drum(b, W / 2, 26, 118, 132, 8, 9, 0xa8aaa8, Brushed, 0x3a3836, 14), tube(b, {W / 2, 132, 26}, {W / 2, 143, 26}, 1, 1, 6, steel, Brushed), tube(b, {W / 2 + 8, 126, 28}, {W / 2 + 15, 128, 32}, .7f, .7f, 6, black);
        flat(b, 6, W - 6, 88, 91, f - .5f, brass, Brushed);
        block(b, 0, 1, W, f + 2, 143, 158, 1, m, Enamel), flat(b, 5, W - 5, 146, 155.4f, f + 2.2f, 0xe8d49a, Indicator);
        for (int i = 0; i < 7; ++i)
            flat(b, 9 + i * 6.2f, 13 + i * 6.2f, 148, 153.4f, f + 2.4f, 0x86302a), flat(b, 10.4f + i * 6.2f, 11.6f + i * 6.2f, 149.6f, 152, f + 2.5f, 0xe8d49a);
        taper(b, 2, 3, W - 2, f, 158, 167, 0, 12, shade(m, .85f), Enamel), drum(b, W / 2, f / 2 + 1, 167, 171, 2, .6f, brass, Brushed, 0, 8);
        break;
    }
    case Dryer: {
        const unsigned c = m;
        b.box(2, 2, W - 2, D - 5, 0, 5, black), b.box(0, 0, W, D - 3, 5, 84, shade(c, .97f), Enamel);
        block(b, -.4f, 0, W + .4f, D - 2, 84.6f, 89, 1, c, Enamel);
        b.slope(0, 0, W, 10, 89, 105, 101, c, Enamel), flat(b, 2, W - 2, 91, 100, 10.2f, shade(c, .72f), Brushed);
        for (float x : {11.f, W - 11})
            dial(b, x, 95.6f, 3.4f, 10.2f, 12.4f, 0xd4d6d6, Brushed, 12, 2.8f), flat(b, x - .3f, x + .3f, 95.6f, 98.6f, 12.6f, black);
        flat(b, 22, 38, 93.6f, 98, 10.4f, 0x2c2e30, Gloss);
        for (int i = 0; i < 4; ++i)
            flat(b, 23.4f + i * 3.6f, 25.6f + i * 3.6f, 95, 96.6f, 10.6f, i ? 0x6a6e70 : 0xc05a3a);
        moulding(b, 10, W - 10, 26, 72, 3, D - 3.4f, D - 1.4f, D - 2.2f, shade(c, .92f), Enamel); // A square door.
        flat(b, 13, W - 13, 29, 69, D - 2.1f, shade(c, .95f), Enamel, shade(c, 1.02f));
        b.box(14.6f, D - 2, 17, D, 43, 56, 0x8a8e90, Brushed);
        for (float y : {32.f, 62.f})
            b.box(W - 10.6f, D - 3, W - 8, D - 1.6f, y, y + 5, 0x9a9ea0, Brushed);
        flat(b, 4, W - 4, 20, 20.4f, D - 2.9f, shade(c, .6f)), flat(b, W - 20, W - 6, 10, 16, D - 2.8f, shade(c, .7f));
        for (int i = 0; i < 4; ++i)
            flat(b, W - 19, W - 7, 10.8f + i * 1.4f, 11.4f + i * 1.4f, D - 2.7f, 0x3a3c3e);
        // A box of soap powder.
        b.box(34, 14, 48, 21, 89, 108, 0x3e6486, Cloth), flat(b, 35.4f, 46.6f, 97, 104, 21.2f, 0xe4c860), flat(b, 37, 45, 92, 94, 21.2f, cream);
        break;
    }
    case ChestFreezer: {
        constexpr unsigned c = 0xdcdcd6;
        b.box(3, 3, W - 3, D - 6, 0, 5, black), b.box(0, 0, W, D - 3, 5, 77, c, Enamel, 0, Enamel);
        b.box(.6f, .6f, W - .6f, D - 3.6f, 77, 79, 0x4a4c4c, Plain); // The seal.
        block(b, -.6f, 0, W + .6f, D - 1.6f, 79, 89, 2, shade(c, 1.03f), Enamel);
        flat(b, 6, W - 6, 12, 72, D - 2.9f, shade(c, .97f), Enamel, shade(c, 1.03f));
        b.box(W / 2 - 9, D - 1.6f, W / 2 + 9, D, 82, 85.4f, 0x9a9e9e, Brushed), b.box(W / 2 - 2, D - 3, W / 2 + 2, D - 1.8f, 73, 78, 0x9a9e9e, Brushed);
        flat(b, W - 28, W - 8, 9, 20, D - 2.7f, 0x8c908e);
        for (int i = 0; i < 5; ++i)
            flat(b, W - 27, W - 9, 10.4f + i * 2, 11.4f + i * 2, D - 2.6f, 0x3a3c3c);
        for (int i = 0; i < 3; ++i)
            dial(b, W - 12 - i * 4.f, 26, 1, D - 3, D - 2.2f, i == 2 ? 0x5ab07a : i == 1 ? 0xc09a3a : 0x8a8e8c, i ? Indicator : Brushed, 8);
        flat(b, 10, 26, 62, 66, D - 2.6f, 0x4a6a86);
        for (int i = 0; i < 3; ++i) // Rust creeping up from the floor.
            art(b, D - 2.6f, {{4 + i * 17.f, 5}, {15 + i * 17.f, 5}, {12 + i * 17.f, 7.4f + i % 2 * 3}, {7 + i * 17.f, 7 + i % 2 * 2.f}}, 0x8a6a4c, Iron);
        break;
    }
    case Ottoman: {
        const Finish f = b.o.visual % 2 ? Weave : Leather;
        for (float x : {7.f, W - 7})
            for (float z : {7.f, D - 7})
                drum(b, x, z, 0, 9, 1.4f, 2.4f, trim, Upright, 0, 8);
        b.box(2, 2, W - 2, D - 2, 9, 13, shade(m, .6f), f);
        taper(b, 1, 1, W - 1, D - 1, 13, 32, .6f, 0, shade(m, .82f), f, m, false), cushion(b, 0, 0, W, D, 30, 45, m, f);
        taper(b, -.3f, -.3f, W + .3f, D + .3f, 31.4f, 32.8f, 0, 0, shade(m, .6f), f, 0, false); // Piping.
        for (int i = 0; i < 9; ++i) // Buttons sunk in the seat.
            drum(b, 14 + i % 3 * 11, 14 + i / 3 * 11, 45, 45.4f, 1.1f, .8f, shade(m, .55f), f, 0, 6);
        break;
    }
    case BarCounter: { // Its front looks at the guests.
        const unsigned w = shade(wood, .8f), stone = b.resolve(Second);
        b.box(2, 8, W - 2, D - 16, 0, 9, black), b.box(0, 6, W, D - 13, 9, 101, w, Upright);
        for (int i = 0; i < 4; ++i)
            panel(b, 4 + i * 36.5f, 36 + i * 36.5f, 18, 94, D - 11.4f, 5, w);
        b.box(-.5f, 5, W + .5f, D - 11, 9, 14, deep, Timbered), taper(b, -1, 4, W + 1, D - 5, 97, 102, 5, 0, deep, Timbered);
        block(b, -3, 0, W + 3, D, 102, 107.4f, 1.6f, stone, stone == 0x4a3222 ? Gloss : Polished);
        tube(b, {-1, 18, D - 4}, {W + 1, 18, D - 4}, 1.7f, 1.7f, 8, brass, Brushed); // Foot rail.
        for (float x : {10.f, W / 2, W - 10})
            tube(b, {x, 15, D - 11}, {x, 18, D - 4}, 1.1f, 1.1f, 6, brass, Brushed);
        for (int i = 0; i < 5; ++i) {
            static constexpr unsigned glass[] = {0x30482e, 0x5e3a1c, 0x9aa8a4, 0x6a2a20, 0x2e4254};
            const unsigned h = hash(b.seed + i), c = glass[h % 5];
            const float x = 14 + i * 9.4f, z = 11 + h % 3, t = (h >> 4) % 5;
            drum(b, x, z, 107.4f, 122 + t, 3.4f, 3.4f, c, Gloss, 0, 10), drum(b, x, z, 122 + t, 126 + t, 3.4f, 1.2f, c, Gloss, 0, 10), drum(b, x, z, 126 + t, 132 + t, 1.2f, 1.2f, c, Gloss, 0, 8), drum(b, x, z, 132 + t, 133.6f + t, 1.4f, 1.4f, h & 64 ? brass : black, Plain, 0, 8);
            drum(b, x, z, 111, 118 + t, 3.5f, 3.5f, h & 128 ? 0xd8ceb0 : 0x9a8a5a, Plain, 0, 10);
        }
        for (float x : {88.f, 97.f}) // Clean glasses, upside down on a cloth.
            drum(b, x, 18, 107.8f, 118, 3.4f, 2.6f, 0xa8b8ba, Gloss, 0, 10);
        b.box(82, 11, 104, 25, 107.4f, 107.9f, 0xb8b09c, Weave);
        drum(b, W - 28, 14, 107.4f, 109, 5, 4, 0x5a5c5e, Brushed), drum(b, W - 28, 14, 109, 130, 2.2f, 2.2f, brass, Brushed), tube(b, {W - 28, 128, 14}, {W - 28, 127, 21}, 1.2f, .9f, 8, brass, Brushed), tube(b, {W - 28, 130, 15}, {W - 28, 141, 18}, 1, 1.5f, 8, 0x3a2418, Gloss);
        break;
    }
    case DisplayCase: {
        const unsigned w = shade(wood, .85f);
        b.box(2, 2, W - 2, D - 4, 0, 6, black), b.box(0, 0, W, D - 1, 6, 50, w, Upright), block(b, -1, -1, W + 1, D + .5f, 50, 53, .8f, deep, Timbered);
        for (int i = 0; i < 3; ++i)
            panel(b, 3 + i * (W - 6) / 3 + 1, 3 + (i + 1) * (W - 6) / 3 - 1, 10, 47, D, 4, w), knob(b, i * (W - 6) / 3 + 7, 30, D);
        b.box(0, 0, W, 1.6f, 53, 108, 0x3a3a38, Brushed);
        b.box(2, 2, W - 2, D - 3, 53, 54.4f, 0x542a2e, Weave), b.box(3, 3, W - 3, D - 14, 79, 80, 0xa4b4b4, Gloss);
        for (float y : {54.4f, 80.f})
            for (int i = 0; i < 6; ++i) {
                const unsigned h = hash(b.seed + i * 5 + unsigned(y));
                const float x = 13 + i * 18.6f, z = y > 60 ? 16 : 26;
                switch (h % 5) {
                case 0: // A watch on its cushion.
                    cushion(b, x - 4, z - 5, x + 4, z + 5, y, y + 5, 0xd0c8b4, Weave), drum(b, x, z, y + 5, y + 6, 2, 2, brass, Brushed, cream, 10), b.box(x - .8f, z - 5, x + .8f, z + 5, y + 4.4f, y + 5.2f, 0x3a2418, Leather);
                    break;
                case 1: // A necklace on a bust.
                    taper(b, x - 4.6f, z - 3, x + 4.6f, z + 3, y, y + 11, 0, 2, 0x2a2628, Weave), drum(b, x, z, y + 11, y + 14, 1.8f, 1.5f, 0x2a2628, Weave, 0, 8);
                    art(b, z + 3.2f, {{x - .6f, y + 4}, {x + .6f, y + 4}, {x + 2.6f, y + 10}, {x + 1.8f, y + 10}}, 0xc8a850, Brushed), art(b, z + 3.2f, {{x - .6f, y + 4}, {x + .6f, y + 4}, {x - 1.8f, y + 10}, {x - 2.6f, y + 10}}, 0xc8a850, Brushed);
                    break;
                case 2: // A camera.
                    b.box(x - 5, z - 2, x + 5, z + 2, y, y + 7, 0x2c2c2e, Leather), b.box(x - 5, z - 2, x + 5, z + 2, y + 7, y + 8.6f, 0xa8aaaa, Brushed), dial(b, x, y + 4, 2.6f, z + 2, z + 5, 0x3a3c3e, Brushed, 10), dial(b, x, y + 4, 1.8f, z + 5, z + 5.2f, 0x1a2a3a, Gloss, 10);
                    break;
                case 3: // Rings in a tray.
                    b.box(x - 6, z - 5, x + 6, z + 5, y, y + 1.6f, 0x3a2c40, Weave);
                    for (int k = 0; k < 6; ++k)
                        drum(b, x - 3.6f + k % 3 * 3.6f, z - 2 + k / 3 * 4, y + 1.6f, y + 3.2f, .9f, .7f, k % 2 ? 0xc8a850 : chrome, Brushed, 0, 6);
                    break;
                default: // A small vase.
                    drum(b, x, z, y, y + 6, 2, 3.8f, 0x4a6a78, Porcelain, 0, 10), drum(b, x, z, y + 6, y + 10, 3.8f, 1.4f, 0x4a6a78, Porcelain, 0, 10), drum(b, x, z, y + 10, y + 12, 1.4f, 2, 0x4a6a78, Porcelain, 0x1a2226, 10);
                }
            }
        for (float x : {0.f, W - 2})
            for (float z : {0.f, D - 2})
                b.box(x, z, x + 2, z + 2, 53, 107, 0x9a9e9e, Brushed);
        b.box(0, D - 2, W, D, 107, 109.4f, 0x9a9e9e, Brushed), b.box(0, 0, W, 2, 107, 109.4f, 0x9a9e9e, Brushed), b.box(0, 2, 2, D - 2, 107, 109.4f, 0x9a9e9e, Brushed), b.box(W - 2, 2, W, D - 2, 107, 109.4f, 0x9a9e9e, Brushed);
        art(b, D - 1, {{W * .62f, 54}, {W * .66f, 54}, {W * .84f, 106}, {W * .8f, 106}}, 0xb4c4c6, Gloss), art(b, D - 1, {{W * .69f, 54}, {W * .7f, 54}, {W * .88f, 106}, {W * .87f, 106}}, 0xb4c4c6, Gloss); // Glints on the glass.
        break;
    }
    case ClothesRack: {
        const float c = D / 2;
        for (float x : {5.f, W - 5}) {
            tube(b, {x, 7, 4}, {x, 7, D - 4}, 1.4f, 1.4f, 8, 0x9ea2a4, Brushed), caster(b, x, 5, 2.6f), caster(b, x, D - 5, 2.6f);
            tube(b, {x, 7, c}, {x, 155, c}, 1.4f, 1.4f, 8, 0xa8acae, Brushed);
        }
        tube(b, {5, 22, c}, {W - 5, 22, c}, 1, 1, 6, 0x9ea2a4, Brushed), tube(b, {3, 155, c}, {W - 3, 155, c}, 1.5f, 1.5f, 8, 0xb0b4b6, Brushed);
        for (int i = 0; i < 13; ++i) {
            static constexpr unsigned cloth[] = {0x46566a, 0x7a3e36, 0xc8bea8, 0x302e2c, 0x5e6a46, 0xa88644, 0x6a5068, 0x86705a};
            const unsigned h = hash(b.seed + i), tone = shade(cloth[(h >> 5) % 8], .9f + (h >> 9) % 5 * .05f);
            const float x = 12 + i * 7.6f + h % 2, low = 74 + (h >> 12) % 34, w = 1.7f + (h >> 3) % 3 * .5f;
            if (h % 9 == 0)
                continue;
            tube(b, {x, 156.4f, c}, {x, 148, c}, .3f, .3f, 4, steel, Metal);
            for (int s : {-1, 1}) { // Each half falls from the hanger: shoulder, sleeve, hem.
                const Point in{x, 120, c};
                const float z = c + s * 17.f, hem = c + s * (15 + float(h % 3)), side = x + w;
                face(b, {side, low, c}, {side, low, hem}, {side, 138, z}, {side, 148, c}, &in, shade(tone, .78f), Weave, tone);
                face(b, {x - w, low, hem}, {side, low, hem}, {side, 138, z}, {x - w, 138, z}, &in, shade(tone, .72f), Weave, tone);
                face(b, {x - w, 138, z}, {side, 138, z}, {side, 148, c}, {x - w, 148, c}, &in, shade(tone, 1.12f), Weave);
                if (h & 256) // A sleeve apart from the body.
                    face(b, {side + .5f, 100, hem - s * 1.f}, {side + .5f, 100, hem + s * 4.f}, {side + .5f, 138, z + s * .6f}, {side + .5f, 138, z - s * 6.f}, &in, shade(tone, .7f), Weave, shade(tone, .95f));
            }
            if (h & 1024) // The price tag.
                face(b, {x + w + .6f, 128, c + 9}, {x + w + .6f, 128, c + 12}, {x + w + .6f, 133, c + 12}, {x + w + .6f, 133, c + 9}, nullptr, cream);
        }
        break;
    }
    case MagazineStand: {
        const Point back{W / 2, 60, 0};
        b.box(0, 0, W, 2, 0, 146, shade(m, .8f), Iron);
        for (float x : {W - 2, 0.f})
            for (float s : {x, x + 2}) {
                const Point in{s > x ? x - 4 : x + 6, 60, 10};
                face(b, {s, 0, 1}, {s, 0, D - 1}, {s, 26, D - 1}, {s, 146, 6}, &in, m, Iron), face(b, {s, 0, 1}, {s, 146, 6}, {s, 146, 1}, {s, 146, 1}, &in, m, Iron);
                face(b, {x, 26, D - 1}, {x + 2, 26, D - 1}, {x + 2, 146, 6}, {x, 146, 6}, &back, shade(m, 1.1f), Iron);
            }
        b.box(2, 2, W - 2, D - 3, 3, 10, shade(m, .75f), Iron), b.box(2, D - 3, W - 2, D - 1.6f, 0, 14, m, Iron);
        for (int r = 0; r < 4; ++r) {
            const float y = 14 + r * 31, z = 27 - r * 7.2f;
            b.box(2, z - 6, W - 2, z + 5, y, y + 1.4f, shade(m, .8f), Iron), b.box(2, z + 4, W - 2, z + 5, y, y + 7, m, Iron);
            for (int i = 0; i < 4; ++i) {
                static constexpr unsigned covers[] = {0x8e342c, 0x2e4562, 0xc09a44, 0xd6cfbe, 0x3c5e50, 0x94566a, 0x5a7a8e, 0x2c2a2a};
                const unsigned h = hash(b.seed + r * 9 + i), c = covers[(h >> 4) % 8], ink = covers[(h >> 8) % 8] == c ? cream : covers[(h >> 8) % 8];
                if (h % 8 == 0)
                    continue;
                const float x = 4 + i * 18.4f, t = y + 25 - (h >> 12) % 3;
                auto page = [&](float x0, float x1, float y0, float y1, unsigned color, float up, unsigned high = 0) { // Leaning back.
                    auto at = [&](float v) { return z + 3 - (v - y) * .2f + up; };
                    face(b, {x0, y0, at(y0)}, {x1, y0, at(y0)}, {x1, y1, at(y1)}, {x0, y1, at(y1)}, &back, color, Gloss, high);
                };
                page(x + .8f, x + 16.6f, y + 1.4f, t + .6f, 0xcac4b4, -.4f), page(x, x + 16, y + 1.4f, t, shade(c, .8f), 0, c);
                page(x + 1.4f, x + 14.6f, t - 5, t - 1.6f, c == cream ? 0x8e342c : 0xe6dfcc, .15f);
                page(x + 4, x + 12, y + 8, t - 7, ink, .15f, shade(ink, 1.3f)), page(x + 5.6f, x + 10.4f, y + 8, t - 11, 0x3a322e, .25f), page(x + 6.4f, x + 9.6f, t - 11, t - 8, 0xc09a80, .25f);
            }
        }
        b.box(0, 1, W, 7, 140, 150, shade(m, 1.1f), Iron), flat(b, 8, W - 8, 142.4f, 147.6f, 7.2f, cream);
        for (int i = 0; i < 9; ++i)
            flat(b, 13 + i * 6.2f, 16.8f + i * 6.2f, 143.4f, 146.6f, 7.4f, 0x7a3029);
        break;
    }
    case Dumpster: { // The front leans out, the lids slope to it, and the paint has given up near the ground.
        const unsigned dim = shade(m, .78f);
        for (float x : {14.f, W - 14})
            for (float z : {16.f, D - 22})
                caster(b, x, z, 5.4f);
        const Ground low[4] = {{0, 6}, {W, 6}, {W, D - 16}, {0, D - 16}}, up[4] = {{0, 4}, {W, 4}, {W, D - 6}, {0, D - 6}};
        loft(b, low, up, 4, 12, 98, dim, Worn, m, false);
        for (int i = 0; i < 6; ++i) { // Ribs.
            const float x = 6 + i * (W - 18) / 5, a = D - 16, e = D - 6;
            const Point in{W / 2, 50, 30}, left{x + 3, 50, a};
            face(b, {x, 14, a + 3}, {x + 6, 14, a + 3}, {x + 6, 94, e + 2.4f}, {x, 94, e + 2.4f}, &in, shade(m, .9f), Worn, shade(m, 1.1f));
            face(b, {x + 6, 14, a}, {x + 6, 14, a + 3}, {x + 6, 94, e + 2.4f}, {x + 6, 94, e}, &left, dim, Worn);
        }
        for (float z : {24.f, 52.f})
            b.box(W, z, W + 2.4f, z + 5, 16, 92, dim, Worn);
        b.box(-2, 2, W + 2, D - 2, 94, 101, shade(m, .92f), Worn);
        b.box(0, 5, W, 7, 101, 126, dim, Worn);
        for (float x : {W, 0.f}) { // Triangular cheeks up to the hinge.
            const Point in{W / 2, 105, 40};
            face(b, {x, 101, 5}, {x, 101, D - 4}, {x, 108, D - 4}, {x, 126, 5}, &in, dim, Worn, m);
        }
        for (int i = 0; i < 2; ++i) { // One lid is not quite shut.
            const float x0 = 1.5f + i * W / 2, x1 = x0 + W / 2 - 3, lift = i == int(b.seed % 2) ? 5 : 0;
            b.slope(x0, 4, x1, D - 1, 106 + lift * .4f, 128, 109 + lift, 0x2b2d2e, Iron);
            for (int k = 0; k < 3; ++k) {
                const float x = x0 + 12 + k * 27, k0 = 128.2f, k1 = 109.4f + lift;
                const Point in{x + 4, 60, 50};
                face(b, {x, k0 + 1, 10}, {x + 8, k0 + 1, 10}, {x + 8, k1 + 1, D - 8}, {x, k1 + 1, D - 8}, &in, 0x3a3c3e, Iron);
            }
            b.box(x0 + 36, D - 1, x0 + 50, D + 1, 105 + lift * .5f, 108 + lift * .6f, 0x1c1c1c, Iron);
        }
        for (float x : {-4.f, W}) { // Pockets for the truck.
            b.box(x, 34, x + 4, 80, 62, 76, shade(m, .85f), Worn), b.box(x, 38, x + 4.2f, 76, 65, 73, 0x1c1c1a, Iron);
        }
        flat(b, W / 2 - 18, W / 2 + 18, 58, 74, D - 6.6f, 0xc8c2ae, Worn), flat(b, W / 2 - 14, W / 2 + 14, 67, 70.4f, D - 6.4f, 0x7a3a30), flat(b, W / 2 - 14, W / 2 + 6, 62, 64, D - 6.4f, 0x6a665c);
        if (b.seed % 3) { // A bag left beside it.
            drum(b, 24, D - 2, 0, 20, 15, 17, 0x242527, Gloss, 0, 9), drum(b, 24, D - 2, 20, 32, 17, 4, 0x2c2d2f, Gloss, 0, 9), drum(b, 24, D - 2, 32, 37, 2.4f, 4.4f, 0x242527, Gloss, 0, 7);
        }
        break;
    }
    case Vanity: {
        const float c = W / 2;
        const unsigned w = wood;
        for (float x : {5.f, W - 5})
            for (float z : {5.f, D - 7})
                turned(b, x, z, 58, 2.6f, w);
        b.box(1.5f, 1, W - 1.5f, D - 3, 58, 74, w, Timbered);
        for (int i = 0; i < 3; ++i) {
            const float x0 = 3 + i * 31.6f;
            panel(b, x0, x0 + 30, 60, 73, D - 2, 2, w, Timbered), knob(b, x0 + 15, 66.5f, D - 1.8f);
        }
        block(b, -1, 0, W + 1, D, 74, 77.4f, .9f, shade(w, .92f), Timbered);
        for (float x : {c - 30, c + 27}) // The posts that hold the mirror.
            b.box(x, 3, x + 3, 7, 77.4f, 126, deep, Upright), drum(b, x + 1.5f, 5, 126, 130, 1.8f, .8f, deep, Upright, 0, 8);
        {
            Ground out[12], in[12];
            const float y = 122;
            for (int i = 0; i < 12; ++i) { // An oval in a wooden frame.
                const float a = (i + .5f) * PI / 6;
                out[i] = {c + cosf(a) * 27, y + sinf(a) * 41}, in[i] = {c + cosf(a) * 22.6f, y + sinf(a) * 36};
            }
            const Point behind{c, y, -30}, mid{c, y, 5};
            for (int i = 0; i < 12; ++i) {
                const Ground p = out[i], q = out[(i + 1) % 12], r = in[(i + 1) % 12], s = in[i];
                face(b, {p.x, p.z, 7}, {q.x, q.z, 7}, {r.x, r.z, 6}, {s.x, s.z, 6}, &behind, shade(w, i < 6 ? .85f : 1.08f), Timbered);
                face(b, {p.x, p.z, 3}, {q.x, q.z, 3}, {q.x, q.z, 7}, {p.x, p.z, 7}, &mid, deep, Timbered);
            }
            for (int i = 1; i + 1 < 12; i += 2) {
                const int k = std::min(i + 2, 11);
                face(b, {in[0].x, in[0].z, 6}, {in[i].x, in[i].z, 6}, {in[i + 1].x, in[i + 1].z, 6}, {in[k].x, in[k].z, 6}, &behind, 0x9ab6c0, Mirror);
            }
        }
        // Perfume, powder, lipstick, a brush.
        drum(b, 10, 20, 77.4f, 84, 3, 3, 0xb08a78, Gloss, 0, 8), drum(b, 10, 20, 84, 87, 1, 1, brass, Brushed, 0, 6), b.box(16, 14, 21, 18, 77.4f, 86, 0x8aa0a4, Gloss), b.box(17.4f, 15, 19.6f, 17, 86, 88.4f, black);
        drum(b, W - 16, 22, 77.4f, 81, 5, 5, 0xc8a8a0, Porcelain, 0xd8c0b4), drum(b, W - 16, 22, 81, 82, 5.3f, 5, brass, Brushed), drum(b, W - 27, 28, 77.4f, 82, 1.1f, 1.1f, brass, Brushed, 0, 6), drum(b, W - 27, 28, 82, 84, .9f, .5f, 0x9a2c34, Gloss, 0, 6);
        b.box(26, 32, 34, 36, 77.4f, 79.6f, 0x4a2c1c, Gloss), b.box(34, 33.2f, 44, 34.8f, 77.4f, 78.8f, 0x4a2c1c, Gloss);
        break;
    }
    case Safe: {
        b.box(3, 3, W - 3, D - 6, 0, 4, black, Iron), block(b, 0, 0, W, D - 5, 4, 88, 1.4f, m, Worn);
        moulding(b, 3, W - 3, 8, 84, 4, D - 6, D - 3.4f, D - 4.8f, shade(m, .9f), Iron);
        block(b, 7.4f, D - 6, W - 7.4f, D - 1.4f, 12.4f, 79.6f, .8f, shade(m, 1.1f), Worn);
        moulding(b, 12, W - 12, 17, 75, 1, D - 2, D - .8f, D - 1.2f, 0xa88a48, Iron);
        for (float y : {18.f, 64.f})
            tube(b, {6, y, D - 2.6f}, {6, y + 11, D - 2.6f}, 1.9f, 1.9f, 8, 0x5a5e60, Brushed);
        dial(b, W / 2 + 4, 58, 7, D - 1.4f, D - .4f, 0x9a9ea0, Brushed, 18), dial(b, W / 2 + 4, 58, 5.4f, D - .4f, D + 1.6f, 0x1c1c1e, Gloss, 16, 4.4f);
        for (int i = 0; i < 10; ++i)
            art(b, D + .1f, {{W / 2 + 4 + sinf(i * PI / 5) * 5.6f - .2f, 58 + cosf(i * PI / 5) * 5.6f}, {W / 2 + 4 + sinf(i * PI / 5) * 5.6f + .2f, 58 + cosf(i * PI / 5) * 5.6f},
                             {W / 2 + 4 + sinf(i * PI / 5) * 6.7f + .2f, 58 + cosf(i * PI / 5) * 6.7f}, {W / 2 + 4 + sinf(i * PI / 5) * 6.7f - .2f, 58 + cosf(i * PI / 5) * 6.7f}}, 0x2a2a2a);
        dial(b, W / 2 + 4, 36, 2.4f, D - 1.4f, D + 1.6f, 0xa8acae, Brushed, 10);
        for (int i = 0; i < 3; ++i) { // The three spokes of the handle.
            const float a = i * 2 * PI / 3 + .5f;
            tube(b, {W / 2 + 4, 36, D + .8f}, {W / 2 + 4 + sinf(a) * 8.4f, 36 + cosf(a) * 8.4f, D + 1.4f}, .9f, .7f, 6, 0xb4b8ba, Brushed), dial(b, W / 2 + 4 + sinf(a) * 8.4f, 36 + cosf(a) * 8.4f, 1.3f, D + .4f, D + 2.4f, 0xb4b8ba, Brushed, 8);
        }
        flat(b, W / 2 - 5, W / 2 + 13, 68, 71.6f, D - 1.2f, 0xa88a48, Brushed);
        break;
    }
    case Speaker: {
        const float c = W / 2;
        for (float x : {5.f, W - 5})
            for (float z : {5.f, D - 5})
                drum(b, x, z, 0, 3, 1.8f, 1.8f, black, Plain, 0, 6);
        block(b, 2, 2, W - 2, D - 3, 3, 108, 1, 0x2e2622, Timbered), flat(b, 3.4f, W - 3.4f, 4.4f, 106.6f, D - 2.9f, 0x1c1c1d, Weave, 0x242425);
        auto cone = [&](float y, float r) { // A ring with its screws, the paper cone and the cap.
            dial(b, c, y, r, D - 3, D - 1.6f, 0x3e4042, Brushed, 18, r * .94f), dial(b, c, y, r * .86f, D - 1.6f, D - 1.4f, 0x141414, Iron, 18), dial(b, c, y, r * .72f, D - 1.4f, D - 1.2f, 0x2c2c2d, Iron, 16);
            dial(b, c, y, r * .3f, D - 1.2f, D - .2f, 0x4a4c4e, Gloss, 12, r * .16f);
            for (int i = 0; i < 4; ++i)
                dial(b, c + cosf(PI / 4 + i * PI / 2) * r * .9f, y + sinf(PI / 4 + i * PI / 2) * r * .9f, .6f, D - 1.6f, D - 1.2f, 0x8a8e90, Brushed, 6);
        };
        cone(28, 14.4f), cone(62, 10.4f), cone(86, 5.4f);
        flat(b, c - 6, c + 6, 98, 101, D - 2.7f, 0x9a9ea0, Brushed), dial(b, c - 10, 9, 2.4f, D - 3, D - 2.7f, black, Plain, 10), dial(b, c + 10, 9, 2.4f, D - 3, D - 2.7f, black, Plain, 10);
        break;
    }
    case Ficus: { // A braided trunk and a round crown of leaves, each one drooping its own way.
        const float c = W / 2;
        const unsigned green = b.resolve(Second);
        drum(b, c, c, 0, 26, 12, 16, shade(m, .9f), Porcelain, 0, 14), drum(b, c, c, 26, 31, 17.4f, 17.4f, m, Porcelain, shade(m, .8f), 14), drum(b, c, c, 31, 31.3f, 15, 15, 0x352a20, Iron, 0, 12);
        for (int k = 0; k < 2; ++k)
            for (int i = 0; i < 6; ++i) {
                const float a = i * 1.15f + k * PI, e = a + 1.15f, y = 30 + i * 13;
                tube(b, {c + cosf(a) * 2.6f, y, c + sinf(a) * 2.6f}, {c + cosf(e) * 2.6f, y + 13.4f, c + sinf(e) * 2.6f}, 1.7f - i * .1f, 1.6f - i * .1f, 5, shade(0x7a6248, .85f + i % 2 * .15f), Upright);
            }
        for (int i = 0; i < 5; ++i) { // Branches.
            const float a = i * 1.257f + b.seed % 6;
            tube(b, {c, 104 + i % 3 * 6.f, c}, {c + cosf(a) * 15, 136 + i % 3 * 12.f, c + sinf(a) * 15}, .9f, .4f, 4, 0x6a543c, Upright);
        }
        for (int i = 0; i < 92; ++i) {
            const float up = (i + .5f) / 92, a = i * 2.39996f + b.seed % 7, h = 1 - 2 * up, r = sqrtf(1 - h * h) * (.62f + chance(b, i) * .4f);
            const float x = c + cosf(a) * r * 25, z = c + sinf(a) * r * 25, y = 146 + h * 40 + chance(b, i + 200) * 6;
            leaf(b, {x, y, z}, a + chance(b, i + 100) * 1.4f - .7f, 10 + chance(b, i + 300) * 5, 6, 6 + chance(b, i + 400) * 6, shade(green, .62f + (1 - up) * .42f + chance(b, i + 500) * .22f));
        }
        for (int i = 0; i < 3; ++i) // Fallen leaves on the soil.
            leaf(b, {c - 8 + i * 6.f, 31.8f, c + 4 - i * 4.f}, i * 2.f, 6, 3, .2f, 0x8a7a3c);
        break;
    }
    case Gurney: {
        constexpr unsigned frame = 0x9ca2a4;
        for (float x : {13.f, W - 13})
            for (float z : {26.f, D - 26}) {
                caster(b, x, z, 6);
                tube(b, {x, 14, z}, {x, 30, z}, 1.3f, 1.3f, 6, frame, Brushed);
            }
        for (float x : {13.f, W - 13}) { // A frame below and the scissors that raise the bed.
            tube(b, {x, 29, 22}, {x, 29, D - 22}, 1.6f, 1.6f, 8, frame, Brushed);
            tube(b, {x, 30, 44}, {x, 56, D - 60}, 1.3f, 1.3f, 6, shade(frame, .85f), Brushed), tube(b, {x, 56, 60}, {x, 30, D - 44}, 1.3f, 1.3f, 6, frame, Brushed);
        }
        for (float z : {26.f, D - 26})
            tube(b, {13, 29, z}, {W - 13, 29, z}, 1.4f, 1.4f, 6, frame, Brushed);
        b.box(16, 60, W - 16, 140, 30, 32, shade(frame, .9f), Brushed); // The shelf with the oxygen on it.
        tube(b, {W / 2, 38, 66}, {W / 2, 38, 118}, 6, 6, 12, 0x3e6248, Enamel), tube(b, {W / 2, 38, 118}, {W / 2, 38, 126}, 5, 1.6f, 10, 0xc8ccca, Enamel);
        block(b, 6, 4, W - 6, D - 4, 56, 61, 1, frame, Brushed), cushion(b, 8, 6, W - 8, D - 6, 61, 73, 0x3c4a50, Leather);
        block(b, 7.4f, 44, W - 7.4f, D - 12, 70.6f, 74, 1.4f, 0xc6cfcc, Weave); // The sheet, turned down at the chest.
        b.box(7, 58, W - 7, 72, 72, 75.2f, 0xd8dedb, Weave), block(b, 6.4f, 72, W - 6.4f, D - 14, 66, 75.4f, 1.8f, m, Weave);
        for (int i = 0; i < 6; ++i) { // Creases.
            const float z = 84 + i * 16 + chance(b, i) * 6, x = 14 + chance(b, i + 9) * 24;
            face(b, {x, 75.6f, z}, {x + 24, 75.6f, z + 4}, {x + 24, 75.6f, z + 5.4f}, {x, 75.6f, z + 1.2f}, nullptr, shade(m, .82f), Weave);
        }
        cushion(b, 15, 11, W - 15, 42, 73, 83, 0xdce0dc, Weave);
        for (float x : {5.f, W - 5}) { // Side rails.
            for (float y : {78.f, 88.f})
                tube(b, {x, y, 62}, {x, y, 144}, 1.2f, 1.2f, 6, 0xb0b6b8, Brushed);
            for (float z : {62.f, 89.f, 117.f, 144.f})
                tube(b, {x, 58, z}, {x, 88, z}, 1, 1, 6, 0xa4aaac, Brushed);
        }
        tube(b, {14, 74, 3}, {W - 14, 74, 3}, 1.4f, 1.4f, 6, black, Plain), tube(b, {14, 58, 4}, {14, 74, 3}, 1.1f, 1.1f, 6, frame, Brushed), tube(b, {W - 14, 58, 4}, {W - 14, 74, 3}, 1.1f, 1.1f, 6, frame, Brushed);
        for (float z : {96.f, 146.f}) // Straps.
            b.box(6, z, W - 6, z + 4, 75.2f, 76, 0x2a2c2e, Weave), b.box(W / 2 - 3, z - .6f, W / 2 + 3, z + 4.6f, 76, 77, 0xa8acae, Brushed);
        break;
    }
    case HandTruck: {
        for (float x : {3.f, W - 12})
            wheel(b, x, 11, 12, 11, 8);
        tube(b, {8, 11, 12}, {W - 8, 11, 12}, 1.2f, 1.2f, 6, 0x5a5e60, Brushed);
        b.slope(8, 18, W - 8, D - 2, 1, 2.6f, 1.8f, 0x74787a, Worn), b.box(8, 17, W - 8, 19, 1, 16, 0x74787a, Worn);
        for (float x : {15.f, W - 15}) {
            tube(b, {x, 6, 17}, {x, 106, 15}, 1.6f, 1.6f, 8, m, Worn), tube(b, {x, 106, 15}, {x, 116, 6}, 1.6f, 1.6f, 8, m, Worn), tube(b, {x, 116, 6}, {x, 119, -2}, 1.9f, 1.9f, 8, black, Plain);
            tube(b, {x, 30, 16}, {x < 20 ? 10 : W - 10, 12, 12}, 1, 1, 6, shade(m, .85f), Worn);
        }
        for (float y : {28.f, 54.f, 80.f, 104.f})
            tube(b, {15, y, 17}, {W - 15, y, 17}, 1.2f, 1.2f, 6, m, Worn);
        auto carton = [&](float x0, float z0, float x1, float z1, float y0, float y1, unsigned c) { // Taped, with a label.
            b.box(x0, z0, x1, z1, y0, y1, c, Cloth), b.box((x0 + x1) / 2 - 2, z0, (x0 + x1) / 2 + 2, z1 + .15f, y1 - 5, y1 + .15f, shade(c, 1.16f), Gloss);
            flat(b, x0 + 3, x0 + 12, y0 + 4, y0 + 11, z1 + .1f, 0xddd6c4), flat(b, x0 + 4, x0 + 10, y0 + 8, y0 + 9, z1 + .2f, 0x5a564e), flat(b, x0 + 4, x0 + 11, y0 + 6, y0 + 7, z1 + .2f, 0x8a867c);
        };
        carton(12, 19, W - 12, D - 4, 2.6f, 32, 0x9c7a52);
        if (b.seed % 2)
            carton(15, 20, W - 16, D - 9, 32, 54, 0x8c6c48);
        break;
    }
    // ---- In the yard ----
    case PicnicTable: { // Weathered planks bolted on two A frames.
        auto plank = [&](float z, float w, float y, int i) {
            const float s = chance(b, i) * 2 - 1;
            block(b, s, z, W + s, z + w, y, y + 4, .7f, shade(wood, .8f + chance(b, i + 20) * .2f), Timbered);
            for (float x : {27.f, W - 27}) // Bolts.
                drum(b, x, z + w / 2, y + 4, y + 4.4f, .9f, .9f, 0x4a4642, Iron, 0, 6);
        };
        for (float z : {1.f, 14.f, D - 26, D - 13})
            plank(z, 12, 41, int(z));
        for (int i = 0; i < 5; ++i)
            plank(43 + i * 15, 14, 71, 50 + i);
        for (float x : {24.f, W - 30}) {
            b.box(x, 4, x + 6, D - 4, 35, 41, deep, Timbered), b.box(x, 46, x + 6, D - 46, 65, 71, deep, Timbered);
            for (int s : {-1, 1}) { // The slanted legs.
                const float foot = D / 2 + s * 50, top = D / 2 + s * 20;
                tube(b, {x + 8.4f, 0, foot}, {x + 8.4f, 68, top}, 3.2f, 3.2f, 4, shade(wood, .76f), Upright);
            }
        }
        tube(b, {W / 2, 68, D / 2}, {30, 38, D / 2}, 2, 2, 4, deep, Timbered), tube(b, {W / 2, 68, D / 2}, {W - 30, 38, D / 2}, 2, 2, 4, deep, Timbered);
        break;
    }
    case DogHouse: {
        const unsigned wall = b.resolve(Second);
        const float c = W / 2, f = D - 12, eave = 50, ridge = 84;
        for (float x : {10.f, W - 16})
            b.box(x, 8, x + 6, f, 0, 5, 0x4a3a2c, Timbered);
        b.box(8, 8, W - 8, f, 5, eave, wall, Timbered);
        for (int i = 1; i < 6; ++i) { // Lapped boards on the side.
            const Point in{c, 30, 40};
            const float y = 5 + i * 7.5f;
            face(b, {W - 7.4f, y, 8}, {W - 7.4f, y, f}, {W - 7.9f, y + 1, f}, {W - 7.9f, y + 1, 8}, &in, shade(wall, .62f));
            for (float x : {8.f, c + 15})
                flat(b, x, x + 17, y, y + .8f, f + .1f, shade(wall, .62f));
        }
        art(b, f, {{8, eave}, {W - 8, eave}, {c, ridge}, {c, ridge}}, wall, Timbered);
        flat(b, c - 14, c + 14, 6, 34, f + .3f, 0x15110f, Plain, 0x211b18);
        for (int i = 0; i < 6; ++i) { // The arch of the door and its trim.
            const float a = i * PI / 6, e = a + PI / 6;
            art(b, f + .3f, {{c, 34}, {c + cosf(a) * 14, 34 + sinf(a) * 14}, {c + cosf(e) * 14, 34 + sinf(e) * 14}, {c, 34}}, 0x211b18);
            art(b, f + .6f, {{c + cosf(a) * 14, 34 + sinf(a) * 14}, {c + cosf(a) * 17, 34 + sinf(a) * 17}, {c + cosf(e) * 17, 34 + sinf(e) * 17}, {c + cosf(e) * 14, 34 + sinf(e) * 14}}, shade(m, 1.1f));
        }
        for (float x : {c - 17, c + 14})
            b.box(x, f, x + 3, f + .8f, 5, 34, shade(m, 1.1f), Upright);
        for (int s : {-1, 1}) { // Three rows of shingles on each side, one over the other.
            const Point under{c, 0, 40};
            for (int i = 0; i < 4; ++i) {
                auto x = [&](float t) { return c + s * (W / 2 + 2) * t; };
                auto y = [&](float t) { return ridge + 6 - (ridge + 6 - 44) * t; };
                const float t0 = i * .25f, t1 = t0 + .27f, up = 1.6f;
                face(b, {x(t1), y(t1) + up, 3}, {x(t1), y(t1) + up, D - 5}, {x(t0), y(t0), D - 5}, {x(t0), y(t0), 3}, &under, shade(m, .96f - i % 2 * .08f), Iron);
                const Point in{x(t0), y(t1) - 4, 40};
                face(b, {x(t1), y(t1) - .6f, 3}, {x(t1), y(t1) - .6f, D - 5}, {x(t1), y(t1) + up, D - 5}, {x(t1), y(t1) + up, 3}, &in, shade(m, .6f), Iron);
            }
            const float e = c + s * (W / 2 + 2);
            art(b, D - 5, {{e, 41}, {e, 46}, {c, ridge + 6}, {c, ridge + 1}}, shade(m, .75f), Timbered);
        }
        b.box(c - 12, f + .4f, c + 12, f + 1.4f, 58, 64, 0xc8b48c, Timbered);
        for (int i = 0; i < 3; ++i)
            flat(b, c - 8 + i * 6, c - 4 + i * 6, 59.6f, 62.4f, f + 1.6f, 0x3a2a1e);
        drum(b, W - 14, D - 5, 0, 4, 6, 7.4f, 0x86363a, Enamel, 0x3a2620, 12); // The bowl.
        break;
    }
    case BirdBath: { // Turned out of old concrete, with moss where it stays wet.
        const float c = W / 2;
        const float at[][2] = {{0, 17}, {4, 17}, {6, 14}, {10, 13}, {14, 8.6f}, {30, 6}, {48, 6}, {58, 8}, {62, 11}, {64, 11}, {66, 8.4f}, {70, 13}, {77, 28}, {82, 29.6f}};
        for (int i = 0; i + 1 < int(sizeof(at) / sizeof(at[0])); ++i)
            tube(b, {c, at[i][0], c}, {c, at[i + 1][0], c}, at[i][1], at[i + 1][1], 16, shade(m, i % 2 ? .94f : 1.f), Iron, i == 12 ? shade(m, 1.05f) : 0);
        for (int i = 0; i < 16; ++i) { // The bowl sinks inside its rim.
            const float a = i * PI / 8, e = a + PI / 8;
            face(b, {c + cosf(a) * 26, 82.2f, c + sinf(a) * 26}, {c + cosf(e) * 26, 82.2f, c + sinf(e) * 26}, {c + cosf(e) * 22, 82.3f, c + sinf(e) * 22}, {c + cosf(a) * 22, 82.3f, c + sinf(a) * 22}, nullptr, shade(m, a > PI * .9f ? .62f : .8f), Iron);
        }
        drum(b, c, c, 82.2f, 82.5f, 22.4f, 22.4f, 0x5a7470, Mirror, 0x5e7a78, 16);
        for (int i = 0; i < 7; ++i) {
            const float a = chance(b, i) * 2 * PI, r = 24 + chance(b, i + 9) * 3;
            leaf(b, {c + cosf(a) * r, 82.6f, c + sinf(a) * r}, a + 1.6f, 7, 3.4f, .1f, 0x5c6a3c);
        }
        for (int i = 0; i < 3; ++i)
            leaf(b, {c - 8 + i * 9.f, 82.8f, c + 6 - i * 7.f}, i * 2.2f, 5, 2.6f, .1f, i % 2 ? 0x8a6a34 : 0x9a7e3e);
        break;
    }
    case Gnome: {
        const float c = W / 2;
        drum(b, c, c, 0, 3, 10, 9.4f, 0x6a6a58, Iron, 0x5a6a40);
        for (float x : {c - 4, c + 4})
            block(b, x - 3, c - 3, x + 3, c + 7.4f, 3, 8, 1.8f, 0x3a2a20, Gloss), drum(b, x, c, 7, 12, 3, 3.4f, 0x5a4a3a, Porcelain, 0, 8);
        const unsigned coat = b.resolve(Second);
        drum(b, c, c, 10, 16, 8, 9, shade(coat, .85f), Porcelain, 0, 12), drum(b, c, c, 16, 28, 9, 5.8f, coat, Porcelain, 0, 12);
        drum(b, c, c, 15, 17.4f, 9.3f, 9.2f, 0x2a1e18, Gloss, 0, 12), b.box(c - 2, c + 8.6f, c + 2, c + 9.8f, 14.6f, 18, 0xb8963e, Brushed);
        for (int s : {-1, 1}) // Arms: one holds a lantern.
            tube(b, {c + s * 6.f, 26, c}, {c + s * 10.4f, 18, c + 4}, 2.6f, 2.2f, 8, coat, Porcelain), drum(b, c + s * 10.4f, c + 5, 15.4f, 18.6f, 1.8f, 1.8f, 0xc89a7c, Porcelain, 0, 8);
        drum(b, c + 10.4f, c + 6.6f, 8, 14, 2.2f, 2.2f, 0xe0c070, Indicator, 0, 8), drum(b, c + 10.4f, c + 6.6f, 14, 16, 2.6f, .8f, 0x3a3634, Iron, 0, 8), drum(b, c + 10.4f, c + 6.6f, 7, 8, 2.6f, 2.6f, 0x3a3634, Iron, 0, 8);
        drum(b, c, c, 28, 33, 5, 6.2f, 0xc89a7c, Porcelain, 0, 12), drum(b, c, c, 33, 38, 6.2f, 5.6f, 0xd0a486, Porcelain, 0, 12);
        art(b, c + 7, {{c - 1, 17}, {c + 1, 17}, {c + 6, 31}, {c - 6, 31}}, 0xc8c4b8, Weave, 0xe0ddd2), art(b, c + 7.4f, {{c - .6f, 20}, {c + .6f, 20}, {c + 3, 32}, {c - 3, 32}}, 0xd8d5ca, Weave, 0xe8e5dc);
        dial(b, c, 34, 1.5f, c + 5, c + 8.6f, 0xc88a70, Porcelain, 8);
        for (int s : {-1, 1})
            dial(b, c + s * 2.6f, 36, .7f, c + 5, c + 6.6f, 0x1a1614, Gloss, 6), leaf(b, {c, 32.6f, c + 7.2f}, s > 0 ? 0 : PI, 5, 2, 1, 0xe0ddd2);
        drum(b, c, c, 37, 39.6f, 7.4f, 7, shade(m, .85f), Porcelain, 0, 12), drum(b, c, c, 39.6f, 48, 6.8f, 4, m, Porcelain, 0, 12);
        tube(b, {c, 48, c}, {c + 1.4f, 58, c - 1}, 4, .5f, 10, m, Porcelain);
        break;
    }
    case SwingSet: {
        const float c = D / 2;
        const unsigned pale = b.resolve(Second);
        tube(b, {4, 194, c}, {W - 4, 194, c}, 3.4f, 3.4f, 10, m, Worn);
        for (float x : {12.f, W - 12}) {
            const float out = x < 20 ? -8 : 8;
            for (int s : {-1, 1})
                tube(b, {x + out, 0, c + s * 74.f}, {x, 194, c}, 3, 3, 8, m, Worn), drum(b, x + out, c + s * 74.f, 0, 1.4f, 7, 6, 0x7a7870, Iron, 0, 10);
            tube(b, {x + out * .6f, 74, c - 46}, {x + out * .6f, 74, c + 46}, 2, 2, 8, pale, Worn);
        }
        for (float x : {74.f, 184.f}) {
            const float z = c + (x < 100 ? 0 : 7); // One hangs a little to the front, as if just left.
            for (float r : {x, x + 42}) {
                tube(b, {r, 188, c}, {r, 192, c}, 1.4f, 1.4f, 6, 0x5a5650, Iron);
                for (int i = 0; i < 9; ++i) { // Chain, link by link.
                    const float a = i / 9.f, e = (i + .62f) / 9.f;
                    tube(b, {r, 190 - a * 143, c + (z - c) * a}, {r, 190 - e * 143, c + (z - c) * e}, .9f, .9f, 4, i % 2 ? 0x8a8a86 : 0x747470, Brushed);
                }
                tube(b, {r, 190, c}, {r, 47, z}, .35f, .35f, 4, 0x6a6a66, Brushed);
            }
            block(b, x - 3, z - 9, x + 45, z + 9, 43, 47, 1.4f, pale, Worn);
        }
        break;
    }
    default: return false;
    }
    return true;
}
} // namespace shapes3d
