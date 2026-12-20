#include "room.h"
#include "canvas.h"

// The floor is under the vision pass, including the borders of rugs and contact shadows.
void Room::drawSurface(int tx, int tz, int tone, float tilt) const {
    unsigned seed = unsigned(tx) * 17597u ^ unsigned(tz) * 97651u;
    auto rect = [&](float x, float z, float w, float h, unsigned rgb) {
        DrawRectangleRec({tx * .5f + x, (tz * .5f + z) * tilt, w, h * tilt}, GetColor(rgb * 256 + 255));
    };
    if (tone == Lawn) {
        rect(0, 0, .5f, .5f, 0x485941 + seed % 6 * 0x010201);
        for (int i = 0; i < 5; i++) {
            seed = seed * 1664525u + 1013904223u;
            rect((seed >> 12) % 43 * .01f, (seed >> 20) % 47 * .01f, .056f, .024f,
                 i % 2 ? 0x3d503c : 0x65734d);
        }
    } else if (tone == Oak) {
        for (int i : {0, 1}) {
            int shift = (tx + 53 + (tz * 2 + i) * 2) & 3;
            unsigned grain = (seed + 43 * i + 5 * shift) % 13;
            float y = i * .25f;
            unsigned color = 0x926248 + grain * 0x020202;
            rect(0, y, shift ? .5f : .488f, .234f, color);
            rect(.03f, y + .01f, .43f, .013f, color + 0x120e09);
            rect(.015f * grain, y + .13f, .27f, .014f, color - 0x0a0907);
        }
    } else if (tone == Rug || tone == Runner || tone == Mat) {
        bool red = tone == Rug;
        rect(0, 0, .5f, .5f, red ? 0x843e34 : tone == Mat ? 0x56483b : 0x345553);
        if (tone == Mat) {
            for (int i = 0; i < 5; ++i)
                rect(.02f, .1f * i, .46f, .037f, 0x917455);
            return;
        }
        unsigned gold = red ? 0xdfaa70 : 0xc6a775;
        for (int i : {-1, 1}) {
            float edge = i == 1 ? .43f : .04f;
            if (world.tileAt(tx + i, tz) != tone)
                rect(edge, 0, .03f, .5f, gold);
            if (world.tileAt(tx, tz + i) != tone)
                rect(0, edge, .5f, .03f, gold);
        }
        rect(.16f, .21f, .18f, .08f, red ? 0xb56b48 : 0x58827b);
        rect(.21f, .16f, .08f, .18f, gold);
    } else {
        unsigned color = tone == Concrete  ? 0x666a68
                         : tone == Paving  ? 0x948e7d
                         : tone == Tile    ? 0xa4c1ba
                         : ((tx ^ tz) & 1) ? 0x627074
                                           : 0xb6b4a2;
        rect(0, 0, tone == Concrete && (tx & 1) ? .5f : .487f, tone == Concrete && (tz & 1) ? .5f : .487f,
             color + seed % 6 * 0x010101);
        if (tone == Tile)
            rect(.20f, .20f, .09f, .09f, 0x598284);
    }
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
