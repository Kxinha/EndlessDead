#include "inventory.h"
#include "icons.h"
#include "itemui.h"
#include <cstring>

namespace {
constexpr float rowH = 25, titleH = 34, headH = 40, footH = 44, wornW = 262, nameX = 46, arrowW = 19, tabW = 168, tabH = 30, filterH = 38;

uint64_t foldKey(const Place &p) { return uint64_t(p.kind) << 32 | p.id; }
struct Columns { // Right edges of the numbers.
    float count, kg, litres, name;
    explicit Columns(Rectangle a) {
        litres = a.x + a.width - 14;
        kg = litres - 56;
        count = kg - 58;
        name = count - 44 - (a.x + nameX);
    }
};
} // namespace

bool Inventory::matches(const ItemType &t) const {
    return searchMatch(t, search.wanted);
}
int Inventory::unitsOf(const Items &items, ItemId id) const {
    const int part = selection.part(id);
    return part < items.get(id)->count ? part : 0;
}

void Inventory::section(const Simulation &game, Panel &panel, Place place, const char *name, const char *where,
                        float capacity, int opening) {
    const Items &items = game.items;
    scratch.clear();
    float kg = 0, litres = 0;
    items.each([&](ItemId id, const Item &item) {
        const bool here = place.kind == Place::Body ? item.place.kind == Place::Worn && item.place.id == game.carrier.who &&
                                                          !isBag(item, game.carrier.who)
                                                    : sameContainer(item.place, place);
        if (!here)
            return;
        if (place.kind == Place::Floor && !game.carrier.reaches(items, game.world, item.place))
            return;
        kg += items.kg(id);
        litres += items.litres(id);
        if (matches(itemTypes[item.type]))
            scratch.push_back(id);
    });
    if (search.wanted[0] && scratch.empty())
        return;
    std::sort(scratch.begin(), scratch.end(), [&](ItemId a, ItemId b) {
        const Item &p = *items.get(a), &q = *items.get(b);
        const ItemType &t = itemTypes[p.type], &u = itemTypes[q.type];
        float s = 0, r = 0; // Larger first.
        if (sort == ByKind)
            s = u.category, r = t.category;
        else if (sort == ByCount)
            s = p.count, r = q.count;
        else if (sort == ByKg)
            s = items.kg(a), r = items.kg(b);
        else if (sort == ByLitres)
            s = items.litres(a), r = items.litres(b);
        if (s != r)
            return s > r;
        char x[96], y[96];
        fold(t.name, x, sizeof x);
        fold(u.name, y, sizeof y);
        int order = strcmp(x, y);
        return order ? order < 0 : a < b;
    });
    bool closed = !search.wanted[0] && std::find(folded.begin(), folded.end(), foldKey(place)) != folded.end();
    panel.lines.push_back({true, 0, place, name, where, kg, litres, capacity, opening, int(scratch.size()), closed});
    if (!closed)
        for (ItemId id : scratch) {
            const char *title = items.type(id).name;
            const int count = items.get(id)->count;
            const bool shut = count > 1 && std::find(opened.begin(), opened.end(), id) == opened.end();
            panel.lines.push_back({false, id, place, title, "", items.kg(id), items.litres(id), 0, 0, count, shut});
            for (int unit = 1; count > 1 && !shut && unit <= count; unit++)
                panel.lines.push_back({false, id, place, title, "", items.kg(id, 1), items.litres(id, 1), 0, 0, 1, false, unit});
        }
}
// Every container lying directly in a place, and the ones inside it.
void Inventory::bags(const Simulation &game, Panel &panel, Place place, const char *where) {
    game.items.each([&](ItemId id, const Item &item) {
        const ItemType &t = itemTypes[item.type];
        if (!t.capacity || !sameContainer(item.place, place) ||
            (place.kind == Place::Floor && !game.carrier.reaches(game.items, game.world, item.place)))
            return;
        section(game, panel, Place::inside(id), t.name, where, t.capacity, t.opening);
        bags(game, panel, Place::inside(id), t.name);
    });
}
void Inventory::rebuild(const Simulation &game) {
    const Items &items = game.items;
    const Carrier &me = game.carrier;
    if (!dirty && seenItems == items.version() && seenWorld == game.world.version() && hypotf(me.x - seenX, me.z - seenZ) < .04f)
        return;
    dirty = false;
    seenItems = items.version(), seenWorld = game.world.version(), seenX = me.x, seenZ = me.z;
    weight = items.carried(me.who);
    for (Panel &p : panels)
        p.lines.clear();
    opened.erase(std::remove_if(opened.begin(), opened.end(), [&](ItemId id) { return !items.get(id) || items.get(id)->count < 2; }), opened.end());
    constexpr Slot first[] = {Back, Pouch, Belt, OverBelt, Vest, Coat, Legs}; // The usual containers on top.
    findFilters(game);
    const Place shown = panels[0].shown, around = panels[1].shown;
    auto carried = [&](Slot slot) {
        const ItemId id = items.worn(slot, me.who);
        if (id && (shown.kind == Place::Body ? !isBag(*items.get(id), me.who) : !shown.kind || shown.id == id))
            bags(game, panels[0], Place::worn(slot, me.who), slotNames[slot]);
    };
    if (shown.kind == Place::Body)
        section(game, panels[0], shown, "Worn and held", "", 0, 0);
    for (Slot slot : first)
        carried(slot);
    for (int slot = 0; slot < Slots; slot++)
        if (std::find(std::begin(first), std::end(first), slot) == std::end(first))
            carried(Slot(slot));
    constexpr float r = Carrier::furnitureReach;
    game.world.visit({me.x - r, me.z - r, me.x + r, me.z + r}, [&](ObjectId id, const Fixture &f) {
        Place p = Place::furniture(id);
        if (around.kind && !p.same(around))
            return;
        Storage s = Carrier::storage(game.world, p);
        if (!s.litres || !me.reaches(items, game.world, p))
            return;
        section(game, panels[1], p, catalog[f.piece - 1].title, "", s.litres, s.opening);
        bags(game, panels[1], p, catalog[f.piece - 1].title);
    });
    if (!around.kind || around.kind == Place::Floor)
        section(game, panels[1], floorPlace, "Ground", "", 0, 0);
    if (!around.kind)
        bags(game, panels[1], floorPlace, "on the ground");
    else if (around.kind == Place::Inside) {
        const ItemType &t = items.type(around.id);
        section(game, panels[1], around, t.name, "on the ground", t.capacity, t.opening);
        bags(game, panels[1], around, t.name);
    }
    findHealing(game);
    auto gone = [&](ItemId id) {
        return !items.get(id) || !me.reaches(items, game.world, items.get(id)->place);
    };
    selection.shrink(items);
    for (size_t i = selection.items.size(); i-- > 0;)
        if (gone(selection.items[i]))
            selection.remove(selection.items[i], 0, 0);
    if (menu.item && gone(menu.item))
        menu.item = 0;
    if (pressed && gone(pressed))
        pressed = 0, dragging = false;
}
void Inventory::send(Simulation &game, Place to, bool half) {
    // Places on the body take one item.
    size_t n = to.kind == Place::Worn ? std::min<size_t>(1, selection.items.size()) : selection.items.size();
    bool sent = false;
    for (size_t i = 0; i < n; i++) {
        const ItemId id = selection.items[i];
        const Item *item = game.items.get(id);
        if (!item || sameContainer(item->place, to)) // Dropped where it already was: it stays selected.
            continue;
        sent = true;
        game.carrier.order({id, half && item->count > 1 && !selection.part(id) ? (item->count + 1) / 2 : unitsOf(game.items, id), to});
    }
    if (sent)
        selection.forgetParts();
}
void Inventory::openMenu(const Items &items, ItemId id) {
    menu.open(id, mouse.at);
    if (chosen(id))
        for (ItemId each : selection.items)
            menu.picks.push_back({each, unitsOf(items, each), {}});
    else
        menu.picks.push_back({id, 0, {}});
}
void Inventory::quickMove(Simulation &game, ItemId id, int count) {
    game.carrier.order({id, count, game.items.onBody(game.items.get(id)->place, game.carrier.who) ? nearbyPlace : bodyPlace});
}
// Mouse button down on an item, in any list.
void Inventory::press(Simulation &game, ItemId id, int unit) {
    const double now = clock;
    if (unit && mouse.shift) { // From the last unit clicked to this one.
        selection.range(id, lastClick == id && lastUnit ? std::min<int>(lastUnit, game.items.get(id)->count) : unit, unit);
        if (lastClick != id || !lastUnit)
            lastClick = id, lastUnit = unit;
        clickTime = -1;
        return;
    }
    if (mouse.shift && !mouse.ctrl) {
        if (chosen(id))
            for (ItemId each : selection.items)
                quickMove(game, each, unitsOf(game.items, each));
        else
            quickMove(game, id);
        selection.clear();
        return;
    }
    if (!mouse.ctrl && lastClick == id && lastUnit == unit && now - clickTime < .4) {
        lastClick = 0;
        quickMove(game, id, unit ? 1 : 0);
        selection.forgetParts();
        return;
    }
    lastClick = mouse.ctrl && !unit ? 0 : id;
    lastUnit = unit;
    clickTime = mouse.ctrl ? -1 : now;
    pressed = id, pressedUnit = unit;
    grabbed = mouse.at;
    // A selected item may start a drag, so it only leaves the selection on release.
    pressedCtrl = mouse.ctrl && selection.has(id, unit);
    if (!selection.has(id, unit)) {
        if (!mouse.ctrl)
            selection.clear();
        selection.add(id, unit);
    }
}
void Inventory::release(Simulation &game) {
    Carrier &me = game.carrier;
    if (dragging && pressedQuick >= 0)
        me.assign(game.items, targetQuick >= 0 ? targetQuick : pressedQuick, targetQuick >= 0 ? me.quick[pressedQuick] : 0);
    else if (dragging && targetQuick >= 0)
        me.assign(game.items, targetQuick, selection.items.empty() ? 0 : selection.items[0]);
    else if (dragging && target.kind)
        send(game, target, mouse.shift);
    else if (!dragging && pressed) {
        if (pressedCtrl)
            selection.remove(pressed, pressedUnit, game.items.get(pressed) ? game.items.get(pressed)->count : 0);
        else if (!mouse.ctrl)
            selection.only(pressed, pressedUnit);
    }
    if (dragging)
        lastClick = 0;
    pressed = 0, pressedQuick = -1;
    dragging = false;
}
bool Inventory::escape() {
    if (!open)
        return false;
    if (health.asking())
        health.leave();
    else if (menu.item || dragging)
        menu.item = pressed = 0, pressedQuick = -1, dragging = false;
    else if (typing)
        typing = false;
    else
        toggle(page);
    return true;
}
void Inventory::leave() {
    changed |= moving || sizing;
    moving = sizing = typing = dragging = inside = turning = false;
    expanded = -1;
    menu.item = pressed = hovered = 0;
    pressedQuick = -1;
    selection.clear();
    health.leave();
}
void Inventory::toggle(Page wanted) {
    if (open)
        leave();
    open = !open || page != wanted;
    page = wanted;
    dirty = true;
}
bool Inventory::input(Simulation &game, Options &o, const Pointer &pointer, float elapsed, bool keyboard) {
    clock += elapsed;
    portrait.turn(elapsed);
    float w = GetScreenWidth(), h = GetScreenHeight(), scale = canvasScale(o);
    float width = w / scale, height = h / scale;
    mouse = pointer;
    mouse.at = {pointer.at.x / scale, pointer.at.y / scale};
    bool save = changed;
    changed = false;
    // Letters go to the search while it is active. Other keys still close the window.
    auto asked = [&](int key) { return keyboard && IsKeyPressed(key) && (!typing || key >= 256); };
    if (asked(o.keyInventory))
        toggle(ItemsPage);
    else if (asked(o.keyHealth))
        toggle(BodyPage);
    else if (asked(o.keySkills))
        toggle(SkillsPage);
    else if (keyboard && typing) {
        if (IsKeyPressed(KEY_ENTER))
            typing = false;
        if (search.type())
            dirty = true;
    } else if (keyboard)
        for (int i = 0; i < Carrier::quickSlots; i++)
            if (IsKeyPressed(quickKey(i))) { // Over an item it creates the shortcut.
                if (open && hovered)
                    game.carrier.assign(game.items, i, hovered);
                else // Shift: into the other hand, keeping the main one.
                    game.carrier.use(game.items, i, IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT));
            }
    if (!open)
        return save;
    if (o.inventoryX < 0)
        o.inventoryX = std::max(0, int(width - o.inventoryW) / 2);
    if ((moving || sizing) && !mouse.down) {
        moving = sizing = false;
        save = true;
    }
    if (moving)
        o.inventoryX = int(mouse.at.x - grabbed.x), o.inventoryY = int(mouse.at.y - grabbed.y);
    if (sizing)
        o.inventoryW = int(mouse.at.x - o.inventoryX + grabbed.x), o.inventoryH = int(mouse.at.y - o.inventoryY + grabbed.y);
    // Always whole on the screen, also after the resolution changes.
    o.inventoryW = std::clamp(o.inventoryW, 980, std::max(980, int(width)));
    // Keep the footer and resize grip above the quick bar even when dragging reveals empty slots.
    const unsigned shown = quickShown(o, game, dragging);
    const float bottom = height - (quickShown(o, game, true) ? quickH * quickSizes[o.quickSize] + 12 : 0);
    o.inventoryH = std::clamp(o.inventoryH, 416, std::max(416, int(bottom - tabH)));
    o.inventoryX = std::clamp(o.inventoryX, 0, std::max(0, int(width) - o.inventoryW));
    o.inventoryY = std::clamp(o.inventoryY, int(tabH), std::max(int(tabH), int(bottom) - o.inventoryH)); // The tabs go above.
    Rectangle window{float(o.inventoryX), float(o.inventoryY), float(o.inventoryW), float(o.inventoryH)};
    const Rectangle tabs{window.x, window.y - tabH, tabW * Pages, tabH};
    inside = CheckCollisionPointRec(mouse.at, window) || CheckCollisionPointRec(mouse.at, tabs) || quickUnder(mouse.at, scale, o, shown) >= 0;
    if (mouse.pressed && !inside)
        typing = false, selection.clear();
    if ((pressed || pressedQuick >= 0) && mouse.down && hypotf(mouse.at.x - grabbed.x, mouse.at.y - grabbed.y) > 5)
        dragging = true;
    return save;
}
// A square with an item, or with the grey shape of what goes there.
void Inventory::drawCell(Simulation &game, const Canvas &c, Rectangle r, int icon, ItemId id, bool over) {
    const Carrier &me = game.carrier;
    const Item *item = game.items.get(id);
    DrawRectangleRec(r, id && chosen(id) ? Fade(c.accent, .25f) : Fade(WHITE, over ? .12f : item ? .07f : .03f));
    DrawRectangleLinesEx(r, c.line, over ? c.accent : item ? Fade(c.accent, .5f) : edge);
    const float gap = r.width * .1f;
    if (item || icon < 0)
        drawIcon(item ? item->type : icon, r.x + gap, r.y + gap, r.width - 2 * gap);
    if (item && item->favorite)
        star(r.x + r.width - 8, r.y + 8, c.accent);
    if (item && !me.orders().empty() && me.orders().front().item == id)
        DrawRectangleRec({r.x, r.y + r.height - 3, r.width * me.progress(), 3}, c.accent);
}
// The character in the middle, the parts of the body around it and the shortcuts below.
void Inventory::drawWorn(Simulation &game, const Canvas &c, Rectangle a) {
    const Items &items = game.items;
    Carrier &me = game.carrier;
    constexpr float quickStep = 50, quickCell = 46;
    constexpr int perRow = Carrier::quickSlots / 2; // The quick bar in two lines of five.
    const float bottom = a.y + a.height - 2 * quickCell - 8, top = a.y + 24, tall = bottom - 28 - top;
    constexpr int rows = 6, last = wearGroupCount - 1;
    const float step = std::min(tall / (rows + 1), 66.f), size = std::min(step - 5, 48.f), middle = a.x + a.width / 2;
    const float first = top + (tall - size - 4 - rows * step) / 2;
    fitted(c, game.named.empty() ? "YOU" : game.named.c_str(), a.x + 8, a.y + 3, 16, a.width - 16, c.accent);
    if (wornList) {
        drawWornList(game, c, {a.x, top, a.width, bottom - 28 - top});
        expanded = -1;
    }

    // Head on top, six on each side, and the main hand, the feet and the other hand at the bottom.
    auto cellOf = [&](int group) {
        const float right = a.x + a.width - 4 - size, low = top + tall - size;
        if (group == 0)
            return Rectangle{middle - size / 2, top, size, size};
        if (group >= last - 2)
            return Rectangle{group == last - 2 ? a.x + 4 : group == last ? right : middle - size / 2, low, size, size};
        int row = (group - 1) % rows;
        return Rectangle{group <= rows ? a.x + 4 : right, first + row * step + (step - size) / 2, size, size};
    };
    // Which way the layers of a group open: towards the character, so they never cover the lists. The head
    // opens downwards and the feet upwards.
    auto toward = [&](int group) { return group > rows && group != last - 1 && group != last - 2 ? -1 : 1; };
    auto grown = [&](int group, int layer) {
        Rectangle r = cellOf(group);
        if (group == 0 || group == last - 1)
            r.y += (group ? -1 : 1) * layer * (size + 4);
        else
            r.x += toward(group) * layer * (size + 4);
        return r;
    };
    // Places that exist now: night vision only on a helmet with a rail, holsters only on a belt.
    auto shown = [&](int group, Slot *out) {
        int n = 0;
        for (int k = 0; k < wearGroups[group].count(); k++)
            if (items.opened(wearGroups[group].slots[k], me.who))
                out[n++] = wearGroups[group].slots[k];
        return n;
    };
    Slot open[WearGroup::most];
    int now = -1;
    if (!turning && !wornList) {
        const int layers = expanded >= 0 ? shown(expanded, open) : 0;
        for (int layer = 0; layer < layers; layer++) {
            Rectangle r = grown(expanded, layer);
            if (c.hover(r.x - 4, r.y - 4, r.width + 8, r.height + 8))
                now = expanded;
        }
        for (int i = 0; now < 0 && i < wearGroupCount; i++) {
            Rectangle r = cellOf(i);
            if (c.hover(r.x, r.y, r.width, r.height))
                now = i;
        }
    }
    expanded = now;

    const Item *held = dragging && pressedQuick < 0 && !selection.items.empty() ? items.get(selection.items[0]) : nullptr;
    if (!wornList) {
        // The portrait. Dragging turns it, the wheel too, a double click brings it back to the front.
        Rectangle doll{a.x + size + 8, top + size + 2, a.width - 2 * size - 16, tall - 2 * size - 4};
        portrait.draw(doll);
        const bool overDoll = expanded < 0 && !dragging && c.hover(doll.x, doll.y, doll.width, doll.height);
        bool arrows = false;
        for (int side : {-1, 1}) {
            float x = middle + side * (doll.width / 2 - 10), y = doll.y + doll.height - 12;
            bool over = overDoll && c.hover(x - 12, y - 12, 24, 24);
            Color ink = over ? c.accent : overDoll || turning ? muted : faint;
            DrawLineEx({x - side * 3.f, y - 6}, {x + side * 3.f, y}, 2, ink);
            DrawLineEx({x + side * 3.f, y}, {x - side * 3.f, y + 6}, 2, ink);
            if (over && c.click)
                portrait.yaw += side * pi / 4, arrows = true;
        }
        if (overDoll && c.click && !arrows) {
            const double time = clock;
            if (time - clickTime < .4 && !lastClick)
                portrait.yaw = portrait.spin = 0;
            turning = true, lastClick = 0, clickTime = time;
            grabbed = mouse.at;
        }
        if (overDoll)
            portrait.spin += mouse.wheel * pi / 12;
        turning = turning && mouse.down;
        if (turning) {
            portrait.yaw += (mouse.at.x - grabbed.x) * .013f;
            grabbed = mouse.at;
        }
        portrait.yaw = wrap(portrait.yaw);

        // Each part shows its main item, and the others of the same part as small pictures at its side.
        for (int i = 0; i < wearGroupCount; i++) {
            const WearGroup &group = wearGroups[i];
            Rectangle r = cellOf(i);
            ItemId shown = 0;
            int extra = 0;
            for (int k = 0; k < group.count(); k++) {
                ItemId id = items.worn(group.slots[k], me.who);
                if (id && shown && i != expanded && extra < 3) {
                    float x = toward(i) < 0 ? r.x - 19 : r.x + size + 3;
                    drawIcon(items.get(id)->type, x, r.y + extra++ * 17, 16);
                }
                shown = shown ? shown : id;
            }
            if (i != expanded)
                drawCell(game, c, r, slotIcon(group.slots[0]), shown, false);
            bool fits = false;
            for (int k = 0; held && k < group.count(); k++)
                fits = fits || (itemTypes[held->type].fits(group.slots[k]) && items.opened(group.slots[k], me.who));
            if (fits)
                DrawRectangleLinesEx(r, 2, c.accent); // Where the dragged item goes.
        }
    }
    // Shortcuts.
    c.label("QUICK BAR", a.x + 8, bottom - 21, 16, c.accent);
    for (int i = 0; i < Carrier::quickSlots; i++) {
        Rectangle r{middle - quickStep * perRow / 2 + i % perRow * quickStep + 2, bottom + i / perRow * (quickCell + 4),
                    quickCell, quickCell};
        ItemId id = items.get(me.quick[i]) ? me.quick[i] : 0;
        bool over = c.hover(r.x, r.y, r.width, r.height);
        drawCell(game, c, r, 0, id, over);
        c.label(quickLabel(i), r.x + 4, r.y + 2, 14, id ? c.accent : faint);
        if (!over)
            continue;
        hovered = id;
        targetQuick = i;
        if (c.click && id)
            pressedQuick = i, grabbed = mouse.at;
        if (mouse.menu)
            me.assign(items, i, 0);
    }
    if (expanded < 0)
        return;
    const int count = shown(expanded, open);
    Rectangle begin = grown(expanded, 0), end = grown(expanded, count - 1);
    float left = std::min(begin.x, end.x), right = std::max(begin.x, end.x) + size;
    float high = std::min(begin.y, end.y), low = std::max(begin.y, end.y) + size;
    if (count > 1) {
        DrawRectangleRec({left - 4, high - 4, right - left + 8, low - high + 8}, {10, 10, 10, 235});
        DrawRectangleLinesEx({left - 4, high - 4, right - left + 8, low - high + 8}, c.line, faint);
    }
    Slot at = open[0];
    for (int k = 0; k < count; k++) {
        Rectangle r = grown(expanded, k);
        Slot slot = open[k];
        ItemId id = items.worn(slot, me.who);
        bool over = c.hover(r.x, r.y, r.width, r.height);
        drawCell(game, c, r, slotIcon(slot), id, over);
        if (!over)
            continue;
        at = slot;
        hovered = id;
        if (c.click && id)
            press(game, id);
        if (mouse.menu && id)
            openMenu(items, id);
    }
    // Dropping on any layer dresses the item in its own one, or in the free twin.
    Slot wish = NoSlot;
    if (held && !itemTypes[held->type].fits(at)) {
        const Slot spot = items.spot(held->type, me.who);
        wish = std::find(open, open + count, spot) != open + count ? spot : NoSlot;
        for (int k = 0; wish == NoSlot && k < count; k++)
            if (itemTypes[held->type].fits(open[k]))
                wish = open[k];
    }
    target = Place::worn(wish != NoSlot ? wish : at, me.who);
    const ItemId id = items.worn(at, me.who);
    const char *text = TextFormat("%s: %s", slotNames[at], id ? items.type(id).name : "empty");
    float w = std::min(c.width(text, 15), a.width - 20) + 12;
    float x = std::clamp(begin.x < middle - size ? left - 4 : begin.x > middle ? right + 4 - w : middle - w / 2, a.x, a.x + a.width - w);
    float y = low + 24 < a.y + a.height ? low + 3 : high - 23;
    DrawRectangleRec({x, y, w, 20}, {10, 10, 10, 235});
    fitted(c, text, x + 6, y + 2, 15, w - 12, id ? paper : muted);
}
// Two tabs above the body: the character with the squares, or the list of everything worn and held.
void Inventory::drawWornTabs(const Canvas &c, Rectangle a) {
    constexpr float step = 44;
    for (int i = 0; i < 2; i++) {
        const Rectangle r{a.x + i * step, a.y, step - 3, a.height};
        const bool active = wornList == (i == 1), over = c.hover(r.x, r.y, r.width, r.height);
        DrawRectangleRec(r, active ? Color{30, 30, 30, 245} : Fade(WHITE, over ? .1f : .03f));
        DrawRectangleLinesEx(r, c.line, edge);
        if (active)
            DrawRectangleRec({r.x, r.y, r.width, 2}, c.accent);
        const float alpha = active || over ? 1 : .6f;
        if (i)
            drawListIcon(r.x + r.width / 2, r.y + 4, c.accent, alpha);
        else
            drawIcon(BodyIcon, r.x + r.width / 2 - 12, r.y + 4, 24, alpha);
        if (over && c.click)
            wornList = i == 1, wornScroll = 0;
    }
    c.label(wornList ? "Equipped" : "Body", a.x + 2 * step + 6, a.y + 7, 16, muted);
}
// Everything worn and held, in the order of the squares, one line each.
void Inventory::drawWornList(Simulation &game, const Canvas &c, Rectangle a) {
    const Items &items = game.items;
    Carrier &me = game.carrier;
    constexpr float lineH = 34;
    const Items::Grip grip = items.grip(me.who);
    const int fit = std::max(1, int(a.height / lineH));
    int total = 0;
    for (const WearGroup &g : wearGroups)
        for (int k = 0; k < g.count(); k++)
            total += items.worn(g.slots[k], me.who) != 0;
    const bool over = c.hover(a.x, a.y, a.width, a.height);
    if (over)
        wornScroll -= int(mouse.wheel * 2);
    wornScroll = std::clamp(wornScroll, 0, std::max(0, total - fit));
    if (!total)
        c.label("Nothing worn or held", a.x + 8, a.y + 6, 16, faint);
    int n = 0;
    for (const WearGroup &g : wearGroups)
        for (int k = 0; k < g.count(); k++) {
            const Slot slot = g.slots[k];
            const ItemId id = items.worn(slot, me.who);
            if (!id || n++ < wornScroll || n - wornScroll > fit)
                continue;
            const Rectangle r{a.x + 2, a.y + (n - 1 - wornScroll) * lineH, a.width - 10, lineH - 2};
            const bool on = c.hover(r.x, r.y, r.width, r.height);
            DrawRectangleRec(r, chosen(id) ? Fade(c.accent, .25f) : Fade(WHITE, on ? .1f : .03f));
            drawIcon(items.get(id)->type, r.x + 3, r.y + 3, 26);
            fitted(c, items.type(id).name, r.x + 34, r.y + 1, 16, r.width - 84, paper);
            const char *how = !inHand(slot) ? slotNames[slot]
                              : id == grip.main && grip.both ? "Both hands"
                              : items.type(id).twoHanded ? TextFormat("%s, one-handed", slotNames[slot]) : slotNames[slot];
            fitted(c, how, r.x + 34, r.y + 17, 13, r.width - 40, inHand(slot) && grip.oneHanded && items.type(id).twoHanded ? warning : muted);
            rightLabel(c, TextFormat("%s kg", number(items.kg(id), 1)), r.x + r.width - 4, r.y + 3, 14, muted);
            if (!on)
                continue;
            hovered = id;
            if (c.click)
                press(game, id);
            if (mouse.menu)
                openMenu(items, id);
        }
    if (total > fit) { // Where the list is.
        const float h = a.height * fit / total;
        DrawRectangleRec({a.x + a.width - 5, a.y + (a.height - h) * wornScroll / (total - fit), 3, h}, faint);
    }
    // Dropping a piece of clothing on the list dresses it.
    const Item *held = dragging && pressedQuick < 0 && !selection.items.empty() ? items.get(selection.items[0]) : nullptr;
    if (over && held && itemTypes[held->type].wear != NoSlot)
        target = Place::worn(items.spot(held->type, me.who), me.who);
}
void Inventory::drawPanel(Simulation &game, const Canvas &c, Panel &panel, Rectangle a, float scale) {
    const bool mine = &panel == &panels[0];
    const Columns col(a);
    bool overPanel = c.hover(a.x, a.y, a.width, a.height);
    // Column names choose the order of every list.
    struct {
        const char *name;
        Sort sort;
        float x, w;
    } heads[] = {{mine ? "CARRIED" : "NEARBY", ByKind, a.x + 8, c.width(mine ? "CARRIED" : "NEARBY", 16)},
                 {"Name", ByName, a.x + 150, 40}, {"Qty", ByCount, col.count - 26, 26}, {"kg", ByKg, col.kg - 18, 18},
                 {"L", ByLitres, col.litres - 9, 9}};
    for (auto &head : heads) {
        bool title = &head == heads, over = c.hover(head.x - 5, a.y, head.w + 10, 22);
        c.label(head.name, head.x, a.y + 3, 16, title ? c.accent : over ? WHITE : sort == head.sort ? paper : muted);
        if (!title && sort == head.sort)
            DrawRectangleRec({head.x, a.y + 21, head.w, c.line}, c.accent);
        if (over && c.click) // A second click returns to the order by kind.
            sort = sort == head.sort ? ByKind : head.sort, dirty = true;
    }
    Rectangle list{a.x, a.y + 25, a.width, a.height - 25};
    float total = 0;
    for (const Line &l : panel.lines)
        total += l.title ? titleH : rowH;
    if (overPanel)
        panel.scroll -= mouse.wheel * rowH * 3;
    if (dragging && overPanel) // Near the edges the list moves on its own.
        panel.scroll += (mouse.at.y > list.y + list.height - 26) * 6.f - (mouse.at.y < list.y + 22) * 6.f;
    panel.scroll = std::clamp(panel.scroll, 0.f, std::max(0.f, total - list.height));
    bool overList = c.hover(list.x, list.y, list.width, list.height);
    if (overList) // Empty part of the list.
        target = panel.shown.kind ? panel.shown : mine ? bodyPlace : floorPlace;
    // The container under the mouse is lit as a whole while dragging.
    float y = list.y - panel.scroll;
    if (overList)
        for (const Line &l : panel.lines) {
            float h = l.title ? titleH : rowH;
            if (mouse.at.y >= y && mouse.at.y < y + h)
                target = l.place;
            y += h;
        }
    const std::vector<Order> &queue = game.carrier.orders();
    clip(list, scale);
    y = list.y - panel.scroll;
    for (const Line &l : panel.lines) {
        float h = l.title ? titleH : rowH;
        Rectangle r{list.x, y, list.width - 6, h - 1};
        y += h;
        if (r.y + h < list.y || r.y > list.y + list.height)
            continue;
        bool over = overList && CheckCollisionPointRec(mouse.at, r);
        if (l.title)
            DrawRectangleRec(r, over && !dragging ? Color{44, 44, 44, 230} : Color{28, 28, 28, 230});
        if (dragging && pressedQuick < 0 && overList && sameContainer(target, l.place))
            DrawRectangleRec(r, Fade(WHITE, .08f));
        if (l.title) {
            float mx = r.x + 12, my = r.y + 15;
            if (l.folded)
                DrawTriangle({mx - 3, my - 5}, {mx - 3, my + 5}, {mx + 5, my}, c.accent);
            else
                DrawTriangle({mx - 5, my - 3}, {mx, my + 5}, {mx + 5, my - 3}, c.accent);
            const Item *bag = l.place.kind == Place::Inside ? game.items.get(l.place.id) : nullptr;
            drawIcon(bag ? bag->type : l.place.kind == Place::Floor ? FloorIcon : l.place.kind == Place::Body ? BodyIcon : FurnitureIcon, r.x + 23, r.y + 4, 25);
            constexpr float at = 54;
            const float most = std::min(170.f, col.litres - 140 - (r.x + at)); // Stops before the weight.
            float nameW = std::min(c.width(l.name, 18), most);
            fitted(c, l.name, r.x + at, r.y + 5, 18, most, paper);
            const char *extra = l.folded ? TextFormat("%s%s%d %s", l.where, l.where[0] ? " · " : "", l.count, l.count == 1 ? "item" : "items") : l.where;
            float room = col.kg - 80 - (r.x + at + 10 + nameW);
            if (room > 34)
                fitted(c, extra, r.x + at + 10 + nameW, r.y + 7, 15, room, muted);
            rightLabel(c, TextFormat("%s kg", number(l.kg, 1)), l.capacity ? col.litres - 92 : col.litres, r.y + 6, 15, muted);
            if (l.capacity) {
                rightLabel(c, TextFormat("%s/%s L", number(l.litres, 1), number(l.capacity, l.capacity == int(l.capacity) ? 0 : 1)), col.litres, r.y + 4, 15, muted);
                bar(col.litres - 82, r.y + 25, 82, l.litres / l.capacity);
            }
            if (over && c.click) {
                uint64_t key = foldKey(l.place);
                auto at = std::find(folded.begin(), folded.end(), key);
                if (at == folded.end())
                    folded.push_back(key);
                else
                    folded.erase(at);
                dirty = true;
            }
            continue;
        }
        const Item *item = game.items.get(l.item);
        if (!item) // Gone in this very frame.
            continue;
        const ItemType &t = itemTypes[item->type];
        bool waiting = std::any_of(queue.begin(), queue.end(), [&](const Order &o) { return o.item == l.item; });
        const int part = selection.part(l.item); // Of an open stack.
        if (l.unit) { // Only the last units wait: those are the ones that will be gone.
            int going = 0;
            for (const Order &o : queue)
                going += o.item == l.item ? (o.count ? o.count : item->count) : 0;
            waiting = l.unit > item->count - going;
        }
        if (l.unit ? selection.has(l.item, l.unit) : chosen(l.item))
            DrawRectangleRec(r, Fade(c.accent, l.unit || !part ? .25f : .1f));
        else if (over && !dragging)
            DrawRectangleRec(r, Fade(WHITE, .07f));
        if (l.unit) {
            const float x = r.x + 14;
            DrawRectangleRec({x, r.y - 1, c.line, l.unit == item->count ? r.height / 2 + 1 : r.height + 1}, faint);
            DrawRectangleRec({x, r.y + r.height / 2, 10, c.line}, faint);
            const char *order = TextFormat("%d", l.unit);
            const float lead = nameX + 8 + std::max(22.f, c.width(order, 15) + 8);
            const Color ink = waiting ? muted : paper;
            drawIcon(item->type, r.x + 28, r.y + 3, 18, waiting ? .5f : 1);
            c.label(order, r.x + nameX + 8, r.y + 4, 15, muted);
            fitted(c, t.name, r.x + lead, r.y + 4, 16, col.name + nameX - lead, ink);
            rightLabel(c, amount(l.kg), col.kg, r.y + 3, 17, muted);
            rightLabel(c, amount(l.litres), col.litres, r.y + 3, 17, muted);
            if (over) {
                hovered = l.item, hoveredUnit = l.unit;
                if (c.click)
                    press(game, l.item, l.unit);
                if (mouse.menu) {
                    if (!selection.has(l.item, l.unit))
                        selection.only(l.item, l.unit);
                    openMenu(game.items, l.item);
                }
            }
            continue;
        }
        const bool overArrow = over && item->count > 1 && mouse.at.x < r.x + arrowW;
        if (item->count > 1) {
            const float x = r.x + 13, y = r.y + r.height / 2;
            const Color ink = overArrow ? WHITE : c.accent;
            if (l.folded)
                DrawTriangle({x - 3, y - 5}, {x - 3, y + 5}, {x + 4, y}, ink);
            else
                DrawTriangle({x - 5, y - 3}, {x, y + 4}, {x + 5, y - 3}, ink);
        }
        if (waiting && queue.front().item == l.item)
            DrawRectangleRec({r.x, r.y + r.height - 3, r.width * game.carrier.progress(), 3}, c.accent);
        Color ink = waiting ? muted : paper;
        drawIcon(item->type, r.x + 20, r.y + 1, 22, waiting ? .5f : 1);
        float space = col.name - (item->favorite ? 18 : 0), nameW = std::min(space, c.width(t.name, 17));
        fitted(c, t.name, r.x + nameX, r.y + 3, 17, space, ink);
        if (item->favorite)
            star(r.x + nameX + 10 + nameW, r.y + 12, c.accent);
        for (int i = 0; i < Carrier::quickSlots; i++) // The number of its shortcut.
            if (game.carrier.quick[i] == l.item)
                c.label(quickLabel(i), r.x + 1, r.y + 5, 14, c.accent);
        if (item->count > 1)
            rightLabel(c, part ? TextFormat("%d/%d", part, item->count) : TextFormat("%d", item->count), col.count, r.y + 3, 17, part ? c.accent : ink);
        rightLabel(c, amount(l.kg), col.kg, r.y + 3, 17, muted);
        rightLabel(c, amount(l.litres), col.litres, r.y + 3, 17, muted);
        if (over) {
            hovered = l.item;
            if (c.click && overArrow) {
                if (l.folded)
                    opened.push_back(l.item);
                else
                    opened.erase(std::remove(opened.begin(), opened.end(), l.item), opened.end());
                dirty = true;
            } else if (c.click)
                press(game, l.item);
            if (mouse.menu) {
                if (!chosen(l.item))
                    selection.only(l.item);
                openMenu(game.items, l.item);
            }
        }
    }
    EndScissorMode();
    if (total > list.height)
        DrawRectangleRec({list.x + list.width - 4, list.y + panel.scroll / total * list.height, 3, list.height * list.height / total}, faint);
}
void Inventory::drawFooter(Simulation &game, const Canvas &c, Rectangle a) {
    Items &items = game.items;
    Carrier &me = game.carrier;
    auto &queue = me.orders();
    float right = a.x + a.width - 22;
    if (!queue.empty()) {
        if (c.button("Cancel", right - 110, a.y + 5, 110))
            me.cancel();
        right -= 120;
    } else if (page == ItemsPage) {
        if (c.button("Take all", right - 120, a.y + 5, 120))
            for (const Line &l : panels[1].lines)
                if (!l.title && !l.unit && !items.get(l.item)->favorite)
                    me.order({l.item, 0, bodyPlace});
        // What I carry goes to the furniture nearby that already has the same item.
        if (c.button("Stash similar", right - 280, a.y + 5, 150))
            items.each([&](ItemId id, const Item &item) {
                if (item.favorite || item.place.kind != Place::Inside || !itemTypes[item.type].stacks() || !items.onBody(item.place, me.who))
                    return;
                for (const Line &l : panels[1].lines)
                    if (!l.title && l.place.kind == Place::Furniture && items.get(l.item)->type == item.type) {
                        me.order({id, 0, l.place});
                        break;
                    }
            });
        right -= 290;
    }
    float x = a.x + 12, y = a.y + 13, room = right - x - 10;
    if (me.noticeTime > 0)
        fitted(c, me.notice.c_str(), x, y, 18, room, warning);
    else if (!queue.empty() && items.get(queue.front().item))
        fitted(c, TextFormat("Moving: %s%s", items.type(queue.front().item).name,
                             queue.size() > 1 ? TextFormat(" · %d more queued", int(queue.size()) - 1) : ""), x, y, 18, room, c.accent);
    else if (selection.items.size() > 1 || !selection.units.empty()) {
        float kg = 0, litres = 0;
        int pieces = 0;
        for (ItemId id : selection.items)
            if (const Item *item = items.get(id)) {
                const int n = unitsOf(items, id);
                kg += items.kg(id, n), litres += items.litres(id, n), pieces += n ? n : item->count;
            }
        const ItemId first = selection.items[0];
        const char *what = selection.items.size() > 1 || !items.get(first) ? TextFormat("%d selected", pieces)
                           : TextFormat("%s: %d of %d", items.type(first).name, pieces, items.get(first)->count);
        fitted(c, TextFormat("%s · %s kg · %s L", what, amount(kg), amount(litres)), x, y, 18, room, paper);
    } else if (hoveredUnit)
        fitted(c, "Click to select one · Ctrl+click to add · Shift+click for a range · Drag to move", x, y, 16, room, muted);
     else if (const Item *item = items.get(hovered)) {
        const ItemType &t = itemTypes[item->type];
        fitted(c, TextFormat("%s · %s · %s kg · %s L · %d cm%s", t.name, categoryNames[t.category], amount(items.kg(hovered)), amount(items.litres(hovered)),
                             t.length, t.capacity ? TextFormat(" · fits up to %d cm", t.opening) : ""), x, y, 18, room, muted);
    } else if (page == BodyPage)
        fitted(c, health.hint(), x, y, 16, room, muted);
    else if (page == SkillsPage)
        fitted(c, skills.hint(), x, y, 16, room, muted);
    else
        fitted(c, "Drag to move · Ctrl+click to select multiple · Shift+click to transfer · Right-click for options", x, y, 16, room, muted);
}
// What is being carried by the mouse, and whether it may be dropped here.
void Inventory::drawDrag(Simulation &game, const Canvas &c, float scale) {
    const Items &items = game.items;
    Carrier &me = game.carrier;
    ItemId first = pressedQuick >= 0 ? me.quick[pressedQuick] : selection.items.empty() ? 0 : selection.items[0];
    const Item *item = items.get(first);
    if (!item)
        return;
    const char *why = nullptr, *text = itemTypes[item->type].name;
    char line[160];
    if (pressedQuick >= 0)
        snprintf(line, sizeof line, "%s%s", text, targetQuick >= 0 ? "" : ": remove shortcut");
    else {
        bool half = mouse.shift && item->count > 1 && selection.items.size() == 1 && !selection.part(first);
        int count = half ? (item->count + 1) / 2 : unitsOf(items, first);
        if (selection.items.size() > 1)
            snprintf(line, sizeof line, "%d items", int(selection.items.size()));
        else if (item->count > 1)
            snprintf(line, sizeof line, "%s x%d", text, count ? count : item->count);
        else
            snprintf(line, sizeof line, "%s", text);
        if (targetQuick >= 0)
            why = items.onBody(item->place, me.who) ? nullptr : "pick it up first";
        else if (target.kind && !sameContainer(target, item->place))
            why = me.refuse(items, game.world, {first, count, target});
    }
    size_t n = strlen(line);
    if (why)
        snprintf(line + n, sizeof line - n, ": %s", why);
    float w = c.width(line, 17) + 46, x = mouse.at.x + 14, y = mouse.at.y + 12;
    if (x + w > GetScreenWidth() / scale)
        x = std::max(0.f, mouse.at.x - w - 14);
    if (y + 27 > GetScreenHeight() / scale)
        y = std::max(0.f, mouse.at.y - 39);
    DrawRectangleRec({x, y, w, 27}, {8, 8, 8, 240});
    DrawRectangleLinesEx({x, y, w, 27}, c.line, why ? warning : c.accent);
    drawIcon(item->type, x + 7, y + 2, 23);
    c.label(line, x + 36, y + 5, 17, why ? warning : paper);
}
void Inventory::drawQuick(Simulation &game, const Canvas &c, const Options &o, float width, bool panelDrag) {
    const Items &items = game.items;
    Carrier &me = game.carrier;
    const Items::Grip hands = items.grip(me.who);
    const float scale = GetScreenWidth() / width, k = quickSizes[o.quickSize], alpha = o.quickOpacity * .01f;
    const unsigned shown = quickShown(o, game, dragging || panelDrag);
    float y = GetScreenHeight() / scale - quickH * k - 8;
    for (int i = 0; i < Carrier::quickSlots; i++) {
        if (!(shown >> i & 1))
            continue;
        const Rectangle r = quickPlace(i, scale, o, shown);
        y = r.y;
        ItemId id = items.get(me.quick[i]) ? me.quick[i] : 0;
        bool over = open && c.hover(r.x, r.y, r.width, r.height), held = id && (id == hands.main || id == hands.off);
        DrawRectangleRec(r, {0, 0, 0, (unsigned char)((id || open ? 130 : 60) * alpha)});
        DrawRectangleLinesEx(r, c.line, held || over ? Fade(c.accent, alpha) : Fade(WHITE, (id ? .35f : .18f) * alpha));
        c.label(quickLabel(i), r.x + 7 * k, r.y + 9 * k, 16 * k, Fade(held ? c.accent : faint, alpha));
        if (id) {
            drawIcon(items.get(id)->type, r.x + 18 * k, r.y + 5 * k, 26 * k, alpha);
            fitted(c, items.type(id).name, r.x + 48 * k, r.y + 9 * k, 16 * k, r.width - 52 * k,
                   Fade(held ? WHITE : muted, alpha));
        }
        if (id && !me.orders().empty() && me.orders().front().item == id)
            DrawRectangleRec({r.x, r.y + r.height - 3, r.width * me.progress(), 3}, Fade(c.accent, alpha));
        if (over) {
            targetQuick = i;
            hovered = id;
            if (c.click && id)
                pressedQuick = i, grabbed = mouse.at;
            if (mouse.menu)
                me.assign(items, i, 0);
        }
    }
    // With the window closed, a failed shortcut still explains itself.
    if (!open && me.noticeTime > 0)
        c.centered(me.notice.c_str(), width / 2, y - 26, 17, Fade(warning, std::min(1.f, me.noticeTime)));
}
// Like the tabs of a browser, on top of the window.
void Inventory::drawTabs(const Canvas &c, const Options &o, Rectangle win) {
    constexpr const char *names[Pages] = {"Inventory", "Health", "Skills"};
    const int keys[Pages] = {o.keyInventory, o.keyHealth, o.keySkills};
    for (int i = 0; i < Pages; i++) {
        const Rectangle r{win.x + i * tabW, win.y - tabH, tabW - 3, tabH};
        const bool active = page == i, over = !dragging && c.hover(r.x, r.y, r.width, r.height);
        DrawRectangleRec(r, active ? Color{16, 16, 16, 245} : Color{0, 0, 0, (unsigned char)(over ? 230 : 190)});
        DrawRectangleRec({r.x, r.y, c.line, r.height}, edge);
        DrawRectangleRec({r.x + r.width - c.line, r.y, c.line, r.height}, edge);
        DrawRectangleRec({r.x, r.y, r.width, active ? 2 : c.line}, active ? c.accent : edge);
        c.label(names[i], r.x + 14, r.y + 6, 18, active || over ? paper : muted);
        rightLabel(c, keyName(keys[i]), r.x + r.width - 12, r.y + 8, 14, faint);
        if (over && c.click && !active)
            toggle(Page(i)), inside = true;
    }
}
// Weight and search.
void Inventory::drawItemsHead(const Canvas &c, Rectangle win) {
    const float right = win.x + win.width, part = weight / Items::carryLimit;
    const char *load = TextFormat("%s of %s kg", number(weight, 1), number(Items::carryLimit, 0));
    c.label(load, win.x + 160, win.y + 10, 18, part > .95f ? warning : paper);
    bar(win.x + 290, win.y + 19, 150, part);
    Rectangle box{right - 300, win.y + 6, 240, 28};
    const bool overBox = c.hover(box.x, box.y, box.width, box.height);
    DrawRectangleRec(box, {0, 0, 0, 160});
    DrawRectangleLinesEx(box, c.line, typing ? c.accent : overBox ? muted : edge);
    const bool clear = search.text[0] && c.hover(box.x + box.width - 26, box.y, 26, box.height);
    search.draw(c, {box.x + 4, box.y, box.width - 30, box.height}, 17, typing, "Search items", paper, faint);
    if (search.text[0])
        c.label("x", box.x + box.width - 18, box.y + 4, 17, clear ? c.accent : muted);
    if (c.click && inside)
        typing = overBox && !clear;
    if (c.click && clear)
        search.clear(), dirty = true;
}
void Inventory::draw(Simulation &game, Avatar &avatar, const Anatomy &anatomy, Options &o, Font font, bool panelDrag) {
    if (open && page == ItemsPage)
        portrait.refresh(avatar, game);
    float w = GetScreenWidth(), h = GetScreenHeight(), scale = canvasScale(o), width = w / scale;
    int *unused = nullptr;
    const bool taken = menu.item || health.asking(); // An open menu takes the click.
    Canvas c{font, mouse.at, mouse.pressed && !taken, taken, unused, std::max(1.f, 1 / scale), accentOf(o)};
    BeginMode2D({{0, 0}, {0, 0}, 0, scale});
    hovered = 0, hoveredUnit = 0;
    targetQuick = -1;
    touched = 0;
    target = open && !inside ? floorPlace : Place{}; // Dropping on the scenery.
    if (open) {
        rebuild(game);
        Rectangle win{float(o.inventoryX), float(o.inventoryY), float(o.inventoryW), float(o.inventoryH)};
        float right = win.x + win.width;
        DrawRectangleRec(win, {0, 0, 0, (unsigned char)(o.inventoryOpacity * 255 / 100)});
        DrawRectangleRec({win.x, win.y, win.width, headH}, {16, 16, 16, 235});
        drawTabs(c, o, win);
        c.label(page == ItemsPage ? "INVENTORY" : page == BodyPage ? "HEALTH" : "SKILLS", win.x + 14, win.y + 9, 21, paper);
        const bool overX = c.hover(right - 42, win.y + 4, 34, 32);
        const bool overSearch = page == ItemsPage && c.hover(right - 300, win.y + 6, 240, 28);
        if (page == ItemsPage)
            drawItemsHead(c, win);
        if (c.click && !overX && !overSearch && c.hover(win.x, win.y, win.width, headH)) {
            moving = true;
            grabbed = {mouse.at.x - win.x, mouse.at.y - win.y};
        }
        Color cross = overX ? c.accent : muted;
        DrawLineEx({right - 32, win.y + 13}, {right - 18, win.y + 27}, 2, cross);
        DrawLineEx({right - 18, win.y + 13}, {right - 32, win.y + 27}, 2, cross);
        Vector2 end{right, win.y + win.height};
        bool overCorner = c.hover(end.x - 18, end.y - 18, 18, 18);
        if (overCorner && c.click) {
            sizing = true;
            grabbed = {end.x - mouse.at.x, end.y - mouse.at.y};
            c.click = false;
        }
        float top = win.y + headH + 4, tall = win.height - headH - footH - 8, half = (win.width - wornW - 14) / 2;
        if (page == BodyPage) {
            const float items = std::clamp(win.width * .24f, 236.f, 380.f), body = win.width - items - 14;
            health.draw(game, c, anatomy, mouse, {win.x + 4, top, body, tall}, scale, o, changed);
            drawHealing(game, c, o, {win.x + body + 10, top, items, tall}, scale);
            DrawRectangleRec({win.x + body + 6, top, c.line, tall}, edge);
        } else if (page == SkillsPage)
            skills.draw(game.skills, c, mouse, {win.x + 8, top, win.width - 14, tall}, scale);
        else {
            const float line = top + filterH - 4; // The three columns start below the tabs.
            DrawRectangleRec({win.x, line, win.width, c.line}, edge);
            top += filterH, tall -= filterH;
            drawWorn(game, c, {win.x + 4, top, wornW - 8, tall});
            drawPanel(game, c, panels[0], {win.x + wornW + 4, top, half, tall}, scale);
            drawPanel(game, c, panels[1], {win.x + wornW + half + 10, top, half, tall}, scale);
            drawWornTabs(c, {win.x + 4, line - 32, wornW - 8, 32});
            drawFilters(c, panels[0], {win.x + wornW + 4, line - 32, half, 32}, scale); // Name boxes go over the lists.
            drawFilters(c, panels[1], {win.x + wornW + half + 10, line - 32, half, 32}, scale);
            DrawRectangleRec({win.x + wornW, top, c.line, tall}, edge);
            DrawRectangleRec({win.x + wornW + half + 7, win.y + headH, c.line, tall + filterH + 4}, edge);
        }
        float foot = win.y + win.height - footH;
        DrawRectangleRec({win.x, foot, win.width, c.line}, edge);
        drawFooter(game, c, {win.x, foot, win.width, footH});
        for (int i = 0; i < 3; i++)
            DrawLineEx({end.x - 5 - i * 4.f, end.y - 3}, {end.x - 3, end.y - 5 - i * 4.f}, 1, overCorner || sizing ? c.accent : faint);
        DrawRectangleLinesEx(win, c.line, edge);
        if (overX && c.click)
            toggle(page);
    }
    drawQuick(game, c, o, width, panelDrag);
    if (open && menu.item) {
        const size_t before = game.carrier.orders().size();
        menu.draw(game, c, mouse, scale);
        if (game.carrier.orders().size() > before)
            selection.forgetParts();
    }
    if (open && taken)
        health.drawMenu(game.health, c, mouse, scale);
    if (open && dragging)
        drawDrag(game, c, scale);
    if (open && mouse.released)
        release(game);
    EndMode2D();
}
