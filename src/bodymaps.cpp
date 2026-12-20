#include "healthpage.h"
#include "icons.h"
#include "protection.h"

// Tabs of the body column and the maps they show over the empty silhouette: one value for each region.
namespace {
struct View {
    const char *title, *name; // Above the tabs, and in the box of the tab.
};
constexpr View views[HealthPage::Views] = {
    {"CORPO", "Ossos e órgãos"},
    {"TEMPERATURA CORPORAL", "Temperatura corporal"},
    {"ISOLAMENTO TÉRMICO", "Isolamento térmico"},
    {"ISOLAMENTO CONTRA O VENTO", "Isolamento contra o vento"},
    {"PERMEABILIDADE", "Permeabilidade à água"},
    {"PROTEÇÃO BALÍSTICA", "Proteção balística"},
    {"PROTEÇÃO ANTICORTE", "Proteção anticorte"}};
constexpr Color bad{196, 84, 70, 255}, fair{209, 180, 92, 255}, good{112, 176, 96, 255}, cold{74, 124, 214, 255};

Color levelColor(float percent) { return percent < 50 ? ColorLerp(bad, fair, percent / 50) : ColorLerp(fair, good, percent / 50 - 1); }
Color heatColor(const Condition &condition, int r) {
    const float part = condition.heat(r) * .01f;
    if (condition.celsius[r] < Condition::normal)
        return ColorLerp(cold, good, part);
    return levelColor(part * 100);
}
} // namespace

const char *HealthPage::hint() const {
    return view == Heat ? "Teste: clique numa região esquenta, e o botão direito esfria"
           : view == Anatomical ? "Teste: clique numa barra de status muda o valor. Botão direito no corpo cria um ferimento, e na lista tira"
           : view == Permeable ? "Quanta água passa pelas roupas: menos é melhor. Passe o mouse numa região para ver quais"
                        : "Vem das roupas vestidas. Passe o mouse numa região para ver de quais";
}
// Returns the tab under the mouse, or -1.
int HealthPage::drawViews(const Canvas &c, Rectangle a) {
    const char *title = views[view].title;
    const float wide = a.width - 16;
    c.label(title, a.x + 8, a.y + 3, std::min(16.f, 16 * wide / c.width(title, 16)), c.accent);
    const float step = std::min(44.f, (wide + 3) / Views);
    int over = -1;
    for (int i = 0; i < Views; i++) {
        const Rectangle r{a.x + 8 + i * step, a.y + 23, step - 3, 30};
        if (c.hover(r.x, r.y, r.width, r.height))
            over = i;
        DrawRectangleRec(r, view == i ? Color{30, 30, 30, 245} : Fade(WHITE, over == i ? .1f : .03f));
        DrawRectangleLinesEx(r, c.line, edge);
        if (view == i)
            DrawRectangleRec({r.x, r.y, r.width, 2}, c.accent);
        drawIcon(viewIcon(i), r.x + r.width / 2 - 11, r.y + 5, 22, view == i || over == i ? 1 : .6f);
    }
    if (over >= 0 && c.click)
        view = View(over);
    return over;
}
void HealthPage::drawViewName(const Canvas &c, Rectangle a, int i) {
    const float w = c.width(views[i].name, 16) + 16, step = std::min(44.f, (a.width - 13) / Views);
    const float x = std::max(a.x, std::min(a.x + 8 + i * step, a.x + a.width - w));
    DrawRectangleRec({x, a.y + 56, w, 24}, {10, 10, 10, 245});
    DrawRectangleLinesEx({x, a.y + 56, w, 24}, c.line, faint);
    c.label(views[i].name, x + 8, a.y + 60, 16, paper);
}
void HealthPage::drawMap(Simulation &game, const Canvas &c, const Anatomy &anatomy, const Pointer &mouse, const Figure &f, Rectangle a) {
    Condition &condition = game.condition;
    const Protection protection(game.items, game.carrier.who);
    const int kind = view - Insulation; // Of guard. Not used by the temperature.
    auto value = [&](int r) { return view == Heat ? condition.heat(r) : protection.of[kind][r]; };
    // In percent, how well the region is. Only the temperature and the permeability are written in another way.
    auto written = [&](int r) {
        return view == Heat ? TextFormat("%s°", number(condition.celsius[r], 1))
                            : TextFormat("%.0f%%", view == Permeable ? 100 - value(r) : value(r));
    };
    const int pointed = c.hover(a.x, a.y, a.width, a.height) ? regionUnder(f, c.mouse) : -1;
    anatomy.silhouette(f, Fade(WHITE, .6f));
    for (int r = 0; r < region::Count; r++) {
        const float v = value(r);
        const Color tone = view == Heat ? heatColor(condition, r) : levelColor(v);
        markRegion(f, r, v < .5f && view != Heat ? BLANK : Fade(tone, r == pointed ? .8f : .55f), Fade(BLACK, .55f), c.line);
    }
    if (pointed >= 0)
        markRegion(f, pointed, BLANK, c.accent, 1.5f * c.line);
    const bool tiny = f.size < .65f; // No room for 24 numbers: only those that differ from the usual.
    for (int r = 0; r < region::Count; r++) {
        const float v = value(r), size = tiny ? 12 : std::clamp(16 * f.size, 10.f, 13.f);
        if (tiny && (view == Heat ? v > 99.5f : v < .5f))
            continue;
        const char *text = written(r);
        const Vector2 at = regionMiddle(f, r);
        const float x = at.x - c.width(text, size) / 2, y = at.y - size / 2;
        for (Vector2 d : {Vector2{-1, 0}, {1, 0}, {0, -1}, {0, 1}}) // Readable over any colour.
            c.label(text, x + d.x, y + d.y, size, Fade(BLACK, .7f));
        c.label(text, x, y, size, v < .5f && view != Heat ? muted : WHITE);
    }
    if (pointed < 0)
        return;
    if (view == Heat && (mouse.menu || c.click)) // Only for tests, until something changes it.
        condition.celsius[pointed] = std::clamp(condition.celsius[pointed] + (mouse.menu ? -.5f : .5f), Condition::coldest, Condition::hottest);

    // Name, value and where it comes from.
    const ItemType *from[6];
    int count = 0;
    if (view != Heat)
        game.items.each([&](ItemId, const Item &item) {
            const ItemType &t = itemTypes[item.type];
            if (count < 6 && Protection::dressed(item, game.carrier.who) && (t.covers & region::bit(pointed)) && t.guards[kind])
                from[count++] = &t;
        });
    const float v = value(pointed), degrees = condition.celsius[pointed] - Condition::normal;
    char head[64], note[64];
    if (view == Heat)
        snprintf(head, sizeof head, "%s: %s °C", regionNames[pointed], number(condition.celsius[pointed], 1));
    else
        snprintf(head, sizeof head, "%s: %s", regionNames[pointed], written(pointed));
    if (view == Heat)
        snprintf(note, sizeof note, "%s", v > 80 ? "Normal" : degrees < 0 ? "Frio" : "Quente");
    else
        snprintf(note, sizeof note, "Nenhuma roupa protege");
    const int rows = std::max(1, count);
    float w = std::max(c.width(head, 16), count ? 0.f : c.width(note, 14));
    for (int i = 0; i < count; i++)
        w = std::max(w, c.width(from[i]->name, 14) + 46);
    w = std::min(w + 16, a.width);
    const float h = 26 + rows * 17 + 4, x = std::clamp(c.mouse.x + 14, a.x, a.x + a.width - w);
    const float y = c.mouse.y - h - 8 > a.y ? c.mouse.y - h - 8 : c.mouse.y + 18;
    DrawRectangleRec({x, y, w, h}, {10, 10, 10, 245});
    DrawRectangleLinesEx({x, y, w, h}, c.line, faint);
    fitted(c, head, x + 8, y + 5, 16, w - 12, paper);
    if (!count)
        fitted(c, note, x + 8, y + 26, 14, w - 12, muted);
    for (int i = 0; i < count; i++) {
        fitted(c, from[i]->name, x + 8, y + 26 + i * 17.f, 14, w - 54, muted);
        rightLabel(c, TextFormat("%d%%", view == Permeable ? 100 - from[i]->guards[kind] : from[i]->guards[kind]), x + w - 8, y + 26 + i * 17.f, 14, paper);
    }
}
