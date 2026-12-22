#include "room.h"
#include "canvas.h"
#include "paints.h"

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
    {nullptr, 0}};
static_assert(sizeof(floorPhotos) / sizeof(*floorPhotos) == SurfaceEnd - Lawn, "one photo per surface");
// A photo resized once to the pixels per metre of the baked floor, read with wrapping.
struct Swatch {
    Image image{};
    bool tried = false;
    float mean = 128; // Brightness, for the materials that only borrow the grain of the photo.
    Color at(int x, int y) const {
        x %= image.width, y %= image.height;
        return static_cast<const Color *>(image.data)[(y < 0 ? y + image.height : y) * image.width + (x < 0 ? x + image.width : x)];
    }
    float grain(int x, int y) const {
        Color c = at(x, y);
        return (c.r * .3f + c.g * .59f + c.b * .11f) / mean;
    }
};
} // namespace

// Bake materials, contact shadows and pools of lamplight once per map. The live sight mask
// still covers this texture, so a light cannot reveal the room on the other side of a wall.
Texture2D Room::makeFloor(Box b) const {
    int cols = lroundf((b.right - b.x) / World::tile), rows = lroundf((b.front - b.z) / World::tile);
    int step = std::min(42, 2048 / std::max(cols, rows) / 3 * 3);
    Image im = GenImageColor(cols * step, rows * step, BLACK);
    Color *pixels = static_cast<Color *>(im.data);
    const float perMetre = step / World::tile;
    const unsigned carpet = carpetColor(world.showroom ? 0 : world.style);
    Swatch swatches[SurfaceEnd - Lawn];
    for (int j = 0; j < rows; j++)
        for (int i = 0; i < cols; i++) {
            int type = world.tileAt(i + lroundf(b.x / World::tile), j + lroundf(b.z / World::tile));
            if (type < Lawn || type >= SurfaceEnd || swatches[type - Lawn].tried)
                continue;
            Swatch &s = swatches[type - Lawn];
            s.tried = true;
            if (!floorPhotos[type - Lawn].file)
                continue;
            s.image = LoadImage(("assets/" + std::string(floorPhotos[type - Lawn].file)).c_str());
            if (!s.image.data)
                continue; // Without the file, the drawn material below.
            ImageFormat(&s.image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            float scale = floorPhotos[type - Lawn].metres * perMetre / s.image.width;
            ImageResize(&s.image, std::max(4, int(lroundf(s.image.width * scale))), std::max(4, int(lroundf(s.image.height * scale))));
            double sum = 0;
            for (int k = 0; k < s.image.width * s.image.height; k++) {
                Color &c = static_cast<Color *>(s.image.data)[k];
                if (type == Parquet)
                    c = ColorLerp(c, {85, 60, 40, 255}, .32f);
                if (type == Slate)
                    c = ColorLerp(c, {248, 247, 243, 255}, .63f * std::clamp((c.r - 55) / 90.f, 0.f, 1.f));
                sum += c.r * .3 + c.g * .59 + c.b * .11;
            }
            s.mean = std::max(1.f, float(sum / (s.image.width * s.image.height)));
        }
    // World pixels: the photos line up across tiles and rooms.
    const int originX = int(lroundf(b.x * perMetre)), originY = int(lroundf(b.z * perMetre));
    for (int j = 0; j < rows; j++)
        for (int i = 0; i < cols; i++) {
            int tx = i + lroundf(b.x / World::tile), tz = j + lroundf(b.z / World::tile);
            int type = world.tileAt(tx, tz);
            bool l = world.tileAt(tx - 1, tz) != type, r = world.tileAt(tx + 1, tz) != type;
            bool t = world.tileAt(tx, tz - 1) != type, d = world.tileAt(tx, tz + 1) != type;
            for (int y = 0; y < step; y++)
                for (int x = 0; x < step; x++) {
                    int edge = std::min(
                        {l ? x : step, r ? step - 1 - x : step, t ? y : step, d ? step - 1 - y : step});
                    int u = i * step + x, v = j * step + y;
                    const Swatch *s = type >= Lawn && type < SurfaceEnd ? &swatches[type - Lawn] : nullptr;
                    int wx = originX + u, wy = originY + v;
                    Color c;
                    if (!s || !s->image.data)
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
    for (auto &s : swatches)
        if (s.image.data)
            UnloadImage(s.image);
    float density = step / World::tile;
    world.visit(b, [&](ObjectId, const Fixture &o) {
        Kind k = Kind(o.piece - 1);
        if (!o.piece || k == Door || k == Stairs || k == Rail || k == Arch)
            return;
        bool lamp = k == Nightstand || k == FloorLamp;
        float pad = lamp ? 1.6f : .52f;
        auto a = o.box;
        int x0 = std::max(0, int((a.x - b.x - pad) * density)),
            x1 = std::min(im.width, int((a.right - b.x + pad) * density));
        int y0 = std::max(0, int((a.z - b.z - pad) * density)),
            y1 = std::min(im.height, int((a.front - b.z + pad) * density));
        for (int y = y0; y < y1; ++y)
            for (int x = x0; x < x1; ++x) {
                float u = x / density + b.x - .045f, v = y / density + b.z + .018f;
                float dx = u - std::clamp(u, a.x, a.right), dz = v - std::clamp(v, a.z, a.front);
                float dist = sqrtf(dx * dx + dz * dz);
                auto &c = pixels[y * im.width + x];
                float shade = 1 - .32f * expf(-dist * 12) - .12f * std::max(0.f, 1 - dist * 2);
                if (lamp) {
                    float glow = .48f * std::max(0.f, 1 - dist * .66f);
                    c = ColorTint(tint(c, shade + glow), {255, (unsigned char)(255 - glow * 49),
                                                          (unsigned char)(255 - glow * 124), 255});
                } else
                    c = tint(c, shade);
            }
    });
    // The opening of the stairs going down: transparent, so the floor leaves a hole in the depth buffer.
    world.visit(b, [&](ObjectId, const Fixture &o) {
        if (o.piece != Stairs + 1)
            return;
        int x0 = std::max(0, int(lroundf((o.box.x - b.x) * density))), x1 = std::min(im.width, int(lroundf((o.box.right - b.x) * density)));
        int y0 = std::max(0, int(lroundf((o.box.z - b.z) * density))), y1 = std::min(im.height, int(lroundf((o.box.front - b.z) * density)));
        for (int y = y0; y < y1; ++y)
            for (int x = x0; x < x1; ++x)
                pixels[y * im.width + x].a = 0;
    });
    Texture2D result = LoadTextureFromImage(im);
    GenTextureMipmaps(&result);
    SetTextureFilter(result, TEXTURE_FILTER_TRILINEAR);
    UnloadImage(im);
    return result;
}
void Room::prompt(const Options &options, Font font) const {
    ObjectId id = interaction();
    if (int room = nearbySwitch()) {
        float scale = canvasScale(options);
        float x = GetScreenWidth() / scale / 2, y = GetScreenHeight() / scale - 187;
        int *drag = nullptr;
        Canvas c{font, {}, false, true, drag, 1, accentOf(options)};
        DrawRectangleRec({x - 105, y, 210, 36}, Fade(BLACK, .9f));
        c.centered(rooms[world.level].lamps[room].on ? "F   Turn light off" : "F   Turn light on",
                   x, y + 7, 19, paper);
        EndMode2D();
    }
    if (!id && world.showroom) {
        const float x = player.x, z = player.z;
        float distance = 1.8f;
        const Fixture *near = nullptr;
        world.visit({x - distance, z - distance, x + distance, z + distance}, [&](ObjectId, const Fixture &o) {
            if (!o.seen || !o.piece || isWall(o.piece) || o.piece == Jamb + 1 || o.piece == Arch + 1)
                return;
            auto p = o.nearest(x, z);
            float d = hypotf(p.x - x, p.z - z);
            if (d < distance)
                distance = d, near = &o;
        });
        int tone = world.tileAt(int(floorf(x / World::tile)), int(floorf(z / World::tile)));
        const char *floor = tone >= Lawn ? surfaceNames[tone - Lawn] : TextFormat("grey %d", tone);
        const char *piece = near ? catalog[near->piece - 1].name : "";
        int sample = near && near->piece == Dresser + 1 ? near->visual >> 8 : 0;
        const char *text = sample ? TextFormat("Wood %d/%d   %s", sample, timberCount, finishes[sample - 1].name)
                                  : TextFormat("Floor   %s%s%s", floor, near ? "     /     " : "", piece);
        float scale = canvasScale(options);
        float cx = GetScreenWidth() / scale / 2, y = GetScreenHeight() / scale - 126;
        int *drag = nullptr;
        Canvas c{font, {}, false, true, drag, 1, accentOf(options)};
        float w = c.width(text, 19) + 40;
        BeginMode2D({{}, {}, 0, scale});
        DrawRectangleRec({cx - w / 2, y, w, 36}, Fade(BLACK, .9f));
        DrawRectangleRec({cx - w / 2, y, 3, 36}, c.accent);
        c.centered(text, cx, y + 7, 19, paper);
        EndMode2D();
    }
    if (!id)
        return;
    const auto &o = world.get(id);
    const char *text = o.piece == Pane + 1 ? (o.flags & Opaque ? "Open curtains" : "Close curtains")
                       : o.flags & Solid    ? "Open door"
                       : inDoor(o)          ? "Step back to close"
                                            : "Close door";
    float scale = canvasScale(options);
    float x = GetScreenWidth() / scale / 2, y = GetScreenHeight() / scale - 144;
    int *drag = nullptr;
    Canvas c{font, {}, false, true, drag, 1, accentOf(options)};
    float w = c.width(text, 19) + 64;
    BeginMode2D({{}, {}, 0, scale});
    DrawRectangleRec({x - w / 2, y, w, 36}, Fade(BLACK, .9f));
    DrawRectangleRec({x - w / 2 + 6, y + 5, 26, 26}, c.accent);
    c.centered("E", x - w / 2 + 19, y + 7, 20, c.onAccent());
    c.label(text, x - w / 2 + 42, y + 7, 19, paper);
    EndMode2D();
}
