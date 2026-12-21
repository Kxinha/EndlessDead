#include "icons.h"
#include "panels.h"
#include <cstring>

// Contents, selection and orders. The drawing is in panels_draw.cpp.
namespace {
constexpr float hideAfter = 2; // Seconds without the mouse.
} // namespace

ObjectId Panels::shown() const {
    const Side &s = sides[1];
    return on && s.visible && !s.collapsed && s.place.kind == Place::Furniture ? s.place.id : 0;
}
int Panels::around(ObjectId *out, int most) const {
    const Side &s = sides[1];
    int n = 0;
    if (on && s.visible && !s.collapsed && s.place.kind == Place::Nearby)
        for (const Button &b : s.buttons)
            if (b.place.kind == Place::Furniture && n < most)
                out[n++] = b.place.id;
    return n;
}
bool Panels::belongs(const Simulation &game, const Item &item, const Place &place) const {
    const uint32_t who = game.carrier.who;
    if (place.kind == Place::Nearby) // The tabs of everything.
        return !game.items.onBody(item.place, who) && game.carrier.reaches(game.items, game.world, item.place);
    if (place.kind == Place::Body && !place.slot)
        return game.items.onBody(item.place, who);
    if (place.kind == Place::Floor)
        return item.place.kind == Place::Floor && game.carrier.reaches(game.items, game.world, item.place);
    if (place.kind != Place::Body)
        return item.place.same(place);
    // The main container: what you wear and what is in the pockets of the clothes. Bags have their own.
    if (item.place.kind == Place::Worn)
        return item.place.id == who;
    const Item *bag = item.place.kind == Place::Inside ? game.items.get(item.place.id) : nullptr;
    return bag && bag->place.kind == Place::Worn && bag->place.id == who && !isBag(*bag, who);
}
void Panels::findButtons(const Simulation &game) {
    const Items &items = game.items;
    const Carrier &me = game.carrier;
    auto &mine = sides[0].buttons, &loot = sides[1].buttons;
    const bool alone = loot.size() <= 2;
    mine.clear(), loot.clear();
    mine.push_back({bodyPlace, "All", BodyIcon, weight, Items::carryLimit});
    mine.push_back({Place::pockets(), "Inventory", BodyIcon, weight, Items::carryLimit});
    loot.push_back({nearbyPlace, "Everything in reach", FloorIcon, 0, 0});
    auto bag = [&](std::vector<Button> &list, ItemId id, const Item &item) {
        const ItemType &t = itemTypes[item.type];
        list.push_back({Place::inside(id), t.name, item.type, items.held(Place::inside(id)), t.capacity});
    };
    float onFloor = 0;
    items.each([&](ItemId id, const Item &item) {
        if (isBag(item, me.who))
            bag(mine, id, item);
        else if (belongs(game, item, floorPlace)) {
            onFloor += items.kg(id);
            if (itemTypes[item.type].capacity)
                bag(loot, id, item);
        }
    });
    constexpr float r = Carrier::furnitureReach;
    game.world.visit({me.x - r, me.z - r, me.x + r, me.z + r}, [&](ObjectId id, const Fixture &f) {
        Place p = Place::furniture(id);
        Storage s = Carrier::storage(game.world, p);
        if (s.litres && me.reaches(items, game.world, p))
            loot.push_back({p, catalog[f.piece - 1].title, FurnitureIcon, items.held(p), s.litres});
    });
    loot.push_back({floorPlace, "Ground", FloorIcon, onFloor, 0});
    items.each([&](ItemId id, const Item &item) { // Kilograms of everything around, counted once.
        if ((item.place.kind == Place::Floor || item.place.kind == Place::Furniture) && belongs(game, item, nearbyPlace))
            loot[0].litres += items.kg(id);
    });
    // Turning to a container shows it, as long as nothing is being done with the mouse.
    const int angle = int(lroundf(me.angle / (pi / 4))) & 7;
    const Button *faced = nullptr;
    if (angle != seenAngle && drag == Nothing && !menu.item) {
        float ax = me.x + sinf(me.angle) * .75f, az = me.z + cosf(me.angle) * .75f, best = .45f;
        for (const Button &b : loot) {
            if (b.place.kind == Place::Floor || b.place.kind == Place::Nearby)
                continue;
            Ground g{};
            if (b.place.kind == Place::Furniture)
                g = game.world.get(b.place.id).nearest(ax, az);
            else
                g = {items.get(b.place.id)->place.x, items.get(b.place.id)->place.z};
            float d = hypotf(g.x - ax, g.z - az);
            if (d < best)
                best = d, faced = &b;
        }
    }
    seenAngle = angle;
    for (Side &s : sides) {
        int at = -1;
        for (size_t i = 0; i < s.buttons.size(); i++)
            if (s.buttons[i].place.same(s.place))
                at = int(i);
        if (&s == &sides[1] && alone && loot.size() > 2)
            at = 0;
        if (&s == &sides[1] && faced)
            at = int(faced - loot.data());
        show(int(&s - sides), std::max(at, 0));
    }
}
void Panels::show(int side, int button) {
    Side &s = sides[side];
    s.current = button;
    if (s.place.same(s.buttons[button].place))
        return;
    s.place = s.buttons[button].place;
    s.picked.clear();
    s.anchor = -1;
    s.scroll = 0;
    dirty = true;
}
void Panels::list(const Simulation &game, int side) {
    Side &s = sides[side];
    const Items &items = game.items;
    s.members.clear(), s.rows.clear(), groups.clear();
    // What is worn and what has a shortcut stay apart from equal items.
    auto keyOf = [&](ItemId id) {
        const Item &item = *items.get(id);
        bool worn = item.place.kind == Place::Worn;
        bool quick = std::find(std::begin(seenQuick), std::end(seenQuick), id) != std::end(seenQuick);
        return uint32_t(item.type) | (worn ? 1u << 16 : quick ? 1u << 17 : 0);
    };
    items.each([&](ItemId id, const Item &item) {
        if (belongs(game, item, s.place) && searchMatch(itemTypes[item.type], s.search.wanted))
            s.members.push_back(id);
    });
    std::sort(s.members.begin(), s.members.end(), [&](ItemId a, ItemId b) {
        uint32_t p = keyOf(a), q = keyOf(b);
        return p != q ? p < q : a < b;
    });
    for (size_t i = 0; i < s.members.size(); i++) {
        uint32_t key = keyOf(s.members[i]);
        if (groups.empty() || groups.back().key != key)
            groups.push_back({key, int(i), 0, 0, 0, 0});
        Group &g = groups.back();
        g.size++;
        g.count += items.get(s.members[i])->count;
        g.kg += items.kg(s.members[i]);
        g.litres += items.litres(s.members[i]);
    }
    std::sort(groups.begin(), groups.end(), [&](const Group &a, const Group &b) {
        bool wornA = a.key >> 16 & 1, wornB = b.key >> 16 & 1, quickA = a.key >> 17, quickB = b.key >> 17;
        if (wornA != wornB)
            return wornB;
        if (s.order >= LitresUp)
            return a.litres != b.litres ? (a.litres < b.litres) == (s.order == LitresUp) : a.key < b.key;
        if (s.order >= KgUp)
            return a.kg != b.kg ? (a.kg < b.kg) == (s.order == KgUp) : a.key < b.key;
        if (quickA != quickB && s.order <= NameDown)
            return quickA;
        const ItemType &t = itemTypes[a.key & 0xffff], &u = itemTypes[b.key & 0xffff];
        char x[96], y[96];
        fold(categoryNames[t.category], x, sizeof x);
        fold(categoryNames[u.category], y, sizeof y);
        int by = s.order >= KindUp ? strcmp(x, y) : 0;
        if (!by) {
            fold(t.name, x, sizeof x);
            fold(u.name, y, sizeof y);
            by = strcmp(x, y);
            return by ? (by < 0) == (s.order != NameDown) : a.key < b.key;
        }
        return (by < 0) == (s.order == KindUp);
    });
    constexpr int most = 50; // Lines of an open group.
    for (const Group &g : groups) {
        bool open = g.count > 1 && std::find(s.opened.begin(), s.opened.end(), g.key) != s.opened.end();
        s.rows.push_back({s.members[g.first], -1, g.first, g.size, g.count, g.key, open});
        int n = 0;
        for (int i = 0; open && i < g.size; i++)
            for (int u = 0; u < items.get(s.members[g.first + i])->count && n < most; u++, n++)
                s.rows.push_back({s.members[g.first + i], u, g.first + i, 1, 1, g.key, false});
    }
    s.picked.erase(std::remove_if(s.picked.begin(), s.picked.end(), [&](const Pick &p) {
        return std::none_of(s.rows.begin(), s.rows.end(), [&](const Row &r) { return r.id == p.id && r.unit == p.unit; });
    }), s.picked.end());
}
void Panels::rebuild(const Simulation &game) {
    const Carrier &me = game.carrier;
    const int angle = int(lroundf(me.angle / (pi / 4))) & 7;
    if (!dirty && seenItems == game.items.version() && seenWorld == game.world.version() && angle == seenAngle &&
        hypotf(me.x - seenX, me.z - seenZ) < .04f && std::equal(std::begin(seenQuick), std::end(seenQuick), std::begin(me.quick)))
        return;
    if (seenItems != game.items.version())
        weight = game.items.carried(me.who);
    seenItems = game.items.version(), seenWorld = game.world.version(), seenX = me.x, seenZ = me.z;
    std::copy(std::begin(me.quick), std::end(me.quick), std::begin(seenQuick));
    findButtons(game);
    dirty = false;
    // The line being pressed is followed to its new position.
    Row kept{};
    if (drag == Holding && pressed >= 0 && pressed < int(sides[from].rows.size()))
        kept = sides[from].rows[pressed];
    for (int i : {0, 1})
        list(game, i);
    if (drag == Holding) {
        auto &rows = sides[from].rows;
        auto at = std::find_if(rows.begin(), rows.end(), [&](const Row &r) { return r.id == kept.id && r.unit == kept.unit; });
        pressed = at == rows.end() ? -1 : int(at - rows.begin());
        if (pressed < 0)
            drag = Nothing;
    }
    if (menu.item && (!game.items.get(menu.item) || !me.reaches(game.items, game.world, game.items.get(menu.item)->place)))
        menu.item = 0;
}
bool Panels::isPicked(const Side &s, const Row &row) const {
    return std::any_of(s.picked.begin(), s.picked.end(), [&](const Pick &p) { return p.id == row.id && p.unit == row.unit; });
}
void Panels::pick(Side &s, int i) {
    // An open group is picked with its units.
    int end = i + 1;
    if (s.rows[i].open)
        while (end < int(s.rows.size()) && s.rows[end].unit >= 0)
            end++;
    for (; i < end; i++)
        if (!isPicked(s, s.rows[i]))
            s.picked.push_back({s.rows[i].id, s.rows[i].unit});
}
void Panels::gatherRow(const Simulation &game, const Side &s, int i, std::vector<Order> &out) const {
    const Row &row = s.rows[i];
    for (int k = 0; k < row.size; k++) {
        ItemId id = s.members[row.first + k];
        auto at = std::find_if(out.begin(), out.end(), [&](const Order &o) { return o.item == id; });
        if (at == out.end()) {
            out.push_back({id, 0, {}});
            at = out.end() - 1;
        } else if (!at->count)
            continue;
        int total = game.items.get(id)->count, count = row.unit < 0 ? total : at->count + 1;
        at->count = count >= total ? 0 : count;
    }
}
void Panels::gather(const Simulation &game, const Side &s, std::vector<Order> &out) const {
    out.clear();
    for (int i = 0; i < int(s.rows.size()); i++) {
        if (!isPicked(s, s.rows[i]))
            continue;
        bool all = true; // An open group counts as a whole only with every unit.
        if (s.rows[i].open)
            for (int k = i + 1; k < int(s.rows.size()) && s.rows[k].unit >= 0; k++)
                all = all && isPicked(s, s.rows[k]);
        if (all)
            gatherRow(game, s, i, out);
    }
}
// Null when it fits. A stack that fits only in part is reduced.
const char *Panels::refuse(const Simulation &game, Order &o, float &room) const {
    const Items &items = game.items;
    const Carrier &me = game.carrier;
    const Item &item = *items.get(o.item);
    const ItemType &t = itemTypes[item.type];
    if (item.favorite && items.onBody(item.place, me.who) && o.to.kind != Place::Body && !items.onBody(o.to, me.who))
        return "favorite, stays with you";
    if (const char *why = me.refuse(items, game.world, {o.item, t.stacks() ? 1 : 0, o.to}))
        return why;
    if (o.to.kind != Place::Inside && o.to.kind != Place::Furniture)
        return me.refuse(items, game.world, o);
    if (t.stacks()) {
        int count = o.count ? o.count : item.count, fits = int(std::min(9999.f, (room + .001f) / t.litres));
        if (fits < count)
            o.count = count = fits;
        if (!count)
            return "no space";
    } else if (items.litres(o.item) > room + .001f)
        return "no space";
    room -= items.litres(o.item, o.count);
    return me.refuse(items, game.world, o);
}
void Panels::prepare(const Simulation &game, std::vector<Order> &orders, Place to) {
    const Items &items = game.items;
    held.clear();
    // Light ones first, so more of them fit.
    std::stable_sort(orders.begin(), orders.end(), [&](const Order &a, const Order &b) { return items.kg(a.item, 1) < items.kg(b.item, 1); });
    float room = to.kind == Place::Inside ? items.type(to.id).capacity - items.held(to)
                 : to.kind == Place::Furniture ? Carrier::storage(game.world, to).litres - items.held(to) : 0;
    for (Order &o : orders) {
        o.to = to;
        bool still = to.kind == Place::None || belongs(game, *items.get(o.item), to);
        const char *why = still ? nullptr : refuse(game, o, room);
        held.push_back({o, why});
    }
}
void Panels::send(Simulation &game, std::vector<Order> &orders, Place to) {
    prepare(game, orders, to);
    const char *why = nullptr;
    bool any = false;
    for (const Held &h : held)
        if (h.why)
            why = h.why;
        else if (!belongs(game, *game.items.get(h.order.item), to))
            game.carrier.order(h.order), any = true;
    if (why && !any) {
        game.carrier.notice = std::string(why) == "no space" ? "No space" : std::string("Cannot move: ") + why;
        game.carrier.noticeTime = 4;
    }
    for (Side &s : sides)
        s.picked.clear();
}
// Grab from outside. From the body: use it, as far as using exists.
void Panels::twice(Simulation &game, int side, int row) {
    Side &s = sides[side];
    Carrier &me = game.carrier;
    const Row r = s.rows[row];
    const Item &item = *game.items.get(r.id);
    const ItemType &t = itemTypes[item.type];
    const bool wear = t.wear != NoSlot && (t.category == Clothing || t.category == Bag);
    if (side == 1 && !(wear && mouse.shift)) {
        std::vector<Order> orders;
        gatherRow(game, s, row, orders);
        send(game, orders, sides[0].place);
        return;
    }
    if (!wear && t.category != Weapon && t.category != Tool)
        return;
    const Place use = Place::worn(wear ? game.items.spot(item.type, me.who) : MainHand, me.who);
    me.order({r.id, 0, item.place.same(use) ? Place::pockets() : use});
    s.picked.clear();
}
void Panels::press(Simulation &game, int side, int i, bool arrow) {
    Side &s = sides[side];
    const Row row = s.rows[i];
    if (arrow && row.unit < 0 && row.count > 1) {
        auto at = std::find(s.opened.begin(), s.opened.end(), row.key);
        if (at == s.opened.end())
            s.opened.push_back(row.key);
        else
            s.opened.erase(at);
        s.picked.clear();
        dirty = true;
        return;
    }
    const bool plain = !mouse.ctrl && !mouse.shift;
    if (!mouse.ctrl && lastClick == row.id && lastUnit == row.unit && clock - clickTime < .4f) {
        lastClick = 0;
        twice(game, side, i);
        return;
    }
    lastClick = row.id, lastUnit = row.unit, clickTime = clock;
    pressedPicked = isPicked(s, row);
    if (mouse.shift) {
        if (s.anchor < 0 || s.anchor >= int(s.rows.size()))
            s.anchor = i;
        s.picked.clear();
        for (int k = std::min(i, s.anchor); k <= std::max(i, s.anchor); k++)
            pick(s, k);
    } else {
        s.anchor = i;
        if (mouse.ctrl && pressedPicked)
            s.picked.erase(std::remove_if(s.picked.begin(), s.picked.end(), [&](const Pick &p) { return p.id == row.id && p.unit == row.unit; }), s.picked.end());
        else {
            if (plain && !pressedPicked)
                s.picked.clear();
            pick(s, i);
        }
    }
    if (s.picked.empty())
        return;
    drag = Holding;
    from = side, pressed = i;
    moved = false;
    grabbed = mouse.at;
    heldFor = {};
    heldVersion = 0;
}
void Panels::release(Simulation &game, float scale, const Options &o) {
    Side &s = sides[from];
    if (drag == Holding && !moved && !mouse.ctrl && !mouse.shift && pressedPicked && pressed >= 0 && pressed < int(s.rows.size())) {
        s.picked.clear();
        pick(s, pressed);
    } else if (drag == Holding && moved) {
        std::vector<Order> orders;
        gather(game, s, orders);
        int quick = quickUnder(mouse.at, scale, o, quickShown(o, game, true));
        if (quick >= 0 && !orders.empty())
            game.carrier.assign(game.items, quick, orders[0].item);
        else if (target.kind && !orders.empty() && !target.same(s.place))
            send(game, orders, target);
        lastClick = 0;
    }
    if (drag == Holding || drag == Boxing)
        drag = Nothing;
    moved = false;
}
void Panels::openMenu(const Simulation &game, int side, int row, ItemId item) {
    Side &s = sides[side];
    menu.open(item, mouse.at);
    menu.take = sides[0].place, menu.away = sides[1].place;
    menu.strict = true;
    if (row < 0)
        menu.picks.push_back({item, 0, {}});
    else {
        if (!isPicked(s, s.rows[row]))
            s.picked.clear(), pick(s, row);
        gather(game, s, menu.picks);
    }
    const Item &it = *game.items.get(item);
    for (const Side &each : sides)
        for (const Button &b : each.buttons)
            if (b.place.kind != Place::Floor && !everything(b.place) && !belongs(game, it, b.place) && !(side == 1 && each.place.same(b.place)))
                menu.targets.push_back({b.place, b.name});
}
// The container on show at the other side has some of these.
bool Panels::shares(const Simulation &game, int side, int type) const {
    const Side &other = sides[1 - side];
    return std::any_of(other.members.begin(), other.members.end(), [&](ItemId id) {
        const Item *item = game.items.get(id);
        return item && item->type == type;
    });
}
void Panels::transfer(Simulation &game, int side, int what) {
    Side &s = sides[side];
    const Items &items = game.items;
    auto loose = [&](ItemId id) { // Favourites, clothes and shortcuts stay.
        const Item *item = items.get(id);
        return item && !item->favorite && (side == 1 || (item->place.kind != Place::Worn &&
               std::find(std::begin(seenQuick), std::end(seenQuick), id) == std::end(seenQuick)));
    };
    std::vector<Order> orders;
    const std::vector<ItemId> members = s.members;
    if (what < 2 || side == 1) {
        for (ItemId id : members)
            if (loose(id) && (what != 1 || shares(game, side, items.get(id)->type)))
                orders.push_back({id, 0, {}});
        send(game, orders, what == 2 ? floorPlace : sides[1 - side].place);
        return;
    }
    // Each kind goes to the first container around that already has it and still has room.
    std::vector<ItemId> gone;
    for (const Button &b : sides[1].buttons) {
        orders.clear();
        for (ItemId id : members) {
            bool there = false;
            if (loose(id) && std::find(gone.begin(), gone.end(), id) == gone.end())
                items.each([&](ItemId, const Item &o) { there = there || (o.type == items.get(id)->type && belongs(game, o, b.place)); });
            if (there)
                orders.push_back({id, 0, {}});
        }
        prepare(game, orders, b.place);
        for (const Held &h : held)
            if (!h.why)
                game.carrier.order(h.order), gone.push_back(h.order.item);
    }
}
void Panels::reveal(ObjectId id) {
    Side &s = sides[1];
    for (size_t i = 0; i < s.buttons.size(); i++)
        if (s.buttons[i].place.same(Place::furniture(id))) {
            s.visible = true;
            s.collapsed = false;
            s.away = 0;
            show(1, int(i));
        }
}
bool Panels::escape() {
    if (on && typing >= 0) {
        typing = -1;
        return true;
    }
    if (!on || (!menu.item && sortMenu < 0 && !drag))
        return false;
    menu.item = 0, sortMenu = -1, drag = Nothing;
    return true;
}
bool Panels::input(Simulation &game, Options &o, const Pointer &pointer, float elapsed, bool enabled, bool keyboard) {
    clock += elapsed;
    float scale = canvasScale(o);
    mouse = pointer;
    mouse.at = {pointer.at.x / scale, pointer.at.y / scale};
    bool save = layoutChanged;
    layoutChanged = false;
    if (drag && drag != Holding && drag != Boxing && !mouse.down) {
        save = drag != Scrolling;
        drag = Nothing;
    }
    if (!enabled) {
        on = inside = false;
        typing = -1;
        menu.item = hovered = 0, under = 0, sortMenu = -1;
        drag = Nothing;
        return save;
    }
    on = true;
    if (typing >= 0 && (mouse.pressed || !sides[typing].visible || IsKeyPressed(KEY_ENTER)))
        typing = -1; // A click on the box itself turns it on again while drawing.
    if (keyboard && typing >= 0) {
        Side &s = sides[typing];
        if (s.search.type())
            s.scroll = 0, dirty = true;
    } else if (keyboard && IsKeyPressed(o.keyQuick)) {
        bool now = !sides[0].visible;
        for (Side &s : sides)
            s.visible = now, s.away = 0;
        drag = Nothing, menu.item = 0, sortMenu = -1;
    }
    rebuild(game);
    inside = false;
    const bool aiming = game.player.ready > .1f, busy = menu.item || sortMenu >= 0;
    const int layoutPinned[] = {o.packPinned, o.lootPinned};
    bool overAny = false, over[2];
    for (int i : {0, 1}) {
        Frame f = frame(o, i);
        over[i] = sides[i].visible && CheckCollisionPointRec(mouse.at, sides[i].collapsed ? f.title : f.all);
        overAny = overAny || (over[i] && !(sides[i].collapsed && aiming));
    }
    for (int i : {0, 1}) {
        Side &s = sides[i];
        Frame f = frame(o, i);
        if (layoutPinned[i] || drag == Holding)
            s.collapsed = false;
        else if (s.collapsed && over[i] && !mouse.down && !aiming && !busy)
            s.collapsed = false;
        if (over[i] || drag || busy || layoutPinned[i] || typing == i)
            s.away = 0;
        else
            s.away += elapsed;
        bool left = (mouse.pressed || mouse.menu || aiming) && !overAny && !busy && !drag && !layoutPinned[i];
        if (s.away > hideAfter || left)
            s.collapsed = true, s.help = false;
        if (over[i] && !s.collapsed && mouse.wheel && !busy) {
            int n = int(s.buttons.size());
            if (mouse.ctrl || CheckCollisionPointRec(mouse.at, f.strip))
                show(i, (s.current + (mouse.wheel < 0 ? 1 : n - 1)) % n);
            else
                s.scroll -= mouse.wheel * 60;
        }
    }
    inside = overAny;
    if (dirty)
        rebuild(game);
    if (drag == Holding && hypotf(mouse.at.x - grabbed.x, mouse.at.y - grabbed.y) > 4)
        moved = true;
    if (drag == Moving || drag == Sizing || drag == Stretching || drag == Splitting) {
        Frame f = frame(o, from);
        int &x = from ? o.lootX : o.packX, &y = from ? o.lootY : o.packY, &w = from ? o.lootW : o.packW,
            &h = from ? o.lootH : o.packH, &split = from ? o.lootSplit : o.packSplit;
        if (drag == Moving)
            x = std::max(0, int(mouse.at.x - grabbed.x)), y = std::max(0, int(mouse.at.y - grabbed.y));
        if (drag == Sizing) {
            x = int(f.all.x); // Stops following the centre of the screen.
            w = std::clamp(int(mouse.at.x - f.all.x + grabbed.x), 300, 1000);
        }
        if (drag == Sizing || drag == Stretching)
            h = std::clamp(int(mouse.at.y - f.all.y + grabbed.y), 130, 1000);
        if (drag == Splitting)
            split = int(mouse.at.x - f.all.x);
    }
    return save;
}

void Panels::find(const char *text) {
    for (Side &s : sides) {
        snprintf(s.search.text, sizeof s.search.text, "%s", text);
        fold(s.search.text, s.search.wanted, sizeof s.search.wanted);
        s.search.caret = int(strlen(s.search.text));
    }
    dirty = true;
}
