#include "room.h"
#include "canvas.h"
#include "paints.h"

// What the character can do right here, at the bottom of the screen.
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
