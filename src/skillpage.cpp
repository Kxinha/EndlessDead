#include "skillpage.h"

namespace {
constexpr float rowH = 24, xpW = 122, gap = 14;
// Two columns of about the same height.
int columnOf(int group) { return group == skill::Crafting || group == skill::Survival; }
// 15000 as 15.000. Small values keep one decimal, or slow skills would look stopped.
void thousands(char *out, size_t size, float v) {
    const int whole = int(v), part = int((v - whole) * 10);
    if (whole >= 1000)
        snprintf(out, size, "%d.%03d", whole / 1000, whole % 1000);
    else if (part)
        snprintf(out, size, "%d,%d", whole, part);
    else
        snprintf(out, size, "%d", whole);
}
void times(char *out, size_t size, float v) { // x0,25 x3 x1,5
    int n = snprintf(out, size, "x%.2f", v);
    while (out[n - 1] == '0')
        out[--n] = 0;
    if (out[n - 1] == '.')
        out[n - 1] = 0;
    else if (char *dot = strchr(out, '.'))
        *dot = ',';
}
float columnHeight(int column) {
    float rows = 0;
    for (int g = 0; g < skill::Groups; g++)
        rows += columnOf(g) == column;
    for (auto &s : skillTable)
        rows += columnOf(s.group) == column;
    return rows * rowH;
}
// Until books can be read: nothing, a book of the current levels, the book and a magazine, nothing.
void tryStudy(Skills &skills, int i) {
    constexpr float book[] = {3, 5, 8, 12, 16}; // One for each two levels.
    const int learning = skills.level[i] + 1, pair = std::min(skills.level[i] / 2, 4);
    const uint8_t from = uint8_t(pair * 2 + 1), to = uint8_t(from + 1);
    if (!skills.books[i].helps(learning))
        skills.books[i] = {book[pair], from, to}, skills.magazines[i] = {};
    else if (!skills.magazines[i].helps(learning))
        skills.magazines[i] = {1.5f, from, to};
    else
        skills.books[i] = skills.magazines[i] = {};
}
} // namespace

void SkillPage::drawRow(const Skills &s, const Canvas &c, int i, Rectangle row, Rectangle bar, bool over) {
    if (over)
        DrawRectangleRec(row, Fade(WHITE, .07f));
    char tag[16], have[16], want[16];
    const float total = s.multiplier(i), natural = s.natural(i);
    times(tag, sizeof tag, total);
    const float tagW = s.full(i) ? 0 : c.width(tag, 13) + 6, room = bar.x - row.x - 14;
    const float nameW = std::min(c.width(skillTable[i].name, 15), room - tagW);
    fitted(c, skillTable[i].name, row.x + 6, row.y + 4, 15, room - tagW, over ? WHITE : s.level[i] ? paper : muted);
    if (!s.full(i)) // Highlighted when something is helping.
        c.label(tag, row.x + 12 + nameW, row.y + 5, 13, total > natural ? c.accent : total < natural ? warning : muted);

    const float step = (bar.width + 2) / Skills::levels, need = s.needed(i, s.level[i]);
    for (int k = 0; k < Skills::levels; k++) {
        const Rectangle part{bar.x + k * step, bar.y, step - 2, bar.height};
        DrawRectangleRec(part, k < s.level[i] ? c.accent : Color{26, 26, 26, 255});
        if (k == s.level[i]) {
            DrawRectangleRec({part.x, part.y, part.width * s.xp[i] / need, part.height}, Fade(c.accent, .6f));
            DrawRectangleLinesEx(part, c.line, muted);
        } else if (k > s.level[i])
            DrawRectangleLinesEx(part, c.line, edge);
    }
    const float right = row.x + row.width - 6;
    if (s.full(i))
        return rightLabel(c, "Máximo", right, row.y + 5, 14, c.accent);
    thousands(have, sizeof have, s.xp[i]);
    thousands(want, sizeof want, need);
    char rest[24];
    snprintf(rest, sizeof rest, " / %s", want);
    rightLabel(c, rest, right, row.y + 5, 14, muted);
    rightLabel(c, have, right - c.width(rest, 14), row.y + 5, 14, s.xp[i] > 0 ? paper : muted);
}
// Everything that multiplies the XP of the skill under the mouse.
void SkillPage::drawBox(const Skills &s, const Canvas &c, int i, Rectangle a) {
    struct Line {
        char text[48], value[16];
        Color color;
    } lines[5];
    int count = 0;
    auto add = [&](const char *text, float value, Color color) {
        snprintf(lines[count].text, sizeof lines[0].text, "%s", text);
        times(lines[count].value, sizeof lines[0].value, value);
        lines[count++].color = color;
    };
    const int learning = s.level[i] + 1;
    if (!s.full(i)) {
        add(s.talent[i] ? "Natural (talento)" : "Natural", s.natural(i), muted);
        char text[48];
        for (auto study : {&s.books[i], &s.magazines[i]})
            if (study->helps(learning)) {
                snprintf(text, sizeof text, "%s (níveis %d a %d)", study == &s.books[i] ? "Livro" : "Revista", study->from, study->to);
                add(text, study->times, muted);
            }
        add("Mundo", s.world, muted);
        add("Multiplicador de XP", s.multiplier(i), c.accent);
    }
    char head[64];
    snprintf(head, sizeof head, "%s: nível %d de %d", skillTable[i].name, s.level[i], Skills::levels);
    float w = std::max({c.width(head, 16), c.width(skillTable[i].about, 14), 210.f}) + 18;
    w = std::min(w, a.width);
    const float h = 50 + count * 18 + (count ? 6 : 0), x = std::clamp(c.mouse.x + 16, a.x, a.x + a.width - w);
    const float y = c.mouse.y + 20 + h < a.y + a.height ? c.mouse.y + 20 : std::max(a.y, c.mouse.y - h - 10);
    DrawRectangleRec({x, y, w, h}, {10, 10, 10, 250});
    DrawRectangleLinesEx({x, y, w, h}, c.line, faint);
    fitted(c, head, x + 9, y + 6, 16, w - 18, paper);
    fitted(c, skillTable[i].about, x + 9, y + 28, 14, w - 18, muted);
    for (int k = 0; k < count; k++) {
        c.label(lines[k].text, x + 9, y + 52 + k * 18.f, 14, lines[k].color);
        rightLabel(c, lines[k].value, x + w - 9, y + 52 + k * 18.f, 14, k == count - 1 ? c.accent : paper);
    }
}
void SkillPage::draw(Skills &skills, const Canvas &c, const Pointer &mouse, Rectangle a, float scale) {
    const float total = std::max(columnHeight(0), columnHeight(1)), wide = (a.width - gap - 8) / 2;
    const bool inside = c.hover(a.x, a.y, a.width, a.height);
    if (inside)
        scroll -= mouse.wheel * rowH * 2;
    scroll = std::clamp(scroll, 0.f, std::max(0.f, total - a.height));
    int pointed = -1;
    clip(a, scale);
    for (int column = 0; column < 2; column++) {
        const float x = a.x + column * (wide + gap);
        float y = a.y - scroll;
        for (int group = 0; group < skill::Groups; group++) {
            if (columnOf(group) != column)
                continue;
            c.label(skillGroups[group], x + 6, y + 4, 16, c.accent);
            DrawRectangleRec({x + 14 + c.width(skillGroups[group], 16), y + 13, wide - 20 - c.width(skillGroups[group], 16), c.line}, edge);
            y += rowH;
            for (int i = 0; i < skill::Count; i++) {
                if (skillTable[i].group != group)
                    continue;
                const Rectangle row{x, y, wide, rowH - 1};
                const float nameW = std::max(192.f, wide * .37f);
                const Rectangle bar{x + nameW, y + 6, wide - nameW - xpW, 12};
                const bool over = inside && CheckCollisionPointRec(c.mouse, row);
                if (over)
                    pointed = i;
                if (over && c.click && c.mouse.x >= bar.x - 4 && c.mouse.x <= bar.x + bar.width + 4) { // Only for tests.
                    const float at = std::clamp((c.mouse.x - bar.x) / bar.width * Skills::levels, 0.f, float(Skills::levels));
                    skills.level[i] = uint8_t(at > 9.95f ? Skills::levels : int(at));
                    skills.xp[i] = skills.full(i) ? 0 : floorf((at - int(at)) * skills.needed(i, skills.level[i]));
                }
                if (over && mouse.menu && !skills.full(i))
                    tryStudy(skills, i);
                drawRow(skills, c, i, row, bar, over);
                y += rowH;
            }
        }
    }
    EndScissorMode();
    if (total > a.height)
        DrawRectangleRec({a.x + a.width - 4, a.y + scroll / total * a.height, 3, a.height * a.height / total}, faint);
    if (pointed >= 0)
        drawBox(skills, c, pointed, a);
}
