#include "room.h"
#include "canvas.h"
#include "paints.h"
#include <cstring>

// One line at the bottom of the screen: the key in a coloured square and what it does. Rows count upwards.
static void keyHint(const Options &options, Font font, const char *key, const char *text, int row) {
    const float scale = canvasScale(options), x = GetScreenWidth() / scale / 2, y = GetScreenHeight() / scale - 144 - row * 44;
    int *drag = nullptr;
    Canvas c{font, {}, false, true, drag, 1, accentOf(options)};
    const int keys = int(strlen(key)); // Pressed together, one square each.
    const float squares = 32.f * float(keys), w = c.width(text, 19) + 32 + squares;
    BeginMode2D({{}, {}, 0, scale});
    DrawRectangleRec({x - w / 2, y, w, 36}, Fade(BLACK, .9f));
    for (int i = 0; i < keys; i++) {
        const char one[2] = {key[i], 0};
        DrawRectangleRec({x - w / 2 + 6 + 32.f * float(i), y + 5, 26, 26}, c.accent);
        c.centered(one, x - w / 2 + 19 + 32.f * float(i), y + 7, 20, c.onAccent());
    }
    c.label(text, x - w / 2 + 10 + squares, y + 7, 19, paper);
    EndMode2D();
}
// What the character can do right here, at the bottom of the screen.
void Room::prompt(const Options &options, Font font) const {
    if (victim >= 0 || dead())
        return;
    if (held()) { // One key, again and again: how free the arms are, and how near the teeth.
        const float s = canvasScale(options), x = GetScreenWidth() / s / 2, y = GetScreenHeight() / s - 172, w = 300;
        const float knock = .5f + .5f * sinf(20 * player.clutch.time);
        int *drag = nullptr;
        Canvas c{font, {}, false, true, drag, 1, accentOf(options)};
        BeginMode2D({{}, {}, 0, s});
        DrawRectangleRec({x - w / 2, y, w, 72}, Fade(BLACK, .9f));
        const float in = 2 * knock; // The key goes down.
        DrawRectangleRec({x - w / 2 + 10 + in, y + 9 + in, 84 - 2 * in, 28 - 2 * in}, c.accent);
        c.centered("SPACE", x - w / 2 + 52, y + 13, 19, c.onAccent());
        c.label("Again and again!", x - w / 2 + 108, y + 13, 19, paper);
        auto bar = [&](float top, float part, Color color) {
            DrawRectangleRec({x - w / 2 + 10, top, w - 20, 7}, fill);
            DrawRectangleRec({x - w / 2 + 10, top, (w - 20) * std::clamp(part, 0.f, 1.f), 7}, color);
        };
        bar(y + 45, freedom, c.accent);
        bar(y + 57, teeth, {176, 24, 24, 255});
        EndMode2D();
        return;
    }
    if (broken() >= 0) { // A stunned zombie that is nearly dead: the five ways to finish it.
        static constexpr const char *keys[finishCount] = {"F", "AF", "DF", "SF", "WF"};
        for (int i = 0, row = finishCount - 1; i < finishCount; i++)
            if (roomFor(BodySlam + i))
                keyHint(options, font, keys[i], finishTable[i].title, row--);
        return;
    }
    ObjectId id = interaction();
    if (int room = nearbySwitch()) // Always above the row of E, so the two never meet nor jump.
        keyHint(options, font, "F", rooms[world.level].lamps[room].on ? "Turn light off" : "Turn light on", 1);
    if (!id && caller() >= 0)
        keyHint(options, font, "Z", "Call a zombie", 0);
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
        const char *lying = nullptr; // An item on the floor says more than the floor.
        float close = 1;
        items.eachIn(Place::Floor, 0, [&](ItemId, const Item &item) {
            const float d = hypotf(item.place.x - x, item.place.z - z);
            if (d < close)
                close = d, lying = itemTypes[item.type].name;
        });
        const char *text = lying ? lying : sample ? TextFormat("Wood %d/%d   %s", sample, timberCount, finishes[sample - 1].name)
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
    if (o.piece == LiftDoor + 1 && !(o.flags & Solid))
        return; // Open: just walk in.
    const bool glazed = o.visual & glazedPane;
    const char *text = o.piece == LiftDoor + 1 ? "Call elevator"
                       : o.piece == Pane + 1 && glazed ? (o.flags & Opaque ? "Raise blinds" : "Lower blinds")
                       : o.piece == Pane + 1 ? (o.flags & Opaque ? "Open curtains" : "Close curtains")
                       : o.flags & Solid    ? "Open door"
                       : inDoor(o)          ? "Step back to close"
                                            : "Close door";
    keyHint(options, font, "E", text, 0);
}
// Over everything, once the body lies still.
void Room::drawDeath(const Options &options, Font font) const {
    const float alpha = std::clamp((player.daze.dead - 1.6f) / .8f, 0.f, 1.f);
    if (alpha <= 0)
        return;
    // On the two black halves that the eyelids leave (src/fever.cpp), never over the bodies.
    const float s = canvasScale(options), x = GetScreenWidth() / s / 2, high = GetScreenHeight() / s;
    int *drag = nullptr;
    Canvas c{font, {}, false, true, drag, 1, accentOf(options)};
    BeginMode2D({{}, {}, 0, s});
    c.centered("YOU DIED", x, high * .10f - 32, 64, Fade({196, 28, 28, 255}, alpha));
    c.centered(cause == Infected ? "The infection got to your heart." : "The dead ate you alive.", x, high * .10f + 36, 22, Fade(paper, alpha));
    c.centered("ENTER   Try again          ESC   Menu", x, high * .90f - 11, 22, Fade(paper, alpha));
    EndMode2D();
}
