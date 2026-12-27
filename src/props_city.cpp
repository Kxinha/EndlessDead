#include "forms.h"

// Offices, lobbies, garages, technical rooms, building sites and roofs. Real measures in centimetres, as in
// props.cpp: x across, z from the back to the front, y up.
namespace shapes3d {
namespace {
constexpr unsigned black = 0x1e2022, white = 0xf2f1ec, rubber = 0x26272a, glassTone = 0x2a3a48, screen = 0x10161c,
                   red = 0xb02a22, yellow = 0xe8b030, orangePaint = 0xe0702a, green = 0x5fae6a, concrete = 0x9a9c98,
                   galvanized = 0xa8acae, paper = 0xe8e4da, cardboard = 0xb08a5a;
struct Set {
    Kind kind;
    Variant variants[8];
    int count;
};
const Set sets[] = {
    {Workstation, {{0xd8d4cc, 0x7a8894}, {0xe4e2dc, 0x4a5a6c}, {0xc8c0b0, 0x5a6a5a}, {0xdadada, 0x8a4a42}}, 4},
    {OfficeChair, {{0x2e3032, 0x3a3c40}, {0x2e3032, 0x4a5a6c}, {0x2e3032, 0x6a3a36}, {0x4a4c50, 0x5a6a5a}}, 4},
    {MeetingTable, {{0x8a5c3a, 0x2e3032}, {0xd8d4cc, 0x8a8f8c}, {0x3a302a, 0x8a8f8c}}, 3},
    {FileCabinet, {{0x8c908e, steel}, {0x5a6266, steel}, {0xb8b4a8, steel}, {0x4a5a6c, steel}}, 4},
    {Vending, {{0xa83a32, 0xe8e4dc}, {0x2e4a7a, 0xe8e4dc}, {0x2e6a4a, 0xe8e4dc}, {0x2e3032, 0xe0902a}}, 4},
    {Reception, {{0x6b4a33, 0xd8d6d0}, {0xb8a586, 0x4a3a30}, {0x3a3c40, 0xb4aa96}, {0x8a7a62, 0x3a3c40}}, 4},
    {Seats, {{0x3e4c62, 0x8a8f8c}, {0x5a5e60, 0x2e3032}, {0x6e2e34, 0x8a8f8c}, {0x2e6468, 0x8a8f8c}}, 4},
    {Divider, {{0x7a8894, 0xb4b8ba}, {0x6a7a62, 0xb4b8ba}, {0x8a7a6a, 0xb4b8ba}}, 3},
    {Teller, {{0xb0a48c, 0xd8d6d0}, {0x8a8f8c, 0xe4e2dc}}, 2},
    {Flag, {{0x2e6a4a, 0xe0c050}, {0x2e4a7a, 0xf2f1ec}, {0xa83a32, 0xf2f1ec}}, 3},
    {Archive, {{0x6a7072}, {0x8c908e}, {0x4a5a52}}, 3},
    {Mailboxes, {{0xb4b8ba, 0x5a5e60}, {0xb8964a, 0x5a4a2a}, {0x4a4c50, 0xb4b8ba}}, 3},
    {PoolTable, {{0x2e6a4a, 0x5a3a26}, {0x2e4a6a, 0x2e2a28}, {0x7a2e34, 0x5a3a26}}, 3},
    {Lounger, {{0xe8e4dc, 0x8a8f8c}, {0x5a7896, 0xe8e4dc}, {0xd8b070, 0x6b4a33}}, 3},
    // Cars: body, and the second colour of nothing. The shape comes from the same number (see below).
    {Car, {{0x9a9ea2}, {0x26282c}, {0xe4e4e0}, {0x7a2024}, {0x24405e}, {0x4a5a48}, {0x6e7276}, {0xb08a3a}}, 8},
    {Motorcycle, {{0xa83a32}, {0x26282c}, {0x2e4a7a}, {0xd8a030}}, 4},
    {Stripe, {{0xe4e2dc}, {0xe0b030}, {0x2e5a9a}, {0xb8382e}}, 4},
    {Transformer, {{0x6a7a70}, {0x8a8f8c}}, 2},
    {Generator, {{0xc8a030}, {0x3a6a4a}, {0xb8bcba}}, 3},
    {Tank, {{0x3a6a8a}, {0xb8bcbc}, {0xc8c4b4}}, 3},
    {Lockers, {{0x5a7896}, {0x8c908e}, {0x5a6a5a}, {0x8a5a42}}, 4},
    {Drum, {{0x2e5a7a}, {0x8a3a2a}, {0x3a5a3a}, {0x5a5e60}}, 4},
    {Barrow, {{0x3a7a4a}, {0xb8382e}, {0x2e5a7a}}, 3},
    {PortableToilet, {{0x2e6a8a, white}, {0x3a7a5a, white}, {0xb85a2a, white}}, 3},
    {AirUnit, {{0xc8ccca}, {0xb0aa9a}}, 2},
};
// A wheel or a dial across the depth c and the height y, along x (side) or along z.
void disc(Builder &b, float c, float y, float r, float from, float to, unsigned color, Finish m, bool side) {
    const int n = r > 15 ? 20 : 14;
    side ? tube(b, {from, y, c}, {to, y, c}, r, r, n, color, m) : dial(b, c, y, r, from, to, color, m, n);
}
// The wheel of a bicycle: a tyre and a few spokes.
void hoop(Builder &b, float x, float c, float y, float r) {
    for (int i = 0; i < 16; ++i) {
        const float a = i * PI / 8, e = a + PI / 8;
        tube(b, {x, y + sinf(a) * r, c + cosf(a) * r}, {x, y + sinf(e) * r, c + cosf(e) * r}, 1.5f, 1.5f, 4, black, Iron);
        if (i % 2)
            tube(b, {x, y, c}, {x, y + sinf(a) * r, c + cosf(a) * r}, .3f, .3f, 4, 0x9a9ea0, Brushed);
    }
    tube(b, {x - 3, y, c}, {x + 3, y, c}, 2, 2, 8, 0x9a9ea0, Brushed);
}
const Set *setOf(int kind) {
    for (const Set &s : sets)
        if (s.kind == kind)
            return &s;
    return nullptr;
}
// A monitor on its foot, seen from the front.
void monitor(Builder &b, float x, float z, float y, float w = 54) {
    b.box(x - 10, z - 6, x + 10, z + 8, y, y + 1.5f, black, Metal);
    b.box(x - 2, z - 2, x + 2, z, y, y + 14, black, Metal);
    b.box(x - w / 2, z, x + w / 2, z + 3, y + 10, y + 42, black, Metal);
    b.box(x - w / 2 + 1.5f, z + 3, x + w / 2 - 1.5f, z + 3.5f, y + 11.5f, y + 40.5f, b.seed % 4 ? screen : 0x2a4a6a, Glaze);
}
void papers(Builder &b, float x, float z, float y, unsigned salt) {
    const float skew = float(hash(b.seed + salt) % 5);
    b.box(x, z, x + 21, z + 29, y, y + 1 + skew, paper);
    b.box(x + 2 + skew, z + 3, x + 22 + skew, z + 31, y + 1 + skew, y + 1.6f + skew, white);
}
// A car in slices along its length: a point of the outline every few centimetres, joined by sloped tops.
void car(Builder &b, int shape) {
    const float W = b.W;
    const unsigned body = b.resolve(Main);
    // 0 sedan, 1 hatchback, 2 SUV, 3 pickup. z of the windscreen foot, roof start, roof end, rear glass foot.
    struct Outline {
        float hood, roof, trunk, a, bb, c, d;
    };
    static constexpr Outline outlines[] = {{92, 143, 100, 300, 240, 120, 70}, {92, 148, 104, 310, 250, 70, 22},
                                           {104, 170, 116, 310, 262, 60, 24}, {104, 168, 74, 310, 262, 176, 160}};
    const Outline o = outlines[shape];
    const float nose = 432, tail = 8, floorY = 26, belt = o.hood + 4;
    // Wheels first: dark arches show around them.
    for (float z : {84.f, 348.f})
        for (float x : {2.f, W - 22}) {
            disc(b, z, 32, 32, x, x + 20, rubber, Cement, true);
            disc(b, z, 32, 19, x + 19, x + 21, 0xa8acae, Metal, true);
        }
    b.box(8, tail + 4, W - 8, nose - 4, floorY - 6, floorY + 8, black);                 // Underside.
    for (auto [from, to] : {std::pair<float, float>{tail, 46}, {122, 310}, {386, nose}}) // Sides between the wheels.
        b.box(3, from, W - 3, to, floorY, 72, body, Enamel);
    b.box(3, tail, W - 3, nose, 66, o.trunk - 12, body, Enamel);
    // Hood, sloping to the nose. Boot or load bed.
    b.slope(5, o.a - 6, W - 5, nose - 4, 60, o.hood, o.hood - 16, body, Enamel);
    if (shape == 3) {
        b.box(5, tail, W - 5, o.c, 60, 74, 0x2a2c2e, Cement);
        for (float x : {5.f, W - 13})
            b.box(x, tail, x + 8, o.c, 60, 98, body, Enamel);
        b.box(5, tail, W - 5, tail + 6, 60, 98, body, Enamel);
        if (b.seed % 3 == 0)
            b.box(40, 60, 100, 120, 74, 108, cardboard, Cloth);
    } else
        b.slope(5, tail, W - 5, o.d + 14, 60, o.trunk - 4, o.trunk, body, Enamel);
    // Cabin: glass all around, with body-coloured pillars and roof.
    b.box(10, o.d, W - 10, o.a, 70, belt, body, Enamel);
    b.slope(14, o.bb - 2, W - 14, o.a - 4, belt - 6, o.roof - 4, belt + 2, glassTone, Glaze); // Windscreen.
    b.slope(14, o.d + 4, W - 14, o.c + 2, belt - 6, belt + 2, o.roof - 4, glassTone, Glaze);  // Rear window.
    b.box(12, o.c, W - 12, o.bb, belt, o.roof - 5, glassTone, Glaze);
    for (float z : {o.c, (o.c + o.bb) / 2 - 4, o.bb - 6})
        b.box(11, z, W - 11, z + 6, belt, o.roof - 4, body, Enamel);
    b.box(12, o.c - 2, W - 12, o.bb + 2, o.roof - 6, o.roof, body, Enamel);
    if (shape == 2)
        for (float x : {18.f, W - 22})
            b.box(x, o.c + 10, x + 4, o.bb - 10, o.roof + 2, o.roof + 5, black, Metal);
    // Bumpers, lights, plate, grille, mirrors and handles.
    b.box(2, nose - 6, W - 2, nose + 2, floorY, 52, shape >= 2 ? 0x2a2c2e : body, Enamel);
    b.box(2, tail - 4, W - 2, tail + 4, floorY, 52, shape >= 2 ? 0x2a2c2e : body, Enamel);
    b.box(46, nose - 2, W - 46, nose + 3, 54, 70, black, Metal);
    for (float x : {8.f, W - 40}) {
        b.box(x, nose - 3, x + 32, nose + 2.5f, 58, 71, 0xe8ecec, Porcelain);
        b.box(x, tail - 3, x + 32, tail + 1, 62, 76, 0x9a2420, Glaze);
    }
    b.box(W / 2 - 20, nose + 2, W / 2 + 20, nose + 3.5f, 38, 49, white);
    b.box(W / 2 - 20, tail - 5, W / 2 + 20, tail - 4, 38, 49, white);
    for (float x : {-6.f, W - 6})
        b.box(x, o.a - 26, x + 12, o.a - 16, belt + 1, belt + 13, body, Enamel);
    for (float z : {150.f, 236.f})
        b.box(W - 4, z, W - 1.5f, z + 16, 78, 81, steel, Metal);
}
void bricks(Builder &b, float x0, float z0, float x1, float z1, float y0, int rows) {
    for (int r = 0; r < rows; ++r) {
        const float y = y0 + r * 13, in = r % 2 ? 1.5f : 0;
        b.box(x0 + in, z0 + in, x1 - in, z1 - in, y, y + 12.2f, shade(0xa86d52, .9f + (hash(b.seed + r) % 5) * .05f), Brick);
    }
}
void pallet(Builder &b, float W, float D) {
    for (float z : {0.f, D / 2 - 5, D - 10})
        b.box(0, z, W, z + 10, 0, 9, 0x8a6a42, Grain);
    b.box(0, 0, W, D, 9, 12, 0x9a7a52, Grain);
}
} // namespace

Variant cityColors(int kind, int style) {
    const Set *s = setOf(kind);
    return s ? s->variants[style % s->count] : Variant{catalog[kind].color};
}
bool cityModel(Builder &b, int kind) {
    const float W = b.W, D = b.D;
    const unsigned seed = b.seed;
    if (officeModel(b, kind))
        return true;
    switch (kind) {
    case BikeRack:
        for (float x : {4.f, W - 8})
            b.box(x, 0, x + 4, D, 0, 4, steel, Metal);
        for (int i = 0; i < 5; ++i)
            b.box(10 + i * 38, 26, 13 + i * 38, 30, 0, 60, steel, Metal), b.box(20 + i * 38, 26, 23 + i * 38, 30, 0, 60, steel, Metal);
        b.box(4, 27, W - 4, 29, 58, 61, steel, Metal);
        for (int i = 0; i < 4; ++i)
            if (hash(seed + i) % 3) {
                static constexpr unsigned frames[] = {0xb8382e, 0x2e5a9a, 0x3a3c40, 0x3a8a5a};
                const float x = 15 + i * 38;
                const unsigned tone = frames[hash(seed * 3 + i) % 4];
                for (float z : {4.f, 66.f}) {
                    hoop(b, x + 1.5f, z, 33, 31);
                }
                b.box(x, 6, x + 3, 62, 60, 64, tone, Enamel);
                b.box(x, 24, x + 3, 28, 34, 84, tone, Enamel);
                b.box(x, 58, x + 3, 62, 34, 92, tone, Enamel);
                b.box(x - 5, 18, x + 8, 34, 84, 90, black, Cloth);
                b.box(x - 18, 58, x + 21, 61, 92, 95, black, Metal);
            }
        break;
    // ---- Garages ----
    case Car: {
        // The shape by where it stands, so every colour comes in every shape.
        car(b, int(seed / 7 % 8) < 3 ? 0 : seed / 7 % 8 < 5 ? 1 : seed / 7 % 8 < 7 ? 2 : 3);
        break;
    }
    case Motorcycle:
        for (float z : {34.f, 176.f}) {
            disc(b, z, 31, 31, 34, 46, rubber, Cement, true);
            disc(b, z, 31, 19, 45, 47, 0x8a8f92, Metal, true);
        }
        b.box(32, 74, 48, 132, 22, 56, 0x5a5e62, Metal);
        b.box(26, 86, 54, 116, 30, 50, 0x3a3c40, Metal);
        b.slope(30, 26, 50, 92, 58, 78, 72, black, Cloth);
        b.slope(28, 90, 52, 138, 58, 80, 92, Main, Enamel);
        b.box(36, 132, 44, 172, 48, 56, 0x8a8f92, Metal);
        b.box(37, 150, 43, 158, 30, 98, steel, Metal);
        b.box(4, 146, 76, 151, 98, 102, black, Metal);
        b.box(32, 156, 48, 168, 82, 98, 0xe8ecec, Porcelain);
        b.box(28, 158, 52, 200, 62, 66, Main, Enamel);
        b.box(48, 20, 54, 110, 24, 31, steel, Metal);
        b.box(30, 14, 50, 30, 62, 74, Main, Enamel);
        b.box(34, 10, 46, 14, 64, 72, 0x9a2420, Glaze);
        break;
    case Barrier:
        b.box(0, 0, 30, 30, 0, 100, yellow, Enamel);
        b.box(-1, -1, 31, 31, 100, 104, black, Metal);
        b.box(10, 30, 20, 30.6f, 70, 84, red, Indicator);
        for (int i = 0; i < 9; ++i)
            b.box(30 + i * 32, 12, 30 + (i + 1) * 32, 18, 86, 96, i % 2 ? red : white, Enamel);
        b.box(W - 8, 11, W - 2, 19, 0, 86, 0x5a5e62, Metal);
        break;
    case Cone:
        block(b, 2, 2, W - 2, D - 2, 0, 4, 1.2f, 0x2a2c2e, Iron);
        drum(b, 20, 20, 4, 7, 14, 12, orangePaint, Plain, 0, 20), drum(b, 20, 20, 7, 26, 11.6f, 9, orangePaint, Plain, 0, 20), drum(b, 20, 20, 26, 42, 9, 6.6f, 0xd8d4c8, Plain, 0, 20);
        drum(b, 20, 20, 42, 66, 6.6f, 3.2f, orangePaint, Plain, 0, 20), drum(b, 20, 20, 66, 70, 3.2f, 2.4f, orangePaint, Plain, 0x3a2a20, 16);
        break;
    case Bollard:
        drum(b, 10, 10, 0, 2, 9.6f, 9, 0x4a4c50, Worn, 0, 16);
        for (int i = 0; i < 4; ++i)
            drum(b, 10, 10, 2 + i * 21.f, 23 + i * 21.f, 6.8f, 6.8f, i % 2 ? black : 0xc09a34, Worn, 0, 16);
        drum(b, 10, 10, 86, 90, 6.8f, 2.6f, 0xc09a34, Worn, 0, 16);
        break;
    case Shutter: // Roller door, down.
        for (int i = 0; i < 24; ++i) {
            const float y = i * 10;
            b.box(6, i % 2 ? 7 : 8, W - 6, i % 2 ? 13 : 12, y, y + 10, i % 2 ? 0xa4a8aa : 0x94989a, Metal);
        }
        b.box(0, 2, W, D - 2, 238, 270, 0x7a7e80, Metal);
        for (float x : {0.f, W - 8})
            b.box(x, 2, x + 8, D - 2, 0, 238, 0x5a5e60, Metal);
        b.box(W / 2 - 14, 13, W / 2 + 14, 15, 12, 16, black, Metal);
        break;
    case Stripe:
        b.box(0, 0, W, D, 0, .6f, Main);
        break;
    // ---- Technical rooms ----
    case Transformer:
        b.box(10, 10, W - 10, D - 10, 0, 14, 0x4a4c50, Metal);
        b.box(36, 26, W - 36, D - 26, 14, 158, Main, Enamel);
        b.box(30, 20, W - 30, D - 20, 158, 166, shade(b.resolve(Main), .85f), Metal);
        for (int i = 0; i < 9; ++i) { // Cooling fins on every side.
            const float x = 42 + i * 16;
            b.box(x, D - 26, x + 4, D - 4, 26, 146, shade(b.resolve(Main), .92f), Enamel);
            b.box(x, 4, x + 4, 26, 26, 146, shade(b.resolve(Main), .92f), Enamel);
        }
        for (int i = 0; i < 5; ++i) {
            const float z = 34 + i * 20;
            b.box(W - 36, z, W - 12, z + 4, 26, 146, shade(b.resolve(Main), .92f), Enamel);
            b.box(12, z, 36, z + 4, 26, 146, shade(b.resolve(Main), .92f), Enamel);
        }
        for (float x : {64.f, 110.f, 156.f}) { // Ceramic insulators with their caps.
            for (int k = 0; k < 4; ++k)
                b.round(x - (k % 2 ? 6 : 9), 60 - (k % 2 ? 6 : 9), x + (k % 2 ? 6 : 9), 60 + (k % 2 ? 6 : 9), 166 + k * 11, 177 + k * 11, 0x7a3a26, Porcelain);
            b.round(x - 3, 57, x + 3, 63, 210, 220, 0xb87a4a, Metal);
        }
        b.round(150, 88, 190, 128, 166, 196, Main, Metal); // Oil tank.
        b.box(96, D - 26, 124, D - 3, 96, 120, yellow, Enamel);
        b.box(107, D - 3, 113, D - 2.4f, 99, 117, black);
        break;
    case Switchgear:
        b.box(0, 0, W, D - 3, 6, 206, 0xb8bab6, Enamel);
        b.box(2, 2, W - 2, D - 6, 0, 6, dark);
        b.box(0, 0, W, D - 2, 206, 210, 0x9a9c98, Metal);
        b.box(2, D - 3, W - 2, D - 1, 8, 204, 0xc4c6c2, Enamel);
        b.box(8, D - 1, W - 8, D - .4f, 150, 196, 0x3a3c40, Metal);
        for (int i = 0; i < 3; ++i) {
            disc(b, 20 + i * 20, 180, 8, D - .4f, D, white, Porcelain, false);
            b.box(19.5f + i * 20, D, 20.5f + i * 20, D + .3f, 179, 187, black);
            b.box(16 + i * 20, D - .4f, 24 + i * 20, D + .4f, 156, 163, i == 0 ? 0xe04a3a : i == 1 ? 0xf0b030 : 0x5ad07a, Indicator);
        }
        for (int r = 0; r < 3; ++r)
            for (int k = 0; k < 2; ++k)
                b.box(12 + k * 32, D - 1, 36 + k * 32, D + 1, 92 + r * 18, 104 + r * 18, black, Metal),
                    b.box(20 + k * 32, D + 1, 28 + k * 32, D + 3, 95 + r * 18, 101 + r * 18, hash(seed + r * 2 + k) % 6 ? 0x3a5a3a : red, Metal);
        b.box(W - 10, D - 1, W - 6, D + 3, 60, 84, steel, Metal);
        b.box(26, D - 1, 54, D - .3f, 50, 74, yellow);
        b.box(38, D - .3f, 42, D, 54, 71, black);
        for (float y : {16.f, 22.f, 28.f, 34.f})
            b.box(14, D - 1, W - 14, D - .4f, y, y + 3, dark);
        break;
    case Generator:
        b.box(0, 6, W, D - 6, 0, 22, 0x2e3032, Metal);
        b.box(6, 10, W - 6, D - 10, 22, 152, Main, Enamel);
        b.box(4, 8, W - 4, D - 8, 152, 158, shade(b.resolve(Main), .85f), Metal);
        for (int i = 0; i < 9; ++i) // Air intakes.
            b.box(20, D - 10, 104, D - 9, 40 + i * 11, 46 + i * 11, dark);
        for (int k = 0; k < 2; ++k) {
            b.box(122 + k * 62, D - 10, 180 + k * 62, D - 8.5f, 30, 144, shade(b.resolve(Main), 1.1f), Enamel);
            b.box(172 + k * 62, D - 8.5f, 176 + k * 62, D - 6, 80, 96, black, Metal);
        }
        b.box(258, D - 10, 304, D - 8, 84, 138, 0x3a3c40, Metal);
        b.box(264, D - 8, 284, D - 7.4f, 112, 130, 0x3a8a6a, Indicator);
        b.box(290, D - 8, 298, D - 7, 116, 124, red, Metal);
        b.round(40, 50, 62, 72, 158, 178, 0x5a4a40, Metal); // Exhaust.
        b.round(44, 54, 58, 68, 178, 180, black);
        b.box(W - 6, 40, W - 2, 90, 60, 130, dark);
        break;
    case Pump:
        b.box(0, 4, W, D - 4, 0, 10, concrete, Cement);
        b.round(8, 10, 44, 46, 10, 48, Main, Enamel);
        b.box(44, 18, 90, 42, 20, 48, Main, Enamel);
        for (int i = 0; i < 5; ++i)
            b.box(48 + i * 8, 16, 51 + i * 8, 44, 18, 50, shade(b.resolve(Main), .85f), Enamel);
        b.box(90, 26, 98, 34, 28, 40, 0x5a5e62, Metal);
        b.round(18, 20, 34, 36, 48, 90, galvanized, Metal);
        b.round(13, 15, 39, 41, 56, 60, galvanized, Metal);
        disc(b, 26, 74, 11, 38, 41, red, Metal, false);
        break;
    case Tank: {
        const unsigned c = b.resolve(Main);
        const float x = W / 2;
        drum(b, x, x, 0, 12, 94, 94, concrete, Cement, 0, 28), drum(b, x, x, 12, 214, 95, 95, c, Worn, 0, 28);
        for (float y : {60.f, 120.f, 180.f})
            drum(b, x, x, y, y + 4, 96.6f, 96.6f, shade(c, .84f), Worn, 0, 28);
        drum(b, x, x, 214, 230, 95, 62, shade(c, 1.04f), Worn, 0, 28), drum(b, x, x, 230, 234, 62, 34, shade(c, 1.06f), Worn, 0, 28), drum(b, x, x, 234, 240, 20, 19, shade(c, .8f), Worn, 0, 18);
        for (float u : {150.f, 176.f}) // Ladder.
            tube(b, {u, 6, D - 16}, {u, 226, D - 16}, 2, 2, 8, galvanized, Brushed);
        for (int i = 0; i < 9; ++i)
            tube(b, {150, 18 + i * 24.f, D - 16}, {176, 18 + i * 24.f, D - 16}, 1.4f, 1.4f, 6, galvanized, Brushed);
        tube(b, {60, 24, D - 22}, {60, 24, D - 2}, 6, 6, 14, galvanized, Brushed), tube(b, {60, 24, D - 6}, {60, 24, D - 3}, 9, 9, 16, galvanized, Brushed), dial(b, 60, 40, 7, D - 8, D - 6, red, Enamel, 14), tube(b, {60, 24, D - 8}, {60, 40, D - 7}, 1.4f, 1.4f, 6, galvanized, Brushed);
        break;
    }
    case Pipes: {
        static constexpr unsigned tones[] = {0x3a7a4a, 0xb02a22, 0x3a6a9a, 0xa8acae};
        for (int i = 0; i < 4; ++i) {
            const float y = 40 + i * 44, r = i % 2 ? 5 : 7;
            const unsigned tone = tones[(seed + i) % 4];
            b.box(0, 9 - r, W, 9 + r, y, y + 2 * r, tone, Enamel);
            for (float x : {30.f, W - 40})
                b.box(x, 8 - r - 1, x + 6, 10 + r + 1, y - 1.5f, y + 2 * r + 1.5f, shade(tone, .8f), Metal);
        }
        for (float x : {12.f, W - 16})
            b.box(x, 0, x + 4, 5, 0, 226, 0x5a5e62, Metal);
        b.round(W / 2 - 6, 4, W / 2 + 6, 16, 0, 230, galvanized, Metal);
        disc(b, W / 2, 62, 12, 17, 19, red, Metal, false);
        break;
    }
    case AirUnit:
        b.box(4, 4, W - 4, D - 4, 0, 12, 0x5a5e60, Metal);
        b.box(0, 0, W, D, 12, 146, Main, Enamel);
        for (int i = 0; i < 10; ++i)
            b.box(6, D, W - 6, D + .8f, 24 + i * 11, 30 + i * 11, 0x5a5e62, Metal);
        for (int i = 0; i < 7; ++i)
            b.box(W, 10, W + .8f, D - 10, 24 + i * 15, 30 + i * 15, 0x6a6e72, Metal);
        for (float x : {50.f, 150.f}) {
            b.round(x - 44, 16, x + 44, D - 16, 146, 156, 0x4a4c50, Metal);
            b.round(x - 38, 22, x + 38, D - 22, 156, 156.6f, black);
            b.box(x - 36, D / 2 - 6, x + 36, D / 2 + 6, 156.6f, 158, 0x8a8f92, Metal);
            b.box(x - 6, 24, x + 6, D - 24, 156.6f, 158, 0x8a8f92, Metal);
            b.round(x - 8, D / 2 - 8, x + 8, D / 2 + 8, 158, 160, 0x6a6e72, Metal);
        }
        break;
    // ---- Building sites ----
    case Scaffold:
        for (float x : {0.f, W - 5})
            for (float z : {0.f, D - 5})
                b.round(x, z, x + 5, z + 5, 0, 250, 0xb4b8ba, Metal);
        for (float y : {60.f, 120.f, 190.f, 245.f}) {
            for (float z : {1.f, D - 4})
                b.box(0, z, W, z + 3, y, y + 3, 0xb4b8ba, Metal);
            for (float x : {1.f, W - 4})
                b.box(x, 0, x + 3, D, y, y + 3, 0xb4b8ba, Metal);
        }
        for (int i = 0; i < 4; ++i)
            b.box(6, 7 + i * 22, W - 6, 27 + i * 22, 193, 197, 0xb0884e, Grain);
        for (int i = 0; i < 6; ++i)
            b.box(W - 34, D - 4, W - 6, D - 1, 14 + i * 30, 17 + i * 30, 0xb4b8ba, Metal);
        break;
    case Bricks:
        pallet(b, W, D);
        bricks(b, 4, 4, W - 4, D - 4, 12, 4 + seed % 3);
        if (seed % 2)
            b.box(20, 20, 40, 30, 12 + (4 + seed % 3) * 13, 21 + (4 + seed % 3) * 13, 0xa86d52, Brick);
        break;
    case CementBags:
        pallet(b, W, D);
        for (int r = 0; r < 4; ++r)
            for (int k = 0; k < 2; ++k)
                if (r < 3 || (seed >> k) % 2) {
                    const float x = 4 + k * 47 + r % 2, z = 5 + r % 2 * 2;
                    b.box(x, z, x + 44, z + 68, 12 + r * 14, 25 + r * 14, r % 2 ? 0xc0baac : 0xb4ae9e, Cloth);
                    b.box(x + 10, z + 68, x + 34, z + 68.6f, 15 + r * 14, 22 + r * 14, 0x3a5a7a);
                }
        break;
    case Rebar:
        for (float x : {60.f, W - 70})
            b.box(x, 0, x + 10, D, 0, 8, 0x8a6a42, Grain);
        for (int i = 0; i < 9; ++i) {
            const float z = 4 + i * 3.8f, y = 8 + (i * 5) % 9;
            b.box(hash(seed + i) % 20, z, W - hash(seed + i + 40) % 20, z + 2.4f, y, y + 2.4f, i % 3 ? 0x7a4a36 : 0x5a4a44, Metal);
        }
        break;
    case Mixer: {
        for (float x : {12.f, 80.f})
            disc(b, 104, 20, 20, x, x + 8, rubber, Cement, true);
        b.box(18, 20, 24, 110, 18, 24, 0x3a3c40, Metal);
        b.box(76, 20, 82, 110, 18, 24, 0x3a3c40, Metal);
        for (float x : {18.f, 76.f})
            b.box(x, 56, x + 6, 66, 0, 84, 0x3a3c40, Metal);
        b.round(20, 24, 80, 92, 46, 84, orangePaint, Enamel);
        b.round(24, 30, 76, 86, 84, 106, orangePaint, Enamel);
        b.round(30, 38, 70, 78, 106, 126, shade(orangePaint, .85f), Enamel);
        b.round(34, 42, 66, 74, 126, 126.5f, 0x4a4844, Cement);
        disc(b, 58, 74, 24, 84, 87, 0x3a3c40, Metal, true);
        b.box(26, 96, 72, 124, 24, 52, 0x5a5e62, Enamel);
        break;
    }
    case Barrow: {
        const unsigned c = b.resolve(Main);
        tube(b, {31, 17, 124}, {39, 17, 124}, 17, 17, 18, rubber, Iron), tube(b, {30, 17, 124}, {40, 17, 124}, 9, 9, 14, galvanized, Worn);
        for (float x : {15.f, 55.f}) {
            tube(b, {x, 52, 0}, {x, 34, 54}, 1.9f, 1.9f, 8, galvanized, Worn), tube(b, {x, 34, 54}, {x < 35 ? 29.f : 41.f, 17, 126}, 1.9f, 1.9f, 8, galvanized, Worn);
            tube(b, {x, 53, -1}, {x, 48, 12}, 2.5f, 2.5f, 8, black), tube(b, {x, 38, 38}, {x, 0, 32}, 1.7f, 1.7f, 8, galvanized, Worn);
        }
        Ground up[12], in[12], low[12], fill[12];
        softRing(low, 14, 34, 56, 98, 0, 8), softRing(up, 4, 24, 66, 114, 0, 12), softRing(in, 4, 24, 66, 114, 1.6f, 11), softRing(fill, 4, 24, 66, 114, 4, 10);
        loft(b, low, up, 12, 36, 61, shade(c, .84f), Worn, c, false), rim(b, up, in, 12, 61, shade(c, 1.1f), Worn), hollow(b, in, fill, 12, 61, 54, shade(c, .8f), Worn);
        const unsigned load = seed % 2 ? 0x9a968c : 0xb89e70;
        taper(b, 10, 32, 60, 106, 54, 58, 0, 6, load, Iron, 0, false), taper(b, 16, 38, 54, 100, 58, 64, 0, 14, shade(load, 1.05f), Iron);
        break;
    }
    case SandPile: {
        const unsigned tone = seed % 3 ? 0xb89e70 : 0x918d84; // Sand or gravel.
        constexpr int n = 20;
        static constexpr float y[] = {0, 10, 28, 50, 66, 74}, in[] = {0, 10, 32, 58, 78, 92};
        Ground r[6][n];
        for (int i = 0; i < 6; ++i)
            for (int k = 0; k < n; ++k) {
                const float a = (k + .5f) * 2 * PI / n, u = (W / 2 - in[i]) * (.93f + .07f * sinf(k * 2.4f + i * .7f + seed % 6));
                r[i][k] = {W / 2 + cosf(a) * u, D / 2 + sinf(a) * u};
            }
        for (int i = 0; i < 5; ++i)
            loft(b, r[i], r[i + 1], n, y[i], y[i + 1], shade(tone, .84f + i * .05f), Iron, shade(tone, .9f + i * .05f), i == 4);
        tube(b, {130, 26, 126}, {146, 128, 146}, 1.6f, 1.6f, 8, 0x9a7a4c, Upright), b.box(140, 126, 154, 148, 128, 131, black), taper(b, 118, 118, 138, 126, 20, 44, 0, 1, 0x7a7e80, Worn); // A shovel stuck in it.
        break;
    }
    case Plywood:
        for (float x : {30.f, W - 40})
            b.box(x, 0, x + 10, D, 0, 10, 0x8a6a42, Grain);
        for (int i = 0; i < 8; ++i)
            b.box(hash(seed + i) % 5, hash(seed + i + 20) % 4, W - hash(seed + i + 50) % 5, D - 2, 10 + i * 6, 15.2f + i * 6, i % 2 ? 0xb8905a : 0xa8804a, Grain);
        break;
    case SafetyRail: {
        const int posts = std::max(1, int(lroundf(b.realW / 100)));
        for (int i = 0; i <= posts; ++i) {
            const float x = std::clamp(i * W / posts, 0.f, W - 5);
            b.box(x, 2, x + 5, 8, 0, 110, yellow, Enamel);
        }
        for (float y : {8.f, 54.f, 102.f})
            b.box(0, 3.5f, W, 6.5f, y, y + 6, y < 20 ? 0xb0884e : yellow, y < 20 ? Grain : Enamel);
        b.box(0, 4.5f, W, 5.2f, 16, 100, orangePaint, Cloth); // Net.
        break;
    }
    case PortableToilet:
        b.box(0, 0, W, D, 0, 8, 0x3a3c40, Cement);
        b.box(2, 2, W - 2, D - 3, 8, 212, Main, Enamel);
        b.box(0, 0, W, D, 212, 222, Second, Enamel);
        b.box(14, 14, W - 14, D - 14, 222, 230, Second, Enamel);
        b.box(16, D - 3, W - 16, D - 1, 12, 204, shade(b.resolve(Main), 1.15f), Enamel);
        b.box(24, D - 1, W - 24, D, 180, 196, dark);
        b.box(74, D - 1, 82, D + 2, 100, 112, black, Metal);
        b.box(42, D - 1, 68, D - .4f, 130, 156, white);
        break;
    case Prop:
        b.box(0, 0, 20, 20, 0, 2, 0xb0503a, Metal);
        b.round(7, 7, 13, 13, 2, 150, 0xb0503a, Metal);
        b.round(5.5f, 5.5f, 14.5f, 14.5f, 146, 156, galvanized, Metal);
        b.round(8, 8, 12, 12, 156, 264, galvanized, Metal);
        b.box(0, 0, 20, 20, 264, 270, 0x9a7a52, Grain);
        break;
    case Drum: {
        const unsigned c = shade(b.resolve(Main), .95f);
        for (int i = 0; i < 3; ++i) // Steel with two hoops pressed in it.
            drum(b, 30, 30, 2 + i * 29.f, 29 + i * 29.f, 27.4f, 27.4f, c, Worn, 0, 22), drum(b, 30, 30, 29 + i * 29.f, 31 + i * 29.f, i == 2 ? 27.4f : 28.8f, i == 2 ? 27.4f : 28.8f, shade(c, .85f), Worn, 0, 22);
        drum(b, 30, 30, 0, 2.4f, 28.6f, 28.6f, shade(c, .7f), Worn, 0, 22), drum(b, 30, 30, 86, 90, 28.8f, 28.4f, shade(c, .9f), Worn, 0, 22), drum(b, 30, 30, 90, 90.1f, 26, 26, shade(c, .7f), Worn, 0, 20);
        drum(b, 42, 20, 90, 91.6f, 3.4f, 3.2f, galvanized, Brushed, 0, 10), drum(b, 18, 38, 90, 91.2f, 2, 2, galvanized, Brushed, 0, 8);
        flat(b, 22, 38, 38, 54, 58, 0xc8b04a), flat(b, 24, 36, 40, 44, 58.1f, black), flat(b, 24, 36, 47, 52, 58.1f, 0x8a3a28);
        break;
    }
    case PipeStack:
        for (int r = 0; r < 3; ++r)
            for (int i = 0; i < 5 - r; ++i) {
                const float z = 8 + r * 7 + i * 14, y = 7 + r * 13;
                disc(b, z, y, 7, 4, W - 4 - hash(seed + r * 5 + i) % 14, r == 1 ? 0xc8ccca : 0xb8bcbc, Enamel, true);
                disc(b, z, y, 5, W - 4, W - 3.5f, dark, Plain, true);
            }
        break;
    case Mast: { // Lattice of a crane or of an aerial.
        for (float x : {10.f, W - 22})
            for (float z : {10.f, D - 22})
                b.box(x, z, x + 12, z + 12, 0, 270, yellow, Enamel);
        for (int i = 0; i < 6; ++i) {
            const float y = 20 + i * 44;
            for (float z : {13.f, D - 19})
                b.box(22, z, W - 22, z + 6, y, y + 6, yellow, Enamel);
            for (float x : {13.f, W - 19})
                b.box(x, 22, x + 6, D - 22, y, y + 6, yellow, Enamel);
            const float t = i % 2 ? 1.f : 0.f;
            Ground r[] = {{22, D - 17}, {W - 22, D - 17}, {W - 22, D - 13}, {22, D - 13}};
            float lo[] = {y + 44 * t, y + 44 * (1 - t), y + 44 * (1 - t), y + 44 * t}, hi[] = {lo[0] + 6, lo[1] + 6, lo[2] + 6, lo[3] + 6};
            b.shape(r, 4, lo, hi, yellow, Enamel);
        }
        b.box(0, 0, W, D, 0, 14, concrete, Cement);
        break;
    }
    case RebarColumn: // Poured to the waist, with the bars waiting for the rest.
        b.box(0, 0, W, D, 0, 118, concrete, Cement);
        for (float x : {8.f, 28.f, 48.f})
            for (float z : {8.f, 28.f, 48.f})
                if (x != 28 || z != 28)
                    b.box(x, z, x + 3, z + 3, 118, 188 + hash(seed + int(x + z)) % 14, 0x7a4a36, Metal);
        for (float y : {132.f, 152.f, 172.f})
            for (auto [x0, z0, x1, z1] : {std::array<float, 4>{6, 6, 53, 8}, {6, 51, 53, 53}, {6, 8, 8, 51}, {51, 8, 53, 51}})
                b.box(x0, z0, x1, z1, y, y + 2, 0x6a4234, Metal);
        break;
    // ---- Roofs ----
    case Parapet:
        b.box(0, 0, W, D, 0, 102, 0xa8a8a2, Cement);
        b.box(0, -2, W, D + 2, 102, 110, 0xc4c4be, Stone);
        break;
    case SolarPanel:
        for (float x : {20.f, W - 26}) {
            b.box(x, 12, x + 6, 18, 0, 92, galvanized, Metal);
            b.box(x, D - 20, x + 6, D - 14, 0, 34, galvanized, Metal);
        }
        b.slope(0, 4, W, D - 4, 26, 106, 38, 0x8a8f92, Metal);
        for (int i = 0; i < 4; ++i)
            for (int k = 0; k < 2; ++k) {
                const float x = 4 + i * 49, z = 8 + k * 48, fall = (106 - 38) / (D - 8);
                b.slope(x, z, x + 45, z + 44, 60, 107 - (z - 4) * fall, 107 - (z + 40) * fall, 0x1e2a44, Glaze);
            }
        break;
    case Pool:
        b.box(0, 0, W, 25, 0, 30, 0xd8d2c0, Stone);
        b.box(0, D - 25, W, D, 0, 30, 0xd8d2c0, Stone);
        b.box(0, 25, 25, D - 25, 0, 30, 0xd8d2c0, Stone);
        b.box(W - 25, 25, W, D - 25, 0, 30, 0xd8d2c0, Stone);
        b.box(25, 25, W - 25, D - 25, 0, 20, 0x4aa8c0, Mirror);
        for (float x : {W - 90, W - 60})
            b.box(x, D - 30, x + 4, D - 4, 30, 74, steel, Metal), b.box(x, D - 34, x + 4, D - 30, 14, 74, steel, Metal);
        break;
    case Dish:
        b.round(40, 40, 80, 80, 0, 10, 0x5a5e60, Metal);
        b.round(54, 54, 66, 66, 10, 90, galvanized, Metal);
        for (int i = 0; i < 4; ++i) {
            const float r = 24 + i * 11;
            b.round(60 - r, 56 - r * .8f, 60 + r, 56 + r * .8f, 90 + i * 9, 100 + i * 9, i == 3 ? 0xe0e2e2 : 0xd0d4d6, Enamel);
        }
        b.round(18, 20, 102, 92, 126, 126.4f, 0xb8bcbe, Enamel);
        b.round(57, 53, 63, 59, 126, 160, galvanized, Metal);
        b.round(53, 49, 67, 63, 160, 170, 0x3a3c40, Metal);
        break;
    case StoreySign: {
        // Seven strokes per digit: top, upper right, lower right, bottom, lower left, upper left, middle.
        static constexpr unsigned char strokes[] = {63, 6, 91, 79, 102, 109, 125, 7, 127, 111, 124, 56}; // 0 to 9, b, L.
        const int height = int(b.o.visual & 255) - 3;
        int signs[2] = {height < 0 ? 10 : height / 10, abs(height) % 10}, count = height < 0 || height > 9 ? 2 : 1;
        if (count == 1)
            signs[0] = height ? height : 11;
        b.box(0, 0, W, 2, 146, 190, white, Enamel);
        b.box(1.5f, 2, W - 1.5f, 2.6f, 147.5f, 188.5f, Main, Enamel);
        for (int k = 0; k < count; ++k) {
            const float x = W / 2 - count * 10.f + k * 20 + 3, y = 154, w = 14, h = 14, t = 3.4f;
            const float box[7][4] = {{0, 2 * h - t, w, 2 * h}, {w - t, h, w, 2 * h}, {w - t, 0, w, h}, {0, 0, w, t}, {0, 0, t, h}, {0, h, t, 2 * h}, {0, h - t / 2, w, h + t / 2}};
            for (int i = 0; i < 7; ++i)
                if (strokes[signs[k]] >> i & 1)
                    b.box(x + box[i][0], 2.6f, x + box[i][2], 3.2f, y + box[i][1], y + box[i][3], white, Porcelain);
        }
        break;
    }
    case Helipad:
        b.round(0, 0, W, D, 0, .2f, yellow, Cement);
        b.round(22, 22, W - 22, D - 22, .2f, .4f, 0x4a5a50, Cement);
        b.round(92, 92, W - 92, D - 92, .4f, .6f, white, Cement);
        b.round(108, 108, W - 108, D - 108, .6f, .8f, 0x4a5a50, Cement);
        for (float x : {215.f, W - 245})
            b.box(x, 200, x + 30, D - 200, .8f, 1, white, Cement);
        b.box(245, 285, W - 245, 315, .8f, 1, white, Cement);
        break;
    default:
        return false;
    }
    return true;
}
} // namespace shapes3d
