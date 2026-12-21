#include "room.h"
#include "canvas.h"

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
Color surface(int type, int x, int y, int edge, int i, int j, int step) {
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
} // namespace

// Bake materials, contact shadows and pools of lamplight once per map. The live sight mask
// still covers this texture, so a light cannot reveal the room on the other side of a wall.
Texture2D Room::makeFloor(Box b) const {
    int cols = lroundf((b.right - b.x) / World::tile), rows = lroundf((b.front - b.z) / World::tile);
    int step = std::min(42, 2048 / std::max(cols, rows) / 3 * 3);
    Image im = GenImageColor(cols * step, rows * step, BLACK);
    Color *pixels = static_cast<Color *>(im.data);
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
                    pixels[v * im.width + u] = surface(type, u, v, edge, i, j, step);
                }
        }
    float density = step / World::tile;
    world.visit(b, [&](ObjectId, const Fixture &o) {
        Kind k = Kind(o.piece - 1);
        if (!o.piece || k == Door || k == Stairs)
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
    Texture2D result = LoadTextureFromImage(im);
    GenTextureMipmaps(&result);
    SetTextureFilter(result, TEXTURE_FILTER_TRILINEAR);
    UnloadImage(im);
    return result;
}
void Room::prompt(const Options &options, Font font) const {
    ObjectId id = interaction();
    if (!id)
        return;
    const auto &o = world.get(id);
    const char *text = o.piece != Door + 1 ? (world.level ? "Subir ao térreo" : "Descer ao porão")
                       : o.flags & Solid   ? "Abrir porta"
                       : inDoor(o)         ? "Afaste-se para fechar"
                                           : "Fechar porta";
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
