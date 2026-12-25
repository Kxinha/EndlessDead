#include "builder.h"

// What hangs on the walls, stands on the counters and fills the corners: shelves, clocks, pictures, a piano, an arcade
// machine. Real measures in centimetres, as in props.cpp: x across, z from the back to the front, y up. What hangs
// starts 2.5 cm behind its footprint (wall below): an inner wall is thinner than the 10 cm of the grid.
namespace shapes3d {
namespace {
constexpr unsigned black = 0x1e2022, white = 0xf2f1ec, paper = 0xe8e4da, screen = 0x10161c, red = 0xb02a22, blue = 0x2e4a7a,
                   green = 0x3a6a42, yellow = 0xe0b040, chrome = 0xc8ccce, glow = 0xffe0a0;
constexpr float wall = -2.5f;
struct Set {
    Kind kind;
    Variant variants[8];
    int count;
};
const Set sets[] = {
    {WallClock, {{white, black}, {black, white}, {0x9a3a30, white}, {0x3e4c62, white}, {brass, 0xf0eadc}, {chrome, white}}, 6},
    // Sky, land and what stands out.
    {Painting, {{0x9ab8cc, 0x5a7a4a, 0x4a5a6c}, {0xe0a868, 0x3e4c62, 0xb0503a}, {0xd8d0c0, 0x8a4a3a, 0x2e4a6a},
                {0x2a3448, 0x1e2a30, 0xe8dcb0}, {0xb8ccd0, 0x3a7a8a, 0xe8e4dc}, {0xc8b088, 0x6a5a3a, 0x7a2e2a},
                {0xe4e0d4, 0x2e2c2a, 0xc0963a}, {0x8a9a7a, 0x4a5a3a, 0xc87a5a}}, 8},
    {Photos, {{0x2e2c2a}, {0xe4e0d8}, {brass}}, 3},
    {Poster, {{0xa83a32, 0xf0e0b0, black}, {0x1e2a4a, 0xe0b040, 0xe8e4dc}, {0xe8b030, 0x2e3032, red}, {0x2e6468, 0xf0e8d8, 0xe0702a},
              {0x3a2a4a, 0xd06a9a, 0xe8dcf0}, {0xe4e0d4, 0x2e5a3a, red}, {black, 0xc8ccce, 0xb02a22}}, 7},
    {WallMirror, {{brass}, {0x2e2c2a}, {0xe4e0d8}}, 3},
    {TowelRack, {{0xe8e4dc}, {0x5a7896}, {0x8a4a4a}, {0x6a8a6a}, {0xc0a878}}, 5},
    {CoatRack, {{0x4a5a6c, 0x7a3a30}, {0x6a6e48, 0x2e2c2a}, {0x8a7a62, 0x3e4c62}, {0x2e2c2a, 0xb09050}}, 4},
    {WallPhone, {{0xe4dcc4}, {0xa83a32}, {0x2e3032}, {0x6a8a7a}}, 4},
    {WallLamp, {{brass, 0xf0e4c0}, {0x2e2c2a, 0xf0eadc}, {chrome, 0xf4f2ea}}, 3},
    {NeonSign, {{0xff5a9a, 0x5ae0f0}, {0xff5a3a, 0xffd050}, {0x5af08a, 0xf0f0e0}, {0x6a8aff, 0xff6ab0}}, 4},
    {Microwave, {{0xd8dadc}, {0x2e3032}, {0xf0eee8}}, 3},
    {CoffeeMaker, {{0x2e3032}, {0xa83a32}, {chrome}}, 3},
    {Radio, {{0x6b4a33}, {0x2e3032}, {0xa83a32}, {0x9aa58c}}, 4},
    {Piano, {{0x2a2422}, {0x5a3020}, {0x6b4a33}}, 3},
    {Fireplace, {{0xa86d52, 0x6a6a6e}, {0xc8bda4, 0x9a8a72}, {0xe4e0d8, 0x8a5240}}, 3},
    {Jukebox, {{0xa83a32, 0xf0c050}, {0x2e4a7a, 0xf07a9a}, {0x6b4a33, 0x7ae0a0}}, 3},
    {Arcade, {{0x2e4a7a, 0xe0b040}, {0x8a2e2a, 0x5ae0f0}, {0x2e3032, 0xff6ab0}, {0x4a2e6a, 0x7af08a}}, 4},
    {Ottoman, {{0x5a6a7c}, {0x7a4a2e}, {0xb8a88a}, {0x6a6e48}, {0x6e2e34}}, 5},
    {BarCounter, {{0x6b4a33, 0x2c2c2e}, {0x3a302a, 0xb8964a}, {0x8a5c3a, 0xe4e2dc}}, 3},
    {Mannequin, {{0x7a3a5a, 0x2e3a4a}, {0x2e6468, 0x4a4a4e}, {0xc0963a, 0x3e4c62}, {0xd8d4cc, 0x6a2e2a}}, 4},
    {MagazineStand, {{0x5a5e60}, {0x2e3032}, {0x8a5c3a}}, 3},
    {Dumpster, {{0x2e5a3a}, {0x2e4a6a}, {0x7a4a2a}}, 3},
    {Safe, {{0x4a4e52}, {0x3a4a3e}, {0x7a7e80}}, 3},
    {Ladder, {{0xc0c4c6}, {0xc49a62}, {0xe0902a}}, 3},
    {Ficus, {{0xb4643c, 0x4f7a43}, {0xe8e4dc, 0x3e6a3a}, {0x3a3c40, 0x5a8a4a}}, 3},
    {HandTruck, {{red}, {0x2e5a7a}, {0x3a3c40}}, 3},
    {DogHouse, {{0xa83a32, 0xe4e0d8}, {0x2e4a7a, 0xc9a77a}, {0x3a5a3a, 0xa98058}}, 3},
    {Gnome, {{red, blue}, {0x2e6a4a, 0x8a5c3a}, {blue, 0xb8382e}}, 3},
    {SwingSet, {{red, yellow}, {0x2e5a7a, 0xe0702a}, {green, 0xe8b030}}, 3},
};
// A flat piece whose top goes from one height at x0 to another at x1: hills, gables, legs of an easel.
void wedge(Builder &b, float x0, float x1, float z0, float z1, float y0, float left, float right, unsigned color, Finish m = Plain) {
    Ground r[4] = {{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}};
    float lo[4] = {y0, y0, y0, y0}, hi[4] = {left, right, right, left};
    b.shape(r, 4, lo, hi, color, m);
}
void frame(Builder &b, float x0, float x1, float y0, float y1, float edge, unsigned color, Finish m = Plain) {
    b.box(x0, wall, x1, 1.5f, y0, y1, color, m);
    b.box(x0, 1.5f, x0 + edge, 2.8f, y0, y1, color, m);
    b.box(x1 - edge, 1.5f, x1, 2.8f, y0, y1, color, m);
    b.box(x0 + edge, 1.5f, x1 - edge, 2.8f, y0, y0 + edge, color, m);
    b.box(x0 + edge, 1.5f, x1 - edge, 2.8f, y1 - edge, y1, color, m);
}
// Jars, bowls and boxes in a row on a board.
void jars(Builder &b, float x0, float x1, float z0, float y, float most, unsigned salt) {
    static constexpr unsigned tones[] = {0xb03a32, 0xe8e4dc, 0x6a8aa0, 0xc8a050, 0x5a7a4a, 0x8a5c3a};
    float x = x0;
    for (int i = 0; x < x1 - 8; ++i) {
        const unsigned h = hash(b.seed * 13 + salt * 101 + i);
        const float w = 7 + h % 5, tall = std::min(most, 8.f + (h >> 5) % 12);
        if (h % 6)
            h % 4 ? b.round(x, z0, x + w, z0 + w, y, y + tall, tones[(h >> 9) % 6], Glaze)
                  : b.box(x, z0, x + w, z0 + w, y, y + tall, tones[(h >> 9) % 6], Cloth);
        x += w + 2 + (h >> 14) % 5;
    }
}
void hands(Builder &b, float x, float y, float r, float z, unsigned color) {
    static constexpr float at[][2] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}};
    const int hour = b.seed % 4, minute = (b.seed >> 4) % 4;
    auto hand = [&](const float *d, float length, float w) {
        const float ex = x + d[0] * length, ey = y + d[1] * length;
        b.box(std::min(x, ex) - w, z, std::max(x, ex) + w, z + .4f, std::min(y, ey) - w, std::max(y, ey) + w, color);
    };
    hand(at[hour], r * .5f, r * .07f), hand(at[minute], r * .8f, r * .045f);
}
void leaves(Builder &b, float cx, float cz, float reach, float from, float step, int count, unsigned leaf) {
    for (int i = 0; i < count; ++i) {
        const float angle = i * 2.4f + (b.seed % 16) * .4f, x = cosf(angle), z = sinf(angle), y = from + i * step, radius = reach - i * reach * .5f / count;
        auto at = [&](float u, float v) { return Ground{cx + x * u - z * v, cz + z * u + x * v}; };
        Ground r[] = {at(2, 0), at(radius * .6f, -8), at(radius, 0), at(radius * .6f, 8)};
        float hi[] = {y, y + 11, y + 3, y + 11}, lo[] = {y - 1, y + 8, y + 2, y + 8};
        b.shape(r, 4, lo, hi, shade(leaf, .8f + (i % 4) * .13f), Cloth);
    }
}
} // namespace
Variant decorColors(int kind, int style) {
    for (const Set &s : sets)
        if (s.kind == kind)
            return s.variants[style % s.count];
    return {catalog[kind].color};
}
bool decorModel(Builder &b, int kind) {
    const float W = b.W, D = b.D;
    switch (kind) {
    // ---- On the walls ----
    case WallShelf: // Two boards on brackets: books above, a few things below.
        for (float y : {140.f, 168.f}) {
            b.box(0, wall, W, D, y, y + 2.5f, Main, Grain);
            for (float x : {12.f, W - 15})
                b.box(x, wall, x + 3, D - 4, y - 5, y, dark, Metal);
        }
        b.books(4, W * .55f, 1, D - 4, 142.5f, 164, 3);
        b.round(W - 26, 4, W - 14, 16, 142.5f, 156, 0xb4643c, Cement, 0x4f7a43, Cloth);
        b.books(W * .45f, W - 6, 1, D - 4, 170.5f, 192, 5);
        b.box(10, 4, 28, 6, 170.5f, 190, 0x2e2c2a, Grain);
        b.box(12, 6, 26, 6.4f, 172.5f, 188, 0xb8b0a0, Glaze);
        break;
    case KitchenShelf: // Jars, and mugs on hooks under them.
        for (float y : {150.f, 176.f}) {
            b.box(0, wall, W, D - 2, y, y + 2, Main, Grain);
            jars(b, 4, W - 4, 3, y + 2, y > 160 ? 14 : 20, unsigned(y));
        }
        for (int i = 0; i < 4; ++i) {
            const float x = 9 + i * (W - 26) / 3;
            b.round(x, 6, x + 8, 14, 139, 147, i % 2 ? 0xe8e4dc : 0x5a7896, Porcelain);
            b.box(x + 3, 9, x + 5, 11, 147, 150, steel, Metal);
        }
        break;
    case WallClock:
        disc(b, W / 2, 190, 17, wall, 3, Main, Metal, false);
        disc(b, W / 2, 190, 14.5f, 3, 3.6f, white, Porcelain, false);
        for (int i = 0; i < 12; ++i) {
            const float a = i * PI / 6, x = W / 2 + sinf(a) * 12, y = 190 + cosf(a) * 12, w = i % 3 ? .5f : 1.1f;
            b.box(x - w, 3.6f, x + w, 3.9f, y - w, y + w, black);
        }
        hands(b, W / 2, 190, 13, 3.9f, black);
        break;
    case Painting: { // Hills, a sea, a night or plain shapes, by its colours.
        frame(b, 0, W, 130, 190, 4, b.seed % 2 ? brass : 0x3a2a20, b.seed % 2 ? Metal : Plain);
        const int style = b.o.visual & 7;
        b.box(4, 1.5f, W - 4, 2, 134, 186, Main);
        if (style == 2 || style == 6) { // Shapes.
            b.box(12, 2, 36, 2.3f, 142, 172, Second);
            b.box(30, 2.3f, 66, 2.6f, 150, 158, Third);
            disc(b, 56, 170, 9, 2, 2.3f, Second, Plain, false);
            break;
        }
        disc(b, style % 2 ? 24 : 58, 174, 6, 2, 2.2f, style == 3 ? 0xf0ecd8 : 0xf4e0a0, Plain, false);
        wedge(b, 4, 34, 2, 2.2f, 134, 150, 168, Third);
        wedge(b, 34, 54, 2, 2.2f, 134, 168, 148, Third);
        wedge(b, 4, 40, 2.2f, 2.5f, 134, 154, 144, Second);
        wedge(b, 40, W - 4, 2.2f, 2.5f, 134, 144, 158, Second);
        b.box(50, 2.5f, 58, 2.8f, 144, 152, style == 4 ? red : white);
        break;
    }
    case Photos: { // A family in frames of different sizes.
        static constexpr float at[][4] = {{0, 134, 26, 168}, {32, 146, 62, 168}, {32, 122, 54, 140}, {68, 132, 100, 158}, {74, 164, 94, 188}};
        for (int i = 0; i < 5; ++i) {
            const float *f = at[i], y0 = f[1] + 2, y1 = f[3];
            frame(b, f[0], f[2], y0, y1, 2, Main);
            b.box(f[0] + 2, 1.5f, f[2] - 2, 1.9f, y0 + 2, y1 - 2, i % 2 ? 0xc8bca0 : 0xa8b4b8, Glaze);
            const float c = (f[0] + f[2]) / 2;
            for (float x : {c - 4, c + 4}) {
                b.box(x - 3, 1.9f, x + 3, 2.2f, y0 + 2, y0 + 9, x < c ? 0x3e4c62 : 0x7a3a30);
                b.box(x - 1.8f, 1.9f, x + 1.8f, 2.2f, y0 + 9, y0 + 13, x < c ? 0xc89a78 : 0x9a6a4a);
            }
        }
        break;
    }
    case Poster:
        b.box(4, wall, W - 4, 1, 118, 196, Main);
        b.box(9, 1, W - 9, 1.3f, 180, 190, Second);
        if (b.o.visual & 1) {
            disc(b, W / 2, 154, 16, 1, 1.3f, Second, Plain, false);
            disc(b, W / 2, 154, 9, 1.3f, 1.6f, Third, Plain, false);
        } else {
            wedge(b, 12, W / 2, 1, 1.3f, 134, 136, 172, Second);
            wedge(b, W / 2, W - 12, 1, 1.3f, 134, 172, 136, Third);
        }
        for (float y : {123.f, 128.f})
            b.box(y > 125 ? 10 : 16, 1, y > 125 ? W - 10 : W - 16, 1.3f, y, y + 2, Second);
        break;
    case WallMirror:
        frame(b, 0, W, 100, 190, 3, Main, Metal);
        b.box(3, 1.5f, W - 3, 1.9f, 103, 187, 0x91c8e3, Mirror);
        break;
    case MedicineCabinet:
        b.box(0, wall, W, 13, 135, 190, white, Enamel);
        b.box(1, 13, W / 2 - .3f, 14, 136, 189, 0x91c8e3, Mirror);
        b.box(W / 2 + .3f, 13, W - 1, 14, 136, 189, 0x91c8e3, Mirror);
        for (float x : {W / 2 - 3, W / 2 + 1.5f})
            b.box(x, 14, x + 1.5f, 15.5f, 156, 166, steel, Metal);
        break;
    case TowelRack:
        for (float x : {2.f, W - 5})
            b.box(x, wall, x + 3, 8, 129, 132, steel, Metal);
        b.box(2, 6, W - 2, 8, 129.5f, 131.5f, steel, Metal);
        b.box(8, 3.5f, 40, 9.5f, 96, 133, Main, Cloth);
        b.box(8, 9.5f, 40, 9.8f, 102, 106, shade(b.resolve(Main), .75f), Cloth);
        b.box(43, 3.5f, 54, 9.3f, 110, 132.6f, shade(b.resolve(Main), 1.15f), Cloth);
        break;
    case CoatRack:
        b.box(0, wall, W, 2, 164, 174, Main, Grain);
        b.box(0, wall, W, 18, 176, 179, 0x3a2a20, Grain);
        for (int i = 0; i < 5; ++i)
            b.box(9 + i * 20, 2, 11 + i * 20, 8, 166, 168.5f, brass, Metal);
        for (int side : {0, 1}) { // A coat and a jacket, wider below the shoulders.
            const float x = side ? 58 : 16, low = side ? 104 : 92;
            b.box(x + 1, 3, x + 25, 13, low, 154, side ? Second : Main, Cloth);
            b.slope(x + 4, 3, x + 22, 12, 154, 166, 158, side ? Second : Main, Cloth);
            b.box(x + 12, 13, x + 13, 13.4f, low + 2, 154, dark);
        }
        b.round(37, 4, 51, 18, 179, 183, 0x8a7a5a, Cloth);
        b.round(40, 7, 48, 15, 183, 191, 0x8a7a5a, Cloth);
        break;
    case Noteboard:
        frame(b, 0, W, 122, 188, 2.5f, 0x8a6a4a);
        b.box(2.5f, 1.5f, W - 2.5f, 1.9f, 124.5f, 185.5f, 0xb0875a, Cloth);
        for (int i = 0; i < 8; ++i) {
            static constexpr unsigned notes[] = {paper, 0xf0dc70, paper, 0xe8a0b0, 0xa0c8e0};
            const unsigned h = hash(b.seed + i * 7);
            const float x = 7 + (i % 4) * 22 + h % 6, y = (i < 4 ? 156 : 129) + (h >> 4) % 6, w = 10 + (h >> 8) % 8, t = 12 + (h >> 11) % 9;
            b.box(x, 1.9f, x + w, 2.2f, y, y + t, notes[(h >> 15) % 5]);
            b.box(x + w / 2 - .8f, 2.2f, x + w / 2 + .8f, 3.2f, y + t - 3, y + t - 1.4f, red);
        }
        break;
    case Calendar:
        b.box(1, wall, W - 1, .8f, 137, 178, paper);
        b.box(2, .8f, W - 2, 1.1f, 160, 176, b.seed % 2 ? 0x6a9ab0 : 0xc89a5a);
        wedge(b, 2, W - 2, 1.1f, 1.3f, 160, 164, 171, green);
        b.box(2, .8f, W - 2, 1.1f, 156.5f, 159, red);
        for (int i = 0; i < 15; ++i)
            b.box(4 + (i % 5) * 4.7f, .8f, 7 + (i % 5) * 4.7f, 1.1f, 150 - i / 5 * 5, 153 - i / 5 * 5, i == int(b.seed % 15) ? red : 0x9a9c98);
        break;
    case WallPhone:
        b.box(3, wall, 17, 5, 132, 160, Main, Enamel);
        disc(b, 11.5f, 144, 4, 5, 6, white, Porcelain, false);
        disc(b, 11.5f, 144, 1.5f, 6, 6.6f, Main, Enamel, false);
        b.box(3.5f, 5, 7, 9, 135, 158, shade(b.resolve(Main), .85f), Enamel);
        b.box(3.2f, 5, 7.4f, 10.5f, 134, 138.5f, shade(b.resolve(Main), .85f), Enamel);
        b.box(3.2f, 5, 7.4f, 10.5f, 154.5f, 159, shade(b.resolve(Main), .85f), Enamel);
        b.box(5, 3, 6, 4, 118, 134, dark); // The cord.
        break;
    case WallLamp:
        b.box(6, wall, 14, 2, 168, 182, Main, Metal);
        b.box(9, 2, 11, 10, 173, 175, Main, Metal);
        b.round(3, 4, 17, 18, 176, 194, Second, Lampshade);
        break;
    case DeerTrophy: {
        constexpr unsigned fur = 0x8a6446;
        b.box(12, wall, 48, 2, 146, 186, 0x4a3020, Grain);
        b.slope(20, 2, 40, 18, 152, 186, 180, fur, Cloth);      // Neck.
        b.box(22, 12, 38, 26, 172, 188, fur, Cloth);            // Head.
        b.box(25, 26, 35, 37, 172, 181, shade(fur, .85f), Cloth); // Muzzle.
        b.box(27.5f, 37, 32.5f, 38, 176, 180, black);
        for (int side : {-1, 1}) {
            const float c = 30;
            auto part = [&](float x0, float x1, float z0, float z1, float y0, float y1, unsigned t, Finish m) {
                side > 0 ? b.box(c + x0, z0, c + x1, z1, y0, y1, t, m) : b.box(c - x1, z0, c - x0, z1, y0, y1, t, m);
            };
            part(8, 9, 20, 22, 181, 183.5f, black, Porcelain);
            part(8, 15, 13, 16, 183, 187, shade(fur, 1.1f), Cloth);
            constexpr unsigned horn = 0xd8c8a0;
            part(4, 6.5f, 14, 16.5f, 188, 200, horn, Plain);
            part(6, 16, 14, 16.5f, 198, 200.5f, horn, Plain);
            part(9, 11, 14, 16.5f, 200, 212, horn, Plain);
            part(14, 16.5f, 14, 16.5f, 199, 220, horn, Plain);
            part(16, 24, 14, 16.5f, 207, 209.5f, horn, Plain);
            part(22, 24, 14, 16.5f, 209, 218, horn, Plain);
        }
        break;
    }
    case Dartboard:
        disc(b, W / 2, 170, 23, wall, 2, black, Cloth, false);
        disc(b, W / 2, 170, 18, 2, 2.4f, 0xd8ccae, Cloth, false);
        disc(b, W / 2, 170, 12, 2.4f, 2.8f, green, Cloth, false);
        disc(b, W / 2, 170, 10, 2.8f, 3.2f, 0x2a2826, Cloth, false);
        disc(b, W / 2, 170, 4, 3.2f, 3.6f, green, Cloth, false);
        disc(b, W / 2, 170, 1.8f, 3.6f, 4, red, Cloth, false);
        for (int i = 0; i < 3; ++i) {
            const unsigned h = hash(b.seed + i);
            const float x = W / 2 - 10 + h % 20, y = 162 + (h >> 6) % 16;
            b.box(x - .4f, 3, x + .4f, 11, y, y + .8f, steel, Metal);
            b.box(x - 1.4f, 8, x + 1.4f, 11, y - 1, y + 1.8f, i ? red : blue);
        }
        break;
    case Pegboard: // A shadow board: hammers, saws, spanners.
        b.box(0, wall, W, 1, 115, 198, 0xb89a70);
        for (int i = 0; i < 9; ++i) {
            const unsigned h = hash(b.seed + i * 3);
            const float x = 8 + i % 5 * 23, y = i < 5 ? 162 : 122, tall = 20 + h % 11;
            const unsigned grip = h & 32 ? 0xa83a32 : h & 64 ? 0xe0902a : 0x2e4a7a;
            switch (h % 4) {
            case 0: // Hammer.
                b.box(x + 4, 1, x + 6.5f, 3, y, y + tall, 0xa98058);
                b.box(x, 1, x + 12, 4, y + tall - 4, y + tall, 0x5a5e62, Metal);
                break;
            case 1: // Saw.
                wedge(b, x, x + 17, 1, 1.8f, y + 8, y + 12, y + 20, steel, Metal);
                b.box(x + 12, 1, x + 18, 3, y + 5, y + 20, grip);
                break;
            case 2: // Screwdrivers.
                for (float s : {0.f, 6.f, 12.f})
                    b.box(x + s, 1, x + s + 3, 4, y + 12, y + 22, grip), b.box(x + s + 1, 1, x + s + 2, 2.4f, y + s * .4f, y + 12, steel, Metal);
                break;
            default: // Spanner.
                b.box(x + 5, 1, x + 8, 2.4f, y, y + tall, steel, Metal);
                b.box(x + 2.5f, 1, x + 10.5f, 2.6f, y + tall - 6, y + tall, steel, Metal);
            }
        }
        break;
    case Diploma:
        frame(b, 0, W, 148, 178, 2.5f, 0x4a3020);
        b.box(2.5f, 1.5f, W - 2.5f, 1.9f, 150.5f, 175.5f, 0xf0e8d0);
        b.box(8, 1.9f, W - 8, 2.2f, 168, 171, black);
        for (float y : {158.f, 162.f})
            b.box(11, 1.9f, W - 11, 2.2f, y, y + 1.2f, 0x8a8478);
        disc(b, W - 10, 155, 2.6f, 1.9f, 2.4f, red, Plain, false);
        break;
    case FirstAidBox:
        b.box(0, wall, W, 14, 140, 178, white, Enamel);
        b.box(W / 2 - 3.5f, 14, W / 2 + 3.5f, 14.6f, 148, 170, 0x2e8a4a, Enamel);
        b.box(W / 2 - 11, 14, W / 2 + 11, 14.6f, 155.5f, 162.5f, 0x2e8a4a, Enamel);
        b.box(W - 5, 14, W - 3, 15.5f, 155, 163, steel, Metal);
        break;
    case RangeHood:
        b.slope(0, 0, W, D, 156, 186, 163, chrome, Metal);
        b.box(0, wall, W, D, 150, 157, chrome, Metal);
        b.box(W / 2 - 13, wall, W / 2 + 13, 24, 160, 268, chrome, Metal);
        for (int i = 0; i < 3; ++i)
            b.box(W / 2 - 7 + i * 5, D, W / 2 - 4 + i * 5, D + .8f, 152, 154.5f, i ? dark : red);
        break;
    case NeonSign: { // Bent tubes on a dark board: a word nobody will read again.
        b.box(0, wall, W, 1, 166, 214, black);
        auto tube = [&](float x0, float x1, float y0, float y1, unsigned c) { b.box(x0, 1, x1, 3.4f, y0, y1, c, Indicator); };
        tube(4, W - 4, 169, 171, Second), tube(4, W - 4, 209, 211, Second);
        tube(4, 6, 171, 209, Second), tube(W - 6, W - 4, 171, 209, Second);
        for (int i = 0; i < 3; ++i) { // B A R.
            const float x = 16 + i * 25, r = x + 16;
            tube(x, x + 2.5f, 177, 203, Main);
            tube(x + 2.5f, r, 200.5f, 203, Main);
            tube(x + 2.5f, r, 189, 191.5f, Main);
            tube(r - 2.5f, r, i == 2 ? 191.5f : 177, 200.5f, Main);
            if (i == 0)
                tube(x + 2.5f, r - 2.5f, 177, 179.5f, Main);
            if (i == 2)
                tube(r - 6, r - 3.5f, 177, 189, Main);
        }
        break;
    }
    case MenuBoard:
        frame(b, 0, W, 145, 213, 3, 0x8a6a4a);
        b.box(3, 1.5f, W - 3, 1.9f, 148, 210, 0x26302c, Cloth);
        for (int c : {0, 1, 2}) {
            const float x = 10 + c * 50;
            b.box(x, 1.9f, x + 28, 2.2f, 200, 204, c == 1 ? yellow : white);
            for (int i = 0; i < 6; ++i) {
                const unsigned h = hash(b.seed + c * 11 + i);
                b.box(x, 1.9f, x + 14 + h % 14, 2.2f, 190 - i * 7, 192 - i * 7, 0xc8ccc6);
                b.box(x + 33, 1.9f, x + 40, 2.2f, 190 - i * 7, 192 - i * 7, yellow);
            }
        }
        break;
    // ---- On a counter ----
    case Microwave:
        b.box(1, 4, W - 1, D - 4, 91, 119, Main, Enamel);
        b.box(2, D - 4, 35, D - 3, 92, 118, black, Glaze);
        b.box(5, D - 3, 32, D - 2.6f, 96, 114, 0x2a3034, Glaze);
        b.box(36, D - 4, 48, D - 3, 92, 118, shade(b.resolve(Main), .8f), Enamel);
        b.box(37.5f, D - 3, 46.5f, D - 2.6f, 111, 115, 0x5ad08a, Indicator);
        for (int i = 0; i < 9; ++i)
            b.box(38 + i % 3 * 3, D - 3, 40 + i % 3 * 3, D - 2.5f, 97 + i / 3 * 4, 99.5f + i / 3 * 4, white);
        break;
    case CoffeeMaker:
        b.box(5, 6, 25, 26, 90, 94, Main, Enamel);
        b.box(5, 6, 25, 13, 94, 116, Main, Enamel);
        b.box(5, 6, 25, 25, 114, 123, Main, Enamel);
        b.round(8, 13.5f, 21, 25, 94, 106, 0x3a2418, Glaze);
        b.box(21, 18, 24, 20, 97, 105, black);
        b.box(9, 25, 12, 25.5f, 117, 119, 0xff7b13, Indicator);
        break;
    case Radio:
        b.box(3, 4, W - 3, 16, 90, 109, Main, Enamel);
        disc(b, 13, 99, 7, 16, 16.6f, dark, Cloth, false);
        b.box(23, 16, W - 6, 16.6f, 101, 106, glow, Indicator);
        for (float x : {24.f, 31.f})
            disc(b, x + 1, 95, 2, 16, 17.5f, chrome, Metal, false);
        b.box(8, 9, W - 8, 11, 109, 111, chrome, Metal);
        b.box(W - 7, 7, W - 6.2f, 7.8f, 109, 134, chrome, Metal);
        break;
    // ---- On the floor ----
    case GrandfatherClock:
        b.box(0, 0, W, D, 0, 26, Main, Grain);
        b.box(6, 2, W - 6, D - 4, 26, 150, Main, Grain);
        b.box(11, D - 4, W - 11, D - 3.6f, 34, 144, 0x2a2420, Glaze);
        b.box(W / 2 - .8f, D - 3.6f, W / 2 + .8f, D - 3, 62, 142, brass, Metal);
        disc(b, W / 2, 60, 7, D - 3.6f, D - 2.6f, brass, Metal, false);
        for (float x : {15.f, W - 19})
            b.box(x, D - 3.6f, x + 4, D - 2.6f, 92, 116, brass, Metal);
        b.box(1, 0, W - 1, D, 150, 200, Main, Grain);
        disc(b, W / 2, 175, 18, D, D + .6f, brass, Metal, false);
        disc(b, W / 2, 175, 16, D + .6f, D + 1, 0xf0e8d0, Porcelain, false);
        hands(b, W / 2, 175, 14, D + 1, black);
        b.box(-1, 0, W + 1, D + 1, 200, 204, Main, Grain);
        wedge(b, 4, W / 2, 2, D - 2, 204, 205, 214, Main, Grain), wedge(b, W / 2, W - 4, 2, D - 2, 204, 214, 205, Main, Grain);
        break;
    case Piano:
        b.box(0, 0, W, 30, 0, 118, Main, Enamel);
        b.box(-1, -1, W + 1, 32, 118, 121, shade(b.resolve(Main), 1.2f), Enamel);
        b.box(0, 30, W, 56, 60, 72, Main, Enamel);
        for (float x : {0.f, W - 7})
            b.box(x, 30, x + 7, 56, 0, 78, Main, Enamel);
        b.box(8, 32, W - 8, 54, 72, 74, 0xf4f2ea, Porcelain);
        for (int i = 0; i < 24; ++i)
            if (i % 7 != 2 && i % 7 != 6)
                b.box(12 + i * 5.4f, 32, 14.5f + i * 5.4f, 45, 74, 75.4f, black);
        b.box(W / 2 - 24, 30, W / 2 + 24, 32, 86, 110, shade(b.resolve(Main), 1.3f), Enamel);
        b.box(W / 2 - 18, 32, W / 2 + 18, 33, 88, 108, paper);
        for (float x : {-9.f, -1.5f, 6.f})
            b.box(W / 2 + x, 30, W / 2 + x + 3, 38, 3, 5, brass, Metal);
        break;
    case Fireplace: { // Brick chest, dark mouth, a mantel with things on it. The logs are cold.
        const Finish m = b.resolve(Main) == 0xa86d52 ? Brick : Stone;
        b.box(0, 0, 32, 36, 0, 106, Main, m), b.box(W - 32, 0, W, 36, 0, 106, Main, m);
        b.box(32, 0, W - 32, 36, 74, 106, Main, m);
        b.box(32, 0, W - 32, 8, 0, 74, 0x1c1816, Cement);
        b.box(0, 0, W, D, 0, 6, Second, Stone);
        b.box(-4, wall, W + 4, 42, 106, 112, 0x5a3a26, Grain);
        for (int i = 0; i < 3; ++i)
            b.box(38 + i * 4, 12 + i * 7, W - 38 - i * 3, 18 + i * 7, i == 1 ? 14 : 8, i == 1 ? 21 : 15, 0x4a3424, Grain);
        b.box(38, 34, W - 38, 35.5f, 6, 9, dark, Metal);
        for (float x = 40; x < W - 40; x += 8)
            b.box(x, 34, x + 1, 35, 9, 30, dark, Metal);
        b.box(38, 34, W - 38, 35.5f, 30, 32, brass, Metal);
        b.round(12, 14, 22, 24, 112, 128, 0x5a7896, Porcelain);
        b.box(W - 34, 14, W - 14, 16, 112, 130, brass, Metal), b.box(W - 32, 16, W - 16, 16.4f, 114, 128, 0xb8b0a0, Glaze);
        break;
    }
    case WoodStove:
        for (float x : {8.f, W - 14})
            for (float z : {8.f, D - 14})
                b.box(x, z, x + 6, z + 6, 0, 16, black, Metal);
        b.box(4, 4, W - 4, D - 6, 16, 80, 0x34363a, Metal);
        b.box(0, 0, W, D - 2, 80, 85, 0x26282a, Metal);
        b.box(14, D - 6, W - 14, D - 4, 30, 66, 0x1e2022, Metal);
        b.box(19, D - 4, W - 19, D - 3.4f, 38, 60, 0x4a2414, Glaze);
        b.box(W - 19, D - 4, W - 16, D - 1, 44, 54, brass, Metal);
        b.round(W / 2 - 8, 8, W / 2 + 8, 24, 85, 262, 0x2a2c2e, Metal);
        b.round(10, 26, 28, 44, 85, 99, 0x8a2e2a, Enamel);
        break;
    case Jukebox: {
        b.box(2, 4, W - 2, D - 6, 0, 104, Main, Enamel);
        b.box(0, 2, W, D - 2, 0, 8, dark, Metal);
        disc(b, W / 2, 104, W / 2 - 2, 4, D - 6, Main, Enamel, false);
        disc(b, W / 2, 104, 36, D - 6, D - 5, Second, Indicator, false);
        disc(b, W / 2, 104, 30, D - 5, D - 4, 0x2a2420, Glaze, false);
        disc(b, W / 2, 108, 14, D - 4, D - 3.4f, black, Glaze, false);
        disc(b, W / 2, 108, 4, D - 3.4f, D - 3, red, Plain, false);
        for (float x : {5.f, W - 11})
            b.box(x, D - 6, x + 6, D - 4, 10, 100, Second, Indicator);
        b.box(16, D - 6, W - 16, D - 3, 70, 84, chrome, Metal);
        for (int i = 0; i < 8; ++i)
            b.box(20 + i * 6.5f, D - 3, 24 + i * 6.5f, D - 2, 74, 79, i % 2 ? white : red);
        for (int i = 0; i < 5; ++i)
            b.box(20 + i * 11, D - 6, 25 + i * 11, D - 4.5f, 14, 62, chrome, Metal);
        break;
    }
    case Arcade:
        b.box(3, 6, W - 3, D - 14, 0, 96, Main);
        b.box(3, 6, W - 3, 46, 96, 178, black);
        for (float x : {0.f, W - 3}) { // Side panels.
            b.box(x, 4, x + 3, D - 6, 0, 104, Main);
            b.box(x, 4, x + 3, 58, 104, 180, Main);
        }
        b.slope(3, 46, W - 3, D - 6, 92, 108, 98, black);
        b.slope(9, 40, W - 9, 52, 108, 152, 112, screen, Glaze);
        b.box(16, 46.5f, W - 16, 47.5f, 124, 138, 0x3ab0d0, Indicator);
        b.box(3, 40, W - 3, 58, 156, 178, dark);
        b.box(6, 58, W - 6, 58.6f, 159, 175, Second, Indicator);
        b.box(18, D - 24, 20, D - 22, 100, 112, chrome, Metal), b.round(15.5f, D - 26.5f, 22.5f, D - 19.5f, 111, 117, red);
        for (int i = 0; i < 3; ++i)
            b.round(36 + i * 8, D - 25, 41 + i * 8, D - 20, 98, 103, i == 1 ? yellow : red);
        b.box(22, D - 14, 48, D - 13, 30, 58, dark, Metal);
        for (float x : {27.f, 38.f})
            b.box(x, D - 13, x + 5, D - 12.4f, 44, 52, red, Indicator);
        break;
    case PopcornMachine: {
        for (float x : {6.f, W - 20}) // Wheels of the cart.
            disc(b, x + 7, 12, 12, D - 12, D - 9, black, Metal, false), disc(b, x + 7, 12, 4, D - 9, D - 8, yellow, Metal, false);
        b.box(2, 4, W - 2, D - 12, 14, 86, Main, Enamel);
        for (int i = 0; i < 4; ++i)
            b.box(8 + i * 13, D - 12, 13 + i * 13, D - 11.6f, 16, 80, white);
        b.box(0, 2, W, D - 8, 86, 90, chrome, Metal);
        b.box(6, 8, W - 6, D - 14, 90, 108, 0xf0dc98, Cloth); // What is left inside.
        for (float x : {4.f, W - 7})
            for (float z : {6.f, D - 14})
                b.box(x, z, x + 3, z + 3, 90, 150, Main, Metal);
        b.round(20, 18, 40, 36, 128, 142, chrome, Metal);
        b.box(0, 2, W, D - 8, 150, 164, Main, Enamel);
        b.box(6, D - 8, W - 6, D - 7.4f, 152.5f, 161.5f, glow, Indicator);
        break;
    }
    case Dryer:
        b.box(0, 0, W, D, 5, 89, Main, Metal);
        b.box(2, 1, W - 2, D - 3, 0, 5, dark, Metal);
        b.box(0, 0, W, D, 89, 90, Main, Metal);
        b.box(0, 0, W, 8, 90, 104, Main, Metal);
        for (float x : {12.f, 44.f})
            disc(b, x, 97, 3.5f, 8, 9.5f, steel, Metal, false);
        b.box(22, 8, 36, 8.5f, 94, 100, dark);
        b.box(11, D, W - 11, D + 1.5f, 24, 70, shade(b.resolve(Main), .93f), Metal); // A square door: not the washer.
        b.box(15, D + 1.5f, 19, D + 3, 42, 52, steel, Metal);
        b.box(36, D, W - 6, D + 1, 10, 18, dark);
        break;
    case ChestFreezer:
        b.box(2, 2, W - 2, D - 3, 0, 5, dark);
        b.box(0, 0, W, D - 1, 5, 78, 0xeceeec, Enamel);
        b.box(0, 0, W, D, 79, 90, 0xf6f6f2, Enamel, 0xf6f6f2, Enamel);
        b.box(W / 2 - 10, D, W / 2 + 10, D + 2, 82, 85, steel, Metal);
        b.box(W - 26, D - 1, W - 8, D - .4f, 8, 20, 0x8a8f8c, Metal);
        b.box(W - 14, D - 1, W - 11, D - .2f, 24, 27, 0x5ad08a, Indicator);
        break;
    case Ottoman:
        b.legs(4, 4, W - 4, D - 4, 5, 0, 9, 0x3a2a20);
        b.box(0, 0, W, D, 9, 36, Main, Cloth);
        b.box(1, 1, W - 1, D - 1, 36, 44, shade(b.resolve(Main), 1.1f), Cloth);
        b.box(W / 2 - 1.5f, D / 2 - 1.5f, W / 2 + 1.5f, D / 2 + 1.5f, 44, 45, shade(b.resolve(Main), .7f), Cloth);
        break;
    case BarCounter: { // Its front looks at the guests.
        b.box(0, 6, W, D - 12, 6, 102, Main, Grain);
        b.box(2, 8, W - 2, D - 16, 0, 6, dark);
        b.box(-2, 0, W + 2, D, 102, 108, Second, Stone);
        for (float x = 6; x < W - 20; x += 36)
            b.box(x, D - 12, x + 30, D - 10.5f, 20, 94, shade(b.resolve(Main), .85f), Grain);
        b.box(0, D - 5, W, D - 2, 14, 17, brass, Metal); // Foot rail.
        for (float x : {6.f, W / 2, W - 9})
            b.box(x, D - 11, x + 3, D - 4, 13, 16, brass, Metal);
        for (int i = 0; i < 5; ++i) {
            static constexpr unsigned bottles[] = {0x2e5a3a, 0x7a4a1e, 0xc8d4d8, 0x8a2e2a, 0x2e4a6a};
            const float x = 14 + i * 11 + b.seed % 5;
            b.round(x, 7, x + 7, 14, 108, 126, bottles[(b.seed + i) % 5], Glaze), b.round(x + 2, 9, x + 5, 12, 126, 134, bottles[(b.seed + i) % 5], Glaze);
        }
        for (float x : {84.f, 96.f, 128.f})
            b.round(x, 26, x + 8, 34, 108, 119, 0xc8d8dc, Glaze);
        break;
    }
    case DisplayCase:
        b.box(0, 0, W, D, 0, 52, Main, Grain);
        b.box(0, 0, W, 2, 52, 108, 0x3a3c40);
        for (float y : {54.f, 80.f}) {
            b.box(3, 2, W - 3, D - 3, y - 2, y, y < 60 ? 0x7a2e34 : 0xa8c0c8, y < 60 ? Cloth : Glaze);
            for (int i = 0; i < 6; ++i) {
                const unsigned h = hash(b.seed + i * 5 + unsigned(y));
                const float x = 9 + i * 18;
                h % 3 ? b.box(x, 14, x + 9, 30, y, y + 4 + h % 9, h % 2 ? brass : 0x4a5a6c, Metal)
                      : b.round(x, 14, x + 9, 26, y, y + 8, chrome, Metal);
            }
        }
        for (float x : {0.f, W - 2.5f})
            for (float z : {0.f, D - 2.5f})
                b.box(x, z, x + 2.5f, z + 2.5f, 52, 108, steel, Metal);
        b.box(0, D - 2.5f, W, D, 105.5f, 110, steel, Metal), b.box(0, 0, W, 4, 107, 110, steel, Metal);
        b.box(0, 4, 2.5f, D - 2.5f, 107, 110, steel, Metal), b.box(W - 2.5f, 4, W, D - 2.5f, 107, 110, steel, Metal);
        break;
    case ClothesRack:
        for (float x : {4.f, W - 7}) {
            b.box(x, 4, x + 3, D - 4, 4, 7, steel, Metal);
            b.box(x, D / 2 - 1.5f, x + 3, D / 2 + 1.5f, 7, 156, steel, Metal);
        }
        b.box(4, D / 2 - 1.5f, W - 4, D / 2 + 1.5f, 153, 156, steel, Metal);
        for (int i = 0; i < 14; ++i) {
            static constexpr unsigned cloth[] = {0x4a5a6c, 0x8a3a32, 0xd8d0c0, 0x2e2c2a, 0x6a7a4a, 0xc0963a, 0x7a5a7a};
            const unsigned h = hash(b.seed + i);
            const float x = 11 + i * 7.1f;
            if (h % 9 == 0)
                continue;
            b.slope(x, D / 2 - 19, x + 4.5f, D / 2, 90 + h % 24, 138, 148, cloth[(h >> 5) % 7], Cloth);
            b.slope(x, D / 2, x + 4.5f, D / 2 + 19, 90 + h % 24, 148, 138, cloth[(h >> 5) % 7], Cloth);
        }
        break;
    case Mannequin: {
        constexpr unsigned skin = 0xe4d4c0;
        b.round(10, 10, 40, 40, 0, 3, chrome, Metal);
        for (float x : {16.f, 26.f})
            b.box(x, 20, x + 8, 30, 3, 84, Second, Cloth);
        b.box(14, 18, 36, 32, 82, 100, Second, Cloth);
        b.box(12, 17, 38, 33, 98, 144, Main, Cloth);
        for (float x : {5.f, 38.f})
            b.box(x, 20, x + 7, 29, 104, 143, Main, Cloth), b.box(x + 1, 21, x + 6, 28, 82, 104, skin, Porcelain);
        b.box(22, 22, 28, 28, 144, 152, skin, Porcelain);
        b.round(17, 16, 33, 34, 152, 176, skin, Porcelain);
        break;
    }
    case MagazineStand:
        b.box(0, 0, W, 3, 0, 148, Main);
        for (float x : {0.f, W - 3})
            b.box(x, 0, x + 3, D, 0, 60, Main), b.slope(x, 3, x + 3, D, 60, 146, 60, Main);
        for (int r = 0; r < 4; ++r) {
            const float y = 14 + r * 33, z = 28 - r * 7;
            b.box(3, 3, W - 3, z + 6, y, y + 2, Main), b.box(3, z + 5, W - 3, z + 6, y + 2, y + 8, Main);
            for (int i = 0; i < 4; ++i) {
                static constexpr unsigned covers[] = {0xa83a32, 0x2e4a7a, 0xe0b040, 0xe8e4dc, 0x3a6a5a, 0xc06a8a};
                const unsigned h = hash(b.seed + r * 9 + i);
                if (h % 7 == 0)
                    continue;
                const float x = 5 + i * 18;
                b.box(x, z, x + 16, z + 2, y + 2, y + 24, covers[(h >> 4) % 6]);
                b.box(x + 2, z + 2, x + 14, z + 2.4f, y + 18, y + 22, h & 64 ? white : yellow);
            }
        }
        break;
    case Dumpster:
        for (float x : {10.f, W - 22})
            for (float z : {8.f, D - 20})
                b.round(x, z, x + 12, z + 12, 0, 12, black, Metal);
        b.box(0, 4, W, D - 4, 12, 104, Main, Metal);
        b.box(-2, 2, W + 2, D - 2, 100, 106, shade(b.resolve(Main), .8f), Metal);
        for (int i = 0; i < 5; ++i)
            b.box(14 + i * 36, D - 4, 19 + i * 36, D - 1, 14, 100, shade(b.resolve(Main), .85f), Metal);
        for (float x : {1.f, W / 2 + 1})
            b.slope(x, 3, x + W / 2 - 2, D - 3, 104, 128, 109, 0x26282a, Cement);
        for (float x : {-5.f, W})
            b.box(x, 30, x + 5, 80, 66, 74, shade(b.resolve(Main), .8f), Metal);
        break;
    case DryingRack:
        for (float x : {1.f, W - 3})
            for (float z : {2.f, D - 4})
                b.box(x, z, x + 2, z + 2, 0, 100, white, Metal);
        for (int i = 0; i < 6; ++i)
            b.box(1, 3 + i * 10.4f, W - 1, 4.2f + i * 10.4f, 99, 100.2f, white, Metal);
        b.box(1, 3, W - 1, 4.2f, 40, 41.2f, white, Metal), b.box(1, D - 4, W - 1, D - 2.8f, 40, 41.2f, white, Metal);
        for (int i = 0; i < 5; ++i) {
            static constexpr unsigned cloth[] = {0xe8e4dc, 0x5a7896, 0x8a4a4a, 0xc8b89a, 0x6a8a6a};
            const unsigned h = hash(b.seed + i);
            const float x = 6 + h % 40, z = 3 + i * 10.4f;
            b.box(x, z - .8f, x + 26 + (h >> 6) % 20, z + 2, 58 + (h >> 10) % 20, 101.5f, cloth[(h >> 3) % 5], Cloth);
        }
        break;
    case Statue: { // A bust on a column.
        constexpr unsigned stone = 0xdcdad4;
        b.box(3, 3, W - 3, D - 3, 0, 10, 0x8a8a86, Stone);
        b.box(9, 9, W - 9, D - 9, 10, 108, 0x9a9a96, Stone);
        b.box(5, 5, W - 5, D - 5, 108, 116, 0x8a8a86, Stone);
        b.round(17, 17, 33, 33, 116, 124, stone, Porcelain);
        b.slope(7, 14, 25, 35, 124, 144, 138, stone, Porcelain), b.slope(25, 14, 43, 35, 124, 144, 138, stone, Porcelain);
        b.box(21, 19, 29, 30, 142, 152, stone, Porcelain);
        b.round(16, 14, 34, 36, 151, 176, stone, Porcelain);
        b.round(15, 13, 35, 31, 166, 181, shade(stone, .9f), Porcelain);
        b.box(23.5f, 35, 26.5f, 38, 158, 165, stone, Porcelain);
        break;
    }
    case Vanity:
        b.legs(2, 2, W - 2, D - 2, 4, 0, 58, 0x3a2a20);
        b.box(0, 0, W, D - 2, 56, 74, Main, Grain);
        b.fronts(0, W, D, 58, 73, 3, 1, Main, true);
        b.box(0, 0, W, D, 74, 77, Main, Grain);
        b.box(W / 2 - 26, 2, W / 2 + 26, 5, 80, 166, Main, Grain);
        b.box(W / 2 - 23, 5, W / 2 + 23, 5.4f, 83, 163, 0x91c8e3, Mirror);
        for (int i = 0; i < 4; ++i) {
            static constexpr unsigned pots[] = {0xe0a0b0, 0xc8d8dc, brass, 0x7a3a5a};
            const float x = i < 2 ? 5 + i * 10 : W - 24 + (i - 2) * 11;
            b.round(x, 10 + i % 2 * 6, x + 7, 17 + i % 2 * 6, 77, 84 + i * 3 % 7, pots[i], Glaze);
        }
        break;
    case Safe:
        b.box(0, 0, W, D - 4, 0, 88, Main, Metal);
        b.box(2, D - 4, W - 2, D, 3, 85, shade(b.resolve(Main), 1.15f), Metal);
        disc(b, W / 2 + 6, 50, 7, D, D + 2, chrome, Metal, false), disc(b, W / 2 + 6, 50, 3, D + 2, D + 4, black, Metal, false);
        b.box(12, D, 15, D + 3, 38, 58, chrome, Metal);
        for (float y : {14.f, 66.f})
            b.box(-1, D - 6, 3, D + 1, y, y + 10, dark, Metal);
        break;
    case Ladder: // Leaning on the wall.
        for (int i = 0; i < 7; ++i) {
            const float z = 17 - i * 2.4f, y = i * 31;
            for (float x : {3.f, W - 7})
                b.box(x, z - 2.4f, x + 4, z + 2.2f, y, y + 31.5f, Main, Metal);
            b.box(7, z - 1.5f, W - 7, z + 1.5f, y + 14, y + 17, shade(b.resolve(Main), .85f), Metal);
        }
        break;
    case Speaker:
        b.box(2, 2, W - 2, D - 2, 0, 108, 0x2a2a2c);
        b.box(4, D - 2, W - 4, D - 1.4f, 4, 104, 0x3a3a3e, Cloth);
        disc(b, W / 2, 32, 14, D - 1.4f, D - .6f, black, Cement, false), disc(b, W / 2, 32, 5, D - .6f, D, 0x5a5e62, Metal, false);
        disc(b, W / 2, 68, 10, D - 1.4f, D - .6f, black, Cement, false), disc(b, W / 2, 68, 3.5f, D - .6f, D, 0x5a5e62, Metal, false);
        disc(b, W / 2, 92, 5, D - 1.4f, D - .6f, chrome, Metal, false);
        break;
    case Ficus:
        b.round(13, 13, 47, 47, 0, 34, Main, Cement);
        b.round(11, 11, 49, 49, 32, 38, Main, Cement, 0x3a2a1e, Cement);
        b.round(27, 27, 33, 33, 38, 150, 0x6a5238, Plain);
        leaves(b, 30, 30, 38, 84, 4.6f, 20, b.resolve(Second));
        break;
    case Gurney:
        for (float x : {10.f, W - 16})
            for (float z : {20.f, 172.f})
                b.round(x, z, x + 7, z + 7, 0, 10, black, Metal), b.box(x + 2, z + 2, x + 5, z + 5, 10, 58, steel, Metal);
        b.box(12, 24, W - 12, 178, 28, 31, steel, Metal);
        b.box(6, 4, W - 6, 196, 58, 63, steel, Metal);
        b.box(8, 6, W - 8, 194, 63, 74, 0xdce6e8, Cloth);
        b.slope(16, 10, W - 16, 42, 74, 84, 79, white, Cloth);
        b.box(7, 90, W - 7, 194, 72, 76, 0x7aa0a8, Cloth);
        for (float x : {2.f, W - 5})
            b.box(x, 60, x + 3, 150, 82, 85, steel, Metal), b.box(x, 62, x + 3, 65, 60, 82, steel, Metal), b.box(x, 145, x + 3, 148, 60, 82, steel, Metal);
        break;
    case HandTruck:
        for (float x : {4.f, W - 14})
            disc(b, 12, 11, 11, x, x + 9, black, Cement, true);
        b.box(8, 20, W - 8, D, 2, 4, steel, Metal);
        for (float x : {14.f, W - 18})
            b.box(x, 14, x + 4, 18, 4, 116, Main, Metal);
        for (float y : {30.f, 62.f, 94.f, 113.f})
            b.box(14, 14, W - 14, 18, y, y + 4, Main, Metal);
        b.box(13, 20, W - 13, D - 2, 4, 36, 0xb08a5a, Cloth);
        if (b.seed % 2)
            b.box(16, 20, W - 18, D - 6, 36, 60, 0x9a7a52, Cloth);
        break;
    // ---- In the yard ----
    case PicnicTable:
        for (float z : {0.f, 135.f}) // Benches.
            b.box(0, z, W, z + 25, 41, 45, Main, Grain);
        for (int i = 0; i < 4; ++i)
            b.box(0, 45 + i * 18, W, 61.5f + i * 18, 71, 75, Main, Grain);
        for (float x : {24.f, W - 30}) {
            b.box(x, 6, x + 6, 154, 35, 41, Main, Grain);
            b.box(x, 48, x + 6, 112, 65, 71, Main, Grain);
            for (float z : {30.f, 122.f})
                b.box(x, z, x + 6, z + 8, 0, 41, Main, Grain);
            for (float z : {50.f, 102.f})
                b.box(x, z, x + 6, z + 8, 41, 65, Main, Grain);
        }
        break;
    case DogHouse:
        b.box(6, 8, W - 6, D - 10, 0, 50, Second, Grain);
        wedge(b, 6, W / 2, 8, D - 10, 50, 52, 84, Second, Grain), wedge(b, W / 2, W - 6, 8, D - 10, 50, 84, 52, Second, Grain);
        b.box(W / 2 - 14, D - 10, W / 2 + 14, D - 9.4f, 3, 36, 0x1c1816);
        disc(b, W / 2, 36, 14, D - 10, D - 9.4f, 0x1c1816, Plain, false);
        for (int side : {0, 1}) { // The roof, thin and wider than the box.
            const float x0 = side ? W / 2 : 0, x1 = side ? W : W / 2;
            Ground r[4] = {{x0, 2}, {x1, 2}, {x1, D - 4}, {x0, D - 4}};
            float lo[4] = {side ? 86.f : 46.f, side ? 46.f : 86.f, side ? 46.f : 86.f, side ? 86.f : 46.f}, hi[4];
            for (int i = 0; i < 4; ++i)
                hi[i] = lo[i] + 5;
            b.shape(r, 4, lo, hi, b.resolve(Main), Plain);
        }
        b.box(W / 2 - 11, D - 9.4f, W / 2 + 11, D - 9, 56, 62, white);
        break;
    case BirdBath:
        b.round(14, 14, 46, 46, 0, 6, Main, Cement);
        b.round(24, 24, 36, 36, 6, 68, Main, Cement);
        b.round(16, 16, 44, 44, 68, 74, Main, Cement);
        b.round(1, 1, 59, 59, 74, 84, Main, Cement);
        b.round(6, 6, 54, 54, 84, 84.6f, 0x6a94a4, Glaze);
        break;
    case Gnome:
        b.round(6, 6, 24, 24, 0, 4, 0x5a7a40, Cement);
        for (float x : {8.f, 16.f})
            b.box(x, 11, x + 6, 21, 4, 10, 0x2e2420);
        b.round(6, 7, 24, 23, 10, 28, Second, Enamel);
        b.box(6, 7, 24, 23.4f, 15, 17.5f, black);
        b.round(8.5f, 9, 21.5f, 21, 28, 38, 0xe0b090, Enamel);
        b.slope(9, 17, 21, 23, 20, 33, 30, white, Cloth); // The beard.
        b.round(7, 7, 23, 23, 37, 43, Main, Enamel), b.round(9.5f, 9.5f, 20.5f, 20.5f, 43, 50, Main, Enamel), b.round(12.5f, 12.5f, 17.5f, 17.5f, 50, 59, Main, Enamel);
        break;
    case SwingSet: {
        b.box(6, 76, W - 6, 84, 192, 200, Main, Metal);
        for (float x : {6.f, W - 14})
            for (int side : {-1, 1}) { // Legs spread from the bar to the ground.
                const float foot = 80 + side * 76.f, z0 = std::min(foot, 80.f), z1 = std::max(foot, 80.f);
                Ground r[4] = {{x, z0}, {x + 8, z0}, {x + 8, z1}, {x, z1}};
                const float a = side < 0 ? 0.f : 180.f, c = side < 0 ? 180.f : 0.f;
                float lo[4] = {a, a, c, c}, hi[4] = {a + 18, a + 18, c + 18, c + 18};
                b.shape(r, 4, lo, hi, b.resolve(Main), Metal);
            }
        for (float x : {70.f, 180.f}) {
            for (float r : {x, x + 42})
                b.box(r, 79, r + 1.5f, 80.5f, 46, 192, steel, Metal);
            b.box(x - 1, 70, x + 45, 90, 42, 46, Second, Cement);
        }
        break;
    }
    default:
        return false;
    }
    return true;
}
} // namespace shapes3d
