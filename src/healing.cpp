#include "icons.h"
#include "inventory.h"

// Health page of the window: what treats the character, carried or within reach, whatever container it is in.
void Inventory::findHealing(const Simulation &game) {
    const Items &items = game.items;
    const Carrier &me = game.carrier;
    healing.clear();
    items.each([&](ItemId id, const Item &item) {
        const int why = urgency.reason(itemTypes[item.type]);
        if (why >= 0 && (everything || urgency.of[why]) && me.reaches(items, game.world, item.place))
            healing.push_back(id);
    });
    std::sort(healing.begin(), healing.end(), [&](ItemId a, ItemId b) {
        const Item &p = *items.get(a), &q = *items.get(b);
        const bool mine = items.onBody(p.place, me.who), other = items.onBody(q.place, me.who);
        const int s = urgency.of[urgency.reason(itemTypes[p.type])], r = urgency.of[urgency.reason(itemTypes[q.type])];
        return mine != other ? mine : s != r ? s > r : p.type != q.type ? p.type < q.type : a < b;
    });
}
void Inventory::drawHealing(Simulation &game, const Canvas &c, Options &o, Rectangle a, float scale) {
    const Items &items = game.items;
    const Carrier &me = game.carrier;
    constexpr float rowH = 36, headH = 24;
    c.label("ITENS DE TRATAMENTO", a.x + 8, a.y + 3, 16, c.accent);
    float x = a.x + 8;
    for (int all : {0, 1}) {
        const char *name = all ? "Todos" : "Em necessidade";
        const Rectangle r{x, a.y + 24, c.width(name, 15) + 14, 22};
        const bool over = c.hover(r.x, r.y, r.width, r.height), on = o.treatAll == all;
        DrawRectangleRec(r, on ? Fade(c.accent, .22f) : Fade(WHITE, over ? .1f : .04f));
        DrawRectangleLinesEx(r, c.line, on || over ? c.accent : edge);
        c.label(name, r.x + 7, r.y + 3, 15, on || over ? paper : muted);
        if (over && c.click && !on) {
            o.treatAll = all;
            changed = true;
            healingScroll = 0;
            selection.clear(); // Nothing hidden stays selected.
        }
        x += r.width + 5;
    }
    const Urgency now(game.condition, game.health);
    if (!(now == urgency) || everything != bool(o.treatAll)) {
        urgency = now, everything = o.treatAll;
        findHealing(game);
    }
    const Rectangle list{a.x, a.y + 52, a.width, a.height - 52};
    if (!everything && !urgency.any()) {
        fitted(c, "Nada para tratar agora", list.x + 10, list.y + 6, 17, list.width - 20, muted);
        healingScroll = 0;
        return;
    }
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
        c.label(mine ? "Com você" : "Ao redor", list.x + 10, y + 2, 16, paper);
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
            drawIcon(item.type, r.x + 6, r.y + 4, 26, waiting ? .5f : 1);
            const char *count = item.count > 1 ? TextFormat("x%d", item.count) : "";
            const float room = r.width - 50 - c.width(count, 17);
            fitted(c, itemTypes[item.type].name, r.x + 38, r.y + 1, 17, room, waiting ? muted : paper);
            rightLabel(c, count, r.x + r.width - 8, r.y + 3, 17, muted);
            const int why = urgency.reason(itemTypes[item.type]);
            const char *reason = why < need::Count ? needNames[why] : "Ferimento";
            const Place &at = item.place;
            const char *where = at.kind == Place::Worn ? slotNames[at.slot] : at.kind == Place::Inside ? items.type(at.id).name
                                : at.kind == Place::Furniture ? catalog[game.world.get(at.id).piece - 1].title : "Chão";
            fitted(c, where, r.x + 38, r.y + 18, 14, r.width - 56 - c.width(reason, 14), muted);
            rightLabel(c, reason, r.x + r.width - 8, r.y + 18, 14, urgency.of[why] ? needTint(why, o) : faint);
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
