#include "builder.h"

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
    {Reception, {{0x6b4a33, 0xd8d6d0}, {0xe4e2dc, 0x6b4a33}, {0x3a3c40, 0xb8964a}, {0x8a7a62, 0x3a3c40}}, 4},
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
const Set *setOf(int kind) {
    for (const Set &s : sets)
        if (s.kind == kind)
            return &s;
    return nullptr;
}
// A disc standing up, facing the front (z) or the side (x): wheels, fans, dials.
void disc(Builder &b, float c, float y, float r, float from, float to, unsigned color, Finish m, bool side) {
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
    switch (kind) {
    // ---- Offices ----
    case Workstation: // Its user sits in front: the screen turns to them, with a low screen behind it.
        b.box(0, 0, W, 4, 0, 118, Second, Cloth);
        b.box(0, 0, W, 4, 118, 120, steel, Metal);
        b.box(0, 4, W, D, 71, 74, Main, Enamel);
        b.box(2, 6, 6, D - 4, 0, 71, 0x8a8f8c, Metal);
        b.box(W - 44, 8, W - 3, D - 6, 3, 66, 0xb8bcba, Metal);
        b.fronts(W - 44, W - 3, D - 5, 4, 65, 1, 3, 0xc8ccca, true, Metal);
        monitor(b, W * .4f, 16, 74);
        b.box(W * .4f - 22, 42, W * .4f + 22, 56, 74, 75.5f, black, Plain);
        b.box(W * .4f + 27, 45, W * .4f + 33, 55, 74, 76.5f, black, Plain);
        if (seed % 3)
            papers(b, W - 34, 28, 74, 1);
        if (seed % 4 == 1)
            b.round(8, 40, 16, 48, 74, 84, seed % 8 > 3 ? 0xa84a2a : white, Glaze);
        if (seed % 5 == 2)
            b.box(6, 10, 22, 13, 74, 92, 0x3a2e26, Grain), b.box(7.5f, 13, 20.5f, 13.4f, 76, 90, 0xb8c0a8);
        if (seed % 3 == 0)
            b.box(W - 30, 4, W - 14, 5, 88, 104, 0xe8d870), b.box(W - 52, 4, W - 36, 5, 92, 108, 0xd8a0a0);
        break;
    case OfficeChair: // Faces the front: the back is behind.
        for (int i = 0; i < 5; ++i) {
            const float a = i * 1.2566f + .3f, x = cosf(a), z = sinf(a);
            Ground r[] = {{30 - z * 3, 30 + x * 3}, {30 + z * 3, 30 - x * 3}, {30 + x * 27 + z * 2, 30 + z * 27 - x * 2}, {30 + x * 27 - z * 2, 30 + z * 27 + x * 2}};
            float lo[] = {5, 5, 4, 4}, hi[] = {11, 11, 7, 7};
            b.shape(r, 4, lo, hi, Main, Metal);
            b.round(28 + x * 26, 28 + z * 26, 32 + x * 26, 32 + z * 26, 0, 5, black);
        }
        b.round(27, 27, 33, 33, 8, 42, steel, Metal);
        b.box(7, 9, 53, 55, 42, 50, Second, Cloth);
        b.slope(9, 11, 51, 53, 50, 52, 51, shade(b.resolve(Second), 1.12f), Cloth);
        b.box(28, 4, 32, 9, 44, 66, Main, Metal);
        b.box(8, 4, 52, 10, 58, 100, Second, Cloth);
        for (float x : {3.f, 53.f})
            b.box(x, 18, x + 4, 42, 64, 67, Main, Metal), b.box(x, 28, x + 4, 32, 46, 64, Main, Metal);
        break;
    case MeetingTable: {
        b.box(0, 0, W, D, 71, 75, Main, Grain);
        for (float x : {W * .2f, W * .8f}) {
            b.box(x - 18, D * .3f, x + 18, D * .7f, 0, 4, Second, Metal);
            b.box(x - 6, D / 2 - 12, x + 6, D / 2 + 12, 4, 71, Second, Metal);
        }
        b.box(W / 2 - 14, D / 2 - 8, W / 2 + 14, D / 2 + 8, 75, 76.5f, black, Metal);
        b.round(W / 2 - 40, D / 2 - 6, W / 2 - 28, D / 2 + 6, 75, 80, black, Metal);
        const int places = std::max(1, int(b.realW / 80));
        for (int i = 0; i < places; ++i) {
            const float x = (i + .5f) * W / places;
            if (hash(seed + i) % 2)
                papers(b, x - 10, D - 36, 75, i);
            if (hash(seed + i + 9) % 3 == 0)
                b.round(x + 14, 14, x + 21, 21, 75, 88, 0xa8c8d8, Glaze);
        }
        break;
    }
    case Whiteboard:
        b.box(0, 0, W, 3, 90, 200, 0xb4b8ba, Metal);
        b.box(3, 3, W - 3, 3.6f, 93, 197, 0xf6f6f4, Porcelain);
        for (int i = 0; i < 7; ++i) { // Something was being planned.
            const unsigned h = hash(seed + i);
            const float x = 12 + h % 90, y = 180 - i * 11, w = 20 + (h >> 8) % 60;
            b.box(x * W / 180, 3.6f, std::min(W - 8, x * W / 180 + w), 3.9f, y, y + 2, i % 3 == 0 ? red : i % 3 == 1 ? 0x2e4a7a : black);
        }
        b.box(W * .3f, 3, W * .7f, 9, 87, 89, 0xb4b8ba, Metal);
        break;
    case Copier:
        b.box(2, 2, W - 2, D - 4, 4, 88, 0xd8dadc, Enamel);
        b.box(4, 4, W - 4, D - 6, 0, 4, dark);
        for (float y : {8.f, 28.f, 48.f})
            b.box(4, D - 4, W - 4, D - 2.5f, y, y + 18, 0xc4c8ca, Enamel), b.box(W / 2 - 10, D - 2.5f, W / 2 + 10, D - 1.5f, y + 12, y + 14, dark);
        b.box(6, D - 4, W - 6, D - 3, 70, 84, 0x3a3c40);
        b.box(0, 0, W, D - 8, 88, 98, 0x4a4c50, Enamel);
        b.box(2, 2, W - 14, D - 12, 98, 108, 0xd8dadc, Enamel);
        b.slope(W - 24, D - 18, W - 2, D - 2, 88, 104, 96, black, Metal);
        b.box(W - 21, D - 14, W - 9, D - 6, 98, 101, 0x3a6a8a, Glaze);
        b.box(10, D - 24, 32, D - 10, 98, 98.8f, white);
        break;
    case FileCabinet:
        b.box(0, 0, W, D - 2, 2, 130, Main, Metal);
        b.box(2, 2, W - 2, D - 5, 0, 2, dark);
        b.fronts(0, W, D, 4, 128, 1, 4, Main, true, Metal);
        for (float y : {30.f, 61.f, 92.f, 123.f})
            b.box(W / 2 - 7, D, W / 2 + 7, D + .6f, y - 14, y - 9, white);
        if (seed % 2)
            b.box(6, 8, 42, 38, 130, 130 + 12 + seed % 12, cardboard, Cloth);
        else
            papers(b, 12, 12, 130, 3);
        break;
    case WaterCooler:
        b.box(4, 4, W - 4, D - 4, 0, 96, 0xe8eaea, Enamel);
        b.box(8, D - 4, W - 8, D - 3, 58, 88, 0x5a5e62);
        b.box(12, D - 3, 17, D + 2, 76, 81, 0x2e6aaa, Metal);
        b.box(23, D - 3, 28, D + 2, 76, 81, red, Metal);
        b.box(8, D - 6, W - 8, D + 4, 56, 59, 0xb4b8ba, Metal);
        b.round(6, 6, W - 6, D - 6, 96, 102, 0x7aa8c0, Glaze);
        b.round(5, 5, W - 5, D - 5, 102, 128, 0x9ac4d8, Glaze);
        b.round(8, 8, W - 8, D - 8, 128, 130, 0x7aa8c0, Glaze);
        break;
    case Vending:
        b.box(0, 0, W, D - 3, 6, 188, Main, Enamel);
        b.box(3, 3, W - 3, D - 6, 0, 6, dark);
        b.box(0, 0, W, D - 2, 188, 190, shade(b.resolve(Main), .8f), Enamel);
        b.box(5, D - 3, 70, D - 2, 40, 180, screen, Glaze);
        for (int r = 0; r < 5; ++r) { // Rows of drinks and snacks behind the glass.
            const float y = 48 + r * 26;
            b.box(7, D - 2, 68, D - 1.4f, y - 3, y - 1, steel, Metal);
            for (int k = 0; k < 7; ++k) {
                static constexpr unsigned tones[] = {0xc83a32, 0x2e6aaa, 0xe8b030, 0x3a8a4a, 0xe8e4dc, 0xe0702a};
                const unsigned h = hash(seed + r * 7 + k / 2);
                if (hash(seed + r * 31 + k) % 5)
                    b.box(9 + k * 8.4f, D - 2, 15 + k * 8.4f, D - 1.2f, y, y + 13 + h % 4, tones[h % 6], Cloth);
            }
        }
        b.box(73, D - 3, W - 4, D - 2, 95, 175, Second, Enamel);
        b.box(77, D - 2, 92, D - 1.5f, 140, 152, 0x3a8a6a, Glaze);
        for (float y : {112.f, 120.f, 128.f})
            b.box(78, D - 2, 91, D - 1.3f, y, y + 5, 0x3a3c40);
        b.box(14, D - 3, 62, D - 2, 14, 32, black);
        break;
    case Reception: // Visitors come to the back of the piece (z = 0): the clerk sits in front, at +z.
        b.box(0, 0, W, 12, 0, 106, Main, Grain);
        b.box(-3, -4, W + 3, 24, 106, 110, Second, Stone);
        for (float x : {0.f, W - 12})
            b.box(x, 0, x + 12, D, 0, 106, Main, Grain), b.box(x - 2, 0, x + 14, D, 106, 110, Second, Stone);
        b.box(12, 12, W - 12, D, 70, 74, Main, Grain);
        monitor(b, W * .32f, 30, 74);
        monitor(b, W * .68f, 30, 74, 48);
        b.box(W * .32f - 20, 56, W * .32f + 20, 68, 74, 75.4f, black);
        b.box(W * .5f - 8, 50, W * .5f + 8, 68, 74, 79, black, Metal); // Telephone.
        papers(b, W * .8f, 44, 74, 2);
        b.box(W * .5f - 30, 4, W * .5f + 10, 6, 110, 122, brass, Metal);
        b.round(W - 34, 4, W - 20, 18, 110, 128, 0xc8b89a, Glaze);
        b.round(W - 38, 0, W - 16, 22, 126, 146, 0x5a8a4a, Cloth);
        break;
    case Turnstile:
        b.box(4, 0, W - 4, D, 0, 92, 0xb4b8ba, Metal);
        b.box(2, -2, W - 2, D + 2, 92, 97, 0x3a3c40, Glaze);
        b.box(8, D - 18, W - 8, D - 8, 97, 98, green, Indicator);
        for (float y : {50.f, 80.f})
            b.box(W - 4, D / 2 - 2, W + 26, D / 2 + 2, y, y + 4, steel, Metal);
        b.box(W - 5, D / 2 - 7, W + 2, D / 2 + 7, 46, 88, 0x5a5e62, Metal);
        break;
    case Seats: {
        const int count = std::max(1, int(b.realW / 50));
        b.box(4, 24, W - 4, 30, 34, 40, Second, Metal);
        for (float x : {10.f, W - 16})
            b.box(x, 8, x + 6, D - 8, 0, 4, Second, Metal), b.box(x, 24, x + 6, 30, 4, 34, Second, Metal);
        for (int i = 0; i < count; ++i) {
            const float x = i * W / count, w = W / count;
            b.slope(x + 3, 12, x + w - 3, D - 4, 40, 42, 45, Main, Cloth);
            b.slope(x + 4, 4, x + w - 4, 12, 44, 85, 82, Main, Cloth);
        }
        break;
    }
    case ServerRack:
        b.box(0, 0, W, D - 3, 0, 206, 0x1e2022, Metal);
        b.box(0, 0, W, D - 2, 206, 210, 0x2a2c30, Metal);
        for (int r = 0; r < 15; ++r) {
            const float y = 8 + r * 13;
            const unsigned h = hash(seed + r);
            b.box(4, D - 3, W - 4, D - 1.5f, y, y + 11, h % 5 ? 0x34373c : 0x24262a, Metal);
            if (h % 5)
                for (int k = 0; k < 3; ++k)
                    b.box(8 + k * 5, D - 1.5f, 10.5f + k * 5, D - 1, y + 4, y + 6.5f, (h >> k) % 3 ? 0x5ad07a : 0xf0a030, Indicator);
        }
        break;
    case Divider:
        b.box(0, 2, W, D - 2, 4, 127, Main, Cloth);
        b.box(0, 1, W, D - 1, 127, 130, Second, Metal);
        for (float x : {0.f, W - 5})
            b.box(x, 0, x + 5, D, 0, 130, Second, Metal);
        break;
    case Lectern:
        b.box(6, 8, W - 6, D - 6, 0, 6, Main, Grain);
        b.box(12, 14, W - 12, D - 10, 6, 96, Main, Grain);
        b.slope(0, 0, W, D, 94, 102, 115, Main, Grain);
        papers(b, 18, 12, 110, 4);
        b.round(8, 6, 10, 8, 104, 134, black, Metal);
        b.round(6, 4, 12, 10, 134, 140, black, Metal);
        break;
    case Teller: { // The public at the back (z = 0) and the clerk at the front.
        b.box(0, 8, W, 20, 0, 104, Main, Grain);
        b.box(-1, 0, W + 1, 40, 104, 108, Second, Stone);
        b.box(0, 40, W, D, 70, 74, Main, Grain);
        for (float x : {0.f, W - 6})
            b.box(x, 8, x + 6, D, 0, 108, Main, Grain), b.box(x, 18, x + 4, 22, 108, 190, steel, Metal);
        b.box(0, 18, W, 22, 186, 190, steel, Metal);
        b.box(0, 18, W, 22, 158, 172, 0x2e4a6a, Enamel); // Number of the window.
        b.box(W / 2 - 8, 17.5f, W / 2 + 8, 22.5f, 160, 170, white);
        monitor(b, W * .3f, 48, 74, 48);
        b.box(W * .3f - 20, 66, W * .3f + 20, 78, 74, 75.4f, black);
        papers(b, W * .68f, 46, 74, 5);
        break;
    }
    case Detector: // The gate to walk through, across the way.
        for (float x : {0.f, W - 9})
            b.box(x, 0, x + 9, D, 0, 206, 0xd0d4d6, Enamel), b.box(x + 2, D, x + 7, D + .6f, 70, 190, 0x3a3c40);
        b.box(0, 4, W, D - 4, 206, 220, 0xb8bcbe, Enamel);
        b.box(W / 2 - 12, D - 4, W / 2 + 12, D - 3.4f, 209, 217, green, Indicator);
        break;
    case Flag:
        b.round(4, 4, 36, 36, 0, 5, brass, Metal);
        b.round(18, 18, 22, 22, 5, 236, brass, Metal);
        b.round(17, 17, 23, 23, 234, 240, brass, Metal);
        b.box(20, 14, 34, 26, 110, 226, Main, Cloth);
        b.box(24, 12, 30, 28, 96, 200, shade(b.resolve(Main), .85f), Cloth);
        b.box(26, 26, 33, 28.5f, 150, 190, Second, Cloth);
        break;
    case Archive: {
        b.legs(0, 0, W, D, 4, 0, 220, Main, Metal);
        for (int r = 0; r < 6; ++r) {
            const float y = 6 + r * 36;
            b.box(0, 0, W, D, y, y + 2.5f, Main, Metal);
            if (r == 5)
                break;
            for (float x = 4; x < W - 12;) { // Boxes and binders.
                const unsigned h = hash(seed * 5 + r * 17 + unsigned(x));
                if (h % 6 == 0) {
                    x += 14;
                    continue;
                }
                const bool box = h % 3 == 0;
                const float w = box ? 26 : 8;
                static constexpr unsigned binders[] = {0x2e3a4a, 0x7a2e2a, 0x3a5a3a, 0xc8c0b0, 0x4a4a4e};
                b.box(x, 4, std::min(x + w - 1, W - 5), D - 3, y + 2.5f, y + 2.5f + (box ? 25 : 30), box ? cardboard : binders[(h >> 5) % 5], Cloth);
                if (box)
                    b.box(x + 6, D - 3, x + 18, D - 2.5f, y + 12, y + 20, white);
                x += w + .5f;
            }
        }
        break;
    }
    case Dais:
        b.box(0, 0, W, D - 40, 0, 30, shade(b.resolve(Main), .8f), Grain);
        b.box(0, 0, W, 12, 0, 116, Main, Grain);
        b.box(-4, -4, W + 4, 26, 116, 120, Main, Grain);
        for (float x : {0.f, W - 10})
            b.box(x, 0, x + 10, D, 0, 116, Main, Grain);
        b.box(10, 12, W - 10, 56, 92, 96, Main, Grain);
        for (int i = 0; i < 3; ++i) {
            const float x = (i + .5f) * W / 3;
            b.box(x - 32, -1.5f, x + 32, 0, 24, 100, shade(b.resolve(Main), 1.15f), Grain);
            b.round(x + 14, 16, x + 16, 18, 120, 140, black, Metal);
            papers(b, x - 16, 20, 96, i);
        }
        b.round(W / 2 - 5, 30, W / 2 + 5, 40, 96, 100, 0x5a3a26, Grain);
        b.box(W / 2 - 3, 32, W / 2 + 14, 35, 100, 104, 0x5a3a26, Grain);
        break;
    case StallPanel:
        b.box(2, 0, W - 2, D, 15, 188, 0x8c948e, Enamel);
        b.box(1, 0, W - 1, D, 188, 190, steel, Metal);
        for (float z : {6.f, D - 10})
            b.box(3, z, W - 3, z + 4, 0, 15, steel, Metal);
        break;
    case Urinal:
        b.box(4, 0, W - 4, 8, 42, 118, white, Porcelain);
        b.box(4, 8, 9, 30, 48, 96, white, Porcelain);
        b.box(W - 9, 8, W - 4, 30, 48, 96, white, Porcelain);
        b.slope(9, 8, W - 9, 32, 42, 78, 58, 0xdfe6ea, Porcelain);
        b.box(4, 30, W - 4, 34, 42, 62, white, Porcelain);
        b.round(W / 2 - 2, 2, W / 2 + 2, 6, 118, 130, steel, Metal);
        break;
    // ---- Homes in towers ----
    case Mailboxes:
        b.box(0, 0, W, D - 2, 30, 166, Main, Metal);
        b.legs(4, 6, W - 4, D - 6, 4, 0, 30, Second, Metal);
        b.box(-1, -1, W + 1, D, 166, 170, Second, Metal);
        for (int r = 0; r < 6; ++r)
            for (int k = 0; k < 6; ++k) {
                const float x = 2 + k * (W - 4) / 6, y = 33 + r * 22, w = (W - 4) / 6;
                const bool ajar = hash(seed + r * 6 + k) % 11 == 0;
                b.box(x + .6f, D - 2, x + w - .6f, D - (ajar ? 1.6f : 1), y, y + 20.5f, ajar ? 0x2a2c2e : b.resolve(Main), Metal);
                b.box(x + 4, D - 1, x + w - 4, D - .5f, y + 14, y + 16, black);
                b.box(x + w - 6, D - 1, x + w - 4, D, y + 7, y + 9, brass, Metal);
            }
        break;
    case Treadmill:
        b.box(4, 24, W - 4, D, 4, 18, 0x2e3032, Enamel);
        b.box(14, 34, W - 14, D - 4, 18, 19, 0x141516, Cement);
        for (float x : {6.f, W - 14}) {
            b.box(x, 12, x + 8, 24, 4, 128, 0x5a5e62, Metal);
            b.box(x + 1, 20, x + 7, 74, 88, 93, black);
        }
        b.box(4, 8, W - 4, 26, 112, 118, 0x3a3c40, Enamel);
        b.slope(10, 8, W - 10, 28, 116, 140, 120, 0x3a3c40, Enamel);
        b.box(26, 26, W - 26, 27.5f, 118, 126, 0x4a9ac0, Indicator);
        break;
    case Weights:
        for (float x : {30.f, 94.f})
            b.box(x, 26, x + 6, 32, 0, 104, 0x3a3c40, Metal);
        b.box(44, 34, 86, 156, 40, 48, 0x3a3230, Cloth);
        for (float z : {46.f, 140.f})
            b.box(60, z, 70, z + 6, 0, 40, 0x3a3c40, Metal), b.box(40, z, 90, z + 6, 0, 5, 0x3a3c40, Metal);
        b.box(0, 27, W, 30, 100, 103, steel, Metal);
        for (float x : {4.f, 116.f})
            disc(b, 28.5f, 101.5f, 20, x, x + 10, black, Metal, true);
        break;
    case PoolTable:
        b.legs(14, 14, W - 14, D - 14, 16, 0, 60, Second);
        b.box(6, 6, W - 6, D - 6, 56, 76, Second, Grain);
        b.box(8, 8, W - 8, D - 8, 76, 79, Main, Cloth);
        b.box(0, 0, W, 10, 70, 85, Second, Grain);
        b.box(0, D - 10, W, D, 70, 85, Second, Grain);
        b.box(0, 10, 10, D - 10, 70, 85, Second, Grain);
        b.box(W - 10, 10, W, D - 10, 70, 85, Second, Grain);
        for (float x : {6.f, W / 2 - 5, W - 16})
            for (float z : {5.f, D - 14})
                b.round(x, z, x + 10, z + 9, 85, 85.4f, black);
        for (int i = 0; i < 9; ++i) {
            static constexpr unsigned balls[] = {0xe0c030, 0x2e4aaa, 0xc83a32, 0x6a3a8a, 0xe0702a, 0x2e7a4a, 0x7a2a2a, black, white};
            const unsigned h = hash(seed + i * 13);
            const float x = 24 + h % 206, z = 22 + (h >> 9) % 92;
            b.round(x, z, x + 6, z + 6, 79, 85, balls[i], Porcelain);
        }
        b.box(70, 50, 200, 52, 80, 82, 0xc8a878, Grain);
        break;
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
                    disc(b, z, 33, 31, x, x + 3, black, Metal, true);
                    disc(b, z, 33, 27, x + 1, x + 4, 0x8a8f92, Metal, true);
                }
                b.box(x, 6, x + 3, 62, 60, 64, tone, Enamel);
                b.box(x, 24, x + 3, 28, 34, 84, tone, Enamel);
                b.box(x, 58, x + 3, 62, 34, 92, tone, Enamel);
                b.box(x - 5, 18, x + 8, 34, 84, 90, black, Cloth);
                b.box(x - 18, 58, x + 21, 61, 92, 95, black, Metal);
            }
        break;
    case Lounger:
        b.legs(4, 10, W - 4, D - 6, 5, 0, 28, Second);
        b.box(2, 60, W - 2, D, 28, 33, Second, Grain);
        b.box(5, 62, W - 5, D - 2, 33, 40, Main, Cloth);
        b.slope(5, 2, W - 5, 64, 28, 60, 40, Main, Cloth);
        b.slope(16, 4, W - 16, 24, 44, 64, 56, white, Cloth);
        break;
    case Grill:
        b.box(4, 6, W - 4, D - 6, 8, 82, 0x2e3032, Metal);
        b.fronts(6, W - 6, D - 5, 12, 78, 2, 1, 0x3a3c40, false, Metal);
        b.box(0, 0, W, D, 82, 86, steel, Metal);
        b.box(22, 4, W - 22, D - 4, 86, 92, 0x2e3032, Metal);
        b.slope(22, 4, W - 22, D - 8, 92, 110, 98, 0x3a3c40, Metal);
        b.box(34, D - 8, W - 34, D - 4, 98, 101, steel, Metal);
        for (float x : {8.f, W - 12})
            for (float z : {12.f, D - 18})
                b.round(x - 4, z, x + 6, z + 8, 0, 8, black);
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
        b.box(2, 2, 38, 38, 0, 4, 0x2a2c2e, Cement);
        b.round(8, 8, 32, 32, 4, 24, orangePaint, Enamel);
        b.round(11, 11, 29, 29, 24, 42, white, Enamel);
        b.round(14, 14, 26, 26, 42, 60, orangePaint, Enamel);
        b.round(17, 17, 23, 23, 60, 70, orangePaint, Enamel);
        break;
    case Bollard:
        b.round(3, 3, 17, 17, 0, 60, yellow, Enamel);
        b.round(3, 3, 17, 17, 60, 74, black, Enamel);
        b.round(3, 3, 17, 17, 74, 90, yellow, Enamel);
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
    case Tank:
        b.round(8, 8, W - 8, D - 8, 0, 12, concrete, Cement);
        b.round(4, 4, W - 4, D - 4, 12, 222, Main, Enamel);
        for (float y : {60.f, 120.f, 180.f})
            b.round(2, 2, W - 2, D - 2, y, y + 5, shade(b.resolve(Main), .82f), Metal);
        b.round(20, 20, W - 20, D - 20, 222, 232, Main, Enamel);
        b.round(80, 80, 120, 120, 232, 240, shade(b.resolve(Main), .8f), Metal);
        b.box(150, D - 24, 156, D - 6, 10, 226, steel, Metal);
        b.box(174, D - 34, 180, D - 16, 10, 226, steel, Metal);
        for (int i = 0; i < 8; ++i)
            b.box(152, D - 20, 178, D - 14, 24 + i * 26, 27 + i * 26, steel, Metal);
        break;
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
    case Extinguisher:
        b.box(0, 0, 20, 2, 60, 100, red, Enamel);
        b.round(4, 3, 16, 15, 20, 62, red, Enamel);
        b.round(7, 6, 13, 12, 62, 68, black, Metal);
        b.box(6, 6, 18, 12, 68, 71, black, Metal);
        b.box(5, 15, 15, 15.6f, 34, 50, white);
        b.box(4, 1.5f, 16, 2.4f, 80, 96, white);
        break;
    case FireHose:
        b.box(0, 0, W, 16, 80, 156, red, Enamel);
        b.box(4, 16, W - 4, 17, 84, 152, 0xc8d0d2, Glaze);
        disc(b, W / 2, 118, 26, 17, 18, 0xd8c8a0, Cloth, false);
        disc(b, W / 2, 118, 9, 18, 19, red, Metal, false);
        b.box(0, 0, W, 17, 156, 160, shade(red, .8f), Enamel);
        b.round(W / 2 - 5, 4, W / 2 + 5, 14, 0, 80, red, Enamel);
        break;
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
    case Lockers: {
        const int doors = std::max(1, int(b.realW / 40));
        b.box(0, 0, W, D - 2, 8, 188, Main, Metal);
        b.box(2, 2, W - 2, D - 5, 0, 8, dark);
        b.box(0, 0, W, D - 1, 188, 190, shade(b.resolve(Main), .8f), Metal);
        for (int i = 0; i < doors; ++i) {
            const float x = i * W / doors, w = W / doors;
            b.box(x + .8f, D - 2, x + w - .8f, D - .5f, 10, 186, shade(b.resolve(Main), 1.08f), Enamel);
            for (float y : {160.f, 166.f, 172.f, 24.f, 30.f})
                b.box(x + 9, D - .5f, x + w - 9, D, y, y + 2.5f, dark);
            b.box(x + w - 9, D - .5f, x + w - 6, D + 1.5f, 92, 104, steel, Metal);
        }
        break;
    }
    case CleaningCart:
        for (float x : {4.f, W - 12})
            for (float z : {4.f, D - 12})
                b.round(x, z, x + 8, z + 8, 0, 10, black);
        b.box(2, 2, W - 2, D - 2, 10, 16, 0x5a5e62, Enamel);
        b.box(4, 4, W - 4, 44, 16, 52, yellow, Enamel);
        b.box(8, 8, W - 8, 40, 52, 53, 0x7aa8c0, Glaze);
        b.legs(4, 48, W - 4, D - 4, 4, 16, 96, 0x8a8f92, Metal);
        b.box(6, 50, W - 6, D - 6, 40, 94, 0x3a4a6a, Cloth);
        b.box(4, 48, W - 4, D - 4, 94, 98, yellow, Enamel);
        b.round(26, 20, 30, 24, 30, 134, 0xc8a878, Grain);
        b.round(18, 12, 38, 32, 54, 62, 0xd8d8d0, Cloth);
        b.round(12, 60, 20, 68, 98, 116, 0x3a8aaa, Glaze);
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
    case Barrow:
        disc(b, 124, 17, 17, 31, 39, rubber, Cement, true);
        for (float x : {14.f, 52.f}) {
            b.box(x, 0, x + 4, 118, 32, 36, 0x8a8f92, Metal);
            b.box(x, 34, x + 4, 40, 0, 32, 0x8a8f92, Metal);
        }
        b.box(12, 34, 58, 104, 36, 44, Main, Enamel);
        b.box(6, 28, 64, 112, 44, 60, Main, Enamel);
        b.box(10, 32, 60, 108, 60, 60.6f, seed % 2 ? 0xa8a49a : 0xc8ac78, Cement);
        break;
    case SandPile: {
        const unsigned tone = seed % 3 ? 0xc8ac78 : 0x9a968c; // Sand or gravel.
        b.round(0, 0, W, D, 0, 16, shade(tone, .9f), Cement);
        b.round(18, 14, W - 22, D - 18, 16, 36, tone, Cement);
        b.round(40, 34, W - 46, D - 42, 36, 56, shade(tone, 1.05f), Cement);
        b.round(66, 58, W - 72, D - 66, 56, 74, shade(tone, 1.1f), Cement);
        b.box(120, 118, 124, 122, 20, 130, 0xb08850, Grain);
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
    case Drum:
        b.round(2, 2, 58, 58, 0, 88, Main, Enamel);
        for (float y : {0.f, 28.f, 58.f, 86.f})
            b.round(0, 0, 60, 60, y, y + 4, shade(b.resolve(Main), .85f), Metal);
        b.round(6, 6, 54, 54, 88, 88.4f, shade(b.resolve(Main), .7f), Metal);
        b.round(38, 14, 46, 22, 88.4f, 90, steel, Metal);
        break;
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
