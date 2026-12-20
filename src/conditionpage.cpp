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

void sections(Rectangle r, float level, Color tint) {
    const float step = (r.width + 2) / needParts;
    for (int i = 0; i < needParts; i++) {
        const Rectangle part{r.x + i * step, r.y, step - 2, r.height};
        DrawRectangleRec(part, Fade(tint, .16f));
        const float full = std::clamp(level * needParts / 100 - i, 0.f, 1.f);
        DrawRectangleRec({part.x, part.y, part.width * full, part.height}, tint);
    }
}
} // namespace

Color needTint(int need) { return need < need::Count ? tints[need] : warning; }

void HealthPage::drawCondition(Simulation &game, const Canvas &c, const Pointer &mouse, Rectangle a, float scale) {
    Condition &condition = game.condition;
    c.label("STATUS", a.x + 8, a.y + 3, 16, c.accent);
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
    constexpr float nameW = 90, valueW = 42;
    for (int i = 0; i < need::Count; i++, y += rowH) {
        const Rectangle bar{left + nameW, y + 5, wide - nameW - valueW, 11};
        const bool over = overView && CheckCollisionPointRec(c.mouse, {left, y, wide, rowH});
        if (over)
            DrawRectangleRec({left - 4, y, wide + 8, rowH - 1}, Fade(WHITE, .07f));
        const float level = condition.level[i];
        fitted(c, needNames[i], left, y + 2, 15, nameW - 6, over ? WHITE : paper);
        sections(bar, level, tints[i]);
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
        DrawRectangleRec(r, tints[i]);
        drawIcon(needIcon(i), r.x + 8, r.y + 4, 30);
        for (int k = 0; k < needParts - 1; k++) // How bad it is.
            DrawRectangleRec({r.x + 5 + k * 9.25f, r.y + cell - 9, 8, 4}, Fade(BLACK, k < strength ? .85f : .22f));
        if (strength == needParts - 1)
            DrawRectangleLinesEx(r, 2, Fade(WHITE, healthPulse(game)));
        if (overView && CheckCollisionPointRec(c.mouse, r))
            named = i, box = r;
    }
    EndScissorMode();
    if (total > view.height)
        DrawRectangleRec({view.x + view.width - 4, view.y + conditionScroll / total * view.height, 3, view.height * view.height / total}, faint);
    if (named < 0)
        return;
    const char *text = TextFormat("%s: %s", needNames[named], levels[condition.effect(named)]);
    const float w = c.width(text, 16) + 14, x = std::clamp(box.x, a.x, a.x + a.width - w);
    const float top = std::max(view.y, box.y - 26);
    DrawRectangleRec({x, top, w, 23}, {10, 10, 10, 245});
    DrawRectangleLinesEx({x, top, w, 23}, c.line, faint);
    c.label(text, x + 7, top + 3, 16, paper);
}
