#include "icons.h"
#include "inventory.h"

// Health page of the window: every healing item you carry or can reach, whatever container it is in.
void Inventory::findHealing(const Simulation &game) {
    const Items &items = game.items;
    const Carrier &me = game.carrier;
    healing.clear();
    items.each([&](ItemId id, const Item &item) {
        if (itemTypes[item.type].category == Medical && me.reaches(items, game.world, item.place))
            healing.push_back(id);
    });
    std::sort(healing.begin(), healing.end(), [&](ItemId a, ItemId b) {
        const Item &p = *items.get(a), &q = *items.get(b);
        const bool mine = items.onBody(p.place, me.who), other = items.onBody(q.place, me.who);
        return mine != other ? mine : p.type != q.type ? p.type < q.type : a < b;
    });
}
void Inventory::drawHealing(Simulation &game, const Canvas &c, Rectangle a, float scale) {
    const Items &items = game.items;
    const Carrier &me = game.carrier;
    constexpr float rowH = 40, headH = 26;
    c.label("ITENS DE CURA", a.x + 8, a.y + 3, 16, c.accent);
    const Rectangle list{a.x, a.y + 26, a.width, a.height - 26};
    const bool overList = c.hover(list.x, list.y, list.width, list.height);
    const float total = 2 * headH + rowH * float(std::max<size_t>(healing.size(), 1)) + rowH;
    if (overList)
        healingScroll -= mouse.wheel * rowH;
    healingScroll = std::clamp(healingScroll, 0.f, std::max(0.f, total - list.height));
    float y = list.y - healingScroll;
    size_t next = 0;
    clip(list, scale);
    for (bool mine : {true, false}) {
        const float top = y;
        size_t end = next;
        while (end < healing.size() && items.get(healing[end]) && items.onBody(items.get(healing[end])->place, me.who) == mine)
            end++;
        const float tall = headH + rowH * float(std::max<size_t>(end - next, 1));
        const bool overGroup = overList && mouse.at.y >= top && (mouse.at.y < top + tall || !mine);
        if (overGroup)
            target = mine ? bodyPlace : nearbyPlace;
        DrawRectangleRec({list.x, y, list.width - 6, headH - 2}, {28, 28, 28, 230});
        c.label(mine ? "Com você" : "Ao redor", list.x + 10, y + 3, 16, paper);
        if (dragging && pressedQuick < 0 && overGroup)
            DrawRectangleRec({list.x, y, list.width - 6, tall}, Fade(WHITE, .08f));
        y += headH;
        if (end == next) {
            c.label("Nada", list.x + 10, y + 5, 16, faint);
            y += rowH;
        }
        for (; next < end; next++, y += rowH) {
            const ItemId id = healing[next];
            const Item &item = *items.get(id);
            const Rectangle r{list.x, y, list.width - 6, rowH - 2};
            const bool over = overList && CheckCollisionPointRec(mouse.at, r);
            const bool waiting = std::any_of(me.orders().begin(), me.orders().end(), [&](const Order &o) { return o.item == id; });
            DrawRectangleRec(r, chosen(id) ? Fade(c.accent, .25f) : Fade(WHITE, over && !dragging ? .1f : .04f));
            if (waiting && me.orders().front().item == id)
                DrawRectangleRec({r.x, r.y + r.height - 3, r.width * me.progress(), 3}, c.accent);
            drawIcon(item.type, r.x + 6, r.y + 5, 28, waiting ? .5f : 1);
            const char *count = item.count > 1 ? TextFormat("x%d", item.count) : "";
            const float room = r.width - 54 - c.width(count, 17);
            fitted(c, itemTypes[item.type].name, r.x + 42, r.y + 2, 17, room, waiting ? muted : paper);
            rightLabel(c, count, r.x + r.width - 8, r.y + 3, 17, muted);
            const Place &at = item.place;
            const char *where = at.kind == Place::Worn ? slotNames[at.slot] : at.kind == Place::Inside ? items.type(at.id).name
                                : at.kind == Place::Furniture ? catalog[game.world.get(at.id).piece - 1].title : "Chão";
            fitted(c, where, r.x + 42, r.y + 20, 14, r.width - 54, muted);
            if (!over)
                continue;
            hovered = id;
            if (c.click)
                press(game, id);
            if (mouse.menu) {
                if (!chosen(id))
                    selection.only(id);
                openMenu(items, id);
            }
        }
    }
    EndScissorMode();
    if (total > list.height)
        DrawRectangleRec({list.x + list.width - 4, list.y + healingScroll / total * list.height, 3, list.height * list.height / total}, faint);
}
