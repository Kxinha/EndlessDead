#include "statushud.h"
#include "healthpage.h"

namespace {
constexpr float pinSize = 18, barsW = 130, cell = 34, gap = 4, moodsW = cell + 8;

// Height of a bar row: the whole list fits in the height of the small human figure.
float rowOf(int count) { return std::min(16.f, (miniHealthH - 6) / std::max(1, count)); }

void pin(float x, float y, Color color) {
    DrawRectangleRec({x - 3, y - 6, 6, 6}, color);
    DrawRectangleRec({x - 5, y, 10, 2}, color);
    DrawRectangleRec({x - .75f, y + 2, 1.5f, 5}, color);
}
} // namespace

// What each window shows now: bars marked as visible (and, if asked, only those below the first section),
// and the effects in the worst first order of the health page, without the hidden ones.
void StatusHud::choose(const Simulation &game, const Options &o) {
    const Condition &condition = game.condition;
    barCount = moodCount = 0;
    for (int i = 0; i < need::Count && (o.barsShown || o.moodsShown); i++) {
        const bool low = condition.effect(i) > 0;
        if (o.barsShown && !(o.barsHidden >> i & 1) && (!o.barsDropped || low))
            shownBars[barCount++] = i;
        if (o.moodsShown && low && !(o.moodsHidden >> i & 1))
            shownMoods[moodCount++] = i;
    }
    std::sort(shownMoods, shownMoods + moodCount, [&](int p, int q) {
        return condition.level[p] != condition.level[q] ? condition.level[p] < condition.level[q] : p < q;
    });
}
Rectangle StatusHud::barsBox(const Options &o) const {
    // By default, left of the small human figure and as tall as it.
    const float scale = canvasScale(o), x = o.barsX < 0 ? GetScreenWidth() / scale - miniHealthW - barsW - 13 : o.barsX;
    return {x, float(o.barsY), barsW, std::max(barCount * rowOf(barCount) + 6, pinSize + 2)};
}
Rectangle StatusHud::moodsBox(const Options &o) const {
    // By default, under the small human figure, at the edge of the screen.
    const float scale = canvasScale(o), x = o.moodsX < 0 ? GetScreenWidth() / scale - moodsW - 8 : o.moodsX;
    return {x, float(o.moodsY), moodsW, pinSize + moodCount * (cell + gap) + 2};
}
bool StatusHud::move(Window &w, int &x, int &y, int &pinned, Rectangle box, bool wide, Vector2 at, const Pointer &mouse, bool enabled) {
    bool save = false;
    if (w.held && w.moving) {
        x = int(std::max(0.f, at.x - w.grabbed.x)), y = int(std::max(0.f, at.y - w.grabbed.y));
        box.x = float(x), box.y = float(y);
    }
    w.inside = enabled && box.height > 10 && CheckCollisionPointRec(at, box);
        // The pin of the narrow column of effects is centred on its top, so the whole top strip takes it.
    const Rectangle pinBox = wide ? Rectangle{box.x + box.width - pinSize, box.y, pinSize, pinSize}
                                  : Rectangle{box.x, box.y, box.width, pinSize};
    w.overPin = w.inside && CheckCollisionPointRec(at, pinBox);
    if (w.inside && mouse.pressed) {
        if (w.overPin)
            pinned = !pinned, save = true;
        else
            w.held = true, w.moving = false, w.start = at, w.grabbed = {at.x - box.x, at.y - box.y};
    }
    if (w.held && !pinned && hypotf(at.x - w.start.x, at.y - w.start.y) > 4)
        w.moving = true;
    if (w.held && !mouse.down) {
        chosen = chosen || (!w.moving && w.inside);
        save = save || w.moving;
        w.held = w.moving = false;
    }
    return save;
}
bool StatusHud::input(const Simulation &game, Options &o, const Pointer &mouse, bool enabled, Rectangle inventory) {
    const float scale = canvasScale(o), width = GetScreenWidth() / scale, height = GetScreenHeight() / scale;
    at = {mouse.at.x / scale, mouse.at.y / scale};
    chosen = false;
    choose(game, o);
    if (!bars.held && CheckCollisionRecs(inventory, barsBox(o)))
        barCount = 0;
    if (!moods.held && CheckCollisionRecs(inventory, moodsBox(o)))
        moodCount = 0;
    bool save = move(bars, o.barsX, o.barsY, o.barsPinned, barsBox(o), true, at, mouse, enabled && barCount);
    save |= move(moods, o.moodsX, o.moodsY, o.moodsPinned, moodsBox(o), false, at, mouse, enabled && moodCount && !bars.held);
    // Kept on the screen, whatever its size.
    const Rectangle b = barsBox(o), m = moodsBox(o);
    if (o.barsX >= 0)
        o.barsX = std::clamp(o.barsX, 0, std::max(0, int(width - b.width)));
    if (o.moodsX >= 0)
        o.moodsX = std::clamp(o.moodsX, 0, std::max(0, int(width - m.width)));
    o.barsY = std::clamp(o.barsY, 0, std::max(0, int(height - b.height)));
    o.moodsY = std::clamp(o.moodsY, 0, std::max(0, int(height - m.height)));
    return save;
}
void StatusHud::draw(const Simulation &game, const Options &o, Font font) {
    const float scale = canvasScale(o);
    int *unused = nullptr;
    Canvas c{font, at, false, true, unused, std::max(1.f, 1 / scale), accentOf(o)};
    const Condition &condition = game.condition;
    BeginMode2D({{0, 0}, {0, 0}, 0, scale});
    if (barCount) {
        const Rectangle box = barsBox(o);
        const bool lit = bars.inside || bars.held;
        const float back = o.barsBack * .01f;
        DrawRectangleRec(box, Fade(BLACK, lit ? std::max(.55f, back) : back));
        if (lit)
            DrawRectangleLinesEx(box, c.line, bars.moving ? c.accent : faint);
        // No names: the one under the mouse shows its own, so the window stays small.
        int over = -1;
        float overY = 0;
        for (int k = 0; k < barCount; k++) {
            const int i = shownBars[k];
            const float rowH = rowOf(barCount), y = box.y + 3 + k * rowH;
            needBar({box.x + 5, y + 1.5f, box.width - pinSize - 8, std::min(8.f, rowH - 3)}, condition.level[i], needTint(i, o), o.barsFront * .01f);
            if (bars.inside && !bars.held && !bars.overPin && at.y >= y && at.y < y + rowH)
                over = i, overY = y;
        }
        if (over >= 0) {
            const char *text = TextFormat("%s: %d%%", needNames[over], int(condition.level[over] + .5f));
            const float w = c.width(text, 15) + 12, x = box.x > w + 8 ? box.x - w - 6 : box.x + box.width + 6;
            DrawRectangleRec({x, overY - 6, w, 22}, {10, 10, 10, 240});
            DrawRectangleLinesEx({x, overY - 6, w, 22}, c.line, faint);
            c.label(text, x + 6, overY - 3, 15, paper);
        }
        if (lit || o.barsPinned)
            pin(box.x + box.width - 9, box.y + 10, bars.overPin || o.barsPinned ? c.accent : muted);
    }
    named = -1;
    if (moodCount) {
        const Rectangle box = moodsBox(o);
        const bool lit = moods.inside || moods.held;
        DrawRectangleRec(box, Fade(BLACK, lit ? std::max(.45f, o.moodsBack * .01f) : o.moodsBack * .01f));
        if (lit) {
            DrawRectangleLinesEx(box, c.line, moods.moving ? c.accent : faint);
        }
        if (lit || o.moodsPinned)
            pin(box.x + box.width / 2, box.y + 10, moods.overPin || o.moodsPinned ? c.accent : muted);
        const float pulse = healthPulse(game);
        Rectangle over{};
        for (int k = 0; k < moodCount; k++) {
            const int i = shownMoods[k];
            const Rectangle r{box.x + 4, box.y + pinSize + k * (cell + gap), cell, cell};
            drawEffect(r, i, needTint(i, o), condition.effect(i), pulse, o.moodsFront * .01f);
            if (moods.inside && !moods.held && CheckCollisionPointRec(at, r))
                named = i, over = r;
        }
        if (named >= 0) { // Name at the side that has room.
            const char *text = TextFormat("%s: %s", needNames[named], effectLevelName(condition.effect(named)));
            const float w = c.width(text, 15) + 12, x = over.x > w + 8 ? over.x - w - 6 : over.x + over.width + 6;
            DrawRectangleRec({x, over.y + 6, w, 22}, {10, 10, 10, 240});
            DrawRectangleLinesEx({x, over.y + 6, w, 22}, c.line, faint);
            c.label(text, x + 6, over.y + 9, 15, paper);
        }
    }
    EndMode2D();
}
