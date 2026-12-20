#include "room.h"
#include <map>
#include <tuple>

namespace {
constexpr unsigned ink = 0x252328, oak = 0x986343, walnut = 0x66402f, brass = 0xe3ae57, cream = 0xeee3cd,
                   steel = 0x718084, dark = 0x384449, mint = 0x92b7aa, clay = 0xbd6144;
// Paint once when loading the scene, in hundredths of the projected bounding rectangle.
// The ordinary obstacle shader handles the result, including memory and cutaways.
struct Painter {
    Image im;
    int x(float u) const { return int(roundf(im.width * u / 100)); }
    int y(float v) const { return int(roundf(im.height * v / 100)); }
    void r(float a, float b, float w, float h, unsigned color, int opacity = 255) {
        ImageDrawRectangle(&im, x(a), y(b), std::max(1, x(a + w) - x(a)), std::max(1, y(b + h) - y(b)),
                           GetColor(color * 256 + opacity));
    }
    void oval(int a, int b, int w, int h, unsigned color) {
        for (int i = -h; i <= h; i++) {
            float dx = w * sqrtf(1 - float(i * i) / (h * h));
            r(a - dx, b + i, 2 * dx, 1, color);
        }
    }
    void panel(int a, int b, int w, int h, unsigned c) {
        r(a, b, w, h, ink);
        r(a + 1, b + 2, w - 2, h - 4, c);
        r(a + 2, b + 2, w - 4, 2, c == cream ? 0xfff6de : c + 0x161613);
    }
    void wall(Kind k, bool opened, float top) {
        if (im.height > im.width * 6 && (k == Door || k == Pane)) {
            // The side wall is viewed edge-on. Mark the full length of its opening on the floor.
            if (!opened) {
                r(0, 0, 100, 100, ink);
                r(12, 1, 76, 98, k == Door ? oak : 0x73999d);
                r(30, 2, 12, 96, k == Door ? brass : cream);
                r(0, top, 100, 2, dark);
            } else
                r(20, 100 - top, 60, top, walnut);
            for (float z : {100 - top, 97.f})
                r(0, z, 100, 3, brass);
            return;
        }
        if (k == Door && opened) {
            r(0, 92, 100, 8, walnut);
            r(0, 94, 100, 2, brass);
            for (int x : {0, 94}) {
                r(x, 0, 6, 100, ink);
                r(x + 1, 1, 4, 97, oak);
            }
            return;
        }
        r(0, 0, 100, 100, ink);
        if (k == Door) {
            r(3, 2, 94, 96, walnut);
            panel(7, 6, 86, 90, oak);
            for (int a : {14, 53}) {
                panel(a, 14, 33, 34, walnut);
                panel(a, 57, 33, 31, walnut);
                r(a + 4, 18, 25, 26, oak);
                r(a + 4, 61, 25, 23, oak);
            }
            r(81, 48, 6, 10, ink);
            r(73, 49, 13, 3, brass);
            return;
        }
        if (k == Pane) {
            // Clear panes, solid sill and mullions.
            ImageClearBackground(&im, BLANK);
            r(0, 0, 100, 100, 0x82c7dc, 72);
            for (int a : {0, 32, 65, 96}) {
                r(a, 2, 4, 72, dark);
                r(a, 2, 1, 70, cream);
                if (a < 90)
                    r(a + 6, 15, 3, 42, 0xd0f7ff, 97);
            }
            r(0, 0, 100, 8, dark);
            r(0, 32, 100, 3, dark);
            r(0, 69, 100, 31, walnut);
            r(0, 70, 100, 5, cream);
            r(0, 77, 100, 18, mint);
            return;
        }
        r(0, top, 100, 97 - top, k == Brick ? 0x503f3a : 0x95a79b);
        if (k == Brick) {
            int cols = std::max(1, im.width / 64);
            float span = 100.f / cols;
            for (int j = 0; j < 9; j++)
                for (int i = -1; i < cols; i++)
                    r((i + .5f * (j % 2)) * span, 10 + j * 10, span * .97f, 9,
                      0x855749 + ((i + 3 * j + 7) % 5) * 0x060402);
        } else {
            r(0, top, 100, 5, 0x778a81);
            r(0, 68, 100, 25, 0x446661);
            r(0, 66, 100, 3, cream);
            for (int i = 0; i < im.width; i += 24)
                r(i * 100.f / im.width, 70, 100.f / im.width, 22, 0x33514f);
            if (k == Gallery) {
                // Framed mountain print and a clock, on wide walls.
                panel(39, 16, 22, 37, walnut);
                r(40, 19, 20, 31, cream);
                r(41, 22, 18, 25, 0x72969a);
                oval(54, 30, 2, 4, brass);
                for (int i = 0; i < 13; ++i) {
                    r(47 - .46f * i, 34 + i, .92f * i, 1, 0x426565);
                    r(53 - .51f * i, 35 + i, 1.02f * i, 1, 0x2f4a4b);
                }
                oval(80, 35, 4, 14, walnut);
                oval(80, 35, 3, 11, cream);
                r(80, 27, .4f, 9, ink);
                r(80, 35, 2, 1, ink);
            }
        }
        r(0, 93, 100, 5, walnut);
        r(0, 1, 100, top - 1, dark);
        r(0, 1, 100, 1.5f, 0xd1c2ab);
    }
    void seats(Kind k) {
        if (k == Chair) {
            r(6, 20, 11, 80, walnut);
            r(83, 20, 11, 80, walnut);
            panel(1, 24, 98, 54, oak);
            panel(4, 32, 92, 40, 0xa95135);
            panel(2, 0, 96, 26, walnut);
            r(10, 6, 80, 11, oak);
            return;
        }
        if (k == Couch) {
            // Faces the TV against the north wall, with its back towards the camera.
            panel(1, 6, 98, 92, 0x274847);
            for (int a : {8, 36, 64}) {
                panel(a, 6, 28, 46, 0x66968c);
                panel(a, 50, 28, 23, 0x497d76);
            }
            panel(10, 26, 16, 26, 0xc47737);
            r(16, 28, 3, 22, brass);
            panel(72, 28, 17, 25, 0x9d4937);
            r(76, 39, 9, 3, cream);
            panel(2, 68, 96, 30, 0x345954);
            for (int a : {0, 92})
                panel(a, 12, 8, 80, 0x3e7069);
            return;
        }
        panel(4, 4, 92, 96, 0x274847);
        panel(11, 2, 78, 48, 0x477771);
        panel(11, 47, 78, 38, 0x64948a);
        r(14, 41, 72, 4, 0x38615e);
        r(15, 13, 70, 2, 0x70988b);
        for (int a : {0, 89})
            panel(a, 26, 11, 64, 0x355754);
    }
    void table(Kind k) {
        for (int a : {4, 90})
            r(a, 23, 6, 77, walnut);
        panel(0, 0, 100, 76, walnut);
        r(1, 2, 98, 65, 0xb27d50);
        for (int j = 1; j < 6; j++)
            r(1, 2 + j * 11, 98, 1, oak);
        if (k == Dining) {
            r(42, 2, 16, 66, 0x356662);
            for (int a : {22, 77})
                for (int b : {17, 50}) {
                    oval(a, b + 1, 9, 10, walnut);
                    oval(a, b, 8, 9, cream);
                    oval(a, b, 6, 7, 0xd6c7ad);
                    r(a - 11, b - 7, 1, 14, cream);
                    r(a + 11, b - 7, 1, 14, cream);
                }
            oval(50, 33, 9, 10, dark);
            oval(50, 32, 8, 8, mint);
            for (int a : {46, 52, 49, 54})
                oval(a, 28 + a % 9, 3, 4, a % 3 ? clay : brass);
        } else if (k == Desk) {
            panel(12, 1, 49, 31, ink);
            r(16, 6, 41, 21, 0x34505b);
            r(21, 10, 16, 2, mint);
            r(21, 15, 27, 2, steel);
            panel(12, 32, 49, 25, steel);
            for (int j = 0; j < 3; j++)
                r(16, 36 + j * 4, 41, 2, dark);
            r(75, 17, 17, 28, cream);
            r(73, 22, 14, 25, clay);
            r(76, 22, 1, 25, brass);
        } else {
            r(13, 12, 28, 35, walnut);
            r(11, 8, 28, 35, cream);
            r(11, 8, 28, 29, 0x3d626d);
            r(16, 14, 18, 5, brass);
            r(60, 38, 22, 9, ink);
            r(62, 40, 3, 4, clay);
            oval(74, 20, 7, 10, cream);
            oval(74, 20, 5, 7, walnut);
        }
    }
    void shelves(Kind k) {
        bool books = k == Shelf;
        panel(0, 0, 100, 100, books ? walnut : dark);
        for (int j : {0, 1, 2}) {
            int b = 34 + j * 29;
            r(4, b - 24, 92, 24, ink);
            r(2, b, 96, 3, books ? oak : steel);
            if (books) {
                constexpr unsigned covers[] = {clay, mint, 0x48727e, brass, 0x98524a, 0x698656};
                for (int i = 0; i < 13; i++) {
                    int h = 13 + (i * 7 + j * 3) % 10;
                    r(5 + i * 7, b - h, 6, h, covers[(i + j * 2) % 6]);
                    r(6 + i * 7, b - 5, 4, 1, cream);
                }
            } else
                for (int i = 0; i < 3; i++) {
                    int a = 6 + i * 30;
                    panel(a, b - 21, 28, 22, (i + j) % 2 ? 0x997048 : 0x58716d);
                    r(a + 11, b - 19, 5, 17, 0xd0a667);
                    r(a + 3, b - 12, 9, 5, cream);
                }
        }
    }
    void kitchen(Kind k) {
        bool white = k == Stove || k == Washer || k == Basin;
        panel(0, 0, 100, 100, white ? 0xb1bdb8 : 0x386460);
        for (int a : {3, 51}) {
            panel(a, 46, 46, 48, white ? 0xc1cdc7 : 0x55837a);
            r(a + 14, 53, 18, 3, brass);
        }
        r(0, 1, 100, 43, cream);
        r(0, 41, 100, 4, steel);
        if (k == Sink || k == Basin) {
            int n = k == Sink ? 2 : 1;
            for (int i = 0; i < n; i++) {
                int a = 6 + 44 * i;
                panel(a, 8, 88 / n, 30, steel);
                r(a + 4, 14, 88 / n - 8, 20, 0x94aaa9);
                oval(a + 44 / n, 24, 3, 4, dark);
            }
            r(47, 1, 6, 18, dark);
            r(48, 2, 3, 14, cream);
        } else if (k == Stove) {
            for (int a : {24, 74})
                for (int b : {11, 31}) {
                    oval(a, b, 15, 9, ink);
                    oval(a, b, 10, 6, steel);
                    oval(a, b, 7, 4, dark);
                }
            panel(6, 48, 88, 43, dark);
            r(14, 59, 72, 24, ink);
            r(14, 53, 72, 3, cream);
            for (int i = 0; i < 5; i++)
                r(10 + i * 18, 42, 9, 5, ink);
        } else if (k == Washer) {
            r(2, 45, 96, 50, 0xc4ceca);
            oval(50, 67, 32, 24, dark);
            oval(50, 67, 25, 19, 0x6c928f);
            oval(50, 69, 20, 15, 0x30414a);
            r(10, 36, 30, 6, dark);
            r(13, 37, 10, 3, mint);
        } else {
            if (im.width > 175) {
                r(3, 3, 94, 35, 0xc59762);
                for (int i : {12, 31, 50, 69}) {
                    panel(i, 50, 18, 38, 0x486d66);
                    r(i + 5, 54, 8, 2, brass);
                }
                panel(8, 7, 17, 25, 0x3b564b);
                r(10, 9, 13, 20, cream);
                r(15, 12, 6, 2, clay);
                r(12, 18, 9, 1, dark);
                r(12, 21, 8, 1, dark);
                oval(76, 20, 10, 14, walnut);
                oval(76, 18, 9, 13, 0x9db1a2);
                oval(76, 18, 7, 10, 0x4e695f);
                for (int i = 0; i < 5; ++i)
                    oval(72 + i * 2, 13 + (i * 7) % 10, 2, 4, i % 2 ? clay : brass);
                return;
            }
            panel(56, 8, 37, 26, 0xbe8855);
            oval(70, 18, 6, 7, clay);
            oval(78, 24, 5, 6, 0x7b944a);
            for (int a : {9, 22, 35}) {
                r(a, 10, 10, 19, a == 22 ? clay : dark);
                r(a, 9, 10, 5, brass);
                r(a + 1, 18, 8, 7, cream);
            }
        }
    }
    void foliage(Kind k) {
        if (k == Fern) {
            panel(22, 52, 56, 47, clay);
            panel(16, 48, 68, 15, 0xd48558);
            r(31, 64, 7, 31, 0xdb8552);
            for (int i = 0; i < 8; i++) {
                int dx = (i % 2 ? -1 : 1) * (8 + 8 * (i / 2));
                int dz = 50 - i * 4;
                for (int j = 0; j < dz; j++) {
                    float t = float(j) / dz;
                    float span = 11 * sinf(t * pi);
                    r(50 + t * dx - span, 53 - j, 2 * span + 1, 2, i % 3 ? 0x285345 : 0x53815b);
                    r(50 + t * dx, 53 - j, 2, 2, 0x99ae69);
                }
            }
            return;
        }
        int n = std::clamp(im.width / 14, 2, 250);
        int m = std::clamp(im.height / 12, 2, 250);
        r(0, 6, 100, 94, k == Flowers ? walnut : 0x233f36);
        for (int j = 0; j < m; j++)
            for (int i = 0; i < n; i++) {
                unsigned s = (j * 177 + i * 93 + j * i) % 13;
                r(100.f * i / n, 6 + 76.f * j / m, 100.f / n, 88.f / m, 0x315239 + s * 0x040502);
                if (k == Flowers && s % 3 == 1)
                    r(100.f * i / n, 6 + 76.f * j / m, 65.f / n, 70.f / m, s % 2 ? brass : clay);
            }
    }
    void draw(Kind k, bool opened, float top) {
        switch (k) {
        case Plaster:
        case Gallery:
        case Brick:
        case Door:
        case Pane:
            wall(k, opened, top);
            break;
        case Stairs:
        case Steps:
            r(0, 0, 100, 100, ink);
            for (int i = 0; i < 10; i++) {
                r(8, i * 10, 84, 8, 0x34251d + (k == Stairs ? i : 9 - i) * 0x100d09);
                r(8, i * 10 + 7, 84, 1, 0xc59868);
            }
            for (int a : {0, 93}) {
                r(a, 0, 7, 100, walnut);
                r(a + 2, 0, 2, 100, brass);
            }
            for (int i = 0; i < 16; ++i)
                r(34 + i, k == Steps ? 40 - i : 40 + i, 32 - 2 * i, 2, cream);
            break;
        case Chair:
        case Armchair:
        case Couch:
            seats(k);
            break;
        case Coffee:
        case Desk:
        case Dining:
            table(k);
            break;
        case Rack:
        case Shelf:
            shelves(k);
            break;
        case Counter:
        case Sink:
        case Stove:
        case Basin:
        case Washer:
            kitchen(k);
            break;
        case Hedge:
        case Flowers:
        case Fern:
            foliage(k);
            break;
        case Bed:
            panel(0, 0, 100, 100, walnut);
            panel(3, 7, 94, 84, 0xc5c5b7);
            for (int a : {9, 53}) {
                panel(a, 10, 39, 22, cream);
                r(a + 4, 27, 29, 2, 0xc8baa5);
            }
            panel(2, 33, 96, 61, 0x426a7a);
            r(3, 34, 94, 13, 0x83a6aa);
            for (int a : {9, 22, 35, 48, 61, 74, 87})
                r(a, 47, 2, 43, 0x527887);
            r(4, 74, 92, 11, clay);
            r(4, 80, 92, 2, brass);
            break;
        case Nightstand:
            panel(1, 0, 98, 98, walnut);
            panel(4, 58, 92, 32, oak);
            r(38, 68, 24, 4, brass);
            oval(50, 39, 32, 12, ink);
            r(46, 13, 8, 29, brass);
            panel(17, 4, 66, 25, 0xe7b970);
            break;
        case Wardrobe:
            panel(0, 0, 100, 100, walnut);
            for (int a : {3, 51}) {
                panel(a, 13, 46, 83, oak);
                r(a + 4, 19, 38, 70, 0x79503a);
                r(a + 7, 21, 32, 66, 0x8d5d41);
                r(a == 3 ? 42 : 55, 46, 2, 13, brass);
            }
            break;
        case Television:
            panel(0, 54, 100, 46, walnut);
            panel(2, 75, 43, 22, oak);
            panel(53, 75, 44, 22, oak);
            r(32, 60, 36, 6, ink);
            r(46, 44, 8, 22, ink);
            panel(9, 0, 82, 57, dark);
            r(11, 3, 78, 49, 0x16242c);
            for (int i = 0; i < 48; ++i)
                r(25 + i * .52f, 3 + i, 9, 1, 0x223640);
            r(83, 54, 2, 2, clay);
            break;
        case Fridge:
            panel(0, 0, 100, 100, steel);
            panel(1, 16, 98, 31, 0xc7d3ca);
            panel(1, 47, 98, 50, 0xa9b7b6);
            r(8, 32, 6, 11, dark);
            r(8, 52, 6, 18, dark);
            r(55, 27, 23, 14, cream);
            r(63, 26, 6, 4, clay);
            r(58, 32, 13, 1, oak);
            break;
        case Tub:
            panel(0, 0, 100, 100, 0x98adae);
            r(1, 2, 98, 67, cream);
            panel(6, 9, 88, 50, steel);
            r(9, 18, 82, 35, mint);
            oval(18, 36, 3, 5, dark);
            r(1, 29, 12, 7, steel);
            break;
        case Toilet:
            oval(50, 78, 31, 21, 0xb2bdb6);
            panel(3, 0, 94, 42, cream);
            r(20, 14, 24, 5, steel);
            oval(50, 56, 46, 29, cream);
            oval(50, 56, 32, 20, steel);
            oval(50, 59, 25, 14, mint);
            break;
        case Bench:
            panel(0, 0, 100, 100, walnut);
            r(3, 5, 94, 39, 0x895d3f);
            for (int i = 0; i < 10; i++) {
                r(8 + i * 9, 14, 2, 25 - i % 4 * 3, steel);
                r(6 + i * 9, 11, 6, 6, i % 2 ? clay : brass);
            }
            r(0, 44, 100, 30, 0xb48557);
            panel(4, 75, 43, 23, dark);
            panel(53, 75, 43, 23, dark);
            panel(7, 48, 14, 16, steel);
            r(72, 52, 21, 9, clay);
            r(75, 54, 15, 2, cream);
            break;
        case Boiler:
            panel(8, 4, 84, 96, steel);
            for (int b : {12, 86})
                r(7, b, 86, 6, dark);
            oval(50, 35, 15, 9, ink);
            oval(50, 35, 12, 7, cream);
            r(49, 30, 3, 6, clay);
            panel(25, 63, 50, 19, dark);
            r(30, 70, 9, 5, clay);
            r(44, 70, 9, 5, mint);
            break;
        case Crate:
            panel(0, 0, 100, 100, oak);
            for (int j = 1; j < 7; ++j)
                r(1, 14 * j, 98, 2, walnut);
            for (int a : {6, 83})
                r(a, 1, 11, 97, 0xd39d65);
            r(0, 51, 100, 6, walnut);
            panel(31, 62, 38, 25, cream);
            r(35, 69, 28, 3, ink);
            r(35, 76, 18, 3, ink);
            break;
        default:
            break;
        }
    }
};
} // namespace

void Room::closeDecor() {
    for (Texture2D sprite : sprites)
        UnloadTexture(sprite);
    sprites.clear();
}
void Room::loadDecor() {
    closeDecor();
    std::map<std::tuple<int, int, int>, unsigned> cache;
    for (int n = 0; n <= int(world.stairs[1] != 0); ++n) {
        world.visit(world.levels[n], [&](ObjectId id, const Fixture &o) {
            if (o.piece <= Cabinet + 1)
                return;
            Kind k = Kind(o.piece - 1);
            float width = o.box.right - o.box.x, depth = o.box.front - o.box.z;
            int w = std::clamp(int(roundf(width * 128)), 24, 2048);
            int h = std::clamp(int(roundf((depth + o.rise) * 80)), 24, 2048);
            auto &index = cache[{k, w, h}];
            if (!index) {
                index = sprites.size() + 1;
                for (int state = 0; state <= (k == Door); ++state) {
                    Painter p{GenImageColor(w, h, BLANK)};
                    p.draw(k, state, 100 * depth / (depth + o.rise));
                    Texture2D sprite = LoadTextureFromImage(p.im);
                    SetTextureFilter(sprite, TEXTURE_FILTER_BILINEAR);
                    sprites.push_back(sprite);
                    UnloadImage(p.im);
                }
            }
            world.setVisual(id, index);
        });
    }
}
