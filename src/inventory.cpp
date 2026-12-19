#include "inventory.h"
#include "canvas.h"
#include <cstring>

namespace {
constexpr float rowH = 25, titleH = 34, headH = 40, footH = 44, wornW = 262, quickH = 36, quickW = 132;
constexpr Color tones[Categories] = {{196, 92, 70, 255}, {214, 222, 222, 255}, {222, 160, 60, 255}, {150, 162, 176, 255},
                                     {190, 70, 64, 255}, {164, 122, 80, 255}, {96, 128, 176, 255}, {112, 146, 92, 255}};
constexpr Color warning = {232, 84, 70, 255};
const Place bodyPlace{Place::Body, 0, 0, 0, 0}, nearbyPlace{Place::Nearby, 0, 0, 0, 0}, floorPlace{Place::Floor, 0, 0, 0, 0};
const char *const slotWhere[Slots] = {"nas mãos", "cabeça", "tronco", "casaco", "pernas", "pés", "costas", "ombro", "cinto", "cintura"};

bool sameContainer(const Place &a, const Place &b) { return a.kind == b.kind && (a.kind == Place::Floor || a.same(b)); }
uint64_t foldKey(const Place &p) { return uint64_t(p.kind) << 32 | p.id; }
const char *number(float v, int digits) {
    char text[32];
    snprintf(text, sizeof text, "%.*f", digits, v);
    if (char *dot = strchr(text, '.'))
        *dot = ',';
    return TextFormat("%s", text);
}
// Small things need more digits: one nail weighs 4 g.
const char *amount(float v) { return number(v, v < .0095f ? 3 : v < 99.95f ? 2 : 1); }
// Lower case without accents, for the search. Only Latin-1 letters appear in the names.
void fold(const char *in, char *out, size_t size) {
    static const char plain[] = "aaaaaaaceeeeiiiidnooooo/ouuuuypsaaaaaaaceeeeiiiidnooooo/ouuuuypy";
    size_t n = 0;
    while (*in && n + 1 < size) {
        unsigned char c = *in++;
        if (c == 0xC3 && *in)
            out[n++] = plain[(unsigned char)(*in++) & 0x3f];
        else
            out[n++] = char(c >= 'A' && c <= 'Z' ? c + 32 : c);
    }
    out[n] = 0;
}
void clip(Rectangle r, float scale) {
    BeginScissorMode(int(r.x * scale), int(r.y * scale), int(ceilf(r.width * scale)), int(ceilf(r.height * scale)));
}
// Cuts the text with dots when it does not fit.
void fitted(const Canvas &c, const char *text, float x, float y, float size, float width, Color color) {
    if (c.width(text, size) <= width) {
        c.label(text, x, y, size, color);
        return;
    }
    char cut[96];
    snprintf(cut, sizeof cut - 4, "%s", text);
    size_t n = strlen(cut);
    do {
        do
            n--;
        while (n && (cut[n] & 0xC0) == 0x80); // Never half a letter.
        strcpy(cut + n, "...");
    } while (n > 1 && c.width(cut, size) > width);
    c.label(cut, x, y, size, color);
}
void rightLabel(const Canvas &c, const char *text, float right, float y, float size, Color color) {
    c.label(text, right - c.width(text, size), y, size, color);
}
void bar(float x, float y, float w, float part) {
    DrawRectangleRec({x, y, w, 4}, edge);
    DrawRectangleRec({x, y, w * std::clamp(part, 0.f, 1.f), 4}, part > .95f ? warning : part > .75f ? Color{222, 160, 60, 255} : muted);
}
void star(float x, float y, Color color) {
    for (int i = 0; i < 5; i++) { // Five thin triangles.
        float a = i * 72 * DEG2RAD, b = a + 144 * DEG2RAD;
        DrawLineEx({x + sinf(a) * 5.5f, y - cosf(a) * 5.5f}, {x + sinf(b) * 5.5f, y - cosf(b) * 5.5f}, 1.4f, color);
    }
}
struct Columns { // Right edges of the numbers.
    float count, kg, litres, name;
    explicit Columns(Rectangle a) {
        litres = a.x + a.width - 14;
        kg = litres - 56;
        count = kg - 58;
        name = count - 44 - (a.x + 24);
    }
};
} // namespace

bool Inventory::matches(const ItemType &t) const {
    if (!wanted[0])
        return true;
    char name[96];
    fold(t.name, name, sizeof name);
    if (strstr(name, wanted))
        return true;
    fold(categoryNames[t.category], name, sizeof name);
    return strstr(name, wanted);
}
bool Inventory::chosen(ItemId id) const { return std::find(selection.begin(), selection.end(), id) != selection.end(); }

void Inventory::section(const Simulation &game, Panel &panel, Place place, const char *name, const char *where,
                        float capacity, int opening) {
    const Items &items = game.items;
    scratch.clear();
    float kg = 0, litres = 0;
    items.each([&](ItemId id, const Item &item) {
        if (!sameContainer(item.place, place))
            return;
        if (place.kind == Place::Floor && !game.carrier.reaches(items, game.world, item.place))
            return;
        kg += items.kg(id);
        litres += items.litres(id);
        if (matches(itemTypes[item.type]))
            scratch.push_back(id);
    });
    if (wanted[0] && scratch.empty())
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
    bool closed = !wanted[0] && std::find(folded.begin(), folded.end(), foldKey(place)) != folded.end();
    panel.lines.push_back({true, 0, place, name, where, kg, litres, capacity, opening, int(scratch.size()), closed});
    if (!closed)
        for (ItemId id : scratch)
            panel.lines.push_back({false, id, place, items.type(id).name, "", items.kg(id), items.litres(id), 0, 0, items.get(id)->count, false});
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
    for (Slot slot : {Back, Pouch, Belt, Coat, Legs, Hands, Cap, Torso, Feet, Shoulder})
        bags(game, panels[0], Place::worn(slot, me.who), slotWhere[slot]);
    constexpr float r = Carrier::furnitureReach;
    game.world.visit({me.x - r, me.z - r, me.x + r, me.z + r}, [&](ObjectId id, const Fixture &f) {
        Place p = Place::furniture(id);
        Storage s = Carrier::storage(game.world, p);
        if (!s.litres || !me.reaches(items, game.world, p))
            return;
        section(game, panels[1], p, catalog[f.piece - 1].title, "", s.litres, s.opening);
        bags(game, panels[1], p, catalog[f.piece - 1].title);
    });
    section(game, panels[1], floorPlace, "Chão", "", 0, 0);
    bags(game, panels[1], floorPlace, "no chão");
    auto gone = [&](ItemId id) {
        return !items.get(id) || !me.reaches(items, game.world, items.get(id)->place);
    };
    selection.erase(std::remove_if(selection.begin(), selection.end(), gone), selection.end());
    if (menuItem && gone(menuItem))
        menuItem = 0;
    if (pressed && gone(pressed))
        pressed = 0, dragging = false;
}
void Inventory::send(Simulation &game, Place to, bool half) {
    // Places on the body take one item.
    size_t n = to.kind == Place::Worn ? std::min<size_t>(1, selection.size()) : selection.size();
    for (size_t i = 0; i < n; i++)
        if (const Item *item = game.items.get(selection[i]))
            game.carrier.order({selection[i], half && item->count > 1 ? (item->count + 1) / 2 : 0, to});
}
void Inventory::quickMove(Simulation &game, ItemId id) {
    game.carrier.order({id, 0, game.items.onBody(game.items.get(id)->place, game.carrier.who) ? nearbyPlace : bodyPlace});
}
// Mouse button down on an item, in any list.
void Inventory::press(Simulation &game, ItemId id) {
    double now = GetTime();
    if (mouse.shift && !mouse.ctrl) {
        if (chosen(id) && selection.size() > 1)
            for (ItemId each : selection)
                quickMove(game, each);
        else
            quickMove(game, id);
        selection.clear();
        return;
    }
    if (!mouse.ctrl && lastClick == id && now - clickTime < .4) {
        lastClick = 0;
        quickMove(game, id);
        return;
    }
    lastClick = mouse.ctrl ? 0 : id;
    clickTime = now;
    pressed = id;
    grabbed = mouse.at;
    // A selected item may start a drag, so it only leaves the selection on release.
    pressedCtrl = mouse.ctrl && chosen(id);
    if (!chosen(id)) {
        if (!mouse.ctrl)
            selection.clear();
        selection.push_back(id);
    }
}
void Inventory::release(Simulation &game) {
    Carrier &me = game.carrier;
    if (dragging && pressedQuick >= 0)
        me.assign(game.items, targetQuick >= 0 ? targetQuick : pressedQuick, targetQuick >= 0 ? me.quick[pressedQuick] : 0);
    else if (dragging && targetQuick >= 0)
        me.assign(game.items, targetQuick, selection.empty() ? 0 : selection[0]);
    else if (dragging && target.kind)
        send(game, target, mouse.shift);
    else if (!dragging && pressed) {
        if (pressedCtrl)
            selection.erase(std::remove(selection.begin(), selection.end(), pressed), selection.end());
        else if (!mouse.ctrl)
            selection.assign(1, pressed);
    }
    if (dragging)
        lastClick = 0;
    pressed = 0, pressedQuick = -1;
    dragging = false;
}
bool Inventory::escape() {
    if (!open)
        return false;
    if (menuItem || dragging)
        menuItem = pressed = 0, pressedQuick = -1, dragging = false;
    else if (typing)
        typing = false;
    else
        open = false;
    return true;
}
bool Inventory::input(Simulation &game, Options &o, const Pointer &pointer, bool keyboard) {
    float w = GetScreenWidth(), h = GetScreenHeight(), scale = std::max(.01f, std::min(w / 1280, h / 720));
    float width = w / scale, height = h / scale;
    mouse = pointer;
    mouse.at = {pointer.at.x / scale, pointer.at.y / scale};
    bool was = open, save = false;
    // Letters go to the search while it is active. Other keys still close the window.
    if (keyboard && IsKeyPressed(o.keyInventory) && (!typing || o.keyInventory >= 256)) {
        open = !open;
        dirty = true;
    } else if (keyboard && typing) {
        bool edited = false;
        size_t n = strlen(search);
        for (int key; (key = GetCharPressed());) {
            int bytes = 0;
            const char *utf = CodepointToUTF8(key, &bytes);
            if (key >= 32 && key < 256 && n + bytes < sizeof search) {
                memcpy(search + n, utf, bytes);
                search[n += bytes] = 0;
                edited = true;
            }
        }
        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && n) {
            do
                n--;
            while (n && (search[n] & 0xC0) == 0x80);
            search[n] = 0;
            edited = true;
        }
        if (IsKeyPressed(KEY_ENTER))
            typing = false;
        if (edited) {
            fold(search, wanted, sizeof wanted);
            dirty = true;
        }
    } else if (keyboard)
        for (int i = 0; i < Carrier::quickSlots; i++)
            if (IsKeyPressed(KEY_ONE + i)) { // Over an item it creates the shortcut.
                if (open && hovered)
                    game.carrier.assign(game.items, i, hovered);
                else
                    game.carrier.use(game.items, i);
            }
    if (!open) {
        if (was) {
            typing = dragging = inside = false;
            menuItem = pressed = hovered = 0;
            pressedQuick = -1;
            selection.clear();
            save = moving || sizing;
            moving = sizing = false;
        }
        return save;
    }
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
    o.inventoryH = std::clamp(o.inventoryH, 380, 720);
    o.inventoryX = std::clamp(o.inventoryX, 0, std::max(0, int(width) - o.inventoryW));
    o.inventoryY = std::clamp(o.inventoryY, 0, std::max(0, int(height) - o.inventoryH));
    Rectangle window{float(o.inventoryX), float(o.inventoryY), float(o.inventoryW), float(o.inventoryH)};
    Rectangle quick{(width - quickW * Carrier::quickSlots) / 2, height - quickH - 8, quickW * Carrier::quickSlots, quickH};
    inside = CheckCollisionPointRec(mouse.at, window) || CheckCollisionPointRec(mouse.at, quick);
    if (mouse.pressed && !inside)
        typing = false, selection.clear();
    if ((pressed || pressedQuick >= 0) && mouse.down && hypotf(mouse.at.x - grabbed.x, mouse.at.y - grabbed.y) > 5)
        dragging = true;
    return save;
}
// Clothes, equipment and shortcuts. Everything here is also a place to drop items on.
void Inventory::drawWorn(Simulation &game, const Canvas &c, Rectangle a) {
    const Items &items = game.items;
    Carrier &me = game.carrier;
    float step = std::min(rowH + 2, (a.height - 60) / (Slots + Carrier::quickSlots)), y = a.y;
    auto row = [&](const char *left, ItemId id, bool quick, int index) {
        Rectangle r{a.x, y, a.width, step - 1};
        bool over = c.hover(r.x, r.y, r.width, r.height);
        if (chosen(id) && id)
            DrawRectangleRec(r, Fade(accent, .25f));
        else if (over)
            DrawRectangleRec(r, Fade(WHITE, dragging ? .16f : .07f));
        float ty = y + (step - 18) / 2;
        c.label(left, r.x + 8, ty, 16, muted);
        if (id) {
            const ItemType &t = items.type(id);
            DrawRectangleRec({r.x + 78, y + 5, 4, step - 11}, tones[t.category]);
            fitted(c, t.name, r.x + 89, ty, 17, r.width - 94, paper);
        } else
            c.label("-", r.x + 89, ty, 17, faint);
        if (over) {
            hovered = id;
            if (quick)
                targetQuick = index;
            else
                target = Place::worn(Slot(index), me.who);
            if (c.click && quick && id)
                pressedQuick = index, grabbed = mouse.at;
            else if (c.click && id)
                press(game, id);
            if (mouse.menu && quick)
                me.assign(items, index, 0);
            else if (mouse.menu && id)
                menuItem = id, menuAt = mouse.at;
        }
        y += step;
    };
    c.label("VOCÊ", a.x + 8, y + 3, 16, accent);
    y += 26;
    for (Slot slot : {Hands, Cap, Torso, Coat, Legs, Feet, Back, Shoulder, Belt, Pouch})
        row(slotNames[slot], items.worn(slot, me.who), false, slot);
    y += 6;
    c.label("BARRA RÁPIDA", a.x + 8, y + 3, 16, accent);
    y += 26;
    for (int i = 0; i < Carrier::quickSlots; i++)
        row(TextFormat("Tecla %d", i + 1), items.get(me.quick[i]) ? me.quick[i] : 0, true, i);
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
    } heads[] = {{mine ? "VOCÊ CARREGA" : "PERTO DE VOCÊ", ByKind, a.x + 8, c.width(mine ? "VOCÊ CARREGA" : "PERTO DE VOCÊ", 16)},
                 {"Nome", ByName, a.x + 150, 40}, {"Qtd", ByCount, col.count - 26, 26}, {"kg", ByKg, col.kg - 18, 18},
                 {"L", ByLitres, col.litres - 9, 9}};
    for (auto &head : heads) {
        bool title = &head == heads, over = c.hover(head.x - 5, a.y, head.w + 10, 22);
        c.label(head.name, head.x, a.y + 3, 16, title ? accent : over ? WHITE : sort == head.sort ? paper : muted);
        if (!title && sort == head.sort)
            DrawRectangleRec({head.x, a.y + 21, head.w, 1}, accent);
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
        target = mine ? bodyPlace : floorPlace;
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
                DrawTriangle({mx - 3, my - 5}, {mx - 3, my + 5}, {mx + 5, my}, accent);
            else
                DrawTriangle({mx - 5, my - 3}, {mx, my + 5}, {mx + 5, my - 3}, accent);
            float nameW = std::min(c.width(l.name, 18), 190.f);
            fitted(c, l.name, r.x + 24, r.y + 5, 18, 190, paper);
            const char *extra = l.folded ? TextFormat("%s%s%d %s", l.where, l.where[0] ? " · " : "", l.count, l.count == 1 ? "item" : "itens") : l.where;
            float room = col.kg - 80 - (r.x + 34 + nameW);
            if (room > 34)
                fitted(c, extra, r.x + 34 + nameW, r.y + 7, 15, room, muted);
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
        if (chosen(l.item))
            DrawRectangleRec(r, Fade(accent, .25f));
        else if (over && !dragging)
            DrawRectangleRec(r, Fade(WHITE, .07f));
        if (waiting && queue.front().item == l.item)
            DrawRectangleRec({r.x, r.y + r.height - 3, r.width * game.carrier.progress(), 3}, accent);
        Color ink = waiting ? muted : paper;
        DrawRectangleRec({r.x + 10, r.y + 5, 4, r.height - 10}, tones[t.category]);
        float space = col.name - (item->favorite ? 18 : 0), nameW = std::min(space, c.width(t.name, 17));
        fitted(c, t.name, r.x + 24, r.y + 3, 17, space, ink);
        if (item->favorite)
            star(r.x + 34 + nameW, r.y + 12, accent);
        for (int i = 0; i < Carrier::quickSlots; i++) // The number of its shortcut.
            if (game.carrier.quick[i] == l.item)
                c.label(TextFormat("%d", i + 1), r.x + 1, r.y + 5, 14, accent);
        if (item->count > 1)
            rightLabel(c, TextFormat("%d", item->count), col.count, r.y + 3, 17, ink);
        rightLabel(c, amount(l.kg), col.kg, r.y + 3, 17, muted);
        rightLabel(c, amount(l.litres), col.litres, r.y + 3, 17, muted);
        if (over) {
            hovered = l.item;
            if (c.click)
                press(game, l.item);
            if (mouse.menu) {
                menuItem = l.item, menuAt = mouse.at;
                if (!chosen(l.item))
                    selection.assign(1, l.item);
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
        if (c.button("Cancelar", right - 110, a.y + 5, 110))
            me.cancel();
        right -= 120;
    } else {
        if (c.button("Pegar tudo", right - 120, a.y + 5, 120))
            for (const Line &l : panels[1].lines)
                if (!l.title && !items.get(l.item)->favorite)
                    me.order({l.item, 0, bodyPlace});
        // What I carry goes to the furniture nearby that already has the same item.
        if (c.button("Guardar iguais", right - 280, a.y + 5, 150))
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
        fitted(c, TextFormat("Movendo: %s%s", items.type(queue.front().item).name,
                             queue.size() > 1 ? TextFormat(" · mais %d na fila", int(queue.size()) - 1) : ""), x, y, 18, room, accent);
    else if (selection.size() > 1) {
        float kg = 0, litres = 0;
        for (ItemId id : selection)
            if (items.get(id))
                kg += items.kg(id), litres += items.litres(id);
        fitted(c, TextFormat("%d selecionados · %s kg · %s L", int(selection.size()), amount(kg), amount(litres)), x, y, 18, room, paper);
    } else if (const Item *item = items.get(hovered)) {
        const ItemType &t = itemTypes[item->type];
        fitted(c, TextFormat("%s · %s · %s kg · %s L · %d cm%s", t.name, categoryNames[t.category], amount(items.kg(hovered)), amount(items.litres(hovered)),
                             t.length, t.capacity ? TextFormat(" · aceita até %d cm", t.opening) : ""), x, y, 18, room, muted);
    } else
        fitted(c, "Arraste para mover · Ctrl+clique seleciona vários · Shift+clique passa para o outro lado · Botão direito: opções", x, y, 16, room, muted);
}
void Inventory::drawMenu(Simulation &game, const Canvas &c) {
    Items &items = game.items;
    Carrier &me = game.carrier;
    const Item item = *items.get(menuItem);
    const ItemType &t = itemTypes[item.type];
    bool mine = items.onBody(item.place, me.who), worn = item.place.kind == Place::Worn && item.place.slot != Hands;
    bool many = selection.size() > 1 && chosen(menuItem);
    enum { Wear, Hold, Other, Half, One, Drop, Quick, Star, Count };
    const char *names[Count] = {};
    if (!many) {
        if (t.wear != NoSlot && !worn)
            names[Wear] = t.category == Clothing ? "Vestir" : "Equipar";
        if (!item.place.same(Place::worn(Hands, me.who)))
            names[Hold] = "Segurar nas mãos";
        if (item.count > 1)
            names[Half] = mine ? "Guardar metade perto" : "Pegar metade", names[One] = mine ? "Guardar 1 perto" : "Pegar 1";
        if (mine)
            names[Quick] = "Pôr na barra rápida";
    }
    names[Other] = mine ? (worn ? "Tirar e guardar com você" : "Guardar perto") : "Pegar";
    if (item.place.kind != Place::Floor)
        names[Drop] = "Largar no chão";
    names[Star] = item.favorite ? "Tirar dos favoritos" : "Favoritar (fica fora das ações em grupo)";
    int n = 0;
    float w = 0;
    for (auto name : names)
        if (name)
            n++, w = std::max(w, c.width(name, 17) + 28);
    Vector2 corner = {GetScreenWidth() / float(std::min(GetScreenWidth() / 1280.f, GetScreenHeight() / 720.f)), 720};
    float x = std::min(menuAt.x, corner.x - w - 4), y = std::min(menuAt.y, corner.y - n * 28.f - 4);
    DrawRectangleRec({x, y, w, n * 28.f}, {8, 8, 8, 250});
    for (int i = 0, k = 0; i < Count; i++) {
        if (!names[i])
            continue;
        Rectangle r{x, y + k++ * 28, w, 28};
        bool over = CheckCollisionPointRec(mouse.at, r);
        if (over)
            DrawRectangleRec(r, accent);
        c.label(names[i], r.x + 12, r.y + 5, 17, over ? BLACK : paper);
        if (!over || !mouse.pressed)
            continue;
        if (!many)
            selection.assign(1, menuItem);
        Place away = mine ? nearbyPlace : bodyPlace;
        int free = 0;
        while (free < Carrier::quickSlots - 1 && items.get(me.quick[free]))
            free++;
        switch (i) {
        case Wear: send(game, Place::worn(t.wear, me.who), false); break;
        case Hold: send(game, Place::worn(Hands, me.who), false); break;
        case Other: send(game, worn ? bodyPlace : away, false); break;
        case Half: send(game, away, true); break;
        case One: me.order({menuItem, 1, away}); break;
        case Drop: send(game, floorPlace, false); break;
        case Quick: me.assign(items, free, menuItem); break;
        case Star:
            for (ItemId id : selection)
                items.favorite(id, !item.favorite);
        }
    }
    DrawRectangleLinesEx({x, y, w, n * 28.f}, 1, faint);
    if (mouse.pressed)
        menuItem = 0;
}
// What is being carried by the mouse, and whether it may be dropped here.
void Inventory::drawDrag(Simulation &game, const Canvas &c) {
    const Items &items = game.items;
    Carrier &me = game.carrier;
    ItemId first = pressedQuick >= 0 ? me.quick[pressedQuick] : selection.empty() ? 0 : selection[0];
    const Item *item = items.get(first);
    if (!item)
        return;
    const char *why = nullptr, *text = itemTypes[item->type].name;
    char line[160];
    if (pressedQuick >= 0)
        snprintf(line, sizeof line, "%s%s", text, targetQuick >= 0 ? "" : ": tirar o atalho");
    else {
        bool half = mouse.shift && item->count > 1 && selection.size() == 1;
        int count = half ? (item->count + 1) / 2 : 0;
        if (selection.size() > 1)
            snprintf(line, sizeof line, "%d itens", int(selection.size()));
        else if (item->count > 1)
            snprintf(line, sizeof line, "%s x%d", text, count ? count : item->count);
        else
            snprintf(line, sizeof line, "%s", text);
        if (targetQuick >= 0)
            why = items.onBody(item->place, me.who) ? nullptr : "pegue antes";
        else if (target.kind && !sameContainer(target, item->place))
            why = me.refuse(items, game.world, {first, count, target});
    }
    size_t n = strlen(line);
    if (why)
        snprintf(line + n, sizeof line - n, ": %s", why);
    float w = c.width(line, 17) + 20, x = mouse.at.x + 14, y = mouse.at.y + 12;
    DrawRectangleRec({x, y, w, 27}, {8, 8, 8, 240});
    DrawRectangleLinesEx({x, y, w, 27}, 1, why ? warning : accent);
    c.label(line, x + 10, y + 5, 17, why ? warning : paper);
}
void Inventory::drawQuick(Simulation &game, const Canvas &c, float width) {
    const Items &items = game.items;
    Carrier &me = game.carrier;
    ItemId hands = items.worn(Hands, me.who);
    float x = (width - quickW * Carrier::quickSlots) / 2, y = GetScreenHeight() / (GetScreenWidth() / width) - quickH - 8;
    for (int i = 0; i < Carrier::quickSlots; i++, x += quickW) {
        Rectangle r{x + 2, y, quickW - 4, quickH};
        ItemId id = items.get(me.quick[i]) ? me.quick[i] : 0;
        bool over = open && c.hover(r.x, r.y, r.width, r.height), held = id && id == hands;
        DrawRectangleRec(r, {0, 0, 0, (unsigned char)(id || open ? 130 : 60)});
        DrawRectangleLinesEx(r, 1, held || over ? accent : Fade(WHITE, id ? .22f : .1f));
        c.label(TextFormat("%d", i + 1), r.x + 7, r.y + 9, 16, held ? accent : faint);
        if (id)
            fitted(c, items.type(id).name, r.x + 22, r.y + 9, 16, r.width - 27, held ? WHITE : muted);
        if (id && !me.orders().empty() && me.orders().front().item == id)
            DrawRectangleRec({r.x, r.y + r.height - 3, r.width * me.progress(), 3}, accent);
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
void Inventory::draw(Simulation &game, Options &o, Font font) {
    float w = GetScreenWidth(), h = GetScreenHeight(), scale = std::max(.01f, std::min(w / 1280, h / 720)), width = w / scale;
    int *unused = nullptr;
    // An open menu takes the click.
    Canvas c{font, mouse.at, mouse.pressed && !menuItem, menuItem != 0, unused};
    BeginMode2D({{0, 0}, {0, 0}, 0, scale});
    hovered = 0;
    targetQuick = -1;
    target = open && !inside ? floorPlace : Place{}; // Dropping on the scenery.
    if (open) {
        rebuild(game);
        Rectangle win{float(o.inventoryX), float(o.inventoryY), float(o.inventoryW), float(o.inventoryH)};
        float right = win.x + win.width;
        DrawRectangleRec(win, {0, 0, 0, (unsigned char)(o.inventoryOpacity * 255 / 100)});
        DrawRectangleRec({win.x, win.y, win.width, headH}, {16, 16, 16, 235});
        c.label("INVENTÁRIO", win.x + 14, win.y + 9, 21, paper);
        float part = weight / Items::carryLimit;
        const char *load = TextFormat("%s de %s kg", number(weight, 1), number(Items::carryLimit, 0));
        c.label(load, win.x + 160, win.y + 10, 18, part > .95f ? warning : paper);
        bar(win.x + 290, win.y + 19, 150, part);
        // Search and close.
        Rectangle box{right - 300, win.y + 6, 240, 28};
        bool overBox = c.hover(box.x, box.y, box.width, box.height), overX = c.hover(right - 42, win.y + 4, 34, 32);
        DrawRectangleRec(box, {0, 0, 0, 160});
        DrawRectangleLinesEx(box, 1, typing ? accent : overBox ? muted : edge);
        bool blink = typing && int(GetTime() * 2) % 2 == 0;
        if (search[0] || typing)
            c.label(TextFormat("%s%s", search, blink ? "|" : ""), box.x + 10, box.y + 5, 17, paper);
        else
            c.label("Procurar item", box.x + 10, box.y + 5, 17, faint);
        bool clear = search[0] && c.hover(box.x + box.width - 26, box.y, 26, box.height);
        if (search[0])
            c.label("x", box.x + box.width - 18, box.y + 4, 17, clear ? accent : muted);
        if (c.click && inside) {
            typing = overBox && !clear;
            if (clear)
                search[0] = wanted[0] = 0, dirty = true;
            else if (!overBox && !overX && c.hover(win.x, win.y, win.width, headH)) {
                moving = true;
                grabbed = {mouse.at.x - win.x, mouse.at.y - win.y};
            }
        }
        Color cross = overX ? accent : muted;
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
        drawWorn(game, c, {win.x + 4, top, wornW - 8, tall});
        drawPanel(game, c, panels[0], {win.x + wornW + 4, top, half, tall}, scale);
        drawPanel(game, c, panels[1], {win.x + wornW + half + 10, top, half, tall}, scale);
        DrawRectangleRec({win.x + wornW, top, 1, tall}, edge);
        DrawRectangleRec({win.x + wornW + half + 7, top, 1, tall}, edge);
        float foot = win.y + win.height - footH;
        DrawRectangleRec({win.x, foot, win.width, 1}, edge);
        drawFooter(game, c, {win.x, foot, win.width, footH});
        for (int i = 0; i < 3; i++)
            DrawLineEx({end.x - 5 - i * 4.f, end.y - 3}, {end.x - 3, end.y - 5 - i * 4.f}, 1, overCorner || sizing ? accent : faint);
        DrawRectangleLinesEx(win, 1, edge);
        if (overX && c.click)
            open = inside = typing = false;
    }
    drawQuick(game, c, width);
    if (open && menuItem)
        drawMenu(game, c);
    if (open && dragging)
        drawDrag(game, c);
    if (open && mouse.released)
        release(game);
    EndMode2D();
}
