#include "room.h"
#include <map>
#include <sstream>
#include <tuple>

namespace {
// The atlas is baked by modelos/moveis.py. Walls, stairs down and garden edges have variable lengths.
struct Atlas {
    Image sheet{};
    Rectangle part[KindCount][4]{};
    void load() {
        std::string data;
        if (!readText("assets/moveis.txt", data))
            return;
        sheet = LoadImage("assets/moveis.png");
        std::istringstream lines(data);
        std::string name;
        int turn;
        Rectangle r;
        while (lines >> name >> turn >> r.x >> r.y >> r.width >> r.height)
            if (turn >= 0 && turn < 4 && r.x >= 0 && r.y >= 0 && r.width > 0 && r.height > 0 &&
                r.x + r.width <= sheet.width && r.y + r.height <= sheet.height)
                for (int k = 0; k < KindCount; ++k)
                    if (catalog[k].name == name)
                        part[k][turn] = r;
    }
    ~Atlas() {
        if (sheet.data)
            UnloadImage(sheet);
    }
};

constexpr unsigned cap = 0x293539, shadow = 0x392b24, trim = 0xd0ba94, paint = 0x899b88;
Color rgb(unsigned c) {
    return GetColor(c * 256 + 255);
}

void architecture(Image &im, Kind k, int turn, bool opened, const Atlas &atlas) {
    bool side = turn & 1;
    int w = im.width, h = im.height;
    auto rect = [&](int x, int y, int a, int b, unsigned c) { ImageDrawRectangle(&im, x, y, a, b, rgb(c)); };
    auto strip = [&](int y, int b, unsigned c) { rect(0, y, w, b, c); };
    int top = side ? h - int(ceilingCm * cameraBack * 1.6f) : 17;
    if (k == Door || k == Jamb) {
        int lintel = h - int((doorCm * cameraBack + 18 * groundTilt) * 1.6f);
        if (k == Door && !side && !opened && atlas.sheet.data) {
            ImageDraw(&im, atlas.sheet, atlas.part[Door][0], {0, float(lintel), float(w), float(h - lintel)},
                      WHITE);
        } else if (k == Jamb || !opened) {
            strip(lintel, h - lintel, shadow);
            rect(3, lintel, w - 6, h - lintel, 0x80492b);
            rect(4, lintel, 2, h - lintel, 0xbf8b60);
            if (side)
                strip(top, 5, trim);
        } else
            strip(h - (side ? 76 : 14), side ? 76 : 14, 0x684531);
        strip(0, lintel, paint);
        strip(0, side ? lintel : 17, cap);
        strip(lintel - 10, 10, shadow);
        strip(lintel - 8, 5, 0x95583b);
        return;
    }
    if (k == Pane) {
        if (side || !atlas.sheet.data) {
            strip(0, h, 0x5d838c);
            rect(5, 1, 5, h - 2, 0x9fc6c9);
            strip(h - top, 6, trim);
            strip(h - 6, 6, trim);
        } else {
            ImageClearBackground(&im, {117, 182, 201, 74});
            ImageDraw(&im, atlas.sheet, atlas.part[k][0], {0, 0, float(w), float(h)}, WHITE);
            strip(0, top, cap);
            strip(h - 15, 15, shadow);
            strip(h - 17, 3, trim);
        }
        return;
    }
    if (k == Stairs) {
        strip(0, h, 0x201c1b);
        for (int i = 0; i < 15; i++) {
            int a = h * i / 15, b = h * (i + 1) / 15;
            rect(13, a, w - 26, b - a - 3, 0x211610 + i * 0x0b0805);
            rect(13, b - 4, w - 26, 2, 0x4e4030 + i * 0x090805);
        }
        for (int a : {1, w - 12}) {
            rect(a, 0, 11, h, shadow);
            rect(a + 2, 0, 4, h, 0xae815a);
        }
        return;
    }
    if (k == Flowers || k == Hedge) {
        unsigned seed = 41;
        auto next = [&](int m) {
            seed = seed * 1664525u + 1013904223u;
            return int((seed >> 8) % m);
        };
        rect(1, 9, w - 2, h - 10, k == Hedge ? 0x293e27 : 0x69432b);
        for (int i = 0; i < w * h / 33; i++) {
            int x = next(w), y = next(h - 20) + 6;
            ImageDrawCircle(&im, x, y, 4 + next(7), rgb(0x243e29 + next(17) * 0x030402));
            if (k == Flowers && next(4) == 1)
                ImageDrawCircle(&im, x, y, 3 + next(4), rgb(next(2) ? 0xffba50 : 0xc65442));
        }
        return;
    }
    if (k == Brick) {
        strip(0, h, 0x544843);
        for (int y = 0; y < h; y += 17)
            for (int x = (y / 17 % 2) * -23; x < w; x += 46)
                rect(x, y, 44, 15, 0x744432 + unsigned((y * 19 + x + 50) % 7) * 0x070604);
        for (int a : {42, 54}) {
            strip(a, 7, shadow);
            strip(a, 4, 0xb47652);
            for (int i = 25; i < w; i += 117)
                rect(i, a - 2, 5, 10, cap);
        }
    } else {
        strip(0, h, paint);
        for (int i = top; i < h; i++)
            strip(i, 1, paint - 0x010101 * std::max(0, 18 - (i - top) / 2));
        strip(h - 112, 112, 0x345752);
        for (int x = 8; x < w; x += 35) {
            rect(x, h - 109, 2, 100, 0x203f3b);
            rect(x + 2, h - 109, 2, 100, 0x476a64);
        }
        strip(h - 114, 6, trim);
        strip(h - 108, 3, shadow);
        if (k == Porch) {
            int x = turn == 2 ? 62 : w - 62;
            // Brass and glass porch lanterns, bell and letter slot.
            for (int i = 0; i < 60; i++) {
                int r = 70 - i;
                ImageDrawCircle(&im, x, 118, r, rgb(paint + 0x010100 * (i / 2)));
            }
            rect(x - 14, 76, 28, 55, cap);
            rect(x - 19, 96, 38, 51, shadow);
            rect(x - 15, 100, 30, 43, 0xffd891);
            rect(x - 2, 100, 4, 43, shadow);
            rect(x - 23, 90, 46, 8, cap);
            rect(x - 9, 147, 18, 6, cap);
            if (turn == 2) {
                rect(22, 180, 14, 26, shadow);
                ImageDrawCircle(&im, 29, 190, 5, rgb(trim));
            } else {
                rect(x - 116, 178, 75, 50, 0x703a2e);
                rect(x - 120, 173, 83, 9, shadow);
                rect(x - 106, 190, 55, 6, cap);
                rect(x - 91, 204, 25, 10, trim);
            }
        } else if (k == Hooks) {
            rect(32, 112, w - 64, 29, shadow);
            rect(33, 113, w - 66, 21, 0xac7142);
            for (int x = 50; x < w - 42; x += 32) {
                ImageDrawCircle(&im, x, 130, 6, rgb(0xdeb06c));
                rect(x - 2, 132, 4, 25, 0x5a4b3e);
                ImageDrawCircle(&im, x, 158, 6, rgb(0xcbab78));
                rect(x, 161, 3, 14, trim);
            }
            rect(w - 30, 183, 18, 24, trim);
            rect(w - 24, 190, 6, 11, cap);
        } else if (k == Gallery) {
            // Landscape above the television and a wall clock.
            int cx = w / 2, cy = 94;
            rect(cx - 107, 39, 214, 110, shadow);
            rect(cx - 101, 45, 202, 98, trim);
            rect(cx - 94, 51, 188, 85, 0x76999b);
            ImageDrawCircle(&im, cx + 49, 77, 18, rgb(0xf6c983));
            for (int x = -94; x < 94; x++) {
                int d = 20 + int(14 * sinf(.047f * x) + 7 * cosf(.09f * x));
                rect(cx + x, 131 - d, 1, d, 0x466867);
                d = 22 + int(14 * cosf(.063f * x));
                rect(cx + x, 136 - d, 1, d, 0x233e41);
            }
            int clock = w * 81 / 100;
            ImageDrawCircle(&im, clock, cy, 33, rgb(shadow));
            ImageDrawCircle(&im, clock, cy, 29, rgb(trim));
            rect(clock, cy - 18, 3, 19, shadow);
            rect(clock, cy, 16, 3, shadow);
        }
    }
    strip(h - 15, 15, shadow);
    strip(h - 17, 3, trim);
    strip(0, top, cap);
    strip(0, 2, 0x647177);
}
} // namespace

void Room::closeDecor() {
    for (auto &tex : flooring) {
        if (tex.id)
            UnloadTexture(tex);
        tex = {};
    }
    for (Texture2D sprite : sprites)
        UnloadTexture(sprite);
    sprites.clear();
}

void Room::loadDecor() {
    closeDecor();
    Atlas atlas;
    atlas.load();
    std::map<std::tuple<int, int, int, int>, unsigned> cache;
    for (int n = 0; n <= int(world.stairs[1] != 0); ++n) {
        if (world.house)
            flooring[n] = makeFloor(world.levels[n]);
        world.visit(world.levels[n], [&](ObjectId id, const Fixture &o) {
            if (o.piece <= Wall + 1 || o.turned())
                return;
            Kind k = Kind(o.piece - 1);
            float width = o.box.right - o.box.x, depth = o.box.front - o.box.z;
            float rise = k == Door ? riseCm(ceilingCm) : o.rise;
            int w = std::clamp(int(roundf(width * 160)), 16, 2048);
            int h = std::clamp(int(roundf((depth + rise) * groundTilt * 160)), 18, 2048);
            auto &index = cache[{k, o.turn, w, h}];
            if (!index) {
                Rectangle r = atlas.part[k][o.turn];
                if (!r.width)
                    r = atlas.part[k][0];
                bool structure = k == Plaster || k == Gallery || k == Brick || k == Jamb || k == Stairs ||
                                 k == Flowers || k == Hedge || k == Pane || k == Door || k == Hooks ||
                                 k == Porch;
                if (!structure && !r.width)
                    return;
                index = sprites.size() + 1;
                for (int state = 0; state <= (k == Door); ++state) {
                    Image im = structure ? GenImageColor(w, h, BLANK) : ImageFromImage(atlas.sheet, r);
                    if (structure)
                        architecture(im, k, o.turn, state, atlas);
                    Texture2D sprite = LoadTextureFromImage(im);
                    SetTextureFilter(sprite, TEXTURE_FILTER_BILINEAR);
                    sprites.push_back(sprite);
                    UnloadImage(im);
                }
            }
            world.setVisual(id, index);
        });
    }
}
