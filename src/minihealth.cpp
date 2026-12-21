#include "minihealth.h"
#include "healthpage.h"

namespace {
constexpr float pinSize = 18;
Rectangle boxOf(const Options &o) { return {float(o.healthX), float(o.healthY), miniHealthW, miniHealthH}; }
} // namespace

bool MiniHealth::input(Options &o, const Pointer &mouse, bool enabled, Rectangle inventory) {
    const float scale = canvasScale(o), width = GetScreenWidth() / scale, height = GetScreenHeight() / scale;
    const Vector2 at{mouse.at.x / scale, mouse.at.y / scale};
    const bool corner = o.healthX < 0; // Never moved: stays in the corner whatever the screen is.
    bool save = false;
    chosen = false;
    if (!o.healthShown) { // Turned off in the settings.
        inside = held = moving = overPin = false;
        return false;
    }
    if (held && moving)
        o.healthX = int(std::max(0.f, at.x - grabbed.x)), o.healthY = int(at.y - grabbed.y);
    else if (corner)
        o.healthX = int(width - miniHealthW - 8);
    o.healthX = std::clamp(o.healthX, 0, std::max(0, int(width - miniHealthW)));
    o.healthY = std::clamp(o.healthY, 0, std::max(0, int(height - miniHealthH)));
    const Rectangle box = boxOf(o);
    hidden = !held && CheckCollisionRecs(inventory, box);
    inside = enabled && !hidden && CheckCollisionPointRec(at, box);
    overPin = inside && CheckCollisionPointRec(at, {box.x + box.width - pinSize, box.y, pinSize, pinSize});
    if (inside && mouse.pressed) {
        if (overPin)
            o.healthPinned = !o.healthPinned, save = true;
        else
            held = true, moving = false, start = at, grabbed = {at.x - box.x, at.y - box.y};
    }
    if (held && !o.healthPinned && hypotf(at.x - start.x, at.y - start.y) > 4)
        moving = true;
    if (held && !mouse.down) {
        chosen = !moving && inside;
        save = save || moving;
        held = moving = false;
    }
    if (corner && !moving && !save)
        o.healthX = -1;
    return save;
}
void MiniHealth::draw(const Simulation &game, const Options &o) {
    if (!o.healthShown || hidden)
        return;
    anatomy.prepare();
    const float scale = canvasScale(o), line = std::max(1.f, 1 / scale);
    const Color accent = accentOf(o);
    Rectangle box = boxOf(o);
    if (o.healthX < 0)
        box.x = float(int(GetScreenWidth() / scale - miniHealthW - 8));
    const bool lit = inside || held;
    BeginMode2D({{0, 0}, {0, 0}, 0, scale});
    const float back = o.healthBack * .01f, front = o.healthFront * .01f;
    DrawRectangleRec(box, Fade(BLACK, lit ? std::max(.55f, back) : back));
    if (lit)
        DrawRectangleLinesEx(box, line, moving ? accent : faint);
    const Figure f = Figure::inside({box.x + 3, box.y + 5, box.width - 13, box.height - 10});
    const Health &health = game.health;
    // The whole figure turns red as life drops, and each wounded part blinks in the colour of its worst wound.
    const unsigned char rest = (unsigned char)(90 + 165 * health.life / 100);
    anatomy.silhouette(f, {255, rest, rest, (unsigned char)((lit ? 235 : 190) * front)});
    const float pulse = healthPulse(game);
    for (int p = 0; p < part::Count && !health.wounds.empty(); p++) {
        float worst = 0;
        for (const Wound &w : health.wounds)
            if (partOf(w.layer, w.place) == p)
                worst = std::max(worst, w.severity);
        if (worst > 0)
            markPlace(f, SkinLayer, p, Fade(severityColor(worst), (.55f + .4f * pulse) * front), BLANK, 0);
    }
    lifeBar({box.x + box.width - 9, box.y + pinSize + 4, 5, box.height - pinSize - 10}, health.life, line, front);
    if (lit || o.healthPinned) {
        const float x = box.x + box.width - 9, y = box.y + 10;
        const Color pin = overPin || o.healthPinned ? accent : muted;
        DrawRectangleRec({x - 3, y - 6, 6, 6}, pin);
        DrawRectangleRec({x - 5, y, 10, 2}, pin);
        DrawRectangleRec({x - .75f, y + 2, 1.5f, 5}, pin);
    }
    EndMode2D();
}
