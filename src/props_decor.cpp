#include "forms.h"

// What hangs on the walls and stands on the counters: shelves, clocks, pictures, a microwave. The floor and the yard
// are in props_room.cpp. Real measures in centimetres, as in props.cpp: x across, z from the back to the front, y up.
// What hangs starts 2.5 cm behind its footprint (wall below): an inner wall is thinner than the 10 cm of the grid.
namespace shapes3d {
namespace {
constexpr unsigned black = 0x1e2022, white = 0xf2f1ec, paper = 0xe8e4da, red = 0xa8322a, blue = 0x2e4a7a, green = 0x3a6a42,
                   chrome = 0xc8ccce, iron = 0x2c2d2f;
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
    {TowelRack, {{0xe0d8c8}, {0x5e7688}, {0x86504c}, {0x74876c}, {0xb09a72}}, 5},
    {CoatRack, {{0x4a5a6c, 0x7a3a30}, {0x6a6e48, 0x2e2c2a}, {0x8a7a62, 0x3e4c62}, {0x2e2c2a, 0xb09050}}, 4},
    {WallPhone, {{0xe4dcc4}, {0xa83a32}, {0x2e3032}, {0x6a8a7a}}, 4},
    {WallLamp, {{brass, 0xf0e4c0}, {0x2e2c2a, 0xf0eadc}, {chrome, 0xf4f2ea}}, 3},
    {NeonSign, {{0xff5a9a, 0x5ae0f0}, {0xff5a3a, 0xffd050}, {0x5af08a, 0xf0f0e0}, {0x6a8aff, 0xff6ab0}}, 4},
    {Microwave, {{0xd8dadc}, {0x2e3032}, {0xf0eee8}}, 3},
    {CoffeeMaker, {{0x2e3032}, {0xa83a32}, {chrome}}, 3},
    {Radio, {{0x6b4a33}, {0x2e3032}, {0xa83a32}, {0x9aa58c}}, 4},
    {Piano, {{0x211c1b}, {0x4a281b}, {0x5c3c28}}, 3},
    {Fireplace, {{0x94604a, 0x55555a}, {0xb0a58e, 0x7e7464}, {0xd6d0c4, 0x7a4c3a}}, 3},
    {Jukebox, {{0x6a3020, 0xf0c060}, {0x4a3022, 0xf09a7a}, {0x7a5030, 0x9ae0b0}}, 3},
    {Arcade, {{0x2a3a58, 0xe0b040}, {0x5e2624, 0x7ad0e0}, {0x26282a, 0xe07aa0}, {0x3a2c4e, 0x8ad8a0}}, 4},
    {Ottoman, {{0x5a6a7c}, {0x7a4a2e}, {0xb8a88a}, {0x6a6e48}, {0x6e2e34}}, 5},
    {BarCounter, {{0x6b4a33, 0x2c2c2e}, {0x3a302a, 0x4a3222}, {0x8a5c3a, 0xe4e2dc}}, 3},
    {MagazineStand, {{0x5a5e60}, {0x2e3032}, {0x8a5c3a}}, 3},
    {Dumpster, {{0x35503c}, {0x34485c}, {0x6a5038}}, 3},
    {Safe, {{0x3f4448}, {0x35443a}, {0x6e7274}}, 3},
    {Ficus, {{0xb4643c, 0x4f7a43}, {0xe8e4dc, 0x3e6a3a}, {0x3a3c40, 0x5a8a4a}}, 3},
    {HandTruck, {{0x9a2c26}, {0x2c5270}, {0x3a3c40}}, 3},
    {DogHouse, {{0x7e3a32, 0xd8d2c4}, {0x3a4c62, 0xb39468}, {0x46583f, 0x9a7650}}, 3},
    {Gnome, {{red, blue}, {0x2e6a4a, 0x8a5c3a}, {blue, 0xb8382e}}, 3},
    {SwingSet, {{0x9a332b, 0xc9a23c}, {0x32566e, 0xb8622e}, {0x3b6044, 0xc79a35}}, 3},
};
// Jars, tins and boxes in a row on a board.
void jars(Builder &b, float x0, float x1, float z, float y, float most, unsigned salt) {
    static constexpr unsigned tones[] = {0x9a3a30, 0xd8d0bc, 0x5e7a8a, 0xb8904a, 0x66784e, 0x7a5238};
    float x = x0;
    for (int i = 0; x < x1 - 8; ++i) {
        const unsigned h = hash(b.seed * 13 + salt * 101 + i), tone = tones[(h >> 9) % 6];
        const float w = 7 + h % 4, tall = std::min(most, 9.f + (h >> 5) % 10), c = x + w / 2, d = z + w / 2 + (h >> 18) % 3;
        switch (h % 5) {
        case 0: break;
        case 1: // A box of cereal.
            b.box(x, z + 1, x + w, z + 6, y, y + tall, tone, Cloth);
            flat(b, x + 1, x + w - 1, y + tall * .45f, y + tall * .8f, z + 6.2f, 0xe8dfc6);
            break;
        case 2: // A tin.
            drum(b, c, d, y, y + tall * .7f, w / 2, w / 2, chrome, Brushed, 0, 10);
            drum(b, c, d, y + 1.2f, y + tall * .7f - 1.2f, w / 2 + .15f, w / 2 + .15f, tone, Plain, 0, 10);
            break;
        default: // A glass jar, full to its shoulder, and its lid.
            drum(b, c, d, y, y + tall * .66f, w / 2, w / 2, shade(tone, .9f), Gloss, 0, 10);
            drum(b, c, d, y + tall * .66f, y + tall * .82f, w / 2, w / 2 - 1.2f, 0xb4c0bf, Gloss, 0, 10);
            drum(b, c, d, y + tall * .82f, y + tall, w / 2 - .8f, w / 2 - .8f, h & 512 ? 0x9a7a4e : chrome, h & 512 ? Timbered : Brushed, 0, 10);
        }
        x += w + 2 + (h >> 14) % 4;
    }
}
void hand(Builder &b, float x, float y, float turn, float length, float w, float z, unsigned color) {
    const float s = sinf(turn), c = cosf(turn), tail = length * -.18f;
    art(b, z, {{x + s * tail - c * w, y + c * tail + s * w}, {x + s * tail + c * w, y + c * tail - s * w},
               {x + s * length + c * w * .4f, y + c * length - s * w * .4f}, {x + s * length - c * w * .4f, y + c * length + s * w * .4f}}, color);
}
// A board on two iron brackets, with a brace below.
void board(Builder &b, float W, float D, float y) {
    block(b, 0, wall, W, D, y, y + 2.6f, .7f, b.light.pass.timber.body, Timbered);
    for (float x : {12.f, W - 13.5f}) {
        b.box(x, wall, x + 1.5f, wall + .8f, y - 13, y, iron, Iron);
        b.box(x, wall, x + 1.5f, D - 3, y - 1, y, iron, Iron);
        tube(b, {x + .75f, y - 11, wall + .8f}, {x + .75f, y - 1, D - 7}, .7f, .7f, 4, iron, Iron);
    }
}
void sheetOfPaper(Builder &b, float x, float y, float w, float t, float z, unsigned color, int lines) {
    flat(b, x, x + w, y, y + t, z, color, Plain, shade(color, .93f));
    for (int i = 0; i < lines; ++i)
        flat(b, x + 1.4f, x + w - 1.6f - (i % 3) * 2, y + t - 4.4f - i * 2.4f, y + t - 3.5f - i * 2.4f, z + .1f, 0x8c8880);
}
// What a painter had in front of them: between (5, 135) and (75, 185).
void canvas(Builder &b, int style) {
    const float z = 1.4f, x0 = 5, x1 = 75, y0 = 135, y1 = 185;
    auto sky = [&](float from, unsigned low, unsigned high) { flat(b, x0, x1, from, y1, z, low, Plain, high); };
    auto ground = [&](float to, unsigned low, unsigned high) { flat(b, x0, x1, y0, to, z, low, Plain, high); };
    auto shape = [&](int layer, std::initializer_list<Ground> p, unsigned c, unsigned high = 0) { art(b, z + layer * .12f, p, c, Plain, high); };
    auto pine = [&](float x, float y, float h, unsigned c) {
        for (int i = 0; i < 3; ++i) {
            const float w = h * (.26f - i * .06f), a = y + h * (.12f + i * .26f);
            shape(4, {{x - w, a}, {x + w, a}, {x, a + h * .38f}, {x, a + h * .38f}}, shade(c, .85f + i * .12f));
        }
    };
    switch (style) {
    case 0: // Mountains over a lake.
        sky(158, 0xd8cdb4, 0x7fa0b4), ground(158, 0x33505c, 0x7e9aa0);
        shape(1, {{5, 158}, {38, 158}, {24, 179}, {19, 176}}, 0x5c6e7c, 0x8c9aa4);
        shape(1, {{30, 158}, {75, 158}, {75, 166}, {54, 182}}, 0x4c5e6c, 0x7c8c98);
        shape(2, {{49, 177.5f}, {60, 177}, {54, 182}, {54, 182}}, 0xe8ecea);
        shape(2, {{19, 174}, {28, 173}, {24, 179}, {19, 176}}, 0xdfe4e2);
        shape(3, {{5, 156}, {75, 157}, {75, 161}, {5, 162}}, 0x3c4e3a, 0x4e6246);
        shape(3, {{44, 146}, {62, 147}, {58, 149}, {48, 149}}, 0x9fb2b4);
        pine(12, 138, 22, 0x2e4232), pine(20, 136, 16, 0x36503a), pine(68, 137, 24, 0x2c3e30);
        break;
    case 1: // A sail at dusk.
        sky(154, 0xe6a767, 0x5a6684), ground(154, 0x26394a, 0x8a6a58);
        shape(1, {{5, 172}, {48, 174}, {40, 176}, {12, 175}}, 0xd08a6a), shape(1, {{34, 180}, {75, 178}, {70, 181}, {42, 182}}, 0x9a7480);
        dial(b, 26, 157, 5, z, z + .1f, 0xf6dc9c, Plain, 10);
        flat(b, x0, x1, 151, 154.2f, z + .2f, 0x2e4152);
        shape(3, {{44, 146}, {64, 146}, {61, 142.5f}, {47, 142.5f}}, 0x3a241a);
        shape(3, {{54, 147}, {63, 147.5f}, {54, 170}, {54, 170}}, 0xe8dcc4, 0xf4ecd8), shape(3, {{52.6f, 147}, {45, 147.5f}, {52.6f, 165}, {52.6f, 165}}, 0xcdbfa4);
        shape(2, {{20, 138}, {32, 139}, {30, 150}, {22, 150}}, 0x9a7a5a, 0xd8a870);
        break;
    case 2: case 6: // Plain shapes on a warm ground.
        flat(b, x0, x1, y0, y1, z, 0xcfc4ac, Plain, 0xddd4be);
        shape(1, {{12, 141}, {40, 143}, {38, 172}, {14, 175}}, style == 2 ? 0x86483a : 0x34363a);
        shape(2, {{30, 150}, {68, 153}, {67, 160}, {31, 157}}, style == 2 ? 0x34506a : 0xb08a40);
        dial(b, 56, 171, 8, z + .1f, z + .3f, style == 2 ? 0xc08a48 : 0x86483a, Plain);
        shape(3, {{48, 139}, {50, 139}, {62, 180}, {60, 180}}, 0x2c2a28);
        break;
    case 3: // A cabin by night.
        sky(150, 0x46586a, 0x161e2e), ground(150, 0x5e6e7c, 0x98a6b0);
        dial(b, 60, 174, 4.5f, z, z + .1f, 0xeeeada, Plain, 10);
        for (int i = 0; i < 7; ++i)
            flat(b, 10 + i * 9.1f, 10.7f + i * 9.1f, 168 + i * 5 % 14, 168.7f + i * 5 % 14, z + .1f, 0xd8dce0);
        shape(1, {{5, 150}, {75, 150}, {70, 160}, {20, 163}}, 0x202c34, 0x2a3844);
        shape(3, {{34, 145}, {52, 145}, {52, 154}, {34, 154}}, 0x3c2a20), shape(4, {{31, 153.5f}, {55, 153.5f}, {49, 161}, {37, 161}}, 0xc8d0d6);
        flat(b, 38, 42, 147, 151, z + .5f, 0xf0c060), flat(b, 45, 49, 145, 152, z + .5f, 0x241a14);
        pine(16, 142, 30, 0x1c2c28), pine(25, 140, 22, 0x243630), pine(66, 141, 27, 0x1e2e2a);
        break;
    case 4: // Cliffs and sea.
        sky(160, 0xdfe2d8, 0x8fb0c0), ground(160, 0x2e5c66, 0x6a98a0);
        shape(1, {{5, 135}, {34, 135}, {26, 164}, {5, 170}}, 0x6e6450, 0xa09478), shape(2, {{5, 165}, {27, 161}, {24, 166}, {5, 172}}, 0x5e7a48, 0x7c9458);
        shape(2, {{24, 135}, {48, 135}, {38, 138}, {30, 140}}, 0xe4e8e2);
        shape(1, {{44, 151}, {72, 151.6f}, {70, 152.6f}, {46, 152}}, 0xb8ccca), shape(1, {{50, 144}, {70, 145}, {66, 146}, {54, 145.4f}}, 0xa8c0be);
        shape(3, {{12, 169}, {16, 169}, {15.5f, 181}, {12.5f, 181}}, 0xeeeae0), shape(4, {{12, 173}, {16, 173}, {15.8f, 176}, {12.2f, 176}}, 0xa03a30);
        break;
    case 5: // Flowers in a jug.
        flat(b, x0, x1, 148, y1, z, 0x5e5444, Plain, 0x3a342c), flat(b, x0, x1, y0, 148, z, 0x6a4a34, Plain, 0x8a6446);
        shape(2, {{33, 141}, {47, 141}, {50, 154}, {30, 154}}, 0x8a9aa4, 0xc4ccd0);
        for (int i = 0; i < 9; ++i) {
            static constexpr unsigned bloom[] = {0xd8c8a0, 0xb0483c, 0xd09a4a};
            const float a = i * 2.4f, r = 4 + i * 1.5f, x = 40 + cosf(a) * r, y = 167 + sinf(a) * r * .75f;
            shape(1, {{x - 5, y - 3}, {x, y - 7}, {x + 5, y - 3}, {x, y + 2}}, 0x4a5c3a);
            dial(b, x, y, 3.2f, z + .2f, z + .3f, bloom[i % 3], Plain, 8);
        }
        shape(3, {{56, 141}, {64, 141}, {63, 147}, {57, 147}}, 0xa85a34, 0xc87a44);
        break;
    default: // A barn in the wheat.
        sky(158, 0xe0dcc4, 0x86a4b4), ground(158, 0x8a6a34, 0xc8a458);
        shape(1, {{5, 158}, {75, 157}, {66, 164}, {14, 165}}, 0x56684a, 0x74845c);
        shape(3, {{42, 152}, {60, 152}, {60, 164}, {42, 164}}, 0x86382c), shape(3, {{40, 163.5f}, {62, 163.5f}, {57, 172}, {45, 172}}, 0x5a5654);
        flat(b, 48, 54, 152, 160, z + .5f, 0x3a2018), flat(b, 49, 53, 165, 168, z + .5f, 0xe0d8c4);
        shape(2, {{20, 135}, {34, 135}, {46, 153}, {43, 153}}, 0x9c8a62);
        pine(18, 150, 18, 0x3e5236), pine(68, 151, 16, 0x465a3c);
    }
}
} // namespace
void volumes(Builder &b, float x0, float x1, float z0, float z1, float y0, float y1, unsigned salt) {
    static constexpr unsigned tones[] = {0x74342c, 0x2c4258, 0x3c5038, 0xa8894a, 0x4c3448, 0xc8beaa, 0x2a2a2a, 0x80583a,
                                         0x5a7484, 0x8a4630, 0x44464e, 0xa8705a};
    float x = x0;
    for (int i = 0; x < x1 - 2.5f; ++i) {
        const unsigned h = hash(b.seed * 31 + salt * 977 + i), c = tones[(h >> 20) % 12];
        const float w = std::min(2.6f + (h % 5) * .7f, x1 - x), tall = (y1 - y0) * (.66f + (h >> 4) % 34 * .01f), z = z1 - (h >> 8) % 4;
        if ((h >> 12) % 11 == 0) {
            x += 5 + (h >> 16) % 6;
            continue;
        }
        b.box(x, z0, x + w - .25f, z, y0, y0 + tall, c, Cloth, 0xd8cfb8, Plain);
        if (h & 4096)
            flat(b, x + .3f, x + w - .55f, y0 + tall * .62f, y0 + tall * .8f, z + .1f, h & 8192 ? 0xc8a860 : 0xddd4c0);
        x += w;
    }
}
void leaf(Builder &b, Point p, float angle, float length, float width, float drop, unsigned color) {
    const float c = cosf(angle), s = sinf(angle);
    auto at = [&](float along, float across, float down) { return Point{p.x + c * along - s * across, p.y - down, p.z + s * along + c * across}; };
    face(b, p, at(length * .5f, -width / 2, drop * .3f), at(length, 0, drop), at(length * .5f, width / 2, drop * .3f), nullptr, shade(color, .82f), Cloth, color);
}
Variant decorColors(int kind, int style) {
    for (const Set &s : sets)
        if (s.kind == kind)
            return s.variants[style % s.count];
    return {catalog[kind].color};
}
bool decorModel(Builder &b, int kind) {
    const float W = b.W, D = b.D;
    const unsigned wood = b.light.pass.timber.body, deep = shade(wood, .7f);
    switch (kind) {
    // ---- On the walls ----
    case WallShelf: // Two boards on brackets: books, a plant that hangs over the edge, a portrait.
        board(b, W, D, 140), board(b, W, D, 170);
        volumes(b, 5, W * .56f, 0, D - 4, 142.6f, 165, 3);
        volumes(b, W * .46f, W - 5, 0, D - 4, 172.6f, 194, 5);
        drum(b, W - 20, 10, 142.6f, 153, 4.6f, 6, 0xa0603e, Iron, 0x3a2c20);
        for (int i = 0; i < 14; ++i)
            leaf(b, {W - 20, 153.f + i % 4 * 2, 10}, i * 2.4f + b.seed % 6, 9 + i % 3 * 3, 4, i % 3 * 6 - 3.f, shade(0x58763f, .8f + i % 4 * .12f));
        b.box(10, 3, 27, 5, 172.6f, 191, deep, Timbered);
        flat(b, 11.6f, 25.4f, 174.4f, 189.4f, 5.1f, 0xc8bca4);
        flat(b, 13.6f, 23.4f, 176.4f, 187.4f, 5.2f, 0x6a7478, Plain, 0x9aa09a);
        art(b, 5.3f, {{15, 176.4f}, {22, 176.4f}, {20.4f, 181}, {16.6f, 181}}, 0x3a3634), dial(b, 18.5f, 183, 1.8f, 5, 5.4f, 0xb08a6c, Plain, 8);
        drum(b, 35, 10, 172.6f, 175, 4, 4, 0x8a9296, Brushed), drum(b, 35, 10, 175, 183, 2.6f, 2.2f, 0xddd6c2);
        break;
    case KitchenShelf: // Jars and tins, and mugs on hooks under them.
        for (float y : {150.f, 176.f}) {
            board(b, W, D - 1, y);
            jars(b, 4, W - 4, 3, y + 2.6f, y > 160 ? 15 : 20, unsigned(y));
        }
        for (int i = 0; i < 4; ++i) {
            static constexpr unsigned mugs[] = {0xe0d8c8, 0x5e7688, 0x8a4a3c, 0x7c8a68};
            const float x = 20 + i * (W - 40) / 3;
            const unsigned c = mugs[(b.seed + i) % 4];
            tube(b, {x, 150, 11}, {x, 147, 11}, .4f, .4f, 4, steel, Metal);
            drum(b, x, 11, 138, 146, 3.4f, 3.8f, c, Porcelain, shade(c, .45f), 10);
            tube(b, {x + 3.4f, 144.4f, 11}, {x + 5.8f, 142, 11}, .6f, .6f, 4, c, Porcelain), tube(b, {x + 5.8f, 142, 11}, {x + 3.4f, 139.6f, 11}, .6f, .6f, 4, c, Porcelain);
        }
        break;
    case WallClock: {
        const float c = W / 2, y = 190;
        dial(b, c, y, 17, wall, 2.4f, shade(b.resolve(Main), .85f), Gloss, 20);
        dial(b, c, y, 17, 2.4f, 3.6f, Main, Gloss, 20, 15.4f);
        dial(b, c, y, 14.6f, 3.6f, 3.7f, 0xe9e5d8, Plain, 20);
        for (int i = 0; i < 12; ++i) {
            const float a = i * PI / 6, s = sinf(a), k = cosf(a), w = i % 3 ? .35f : .8f, r = i % 3 ? 11.6f : 10.4f;
            art(b, 3.9f, {{c + s * r - k * w, y + k * r + s * w}, {c + s * r + k * w, y + k * r - s * w},
                          {c + s * 13.4f + k * w, y + k * 13.4f - s * w}, {c + s * 13.4f - k * w, y + k * 13.4f + s * w}}, black);
        }
        const float minutes = b.seed % 60, hours = (b.seed >> 7) % 12 + minutes / 60;
        hand(b, c, y, hours * PI / 6, 7.4f, 1, 4.1f, black), hand(b, c, y, minutes * PI / 30, 11.4f, .7f, 4.3f, black);
        hand(b, c, y, (b.seed >> 12) % 60 * PI / 30, 12, .25f, 4.5f, red);
        dial(b, c, y, 1.1f, 4, 4.8f, black, Plain, 8);
        break;
    }
    case Painting: {
        const bool gilt = b.seed % 2;
        moulding(b, 0, W, 130, 190, 5, wall, 3.4f, 1.6f, gilt ? 0xa08040 : 0x46301f, gilt ? Iron : Timbered);
        canvas(b, b.o.visual & 7);
        break;
    }
    case Photos: { // A family in frames of different sizes.
        static constexpr float at[][4] = {{0, 136, 26, 168}, {31, 147, 63, 170}, {33, 121, 55, 143}, {69, 131, 100, 159}, {72, 164, 94, 190}};
        static constexpr unsigned skin[] = {0xc89a7c, 0x8e6248, 0xe0b898}, clothes[] = {0x3c4a5c, 0x7a3c34, 0x5a6a4c, 0xc8bca0, 0x2e2c2c};
        for (int i = 0; i < 5; ++i) {
            const float *f = at[i], x0 = f[0], x1 = f[2], y0 = f[1], y1 = f[3], c = (x0 + x1) / 2;
            const unsigned h = hash(b.seed + i * 5);
            moulding(b, x0, x1, y0, y1, 1.8f, wall, 1.8f, 1, Main, Gloss);
            flat(b, x0 + 1.8f, x1 - 1.8f, y0 + 1.8f, y1 - 1.8f, .8f, 0xe6e0d2);
            flat(b, x0 + 4, x1 - 4, y0 + 4, y1 - 4, .9f, h % 2 ? 0x5e6e58 : 0x7c7468, Plain, h % 2 ? 0xa4b4b8 : 0xb8ae9a);
            const int people = x1 - x0 > 28 ? 3 : i == 2 ? 1 : 2;
            for (int p = 0; p < people; ++p) {
                const float x = c + (p - (people - 1) * .5f) * 6.4f, y = y0 + 4, tall = p == 1 && people == 3 ? 6.5f : 9 + (h >> (p * 3)) % 3;
                art(b, 1 + p * .1f, {{x - 3.6f, y}, {x + 3.6f, y}, {x + 2.2f, y + tall}, {x - 2.2f, y + tall}}, clothes[(h >> (p * 3 + 4)) % 5]);
                dial(b, x, y + tall + 2, 2, 1, 1.1f + p * .1f, skin[h % 3], Plain, 8);
                art(b, 1.2f + p * .1f, {{x - 2, y + tall + 2.4f}, {x + 2, y + tall + 2.4f}, {x + 1.3f, y + tall + 4.2f}, {x - 1.3f, y + tall + 4.2f}}, h & 256 ? 0x3a261c : 0x7a5a38);
            }
        }
        break;
    }
    case Poster: {
        const unsigned c = b.resolve(Main), dim = shade(c, .72f);
        b.box(4, wall, W - 4, .2f, 118, 196, 0xd8d0bc);
        flat(b, 4.8f, W - 4.8f, 118.8f, 195.2f, .3f, dim, Plain, c);
        switch (b.o.visual & 3) {
        case 0: // A road under the sun.
            for (int i = 0; i < 8; ++i) {
                const float a = i * PI / 7, e = a + .2f;
                art(b, .5f, {{30, 150}, {30, 150}, {30 + cosf(e) * 24, 150 + sinf(e) * 24}, {30 + cosf(a) * 24, 150 + sinf(a) * 24}}, shade(b.resolve(Second), .8f));
            }
            dial(b, 30, 150, 11, .4f, .7f, Second, Plain, 14);
            flat(b, 4.8f, W - 4.8f, 132, 150, .9f, shade(b.resolve(Third), .6f), Plain, Third);
            art(b, 1.1f, {{20, 132}, {40, 132}, {31, 150}, {29, 150}}, 0x3a3836), art(b, 1.2f, {{29, 133}, {31, 133}, {30.3f, 146}, {29.7f, 146}}, 0xe0d8c0);
            break;
        case 1: // The singer of some band.
            art(b, .5f, {{12, 134}, {48, 134}, {43, 152}, {17, 152}}, Third), dial(b, 30, 160, 8, .4f, .6f, Second, Plain, 12);
            art(b, .8f, {{20, 160}, {23, 171}, {37, 171}, {40, 160}}, shade(b.resolve(Third), .5f)), flat(b, 22, 38, 159, 162, .9f, black);
            art(b, .9f, {{12, 138}, {15, 134}, {46, 158}, {44, 161}}, 0x8a5c34);
            break;
        case 2: // Peaks and a tent.
            art(b, .5f, {{8, 136}, {42, 136}, {25, 174}, {25, 174}}, shade(b.resolve(Third), .8f)), art(b, .6f, {{26, 136}, {54, 136}, {42, 162}, {40, 162}}, Third);
            art(b, .7f, {{21, 165}, {29, 165}, {25, 174}, {25, 174}}, Second), art(b, .8f, {{14, 136}, {30, 136}, {22, 146}, {22, 146}}, Second);
            break;
        default: // A film: a face in half light.
            dial(b, 30, 156, 15, .4f, .5f, shade(b.resolve(Second), .55f), Plain, 14);
            art(b, .7f, {{30, 141}, {42, 147}, {45, 160}, {30, 171}}, Second), flat(b, 34, 40, 157, 159, .9f, black), flat(b, 21, 26, 157, 159, .9f, Second);
        }
        flat(b, 9, W - 9, 180, 189, .6f, Second);
        for (int i = 0; i < 5; ++i) // Letters cut out of the title.
            flat(b, 15.6f + i * 7, 16.6f + i * 7, 180, 187 - i % 2 * 3, .7f, c);
        for (float y : {122.f, 126.f})
            flat(b, y > 125 ? 11 : 17, y > 125 ? W - 11 : W - 17, y, y + 1.6f, .6f, shade(b.resolve(Second), .85f));
        for (float x : {4.f, W - 9})
            flat(b, x, x + 5, 193, 196.6f, .9f, 0xcabf9c);
        break;
    }
    case WallMirror:
        moulding(b, 0, W, 100, 190, 4.5f, wall, 3.4f, 1.4f, Main, b.resolve(Main) == brass ? Iron : Gloss);
        flat(b, 4.5f, W - 4.5f, 104.5f, 185.5f, 1.2f, 0x8fb0bd, Mirror, 0xa8c4cd);
        break;
    case MedicineCabinet:
        b.box(0, wall, W, 12.4f, 135, 190, 0xe4e3dc, Enamel);
        flat(b, .5f, W - .5f, 135.5f, 189.5f, 12.5f, 0x5a5c5c);
        for (float x : {1.f, W / 2 + .3f}) {
            const float e = x + W / 2 - 1.3f;
            b.box(x, 12.5f, e, 14, 136, 189, 0xeceae4, Enamel);
            flat(b, x + 2, e - 2, 138, 187, 14.1f, 0x86a6b2, Mirror, 0xa8c2ca);
        }
        for (float x : {W / 2 - 2.4f, W / 2 + 2.4f})
            tube(b, {x, 154, 15.2f}, {x, 163, 15.2f}, .7f, .7f, 6, chrome, Brushed);
        b.box(2, 0, W - 2, 13, 133.5f, 135, 0xcfcec6, Enamel);
        break;
    case TowelRack: {
        const unsigned c = b.resolve(Main);
        for (float x : {3.f, W - 3})
            dial(b, x, 130.5f, 2.6f, wall, -.8f, chrome, Brushed, 10), tube(b, {x, 130.5f, -.8f}, {x, 130.5f, 6.4f}, .9f, .9f, 6, chrome, Brushed);
        tube(b, {1, 130.5f, 6.4f}, {W - 1, 130.5f, 6.4f}, .9f, .9f, 6, chrome, Brushed);
        cushion(b, 8, 3.6f, 39, 9, 98, 133, c, Weave);
        for (float x : {15.f, 23.f, 31.f}) // Folds.
            flat(b, x, x + .7f, 100, 130, 9.1f, shade(c, .8f), Weave);
        flat(b, 8, 39, 103, 104.6f, 9.2f, shade(c, .68f), Weave), flat(b, 8, 39, 106, 107, 9.2f, shade(c, .68f), Weave);
        cushion(b, 43, 3.8f, 55, 8.8f, 111, 132.6f, shade(c, 1.14f), Weave);
        break;
    }
    case CoatRack: {
        b.box(0, wall, W, .6f, 162, 173, wood, Timbered);
        block(b, -1, wall, W + 1, 17, 176, 179, .8f, wood, Timbered);
        for (float x : {4.f, W - 6})
            art(b, .8f, {{x, 162}, {x + 2, 162}, {x + 2, 176}, {x, 176}}, deep, Upright), b.slope(x, .6f, x + 2, 13, 170, 171, 176, deep, Upright);
        for (int i = 0; i < 5; ++i) {
            const float x = 10 + i * 20;
            tube(b, {x, 168, .6f}, {x, 166, 6}, .8f, .8f, 6, brass, Iron), tube(b, {x, 166, 6}, {x, 170, 7.6f}, .8f, 1, 6, brass, Iron);
        }
        for (int side : {0, 1}) { // A coat and a jacket hanging by the collar, with sleeves and folds.
            const float c = side ? 70 : 30, low = side ? 108 : 94;
            const unsigned tone = b.resolve(side ? Second : Main);
            Ground hem[4] = {{c - 13, 2}, {c + 13, 2}, {c + 13, 13}, {c - 13, 13}}, chest[4] = {{c - 10, 2}, {c + 10, 2}, {c + 10, 11}, {c - 10, 11}},
                   neck[4] = {{c - 3, 3}, {c + 3, 3}, {c + 3, 8}, {c - 3, 8}};
            loft(b, hem, chest, 4, low, 148, shade(tone, .78f), Weave, tone, false), loft(b, chest, neck, 4, 148, 165, tone, Weave, shade(tone, 1.1f));
            for (int s : {-1, 1})
                tube(b, {c + s * 9.f, 153, 7}, {c + s * 13.5f, low + 16, 8}, 3.4f, 2.8f, 8, shade(tone, .9f), Weave, 0x1c1a18);
            art(b, 13.2f, {{c - .5f, low + 1}, {c + .5f, low + 1}, {c + .4f, 147}, {c - .4f, 147}}, shade(tone, .45f));
            for (int i = 0; i < 4; ++i)
                dial(b, c + 2, low + 10 + i * 9, .7f, 11, 13.6f - i * .4f, side ? brass : 0x1c1a18, Plain, 6);
            art(b, 11.5f, {{c - 7, 148}, {c - .5f, 140}, {c - .5f, 160}, {c - 3, 163}}, shade(tone, 1.15f), Weave), art(b, 11.5f, {{c + .5f, 140}, {c + 7, 148}, {c + 3, 163}, {c + .5f, 160}}, shade(tone, 1.05f), Weave);
        }
        drum(b, 48, 8, 179, 180, 9, 8.6f, 0x6e6048, Weave, 0, 14), drum(b, 48, 8, 180, 188, 5.6f, 4.6f, 0x6e6048, Weave, 0, 12), drum(b, 48, 8, 180, 182, 5.8f, 5.7f, 0x2e2824, Weave, 0, 12);
        break;
    }
    case Noteboard: {
        moulding(b, 0, W, 122, 188, 3, wall, 2.4f, 1.2f, 0x7a5a3a, Timbered);
        flat(b, 3, W - 3, 125, 185, 1, 0xa47c50, Iron);
        static constexpr unsigned notes[] = {0xe2dccb, 0xd8c56a, 0xe6e2d8, 0xcf98a2, 0x98b4c2, 0xe2dccb};
        for (int i = 0; i < 9; ++i) {
            const unsigned h = hash(b.seed + i * 7), c = notes[(h >> 15) % 6];
            const float x = 6 + i % 5 * 18.5f + h % 4, y = (i < 5 ? 156 : 130) + (h >> 4) % 5, w = 10 + (h >> 8) % 5, t = 13 + (h >> 11) % 9, z = 1.1f + i * .06f;
            if (h % 5 == 0) { // A photograph.
                flat(b, x, x + w + 2, y, y + 10, z, 0xe8e4da), flat(b, x + 1, x + w + 1, y + 2, y + 9, z + .05f, 0x5a6a5a, Plain, 0x9ab0ba);
                dial(b, x + w / 2 + 1, y + 9, .8f, z, z + 1, 0x3a5a86, Plain, 6);
                continue;
            }
            sheetOfPaper(b, x, y, w, t, z, c, w > 11 && c != 0xd8c56a ? 4 : 2);
            dial(b, x + w / 2, y + t - 1.6f, .8f, z, z + 1, h & 64 ? 0xb03a30 : 0x3a5a86, Plain, 6);
        }
        break;
    }
    case Calendar:
        for (int i = 0; i < 3; ++i) // Loose pages behind.
            flat(b, 1 + i * .3f, W - 1.f + i * .3f, 137 - i * .5f, 178, .2f - i * .3f, shade(paper, .92f - i * .06f));
        flat(b, 1, W - 1, 137.5f, 178, .4f, 0xe6e1d4), flat(b, 2, W - 2, 160, 176.5f, .6f, 0xd8c8a0, Plain, 0x86a8ba);
        art(b, .7f, {{2, 160}, {W - 2, 160}, {W - 2, 165}, {11, 170}}, 0x4e6a48, Plain, 0x6e8a5c), art(b, .8f, {{12, 160}, {W - 2, 160}, {W - 2, 171}, {21, 167}}, 0x3c5640);
        flat(b, 2, W - 2, 156, 159, .6f, 0x9a342c);
        for (int i = 0; i < 28; ++i)
            flat(b, 3.4f + i % 7 * 3.4f, 5 + i % 7 * 3.4f, 152 - i / 7 * 4, 153.8f - i / 7 * 4, .6f, i % 7 == 6 ? 0xb05a50 : 0x8c8c88);
        dial(b, 4.2f + b.seed % 7 * 3.4f, 144.9f, 1.8f, .5f, .7f, 0xb03a30, Plain, 8);
        for (int i = 0; i < 6; ++i)
            tube(b, {4.f + i * 4.4f, 177, 0}, {4.f + i * 4.4f, 179, .8f}, .4f, .4f, 4, 0x6a6c6e, Metal);
        break;
    case WallPhone: {
        const unsigned c = b.resolve(Main);
        taper(b, 2, wall, 18, 5, 131, 161, 0, 1.4f, shade(c, .85f), Gloss, c);
        dial(b, 12, 144, 5, 4.6f, 5.4f, 0xd8d4c6, Gloss, 14), dial(b, 12, 144, 2, 5.4f, 5.9f, c, Gloss, 10);
        for (int i = 0; i < 9; ++i)
            dial(b, 12 + cosf(i * .6f - .6f) * 3.6f, 144 + sinf(i * .6f - .6f) * 3.6f, .7f, 5.4f, 5.6f, 0x3a3836, Plain, 6);
        cushion(b, 2.6f, 5, 6.8f, 10, 134, 159, shade(c, .92f), Gloss);
        taper(b, 2, 5, 7.4f, 10.8f, 133, 140, .4f, 0, shade(c, .8f), Gloss, c), taper(b, 2, 5, 7.4f, 10.8f, 152.6f, 160, 0, .8f, c, Gloss);
        for (int i = 0; i < 7; ++i) { // The curled cord.
            const float s = i % 2 ? 1.2f : -1.2f, y = 133 - i * 2.4f;
            tube(b, {5 + s, y, 6}, {5 - s, y - 2.4f, 6}, .5f, .5f, 4, shade(c, .6f), Plain);
        }
        break;
    }
    case WallLamp: {
        const unsigned c = b.resolve(Main);
        dial(b, 10, 174, 5, wall, .4f, c, Brushed, 12, 4);
        tube(b, {10, 174, .4f}, {10, 170, 7}, .8f, .8f, 6, c, Brushed), tube(b, {10, 170, 7}, {10, 176, 10.4f}, .8f, .8f, 6, c, Brushed);
        drum(b, 10, 10.4f, 175, 178, 2.4f, 1.6f, c, Brushed);
        drum(b, 10, 10.4f, 177, 193, 8.4f, 5.4f, Second, Lampshade, 0xfff0c8, 14);
        drum(b, 10, 10.4f, 176.4f, 177.4f, 8.6f, 8.5f, c, Brushed, 0, 14);
        break;
    }
    case DeerTrophy: {
        constexpr unsigned fur = 0x7d5c40, pale = 0xb09a7c, horn = 0xb8a684;
        art(b, .8f, {{30, 143}, {46, 152}, {46, 184}, {30, 188}}, 0x4a3020, Timbered), art(b, .8f, {{30, 143}, {30, 188}, {14, 184}, {14, 152}}, 0x4a3020, Timbered);
        b.box(14, wall, 46, .7f, 152, 184, 0x3e281a, Timbered);
        tube(b, {30, 156, .8f}, {30, 172, 13}, 10, 6.4f, 10, fur, Weave), tube(b, {30, 153, 3}, {30, 166, 15}, 5.4f, 3.6f, 8, pale, Weave);
        tube(b, {30, 175, 10}, {30, 177, 21}, 6.4f, 5.6f, 10, fur, Weave), tube(b, {30, 177, 21}, {30, 171, 34}, 5.2f, 2.9f, 10, shade(fur, 1.1f), Weave);
        tube(b, {30, 171.3f, 33}, {30, 170.6f, 35.6f}, 2.9f, 2.3f, 8, 0x1c1816, Gloss);
        for (int s : {-1, 1}) {
            auto x = [&](float d) { return 30 + s * d; };
            tube(b, {x(4.6f), 177.6f, 19}, {x(5.5f), 178, 20}, 1.2f, 1, 8, 0x120e0c, Gloss);
            leaf(b, {x(5), 180, 13}, s > 0 ? .3f : PI - .3f, 11, 5.5f, -2, shade(fur, 1.05f));
            const Point beam[] = {{x(3), 182, 14}, {x(9), 193, 10}, {x(17), 201, 11}, {x(22), 212, 17}, {x(20), 221, 22}};
            for (int i = 0; i < 4; ++i)
                tube(b, beam[i], beam[i + 1], 1.7f - i * .3f, 1.4f - i * .3f, 6, shade(horn, .82f + i * .08f), Iron);
            tube(b, beam[1], {x(7), 201, 18}, 1.1f, .3f, 6, horn, Iron), tube(b, beam[2], {x(14), 215, 13}, 1, .3f, 6, horn, Iron), tube(b, beam[3], {x(28), 221, 15}, .8f, .3f, 6, horn, Iron);
        }
        break;
    }
    case Dartboard: {
        const float c = W / 2, y = 170;
        dial(b, c, y, 23.5f, wall, 1.6f, 0x1c1c1c, Iron, 20);
        for (int i = 0; i < 20; ++i) { // The twenty beds, with the double and the treble rings.
            const float a = (i - .5f) * PI / 10, e = a + PI / 10;
            auto ring = [&](float r, float q, float z, unsigned color) {
                art(b, z, {{c + sinf(a) * r, y + cosf(a) * r}, {c + sinf(e) * r, y + cosf(e) * r}, {c + sinf(e) * q, y + cosf(e) * q}, {c + sinf(a) * q, y + cosf(a) * q}}, color, Weave);
            };
            ring(0, 18.6f, 1.8f, i % 2 ? 0xc9ba94 : 0x23211f);
            ring(17.2f, 18.6f, 2, i % 2 ? 0x3c6a42 : 0xa0362c), ring(10.2f, 11.6f, 2, i % 2 ? 0x3c6a42 : 0xa0362c);
        }
        dial(b, c, y, 2, 1.8f, 2.2f, 0x3c6a42, Weave, 10), dial(b, c, y, .9f, 2.2f, 2.5f, 0xa0362c, Plain, 8);
        for (int i = 0; i < 3; ++i) {
            const unsigned h = hash(b.seed + i), tone = i ? 0xa0362c : 0x2e4a7a;
            const float x = c - 9 + h % 18, v = y - 7 + (h >> 6) % 15;
            tube(b, {x, v, 2}, {x, v + 1, 7}, .3f, .6f, 6, chrome, Metal), tube(b, {x, v + 1, 7}, {x, v + 1.6f, 10}, .4f, .4f, 4, black);
            face(b, {x, v - .8f, 9.4f}, {x, v - .4f, 12.4f}, {x, v + 4, 12.4f}, {x, v + 3.6f, 9.4f}, nullptr, tone);
            face(b, {x - 2, v + 1.4f, 9.4f}, {x - 2, v + 1.8f, 12.4f}, {x + 2, v + 1.8f, 12.4f}, {x + 2, v + 1.4f, 9.4f}, nullptr, shade(tone, 1.2f));
        }
        break;
    }
    case Pegboard: { // Every tool in its place: hammers, saws, spanners, pliers.
        b.box(0, wall, W, .2f, 115, 198, 0xa98a62, Iron);
        for (int i = 0; i < 40; ++i) // The holes, where no tool hangs.
            flat(b, 5 + i % 10 * 12, 5.8f + i % 10 * 12, 119 + i / 10 * 24, 119.8f + i / 10 * 24, .3f, 0x4a3c2a);
        for (int i = 0; i < 10; ++i) {
            const unsigned h = hash(b.seed + i * 3);
            const float x = 6 + i % 5 * 23, y = i < 5 ? 160 : 121, tall = 24 + h % 7;
            const unsigned grip = h & 32 ? 0x9a342c : h & 64 ? 0xb87a2c : 0x34506e;
            dial(b, x + 5.5f, y + tall + 1.4f, .6f, .2f, 4, steel, Metal, 6);
            switch (h % 5) {
            case 0: // Hammer: handle, head and claw.
                tube(b, {x + 5, y, 2}, {x + 5, y + tall - 3, 2}, 1.3f, .9f, 6, 0x9a7048, Upright);
                b.box(x + 1, .6f, x + 9, 3.6f, y + tall - 5, y + tall - 1, 0x55595c, Brushed);
                art(b, 3, {{x + 9, y + tall - 4}, {x + 14, y + tall - 6}, {x + 14, y + tall - 5}, {x + 9, y + tall - 1}}, 0x6a6e72, Brushed);
                break;
            case 1: // Handsaw, teeth down.
                art(b, 1.2f, {{x, y + 3}, {x + 13, y + 11}, {x + 13, y + 23}, {x, y + 9}}, 0x9aa0a4, Brushed);
                b.box(x + 12, .4f, x + 18, 2.6f, y + 9, y + 25, 0x8a5c38, Upright), flat(b, x + 13.8f, x + 16.4f, y + 13, y + 21, 2.8f, 0x2a1e14);
                break;
            case 2: // Screwdrivers.
                for (int k = 0; k < 3; ++k) {
                    const float c = x + 2 + k * 6;
                    tube(b, {c, y + 11, 2}, {c, y + 22, 2}, 1.1f, 1.6f, 6, k == 1 ? 0xb87a2c : grip, Gloss), tube(b, {c, y + k * 2, 2}, {c, y + 11, 2}, .5f, .5f, 4, steel, Brushed);
                }
                break;
            case 3: // Pliers.
                tube(b, {x + 3, y, 1.6f}, {x + 5, y + 14, 1.6f}, 1.1f, 1, 6, grip, Gloss), tube(b, {x + 9, y, 1.6f}, {x + 7, y + 14, 1.6f}, 1.1f, 1, 6, grip, Gloss);
                art(b, 2.6f, {{x + 3.6f, y + 14}, {x + 8.4f, y + 14}, {x + 7, y + 23}, {x + 5, y + 23}}, 0x5a5e62, Brushed);
                break;
            default: // Spanner.
                b.box(x + 5, .4f, x + 7.4f, 1.6f, y + 4, y + tall - 4, 0x8a9094, Brushed);
                dial(b, x + 6.2f, y + 3, 3, .4f, 1.8f, 0x8a9094, Brushed, 8), dial(b, x + 6.2f, y + 3, 1.3f, 1.8f, 1.9f, 0x3a3226, Plain, 8);
                dial(b, x + 6.2f, y + tall - 4, 3.4f, .4f, 1.8f, 0x8a9094, Brushed, 8), flat(b, x + 5, x + 7.4f, y + tall - 3, y + tall, 2, 0xa98a62);
            }
        }
        break;
    }
    case Diploma:
        moulding(b, 0, W, 148, 178, 2.6f, wall, 2, 1, 0x3e281a, Gloss);
        flat(b, 2.6f, W - 2.6f, 150.6f, 175.4f, .8f, 0x46584a), flat(b, 4.6f, W - 4.6f, 152.6f, 173.4f, .9f, 0xe4dabc, Plain, 0xeee6cc);
        flat(b, 10, W - 10, 168.4f, 170.6f, 1, 0x2a2622);
        for (float y : {160.f, 162.4f, 164.8f})
            flat(b, y > 164 ? 8 : 11, y > 164 ? W - 8 : W - 11, y, y + .8f, 1, 0x8a8068);
        flat(b, 7, 17, 155.4f, 155.9f, 1, 0x4a4438);
        art(b, 1, {{W - 13, 152.6f}, {W - 11, 152.6f}, {W - 10, 157}, {W - 12, 157}}, 0x8a2c26), dial(b, W - 11, 157, 2.2f, 1, 1.4f, 0xb08a3c, Iron, 10);
        break;
    case FirstAidBox:
        block(b, 0, wall, W, 13, 140, 178, .8f, 0xe2e0d8, Enamel);
        b.box(1, 13, W - 1, 14, 141, 177, 0xeceae2, Enamel);
        flat(b, W / 2 - 3.4f, W / 2 + 3.4f, 149, 171, 14.1f, 0x2e7a4a), flat(b, W / 2 - 11, W / 2 + 11, 156.6f, 163.4f, 14.2f, 0x2e7a4a);
        for (float y : {146.f, 168.f})
            tube(b, {1.4f, y, 13.4f}, {1.4f, y + 5, 13.4f}, .9f, .9f, 6, steel, Brushed);
        b.box(W - 5, 14, W - 2.6f, 15.6f, 154, 164, steel, Brushed);
        flat(b, 5, 15, 143, 145, 14.1f, 0x8a8c88);
        break;
    case RangeHood: {
        b.box(0, wall, W, D, 150, 156, 0xaeb3b5, Brushed);
        Ground low[4] = {{0, wall}, {W, wall}, {W, D}, {0, D}}, up[4] = {{W / 2 - 14, wall}, {W / 2 + 14, wall}, {W / 2 + 14, 24}, {W / 2 - 14, 24}};
        loft(b, low, up, 4, 156, 184, 0xa2a8aa, Brushed, 0xbcc1c3);
        b.box(W / 2 - 14, wall, W / 2 + 14, 24, 184, 268, 0xb4b9bb, Brushed);
        flat(b, W / 2 - 14, W / 2 + 14, 224, 224.8f, 24.1f, 0x7a7e80);
        flat(b, 2, W - 2, 151, 151.6f, D + .1f, 0x6e7274);
        for (int i = 0; i < 4; ++i)
            dial(b, W / 2 - 7.5f + i * 5, 153.6f, 1.1f, D, D + .8f, i ? 0x2a2c2e : 0xb8483a, Plain, 8);
        break;
    }
    case NeonSign: { // Bent tubes on a board, held by clips: a word nobody will read again.
        block(b, 0, wall, W, .6f, 166, 214, .8f, 0x191a1c, Iron);
        const unsigned c = b.resolve(Main), d = b.resolve(Second);
        auto line = [&](std::initializer_list<Ground> p, unsigned tone, float r) {
            const Ground *q = p.begin();
            for (size_t i = 0; i + 1 < p.size(); ++i) {
                tube(b, {q[i].x, q[i].z, 1.4f}, {q[i + 1].x, q[i + 1].z, 1.4f}, r * 1.7f, r * 1.7f, 4, shade(tone, .32f), Indicator);
                tube(b, {q[i].x, q[i].z, 3.8f}, {q[i + 1].x, q[i + 1].z, 3.8f}, r, r, 6, tone, Indicator);
            }
        };
        line({{8, 170}, {W - 8, 170}, {W - 4, 174}, {W - 4, 206}, {W - 8, 210}, {8, 210}, {4, 206}, {4, 174}, {8, 170}}, d, .7f);
        line({{17, 178}, {17, 202}, {28, 202}, {31, 199}, {31, 193}, {28, 190}, {17, 190}}, c, 1), line({{28, 190}, {32, 187}, {32, 181}, {28, 178}, {17, 178}}, c, 1);
        line({{41, 178}, {50, 202}, {59, 178}}, c, 1), line({{45, 186}, {55, 186}}, c, 1);
        line({{69, 178}, {69, 202}, {80, 202}, {84, 198}, {84, 194}, {80, 190}, {69, 190}}, c, 1), line({{76, 190}, {84, 178}}, c, 1);
        break;
    }
    case MenuBoard:
        moulding(b, 0, W, 145, 213, 4, wall, 2.8f, 1.4f, 0x6a4a30, Timbered);
        flat(b, 4, W - 4, 149, 209, 1.2f, 0x222a27, Iron, 0x2c3531);
        for (int c : {0, 1, 2}) {
            const float x = 12 + c * 48;
            flat(b, x, x + 26, 200, 203.6f, 1.4f, c == 1 ? 0xd0aa58 : 0xd8d6cc), flat(b, x, x + 38, 197.4f, 197.9f, 1.4f, 0x8a908a);
            for (int i = 0; i < 6; ++i) {
                const unsigned h = hash(b.seed + c * 11 + i);
                float at = x;
                for (int word = 0; word < 2 + int(h % 2); ++word) {
                    const float w = 5 + (h >> (word * 3 + 2)) % 5;
                    flat(b, at, at + w, 189 - i * 7, 190.8f - i * 7, 1.4f, 0xb4b8b0), at += w + 1.6f;
                }
                flat(b, x + 32, x + 38, 189 - i * 7, 190.8f - i * 7, 1.4f, 0xd0aa58);
            }
        }
        break;
    // ---- On a counter ----
    case Microwave: {
        const unsigned c = b.resolve(Main);
        b.legs(4, 6, W - 4, D - 6, 3, 90, 91.4f, black, Plain);
        block(b, 1, 3, W - 1, D - 3, 91.4f, 119, .8f, shade(c, .9f), Enamel, c);
        b.box(1.6f, D - 3, 35.4f, D - 1.4f, 92.4f, 118, 0x202224, Gloss);
        flat(b, 5, 31, 96, 114.4f, D - 1.3f, 0x101214, Gloss, 0x34393c);
        flat(b, 7, 14, 97, 113.6f, D - 1.2f, 0x3e4548, Plain, 0x52595c);
        tube(b, {33.6f, 95, D}, {33.6f, 115.6f, D}, .8f, .8f, 6, chrome, Brushed);
        b.box(36, D - 3, 48.4f, D - 1.6f, 92.4f, 118, shade(c, .82f), Enamel);
        flat(b, 37.4f, 47, 111, 115.6f, D - 1.5f, 0x0e1a14), flat(b, 39, 45.4f, 112.2f, 114.4f, D - 1.4f, 0x62c890, Indicator);
        for (int i = 0; i < 12; ++i)
            flat(b, 37.8f + i % 3 * 3.2f, 40.2f + i % 3 * 3.2f, 98 + i / 3 * 3, 100 + i / 3 * 3, D - 1.5f, shade(c, i % 2 ? .62f : .56f));
        flat(b, 37.8f, 46.6f, 94, 96.4f, D - 1.4f, 0x8a3a30);
        for (int i = 0; i < 5; ++i) // Vents on the side.
            face(b, {W - .9f, 108.f + i * 1.8f, 10}, {W - .9f, 108.f + i * 1.8f, 24}, {W - .9f, 108.9f + i * 1.8f, 24}, {W - .9f, 108.9f + i * 1.8f, 10}, nullptr, shade(c, .5f));
        break;
    }
    case CoffeeMaker: {
        const unsigned c = b.resolve(Main);
        block(b, 5, 5, 25, 26, 90, 93.4f, .8f, c, Gloss), drum(b, 14.6f, 18.4f, 93.4f, 94, 6.4f, 6.4f, 0x4a4c4e, Brushed);
        b.box(6, 5, 24, 11, 93.4f, 114, shade(c, .85f), Gloss);
        block(b, 5, 5, 25, 25, 113, 123, 1.4f, c, Gloss);
        drum(b, 14.6f, 18.4f, 109.6f, 113, 3, 5, black, Plain);
        drum(b, 14.6f, 18.4f, 94, 101, 5.6f, 6, 0x2e1a10, Gloss), drum(b, 14.6f, 18.4f, 101, 107, 6, 4, 0x8e9a9c, Gloss);
        drum(b, 14.6f, 18.4f, 106.6f, 108, 4.3f, 4, black, Plain);
        tube(b, {19, 106, 20}, {23.4f, 104, 21.6f}, .9f, .9f, 6, black, Gloss), tube(b, {23.4f, 104, 21.6f}, {21, 97, 20.6f}, .9f, .9f, 6, black, Gloss);
        flat(b, 8, 12, 117, 119, 25.1f, 0xe07a2c, Indicator), flat(b, 15, 22, 116.6f, 119.4f, 25.1f, 0x8a8e90);
        break;
    }
    case Radio: {
        const unsigned c = b.resolve(Main);
        const bool old = c == 0x6b4a33;
        block(b, 3, 4, W - 3, 15.4f, 90, 109.6f, 1.6f, c, old ? Timbered : Gloss);
        flat(b, 5, 21, 92.4f, 107, 15.5f, 0x2a2622);
        for (int i = 0; i < 7; ++i)
            flat(b, 6, 20, 93.4f + i * 1.9f, 94.3f + i * 1.9f, 15.7f, old ? 0x9a8660 : 0x6a6e70, Brushed);
        flat(b, 22.6f, W - 4.6f, 100.6f, 106.6f, 15.6f, 0xc8a860, Indicator, 0xe8d8a0);
        for (int i = 0; i < 5; ++i)
            flat(b, 24 + i * 2.4f, 24.4f + i * 2.4f, 101.4f, 104 + i % 2, 15.8f, 0x3a2c1c);
        flat(b, 29.4f, 29.9f, 101, 106.4f, 15.9f, red);
        for (float x : {25.6f, 32.4f})
            dial(b, x, 95.6f, 2.4f, 15.4f, 17.4f, old ? 0xb09a60 : chrome, Brushed, 10, 2);
        tube(b, {8, 109, 9.6f}, {10, 113, 9.6f}, .7f, .7f, 6, 0x3a3634), tube(b, {10, 113, 9.6f}, {W - 10, 113, 9.6f}, .9f, .9f, 6, 0x3a3634), tube(b, {W - 10, 113, 9.6f}, {W - 8, 109, 9.6f}, .7f, .7f, 6, 0x3a3634);
        tube(b, {W - 6, 108, 7}, {W - 1, 134, 6}, .5f, .25f, 6, chrome, Brushed);
        break;
    }
    default: return roomModel(b, kind);
    }
    return true;
}
} // namespace shapes3d
