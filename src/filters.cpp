#include "icons.h"
#include "inventory.h"

// Tabs above the two lists. Yours: everything, your own pockets and one for each bag you wear or hold.
// Nearby: everything, the floor, one for each piece of furniture and one for each bag on the floor.
void Inventory::findFilters(const Simulation &game) {
    const Items &items = game.items;
    const Carrier &me = game.carrier;
    auto &mine = panels[0].filters, &near = panels[1].filters;
    auto bag = [&](std::vector<Filter> &list, ItemId id) {
        const Place p = Place::inside(id);
        list.push_back({p, items.type(id).name, items.get(id)->type, items.held(p), items.type(id).capacity});
    };
    mine.clear(), near.clear();
    mine.push_back({{}, "Tudo", BodyIcon, 0, 0});
    mine.push_back({Place::pockets(), "Só o seu inventário", BodyIcon, 0, 0});
    for (Slot slot : {Back, Pouch, Belt, OverBelt, Hands})
        if (const ItemId id = items.worn(slot, me.who); id && isBag(*items.get(id), me.who))
            bag(mine, id);
    near.push_back({{}, "Tudo ao alcance", FloorIcon, 0, 0});
    near.push_back({floorPlace, "Chão", FloorIcon, 0, 0});
    constexpr float r = Carrier::furnitureReach;
    game.world.visit({me.x - r, me.z - r, me.x + r, me.z + r}, [&](ObjectId id, const Fixture &f) {
        const Place p = Place::furniture(id);
        const Storage s = Carrier::storage(game.world, p);
        if (s.litres && me.reaches(items, game.world, p))
            near.push_back({p, catalog[f.piece - 1].title, FurnitureIcon, items.held(p), s.litres});
    });
    items.each([&](ItemId id, const Item &item) {
        if (item.place.kind == Place::Floor && itemTypes[item.type].capacity && me.reaches(items, game.world, item.place))
            bag(near, id);
    });
    // The container on show may be gone.
    for (Panel &p : panels)
        if (std::none_of(p.filters.begin(), p.filters.end(), [&](const Filter &f) { return f.place.same(p.shown); }))
            p.shown = {}, p.scroll = 0;
}
void Inventory::drawFilters(const Canvas &c, Panel &panel, Rectangle a, float scale) {
    constexpr float step = 44, arrowW = 18;
    const bool mine = &panel == &panels[0];
    const Filter *named = nullptr;
    float namedX = 0;
    auto tab = [&](const Filter &f, float left, bool reachable) {
        const Rectangle r{left, a.y, step - 3, a.height};
        const bool active = f.place.same(panel.shown), over = reachable && c.hover(r.x, r.y, r.width, r.height);
        const bool dropping = over && dragging && pressedQuick < 0;
        DrawRectangleRec(r, active ? Color{30, 30, 30, 245} : Fade(WHITE, over ? .1f : .03f));
        DrawRectangleLinesEx(r, c.line, dropping ? c.accent : edge);
        if (active)
            DrawRectangleRec({r.x, r.y, r.width, 2}, c.accent);
        const float x = r.x + r.width / 2, y = r.y + 4, alpha = active || over ? 1 : .6f;
        if (!f.place.kind) // A list.
            for (int k = 0; k < 3; k++) {
                DrawRectangleRec({x - 10, y + 5 + k * 6.f, 3, 3}, Fade(c.accent, alpha));
                DrawRectangleRec({x - 4, y + 5 + k * 6.f, 14, 3}, Fade(paper, alpha));
            }
        else
            drawIcon(f.icon, x - 12, y, 24, alpha);
        if (!over)
            return;
        named = &f, namedX = r.x;
        if (f.place.kind == Place::Furniture)
            touched = f.place.id;
        if (dragging)
            target = f.place.kind ? f.place : mine ? bodyPlace : nearbyPlace;
        else if (c.click && !active) {
            panel.shown = f.place;
            panel.scroll = 0;
            selection.clear(); // Nothing out of sight stays selected.
            dirty = true;
        }
    };
    // The first tab never leaves. The others slide when they do not fit.
    tab(panel.filters[0], a.x, true);
    Rectangle view{a.x + step, a.y, a.width - step, a.height};
    const float total = (panel.filters.size() - 1) * step - 3;
    const bool sliding = total > view.width;
    if (sliding) {
        view.x += arrowW, view.width -= 2 * arrowW + 3;
        const float most = total - view.width;
        if (c.hover(a.x, a.y, a.width, a.height))
            panel.slide -= mouse.wheel * step;
        for (int side : {-1, 1}) {
            const Rectangle r{side < 0 ? a.x + step : view.x + view.width + 3, a.y, arrowW - 3, a.height};
            const bool more = side < 0 ? panel.slide > 0 : panel.slide < most;
            const bool over = more && c.hover(r.x, r.y, r.width, r.height);
            if (over && c.click)
                panel.slide += side * step * 2;
            else if (over && dragging) // Reaches a hidden tab with an item in hand.
                panel.slide += side * 6.f;
            DrawRectangleRec(r, Fade(WHITE, over ? .14f : .04f));
            const float x = r.x + r.width / 2, y = r.y + r.height / 2;
            const Color ink = over ? c.accent : more ? paper : edge;
            DrawLineEx({x - side * 2.5f, y - 6}, {x + side * 2.5f, y}, 2, ink);
            DrawLineEx({x + side * 2.5f, y}, {x - side * 2.5f, y + 6}, 2, ink);
        }
        panel.slide = std::clamp(panel.slide, 0.f, most);
        clip(view, scale);
    } else
        panel.slide = 0;
    const bool inView = c.hover(view.x, view.y, view.width, view.height);
    for (size_t i = 1; i < panel.filters.size(); i++) {
        const float x = view.x + (i - 1) * step - panel.slide;
        if (x + step > view.x && x < view.x + view.width)
            tab(panel.filters[i], x, inView);
    }
    if (sliding)
        EndScissorMode();
    if (!named)
        return;
    const char *text = named->capacity ? TextFormat("%s · %s/%s L", named->name, number(named->litres, 1),
                                                    number(named->capacity, named->capacity == int(named->capacity) ? 0 : 1))
                                       : named->name;
    const float w = c.width(text, 16) + 16, x = std::clamp(namedX, a.x, a.x + a.width - w), y = a.y + a.height + 3;
    DrawRectangleRec({x, y, w, 24}, {10, 10, 10, 245});
    DrawRectangleLinesEx({x, y, w, 24}, c.line, faint);
    c.label(text, x + 8, y + 4, 16, paper);
}
