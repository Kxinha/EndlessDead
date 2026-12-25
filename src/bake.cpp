#include "bake.h"
#include "jobs.h"
#include "paints.h"
#include <map>
#include <mutex>
#include <string>

namespace {
unsigned hash2(int x, int y) {
    unsigned v = unsigned(x) * 17597u ^ unsigned(y) * 97651u;
    v = (v ^ (v >> 15)) * 0x846ca68bu;
    return v ^ (v >> 16);
}
Color tint(Color c, float amount) {
    auto channel = [&](int n) { return (unsigned char)std::clamp(int(n * amount), 0, 255); };
    return {channel(c.r), channel(c.g), channel(c.b), 255};
}
// A tile is still 50 cm. Its subdivisions below are texture coordinates only.
Color surface(int type, int x, int y, int edge, int i, int j, int step, unsigned carpet) {
    float u = (x % step + .5f) / step, v = (y % step + .5f) / step;
    int grain = int(hash2(x, y) % 19) - 9;
    auto paint = [&](unsigned rgb, float brightness = 1.f) {
        return tint(GetColor(rgb * 256 + 255), brightness + grain * .008f);
    };
    if (type == Lawn) {
        int tuft = hash2(x / 3, y / 4) % 11;
        return paint(0x49583b, .84f + .025f * tuft + .07f * sinf(.07f * x + .1f * y) +
                                   .12f * sinf(.032f * y - .009f * x));
    }
    if (type == Oak) {
        int row = y * 3 / step;
        int board = (x + (hash2(row, 9) % step) * 4) / (4 * step);
        unsigned seed = hash2(board, row);
        float knot = .075f * sinf(x * .017f + seed % 20);
        float stripe = .04f * sinf((y + knot * 15) * 1.6f + board);
        float light = .84f + (seed % 23) * .01f + stripe + .023f * (int(hash2(x / 28, y) % 7) - 3);
        if (y % (step / 3) == 0 || (x + (hash2(row, 9) % step) * 4) % (4 * step) == 0)
            light *= .62f;
        else if (y % (step / 3) == 1)
            light *= 1.16f;
        return paint(0xa17351, light);
    }
    if (type == Rug || type == Runner) {
        unsigned base = type == Rug ? 0x853e32 : 0x284f50, accent = type == Rug ? 0xca8454 : 0x739088;
        float dx = fabsf(u - .5f), dy = fabsf(v - .5f);
        float diamond = dx + dy;
        unsigned c = base;
        if (diamond < .37f && diamond > .31f)
            c = accent;
        if (diamond < .20f || (std::min(dx, dy) < .04f && diamond < .31f))
            c = 0xd2aa75;
        if (diamond < .085f || diamond > .83f)
            c = 0x432d2c;
        if (edge < .41f * step) {
            c = 0x492c28;
            if (edge < .06f * step || edge > .34f * step)
                c = accent;
            else if (fabsf(edge / float(step) - .205f) + std::min(dx, dy) * .5f < .11f)
                c = 0xe6bd82;
        }
        return paint(c, ((x + y) % 3 == 0) ? .88f : 1.f);
    }
    if (type == Mat)
        return paint(y % 4 ? 0x946842 : 0x543826);
    if (type == FittedCarpet)
        return paint(carpet);
    if (type < Lawn)
        return paint(type * 0x010101 + 0x000a0c);
    bool concrete = type == Concrete;
    unsigned color = concrete         ? 0x646863
                     : type == Tile   ? 0xadc1af
                     : type == Paving ? 0x918d80
                     : ((i ^ j) & 1)  ? 0x4b5c5f
                                      : 0xbcb39b;
    float shade = 1.f + (int(hash2(i, j) % 9) - 4) * .011f + .04f * sinf(.15f * x + .11f * y);
    if ((u < .025f && (!concrete || (i & 1))) || (v < .025f && (!concrete || (j & 1))))
        shade *= .59f;
    if (type == Tile && fabsf(u - .5f) + fabsf(v - .5f) < .14f)
        color = 0x3c7473;
    return paint(color, shade);
}

// Photos of the floors (scripts/texturas.py), in the order of Surface from Lawn, and the metres across each.
struct FloorPhoto {
    const char *file;
    float metres;
};
constexpr FloorPhoto floorPhotos[] = {
    {"floor_grass.png", 2},      {"floor_oak.png", 1.5f},       {"floor_tile.png", 1},     {"floor_slate.png", 1.2f},
    {"floor_runner.png", 1},     {"floor_rug.png", 1},       {"floor_stone.png", 1.5f}, {"floor_concrete.png", 2},
    {"floor_mat.png", .5f},      {"floor_walnut.png", 2}, {"floor_walnut.png", 1.2f}, {"floor_rustic.png", 1.4f},
    {"floor_white_tile.png", 1}, {"floor_dark_tile.png", 1.2f}, {"floor_carpet.png", 1.5f}, {"floor_gravel.png", 1.5f},
    {nullptr, 0},
    // The floors of buildings are drawn (cityFloor) over the grain of these.
    {"floor_gravel.png", 1}, {"floor_concrete.png", 3}, {"floor_carpet.png", 1}, {"floor_concrete.png", 2},
    {"floor_concrete.png", 3}, {"floor_concrete.png", 2}, {"floor_concrete.png", 2}, {"floor_gravel.png", 2}};
static_assert(sizeof(floorPhotos) / sizeof(*floorPhotos) == SurfaceEnd - Lawn, "one photo per surface");
// A photo resized once to the pixels per metre of the baked floor, read with wrapping. Kept for the next storey:
// reading and resizing the files costs more than painting with them.
struct Swatch {
    std::vector<Color> pixels;
    int width = 0, height = 0;
    float mean = 128; // Brightness, for the materials that only borrow the grain of the photo.
    Color at(int x, int y) const {
        x %= width, y %= height;
        return pixels[(y < 0 ? y + height : y) * width + (x < 0 ? x + width : x)];
    }
    float grain(int x, int y) const {
        Color c = at(x, y);
        return (c.r * .3f + c.g * .59f + c.b * .11f) / mean;
    }
};
const Swatch *swatch(int type, int step) {
    static std::mutex lock;
    static std::map<std::pair<int, int>, Swatch> all;
    std::lock_guard<std::mutex> guard(lock);
    auto [found, fresh] = all.try_emplace({type, step});
    Swatch &s = found->second;
    if (fresh && floorPhotos[type - Lawn].file) {
        Image image = LoadImage(("assets/" + std::string(floorPhotos[type - Lawn].file)).c_str());
        if (image.data) { // Without the file, the drawn material of surface().
            ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            float scale = floorPhotos[type - Lawn].metres * (step / World::tile) / image.width;
            ImageResize(&image, std::max(4, int(lroundf(image.width * scale))), std::max(4, int(lroundf(image.height * scale))));
            const Color *data = static_cast<const Color *>(image.data);
            s.width = image.width, s.height = image.height;
            s.pixels.assign(data, data + image.width * image.height);
            UnloadImage(image);
            double sum = 0;
            for (Color &c : s.pixels) {
                if (type == Parquet)
                    c = ColorLerp(c, {85, 60, 40, 255}, .32f);
                if (type == Slate)
                    c = ColorLerp(c, {248, 247, 243, 255}, .63f * std::clamp((c.r - 55) / 90.f, 0.f, 1.f));
                sum += c.r * .3 + c.g * .59 + c.b * .11;
            }
            s.mean = std::max(1.f, float(sum / s.pixels.size()));
        }
    }
    return s.width ? &s : nullptr;
}
// Smooth noise from 0 to 1, for stains and veins. x and y in cells.
float cloud(float x, float y, int salt) {
    const float fx = floorf(x), fy = floorf(y);
    const int i = int(fx), j = int(fy);
    float u = x - fx, v = y - fy;
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
    auto at = [&](int a, int b) { return (hash2(a + salt * 131, b - salt * 57) & 1023) / 1023.f; };
    return (at(i, j) * (1 - u) + at(i + 1, j) * u) * (1 - v) + (at(i, j + 1) * (1 - u) + at(i + 1, j + 1) * u) * v;
}
// Asphalt, marble, carpet tiles and the like. x and y are pixels of the world, so they line up across rooms;
// grain is the photo at that pixel, around 1.
Color cityFloor(int type, int x, int y, int step, float grain, unsigned style) {
    const float metre = step / World::tile, mx = x / metre, mz = y / metre;
    auto paint = [&](unsigned rgb, float light) { return tint(GetColor(rgb * 256 + 255), light); };
    auto joint = [&](float at, float every, float wide) { // Distance to the nearest line of a pattern.
        const float d = at / every - floorf(at / every);
        return std::min(d, 1 - d) * every < wide;
    };
    const float line = std::max(.006f, .6f / metre);
    switch (type) {
    case Asphalt: {
        const float worn = .86f + .24f * cloud(mx * .7f, mz * .7f, 1) + .08f * cloud(mx * 3, mz * 3, 2);
        const float crack = fabsf(cloud(mx * .45f, mz * .45f, 3) - .5f + .06f * (cloud(mx * 5, mz * 5, 4) - .5f));
        return paint(0x4a4b4c, worn * (.55f + .45f * grain) * (crack < .004f ? .6f : 1));
    }
    case Marble: { // Polished slabs of one metre, each cut from another place.
        const int i = int(floorf(mx)), j = int(floorf(mz));
        const unsigned cut = hash2(i, j);
        const float u = mx + cut % 97, v = mz + (cut >> 8) % 89;
        const float bend = cloud(u * 1.7f, v * 1.7f, 5) * 2.2f + cloud(u * 5, v * 5, 6) * .7f;
        const float vein = fabsf(sinf((u * .8f + v * 1.3f + bend) * 2.4f));
        float light = .94f + .07f * cloud(u * 2, v * 2, 7) + (cut >> 16) % 7 * .006f;
        light *= vein < .045f ? .80f : vein < .11f ? .91f : 1;
        const bool dark = ((i % 4 + 4) % 4 == 0) && ((j % 4 + 4) % 4 == 0);
        if (joint(mx, 1, line * .5f) || joint(mz, 1, line * .5f))
            light *= .72f;
        return paint(dark ? 0x4a4644 : 0xd9d3c6, light);
    }
    case OfficeCarpet: { // Tiles of half a metre, laid a quarter turn from each other.
        const int i = int(floorf(mx * 2)), j = int(floorf(mz * 2));
        static constexpr unsigned tones[] = {0x5c6672, 0x676462, 0x566a68, 0x6e6a74};
        const bool turned = (i + j) & 1;
        const float rib = ((turned ? x : y) & 1) ? .955f : 1.03f;
        const float light = (turned ? .97f : 1.02f) * rib * (.62f + .38f * grain) * (.985f + (hash2(i, j) % 7) * .006f);
        return paint(tones[style % 4], light);
    }
    case Terrazzo: { // Chips in cement, with brass strips every two metres.
        const unsigned h = hash2(x / 2, y / 2);
        static constexpr unsigned chips[] = {0x8a8078, 0xb0a698, 0x6e5a4c, 0xe2ddd2, 0x7a8480};
        if (joint(mx, 2, line * .6f) || joint(mz, 2, line * .6f))
            return paint(0xa89058, .9f);
        if (h % 100 < 26)
            return paint(chips[(h >> 8) % 5], .95f + (h >> 16) % 9 * .012f);
        return paint(0xc6bfb1, .95f + .06f * cloud(mx * 2, mz * 2, 8));
    }
    case Epoxy: // Painted concrete of garages.
        return paint(0x9da3a2, (.93f + .1f * cloud(mx * .5f, mz * .5f, 9)) * (.72f + .28f * grain) *
                                   (joint(mx, 5, line) || joint(mz, 5, line) ? .8f : 1));
    case SteelPlate: { // Chequer plate.
        const float u = (mx + mz) * 14, v = (mx - mz) * 14;
        const int i = int(floorf(u)), j = int(floorf(v));
        const float a = u - i - .5f, b = v - j - .5f;
        const bool lug = (i + j) & 1 ? fabsf(a) < .14f && fabsf(b) < .4f : fabsf(b) < .14f && fabsf(a) < .4f;
        const bool seam = joint(mx, 1.5f, line * .7f) || joint(mz, 3, line * .7f);
        return paint(0x7c8386, (lug ? 1.14f : .94f) * (.8f + .2f * grain) * (seam ? .55f : 1));
    }
    case Roofing: { // Strips of bitumen felt with their overlaps, and a little gravel.
        const bool seam = joint(mz, 1, line * 1.4f);
        const int strip = int(floorf(mz));
        const bool end = joint(mx + strip * 1.7f, 5, line * 1.2f);
        return paint(0x5d5e5c, (.86f + .2f * cloud(mx * .6f, mz * .6f, 10)) * (.62f + .38f * grain) * (seam || end ? .74f : 1));
    }
    default: { // Dirt, with the tracks of machines.
        const float wet = cloud(mx * .5f, mz * .5f, 11), track = fabsf(sinf(mz * 1.3f + cloud(mx * .2f, mz * .2f, 12) * 5));
        return paint(0x7d6549, (.76f + .34f * wet) * (.5f + .5f * grain) * (track < .16f ? .86f : 1));
    }
    }
}
// The compressed format of the graphics cards since 1999: blocks of 4 x 4 pixels with two colours and what lies
// between them. half a byte per pixel. Transparent pixels, the holes of the stairs, stay exact.
void packBlock(const Color *in, int width, unsigned char *out) {
    int lo[3] = {255, 255, 255}, hi[3] = {0, 0, 0}, sum[3] = {}, solid = 0;
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 4; ++i) {
            const Color c = in[j * width + i];
            if (c.a < 128)
                continue;
            const int v[3] = {c.r, c.g, c.b};
            for (int k = 0; k < 3; ++k)
                lo[k] = std::min(lo[k], v[k]), hi[k] = std::max(hi[k], v[k]), sum[k] += v[k];
            ++solid;
        }
    const bool hole = solid < 16;
    // The line between the two colours follows the corners of the box that hold more of the block.
    int cross[3] = {};
    if (solid)
        for (int j = 0; j < 4; ++j)
            for (int i = 0; i < 4; ++i) {
                const Color c = in[j * width + i];
                if (c.a >= 128) {
                    const int g = c.g * solid - sum[1];
                    cross[0] += (c.r * solid - sum[0]) * g / 64, cross[2] += (c.b * solid - sum[2]) * g / 64;
                }
            }
    if (cross[0] < 0)
        std::swap(lo[0], hi[0]);
    if (cross[2] < 0)
        std::swap(lo[2], hi[2]);
    for (int k = 0; k < 3; ++k) { // A little inside: the ends are rare.
        const int in16 = (hi[k] - lo[k]) / 16;
        hi[k] -= in16, lo[k] += in16;
    }
    auto pack = [](const int *v) {
        return unsigned((v[0] * 31 + 127) / 255) << 11 | unsigned((v[1] * 63 + 127) / 255) << 5 | unsigned((v[2] * 31 + 127) / 255);
    };
    unsigned a = solid ? pack(hi) : 0, b = solid ? pack(lo) : 0;
    if ((a < b) != hole && a != b)
        std::swap(a, b);
    int table[4][3];
    auto unpack = [](unsigned v, int *o) {
        o[0] = int((v >> 11) * 255 / 31), o[1] = int((v >> 5 & 63) * 255 / 63), o[2] = int((v & 31) * 255 / 31);
    };
    unpack(a, table[0]);
    unpack(b, table[1]);
    const bool four = a > b;
    for (int k = 0; k < 3; ++k) {
        table[2][k] = four ? (2 * table[0][k] + table[1][k]) / 3 : (table[0][k] + table[1][k]) / 2;
        table[3][k] = four ? (table[0][k] + 2 * table[1][k]) / 3 : 0;
    }
    unsigned bits = 0;
    for (int n = 0; n < 16; ++n) {
        const Color c = in[n / 4 * width + n % 4];
        int best = 3;
        if (c.a >= 128) {
            int least = 1 << 30;
            for (int k = 0; k < (four ? 4 : 3); ++k) {
                const int r = c.r - table[k][0], g = c.g - table[k][1], bl = c.b - table[k][2], d = r * r * 2 + g * g * 4 + bl * bl;
                if (d < least)
                    least = d, best = k;
            }
        }
        bits |= unsigned(best) << (2 * n);
    }
    const unsigned head = a | b << 16;
    for (int k = 0; k < 4; ++k)
        out[k] = (unsigned char)(head >> (8 * k)), out[4 + k] = (unsigned char)(bits >> (8 * k));
}
// With its own reduced copies, down to the last size made of whole blocks (Room::show tells the card).
Image packFloor(Image from) {
    int levels = 1;
    size_t total = size_t(from.width) * from.height / 2;
    for (int w = from.width, h = from.height; w % 8 == 0 && h % 8 == 0 && w > 8 && h > 8; ++levels)
        w /= 2, h /= 2, total += size_t(w) * h / 2;
    auto *data = static_cast<unsigned char *>(MemAlloc(unsigned(total)));
    std::vector<Color> now, next;
    const Color *pixels = static_cast<Color *>(from.data);
    size_t at = 0;
    Jobs &jobs = Jobs::shared();
    for (int n = 0, w = from.width, h = from.height; n < levels; ++n) {
        jobs.each(h / 4, 8, [&](int j) {
            for (int i = 0; i < w / 4; ++i)
                packBlock(pixels + j * 4 * w + i * 4, w, data + at + size_t(j) * (w / 4) * 8 + i * 8);
        });
        at += size_t(w) * h / 2;
        if (n + 1 == levels)
            break;
        next.resize(size_t(w / 2) * (h / 2));
        jobs.each(h / 2, 16, [&](int j) {
            for (int i = 0; i < w / 2; ++i) {
                const Color *c[] = {pixels + j * 2 * w + i * 2, pixels + j * 2 * w + i * 2 + 1, pixels + (j * 2 + 1) * w + i * 2, pixels + (j * 2 + 1) * w + i * 2 + 1};
                int r = 2, g = 2, b = 2, a = 2;
                for (const Color *k : c)
                    r += k->r, g += k->g, b += k->b, a += k->a;
                next[size_t(j) * (w / 2) + i] = {(unsigned char)(r / 4), (unsigned char)(g / 4), (unsigned char)(b / 4), (unsigned char)(a / 4)};
            }
        });
        now.swap(next);
        pixels = now.data();
        w /= 2, h /= 2;
    }
    return {data, from.width, from.height, levels, PIXELFORMAT_COMPRESSED_DXT1_RGBA};
}
// Materials, contact shadows and pools of lamplight. The live sight mask still covers this texture, so a light
// cannot reveal the room on the other side of a wall.
Image bakeFloor(const World &world, Box b, bool packed) {
    int cols = lroundf((b.right - b.x) / World::tile), rows = lroundf((b.front - b.z) / World::tile);
    int step = std::min(42, 2048 / std::max(cols, rows) / 3 * 3);
    if (packed) // Eight times smaller, so a whole floor of a tower is sharper and still light.
        step = std::clamp(4096 / std::max(cols, rows) / 4 * 4, 8, 36);
    Image im = GenImageColor(cols * step, rows * step, BLACK);
    Color *pixels = static_cast<Color *>(im.data);
    const float perMetre = step / World::tile;
    const unsigned carpet = carpetColor(world.showroom ? 0 : world.style);
    const Swatch *swatches[SurfaceEnd - Lawn]{};
    bool tried[SurfaceEnd - Lawn]{};
    const int left = lroundf(b.x / World::tile), top = lroundf(b.z / World::tile);
    for (int j = 0; j < rows; j++)
        for (int i = 0; i < cols; i++) {
            int type = world.tileAt(i + left, j + top);
            if (type < Lawn || type >= SurfaceEnd || tried[type - Lawn])
                continue;
            tried[type - Lawn] = true;
            swatches[type - Lawn] = swatch(type, step);
        }
    // World pixels: the photos line up across tiles and rooms.
    const int originX = int(lroundf(b.x * perMetre)), originY = int(lroundf(b.z * perMetre));
    Jobs &jobs = Jobs::shared();
    const unsigned office = world.style >> 5;
    jobs.each(rows, 1, [&](int j) {
        for (int i = 0; i < cols; i++) {
            int tx = i + left, tz = j + top;
            int type = world.tileAt(tx, tz);
            bool l = world.tileAt(tx - 1, tz) != type, r = world.tileAt(tx + 1, tz) != type;
            bool t = world.tileAt(tx, tz - 1) != type, d = world.tileAt(tx, tz + 1) != type;
            const Swatch *s = type >= Lawn && type < SurfaceEnd ? swatches[type - Lawn] : nullptr;
            for (int y = 0; y < step; y++)
                for (int x = 0; x < step; x++) {
                    int edge = std::min(
                        {l ? x : step, r ? step - 1 - x : step, t ? y : step, d ? step - 1 - y : step});
                    int u = i * step + x, v = j * step + y;
                    int wx = originX + u, wy = originY + v;
                    Color c;
                    if (type >= Asphalt)
                        c = cityFloor(type, wx, wy, step, s ? s->grain(wx, wy) : 1, office);
                    else if (!s)
                        c = surface(type, u, v, edge, i, j, step, carpet);
                    else if (type == Rug || type == Runner)
                        c = tint(surface(type, u, v, edge, i, j, step, carpet), .25f + .75f * s->grain(wx, wy));
                    else if (type == Mat)
                        c = tint({138, 96, 64, 255}, s->grain(wx, wy));
                    else
                        c = s->at(wx, wy);
                    pixels[v * im.width + u] = c;
                }
        }
    });
    struct Shade {
        Box a;
        bool lamp;
        int x0, x1, y0, y1;
    };
    std::vector<Shade> shades, holes;
    float density = step / World::tile;
    world.visit(b, [&](ObjectId, const Fixture &o) {
        Kind k = Kind(o.piece - 1);
        auto a = o.box;
        auto open = [&](Box a) {
            holes.push_back({a, false, std::max(0, int(lroundf((a.x - b.x) * density))), std::min(im.width, int(lroundf((a.right - b.x) * density))),
                             std::max(0, int(lroundf((a.z - b.z) * density))), std::min(im.height, int(lroundf((a.front - b.z) * density)))});
        };
        if (k == Stairs) // The opening of the stairs going down.
            open(a);
        if (k == Well && o.visual & WellDown)
            open(stairPart(o, 0, 0, 1, wellLanding)), open(stairPart(o, .5f, wellLanding, 1, 1));
        if (!o.piece || k == Door || k == Stairs || k == Rail || k == Arch || k == Well || k == LiftDoor || k == Cabin || k == Stripe ||
            k == Detector || k == Whiteboard || k == StoreySign || catalog[k].above || k == Helipad || (k == Steps && o.visual & rampFlight))
            return;
        bool lamp = k == Nightstand || k == FloorLamp;
        float pad = lamp ? 1.6f : .52f;
        shades.push_back({a, lamp, std::max(0, int((a.x - b.x - pad) * density)), std::min(im.width, int((a.right - b.x + pad) * density)),
                          std::max(0, int((a.z - b.z - pad) * density)), std::min(im.height, int((a.front - b.z + pad) * density))});
    });
    // A storey of a tower has hundreds of pieces: there the falloff comes from a table, by the square of the distance.
    constexpr int falloffs = 1024;
    constexpr float falloffReach = .56f; // Square metres.
    std::vector<float> falloff(packed ? falloffs + 1 : 0);
    for (size_t i = 0; i < falloff.size(); ++i) {
        const float dist = sqrtf((i + .5f) * falloffReach / falloffs);
        falloff[i] = (1 - .32f * expf(-dist * 12) - .12f * std::max(0.f, 1 - dist * 2)) * 256;
    }
    // Bands of the image, each with every piece that reaches it in the same order: the same result as one thread.
    constexpr int band = 32;
    jobs.each((im.height + band - 1) / band, 1, [&](int n) {
        const int from = n * band, to = std::min(im.height, from + band);
        for (const Shade &s : shades) {
            const Box &a = s.a;
            if (packed && !s.lamp) {
                for (int y = std::max(from, s.y0); y < std::min(to, s.y1); ++y) {
                    const float v = y / density + b.z + .018f, dz = v - std::clamp(v, a.z, a.front);
                    Color *row = pixels + size_t(y) * im.width;
                    for (int x = s.x0; x < s.x1; ++x) {
                        const float u = x / density + b.x - .045f, dx = u - std::clamp(u, a.x, a.right);
                        const int shade = int(falloff[std::min(falloffs, int((dx * dx + dz * dz) * (falloffs / falloffReach)))]);
                        Color &c = row[x];
                        c = {(unsigned char)(c.r * shade >> 8), (unsigned char)(c.g * shade >> 8), (unsigned char)(c.b * shade >> 8), c.a};
                    }
                }
                continue;
            }
            for (int y = std::max(from, s.y0); y < std::min(to, s.y1); ++y)
                for (int x = s.x0; x < s.x1; ++x) {
                    float u = x / density + b.x - .045f, v = y / density + b.z + .018f;
                    float dx = u - std::clamp(u, a.x, a.right), dz = v - std::clamp(v, a.z, a.front);
                    float dist = sqrtf(dx * dx + dz * dz);
                    auto &c = pixels[y * im.width + x];
                    float shade = 1 - .32f * expf(-dist * 12) - .12f * std::max(0.f, 1 - dist * 2);
                    if (s.lamp) {
                        float glow = .48f * std::max(0.f, 1 - dist * .66f);
                        c = ColorTint(tint(c, shade + glow), {255, (unsigned char)(255 - glow * 49),
                                                              (unsigned char)(255 - glow * 124), 255});
                    } else
                        c = tint(c, shade);
                }
        }
        // Transparent, so the floor leaves a hole in the depth buffer.
        for (const Shade &s : holes)
            for (int y = std::max(from, s.y0); y < std::min(to, s.y1); ++y)
                for (int x = s.x0; x < s.x1; ++x)
                    pixels[y * im.width + x].a = 0;
    });
    return im;
}
// The paint areas of the scene, one texel per 10 cm. Alpha: the finish, zero where unpainted.
Image bakePaint(const World &world, Box r) {
    int w = std::max(1, int(lroundf((r.right - r.x) * 10))), h = std::max(1, int(lroundf((r.front - r.z) * 10)));
    Image map = GenImageColor(w, h, BLANK);
    for (const auto &a : world.paintAreas) {
        const Paint &p = paints[a.paint];
        Color c{(unsigned char)(p.color >> 16), (unsigned char)(p.color >> 8), (unsigned char)p.color, p.material};
        int i0 = std::max(0, int(lroundf((a.area.x - r.x) * 10))), i1 = std::min(w, int(lroundf((a.area.right - r.x) * 10)));
        int j0 = std::max(0, int(lroundf((a.area.z - r.z) * 10))), j1 = std::min(h, int(lroundf((a.area.front - r.z) * 10)));
        for (int j = j0; j < j1; j++)
            for (int i = i0; i < i1; i++)
                static_cast<Color *>(map.data)[j * w + i] = c;
    }
    return map;
}
// Light of each spot of a floor, for the rich lighting option (shaders/common.glsl), as a colour up to 1.
// Indoors a dim ambient, the daylight that comes through each window and falls off with distance and angle,
// and the warm light of lamps (floor lamps and the lamps on nightstands); walls and tall furniture cast
// their shadows (World::clearSight). Outdoors full daylight. Switched ceiling lighting is added separately.
Image bakeLight(const World &world, int level) {
    constexpr float cell = .2f;
    const Box &r = world.levels[level];
    int w = std::max(1, int(lroundf((r.right - r.x) / cell))), h = std::max(1, int(lroundf((r.front - r.z) / cell)));
    Image map = GenImageColor(w, h, WHITE);
    auto indoor = [&](float x, float z) {
        int tone = world.tileAt(int(floorf(x / World::tile)), int(floorf(z / World::tile)));
        return tone && !outdoors(tone) && x > r.x && x < r.right && z > r.z && z < r.front;
    };
    struct Source {
        float x, z, nx, nz; // Where the light starts, and the way a window faces (zero for lamps).
        float power, reach, falloff;
        Vector3 colour;
    };
    const Vector3 day{1, .97, .9}, lamp{1, .74, .46};
    std::vector<Source> sources;
    world.visit(r, [&](ObjectId, const Fixture &o) {
        Ground m = o.center();
        if (o.piece == Pane + 1) {
            float nx = o.turn ? 1.f : 0.f, nz = o.turn ? 0.f : 1.f;
            if (!indoor(m.x + nx * .5f, m.z + nz * .5f))
                nx = -nx, nz = -nz;
            if (!indoor(m.x + nx * .5f, m.z + nz * .5f) || indoor(m.x - nx * .5f, m.z - nz * .5f))
                return; // Only windows between outdoors and a room.
            float width = o.turn ? o.box.front - o.box.z : o.box.right - o.box.x;
            sources.push_back({m.x + nx * .15f, m.z + nz * .15f, nx, nz, .55f + .3f * width, 6.5f, 1.7f, day});
        } else if (o.piece == FloorLamp + 1 || o.piece == Nightstand + 1)
            sources.push_back({m.x, m.z, 0, 0, o.piece == FloorLamp + 1 ? .5f : .32f, 4, 1.1f, lamp});
    });
    const Vector3 ambient = world.heights[level] < 0 ? Vector3{.34f, .34f, .37f} : Vector3{.46f, .48f, .53f};
    auto *texels = static_cast<Color *>(map.data);
    Jobs::shared().each(h, 2, [&](int j) {
        for (int i = 0; i < w; i++) {
            float x = r.x + (i + .5f) * cell, z = r.z + (j + .5f) * cell;
            if (!indoor(x, z)) {
                texels[j * w + i] = {255, 250, 236, 255};
                continue;
            }
            Vector3 sum = ambient;
            for (const Source &s : sources) {
                float dx = x - s.x, dz = z - s.z, d = hypotf(dx, dz);
                if (d > s.reach)
                    continue;
                float facing = 1;
                if (s.nx || s.nz) { // Brightest straight in front of the window.
                    facing = (dx * s.nx + dz * s.nz) / std::max(d, .01f);
                    if (facing <= 0)
                        continue;
                    facing = .3f + .7f * facing;
                }
                if (!world.clearSight(s.x, s.z, x, z))
                    continue;
                float k = s.power * facing / (1 + d * d / (s.falloff * s.falloff)) * (1 - d / s.reach);
                sum = {sum.x + s.colour.x * k, sum.y + s.colour.y * k, sum.z + s.colour.z * k};
            }
            auto byte = [](float v) { return (unsigned char)lroundf(std::clamp(v, 0.f, 1.f) * 255); };
            texels[j * w + i] = {byte(sum.x), byte(sum.y), byte(sum.z), 255};
        }
    });
    return map;
}
} // namespace

Baked bakeStorey(const World &world, int level, bool lit, bool packed) {
    Baked done;
    const Box b = world.levels[level];
    // The three maps at the same time, each one split again among whoever is free.
    Jobs::shared().each(3, 1, [&](int part) {
        if (part == 0) {
            done.floor = bakeFloor(world, b, packed);
            if (packed) {
                Image small = packFloor(done.floor);
                UnloadImage(done.floor);
                done.floor = small;
            }
        }
        else if (part == 1)
            done.paint = bakePaint(world, b);
        else if (lit)
            done.light = bakeLight(world, level);
    });
    return done;
}
