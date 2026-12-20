#include "healthpage.h"
#include "icons.h"

// First column of the health page: the bars of src/condition.h and, below them, a square for each one that is low.
namespace {
constexpr float titleH = 24, rowH = 22, cell = 46, gap = 6;
constexpr Color tints[need::Count] = { // Slightly faded on purpose.
    {195, 145, 87, 255}, {87, 139, 191, 255}, {136, 122, 193, 255}, {125, 178, 107, 255}, {209, 192, 105, 255},
    {188, 100, 153, 255}, {179, 80, 75, 255}, {101, 122, 170, 255}, {78, 163, 154, 255}, {133, 186, 207, 255},
    {159, 170, 88, 255}, {76, 140, 99, 255}, {201, 113, 79, 255}, {158, 127, 98, 255}};
constexpr const char *levels[needParts] = {"", "leve", "moderado", "forte", "extremo"};

} // namespace

void needBar(Rectangle r, float level, Color tint, float alpha) {
    const float step = (r.width + 2) / needParts;
    for (int i = 0; i < needParts; i++) {
        const Rectangle part{r.x + i * step, r.y, step - 2, r.height};
        DrawRectangleRec(part, Fade(tint, .16f * alpha));
        const float full = std::clamp(level * needParts / 100 - i, 0.f, 1.f);
        DrawRectangleRec({part.x, part.y, part.width * full, part.height}, Fade(tint, alpha));
    }
}
void drawEffect(Rectangle r, int i, Color tint, int strength, float pulse, float alpha) {
    const float u = r.width / cell;
    DrawRectangleRec(r, Fade(tint, alpha));
    drawIcon(needIcon(i), r.x + 8 * u, r.y + 4 * u, 30 * u, alpha);
    for (int k = 0; k < needParts - 1; k++) // How bad it is.
        DrawRectangleRec({r.x + (5 + k * 9.25f) * u, r.y + r.height - 9 * u, 8 * u, 4 * u}, Fade(BLACK, (k < strength ? .85f : .22f) * alpha));
    if (strength == needParts - 1)
        DrawRectangleLinesEx(r, 2, Fade(WHITE, pulse * alpha));
}
const char *effectLevelName(int strength) { return levels[std::clamp(strength, 0, needParts - 1)]; }
void drawEye(float x, float y, bool open, Color color) {
    DrawEllipseLines(int(x), int(y), 7, 4, color);
    if (open)
        DrawCircleV({x, y}, 2.2f, color);
    else
        DrawLineEx({x - 7, y + 5}, {x + 7, y - 5}, 1.5f, color);
}

static_assert(Options::needColors == need::Count, "one colour per status");
Color needTint(int need, const Options &o) {
    if (need >= need::Count)
        return warning;
    return o.needHue[need] < 0 ? tints[need] : ColorFromHSV(o.needHue[need], o.needSat[need] * .01f, o.needValue[need] * .01f);
}

void HealthPage::drawCondition(Simulation &game, const Canvas &c, const Pointer &mouse, Rectangle a, float scale, Options &o,
                               bool &changed) {
    Condition &condition = game.condition;
    c.label("STATUS", a.x + 8, a.y + 3, 16, c.accent);
    { // The small window of bars can leave out the ones still in their first section.
        const char *text = "Na tela, só as caídas";
        const float w = c.width(text, 14), x = a.x + a.width - 12 - w, y = a.y + 4;
        const bool over = c.hover(x - 22, y - 2, w + 24, 20);
        DrawRectangleLinesEx({x - 20, y + 1, 14, 14}, c.line, over ? c.accent : faint);
        if (o.barsDropped)
            DrawRectangleRec({x - 17, y + 4, 8, 8}, c.accent);
        c.label(text, x, y, 14, over ? WHITE : muted);
        if (over && c.click)
            o.barsDropped = !o.barsDropped, changed = true;
    }
    const Rectangle view{a.x, a.y + titleH, a.width, a.height - titleH};
    const float left = view.x + 8, wide = view.width - 18;
    int low = 0, worst[need::Count];
    for (int i = 0; i < need::Count; i++)
        if (condition.effect(i))
            worst[low++] = i;
    std::sort(worst, worst + low, [&](int p, int q) { // The most serious first.
        return condition.level[p] != condition.level[q] ? condition.level[p] < condition.level[q] : p < q;
    });
    const int columns = std::max(1, int((wide + gap) / (cell + gap)));
    const int lines = (low + columns - 1) / columns;
    const float bars = rowH * need::Count + 8, total = bars + titleH + (low ? lines * (cell + gap) : titleH);
    const bool overView = c.hover(view.x, view.y, view.width, view.height);
    if (overView)
        conditionScroll -= mouse.wheel * rowH * 2;
    conditionScroll = std::clamp(conditionScroll, 0.f, std::max(0.f, total - view.height));

    clip(view, scale);
    float y = view.y - conditionScroll;
    constexpr float nameW = 108, valueW = 42, eyeW = 20;
    for (int i = 0; i < need::Count; i++, y += rowH) {
        const Rectangle bar{left + nameW, y + 5, wide - nameW - valueW, 11};
        const bool over = overView && CheckCollisionPointRec(c.mouse, {left, y, wide, rowH});
        if (over)
            DrawRectangleRec({left - 4, y, wide + 8, rowH - 1}, Fade(WHITE, .07f));
        const float level = condition.level[i];
        const bool shown = !(o.barsHidden >> i & 1), overEye = over && c.mouse.x < left + eyeW - 2;
        drawEye(left + 8, y + rowH / 2, shown, overEye ? c.accent : shown ? muted : faint);
        if (overEye && c.click) // On the small window of bars.
            o.barsHidden ^= 1 << i, changed = true;
        fitted(c, needNames[i], left + eyeW, y + 2, 15, nameW - eyeW - 6, over ? WHITE : shown ? paper : muted);
        needBar(bar, level, needTint(i, o));
        rightLabel(c, TextFormat("%.0f%%", level), left + wide, y + 2, 15, condition.effect(i) ? paper : muted);
        if (over && c.click && c.mouse.x >= bar.x - 4 && c.mouse.x <= bar.x + bar.width + 4) // Only for tests, until something changes them.
            condition.level[i] = std::clamp(roundf((c.mouse.x - bar.x) / bar.width * 100), 0.f, 100.f);
    }
    y += 8;
    DrawRectangleRec({left, y - 4, wide, c.line}, edge);
    c.label("EFEITOS", left, y + 2, 16, c.accent);
    y += titleH;
    if (!low)
        c.label("Nenhum efeito", left, y + 2, 15, faint);
    int named = -1;
    Rectangle box{};
    for (int at = 0; at < low; at++) {
        const int i = worst[at], strength = condition.effect(i);
        const Rectangle r{left + at % columns * (cell + gap), y + at / columns * (cell + gap), cell, cell};
        drawEffect(r, i, needTint(i, o), strength, healthPulse(game));
        // Eye in the corner: shown or not in the column of effects over the game.
        const bool shown = !(o.moodsHidden >> i & 1), overSquare = overView && CheckCollisionPointRec(c.mouse, r);
        const Vector2 eye{r.x + r.width - 9, r.y + 7};
        const bool overEye = overSquare && hypotf(c.mouse.x - eye.x, c.mouse.y - eye.y) < 9;
        if (!shown)
            DrawRectangleRec(r, Fade(BLACK, .55f));
        if (overSquare || !shown) {
            DrawCircleV(eye, 8, Fade(BLACK, .75f));
            drawEye(eye.x, eye.y, shown, overEye ? c.accent : WHITE);
        }
        if (overEye && c.click)
            o.moodsHidden ^= 1 << i, changed = true;
        if (overSquare)
            named = i, box = r;
    }
    EndScissorMode();
    if (total > view.height)
        DrawRectangleRec({view.x + view.width - 4, view.y + conditionScroll / total * view.height, 3, view.height * view.height / total}, faint);
    if (named < 0)
        return;
    const char *text = TextFormat("%s: %s%s", needNames[named], levels[condition.effect(named)], o.moodsHidden >> named & 1 ? " (oculto na tela)" : "");
    const float w = c.width(text, 16) + 14, x = std::clamp(box.x, a.x, a.x + a.width - w);
    const float top = std::max(view.y, box.y - 26);
    DrawRectangleRec({x, top, w, 23}, {10, 10, 10, 245});
    DrawRectangleLinesEx({x, top, w, 23}, c.line, faint);
    c.label(text, x + 7, top + 3, 16, paper);
}
