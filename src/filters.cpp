#include "icons.h"
#include "inventory.h"

// Tabs above the carried list: everything, your own pockets and one for each bag you wear or hold.
void Inventory::findFilters(const Simulation &game) {
    const Items &items = game.items;
    const uint32_t who = game.carrier.who;
    filters.clear();
    filters.push_back({{}, "Tudo", BodyIcon, 0, 0});
    filters.push_back({Place::pockets(), "Só o seu inventário", BodyIcon, 0, 0});
    for (Slot slot : {Back, Pouch, Belt, OverBelt, Hands}) {
        const ItemId id = items.worn(slot, who);
        if (id && isBag(*items.get(id), who))
            filters.push_back({Place::inside(id), items.type(id).name, items.get(id)->type, items.held(Place::inside(id)),
                               items.type(id).capacity});
    }
    // The bag on show may have been taken off.
    if (std::none_of(filters.begin(), filters.end(), [&](const Filter &f) { return f.place.same(shown); }))
        shown = {}, panels[0].scroll = 0;
}
void Inventory::drawFilters(const Canvas &c, Rectangle a) {
    const float step = std::min(44.f, a.width / filters.size());
    const Filter *named = nullptr;
    float namedX = 0;
    for (size_t i = 0; i < filters.size(); i++) {
        const Filter &f = filters[i];
        const Rectangle r{a.x + i * step, a.y, step - 3, a.height};
        const bool active = f.place.same(shown), over = c.hover(r.x, r.y, r.width, r.height);
        const bool dropping = over && dragging && pressedQuick < 0;
        DrawRectangleRec(r, active ? Color{30, 30, 30, 245} : Fade(WHITE, over ? .1f : .03f));
        DrawRectangleLinesEx(r, c.line, dropping ? c.accent : edge);
        if (active)
            DrawRectangleRec({r.x, r.y, r.width, 2}, c.accent);
        const float x = r.x + r.width / 2, y = r.y + 4, alpha = active || over ? 1 : .6f;
        if (i == 0) // A list.
            for (int k = 0; k < 3; k++) {
                DrawRectangleRec({x - 10, y + 5 + k * 6.f, 3, 3}, Fade(c.accent, alpha));
                DrawRectangleRec({x - 4, y + 5 + k * 6.f, 14, 3}, Fade(paper, alpha));
            }
        else
            drawIcon(f.icon, x - 12, y, 24, alpha);
        if (!over)
            continue;
        named = &f, namedX = r.x;
        if (dragging)
            target = f.place.kind ? f.place : bodyPlace;
        else if (c.click && !active) {
            shown = f.place;
            panels[0].scroll = 0;
            selection.clear(); // Nothing out of sight stays selected.
            dirty = true;
        }
    }
    if (!named)
        return;
    const char *text = named->capacity ? TextFormat("%s · %s/%s L", named->name, number(named->litres, 1),
                                                    number(named->capacity, named->capacity == int(named->capacity) ? 0 : 1))
                                       : named->name;
    const float w = c.width(text, 16) + 16, x = std::min(namedX, a.x + a.width - w), y = a.y + a.height + 3;
    DrawRectangleRec({x, y, w, 24}, {10, 10, 10, 245});
    DrawRectangleLinesEx({x, y, w, 24}, c.line, faint);
    c.label(text, x + 8, y + 4, 16, paper);
}
