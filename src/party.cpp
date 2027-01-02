#include "party.h"
#include "healthpage.h"
#include "itemui.h"

void Party::pass(Room &room, float elapsed) {
    clock = fmodf(clock + elapsed, 60);
    for (Line &l : lines)
        l.age += elapsed;
    lines.erase(std::remove_if(lines.begin(), lines.end(), [](const Line &l) { return l.age > 6; }), lines.end());
    if (!room.net)
        return;
    for (size_t n = 0; n < room.guests.size(); n++) {
        const Guest &g = room.guests[n];
        const bool dead = g.here && room.dead(int(n));
        if (dead && !fell[n])
            lines.push_back({g.name + " died"});
        fell[n] = dead;
    }
    for (std::string &note : room.net->notes)
        lines.push_back({std::move(note)});
    room.net->notes.clear();
    while (lines.size() > 5)
        lines.erase(lines.begin());
}
void Party::draw(const Room &room, const Options &options, Font font) const {
    if (room.guests.empty() && lines.empty())
        return;
    const float s = canvasScale(options), w = GetScreenWidth() / s, h = GetScreenHeight() / s;
    int *drag = nullptr;
    const Canvas c{font, {}, false, true, drag, 1, accentOf(options)};
    BeginMode2D({{}, {}, 0, s});
    drawNames(room, c, w, h, s);
    const int rows = int(std::count_if(room.guests.begin(), room.guests.end(), [](const Guest &g) { return !g.name.empty(); }));
    // Over the quick bar, unless the performance panel is in that corner.
    if (rows)
        drawList(room, c, options.hudOn && options.corner == 2 ? 12 : h - 84 - 26.f * float(rows) - 24.f * float(lines.size()));
    for (size_t i = 0; i < lines.size(); i++) {
        const float y = h - 78 - 24.f * float(lines.size() - i), seen = std::clamp((6 - lines[i].age) / .8f, 0.f, 1.f);
        DrawRectangleRec({12, y, c.width(lines[i].text.c_str(), 18) + 16, 22}, Fade(BLACK, .6f * seen));
        c.label(lines[i].text.c_str(), 20, y + 2, 18, Fade(paper, seen));
    }
    EndMode2D();
}
void Party::drawNames(const Room &room, const Canvas &c, float w, float h, float scale) const {
    std::vector<Rectangle> taken;
    for (size_t n = 0; n < room.guests.size(); n++) {
        const Guest &g = room.guests[n];
        Vector2 at;
        bool seen;
        if (!g.here || !room.over(int(n), at, seen))
            continue;
        at = {at.x / scale, at.y / scale};
        const bool dead = room.dead(int(n)), help = !dead && room.held(int(n)) > 0;
        const float beat = .5f + .5f * sinf(clock * 2 * PI * 2); // Whoever needs help is noticed.
        const Color ink = dead ? muted : help ? ColorLerp(warning, WHITE, .6f * beat) : paper;
        const Rectangle inside{40, 56, w - 80, h - 136};
        if (CheckCollisionPointRec(at, {16, 30, w - 32, h - 90})) {
            const float wide = c.width(g.name.c_str(), 17), dim = seen || help ? 1 : .5f;
            const float x = std::clamp(at.x, wide / 2 + 8, w - wide / 2 - 8), broad = std::max(wide + 12, 64.f);
            Rectangle box{x - broad / 2, at.y - (dead ? 22 : 30), broad, dead ? 20.f : 28.f};
            for (bool again = true; again;) { // Friends who stand together: each name above the other.
                again = false;
                for (const Rectangle &r : taken)
                    if (CheckCollisionRecs(box, r))
                        box.y = r.y - box.height - 1, again = true;
            }
            taken.push_back(box);
            DrawRectangleRec({x - wide / 2 - 6, box.y, wide + 12, 20}, Fade(BLACK, .55f * dim));
            c.label(g.name.c_str(), x - wide / 2, box.y + 1, 17, Fade(ink, dim));
            if (!dead)
                lifeBar({x - 32, box.y + 22, 64, 5}, g.life, 1, dim);
            continue;
        }
        // Out of the screen: where to go, and how far.
        const Vector2 middle{w / 2, h / 2}, way{at.x - middle.x, at.y - middle.y};
        const float fit = std::min(inside.width / 2 / std::max(fabsf(way.x), .01f), inside.height / 2 / std::max(fabsf(way.y), .01f));
        const Vector2 edge{inside.x + inside.width / 2 + way.x * fit, inside.y + inside.height / 2 + way.y * fit};
        const float turn = atan2f(way.y, way.x), size = help ? 11 + 3 * beat : 11;
        const auto corner = [&](float off, float far) { return Vector2{edge.x + cosf(turn + off) * far, edge.y + sinf(turn + off) * far}; };
        const Vector2 tip = corner(0, size), left = corner(-2.5f, size), right = corner(2.5f, size);
        DrawTriangle(tip, left, right, dead ? muted : help ? warning : c.accent);
        const float far = hypotf(g.player.x - room.player.x, g.player.z - room.player.z);
        const char *text = TextFormat("%s  %.0f m", g.name.c_str(), far);
        const float wide = c.width(text, 17), x = std::clamp(edge.x, wide / 2 + 14, w - wide / 2 - 14), y = way.y > 0 ? edge.y - 36 : edge.y + 16;
        DrawRectangleRec({x - wide / 2 - 6, y, wide + 12, 20}, Fade(BLACK, .55f));
        c.label(text, x - wide / 2, y + 1, 17, ink);
    }
}
void Party::drawList(const Room &room, const Canvas &c, float top) const {
    constexpr float left = 12, name = 128, life = 84, state = 118, row = 26;
    float y = top;
    for (size_t n = 0; n < room.guests.size(); n++) {
        const Guest &g = room.guests[n];
        if (g.name.empty())
            continue;
        const bool dead = g.here && room.dead(int(n)), help = g.here && !dead && room.held(int(n)) > 0;
        const int higher = g.here ? room.world.heights[g.storey] - room.world.heights[room.world.level] : 0;
        const char *text = !g.here ? "opening the map" : dead ? "dead" : help ? "needs help!"
                           : higher ? TextFormat("%d %s %s", abs(higher), abs(higher) == 1 ? "floor" : "floors", higher > 0 ? "up" : "down")
                           : g.sick > .02f ? TextFormat("infected %.0f%%", ceilf(g.sick * 100)) : "";
        DrawRectangleRec({left, y, name + life + (*text ? state : 0) + 22, row - 2}, Fade(BLACK, .6f));
        DrawRectangleRec({left, y, 3, row - 2}, help ? warning : dead || !g.here ? faint : c.accent);
        fitted(c, g.name.c_str(), left + 11, y + 3, 18, name - 6, dead || !g.here ? muted : paper);
        lifeBar({left + name + 9, y + 8, life, 8}, g.here ? g.life : 0, 1, 1);
        c.label(text, left + name + life + 18, y + 4, 16, help ? warning : muted);
        y += row;
    }
}
