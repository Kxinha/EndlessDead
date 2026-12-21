#include "icons.h"
#include "panels.h"

namespace {
constexpr float titleH = 24, headH = 21, rowH = 22, stripW = 32, footH = 9, controlsH = 24, textSize = 15;
constexpr float iconEnd = 42; // Arrow and picture, before the name.
constexpr float numW = 44, railW = 12; // Columns of kg and L, at the right of the list, and room for its rail.
// Returns true when clicked.
bool small(const Canvas &c, const char *text, Rectangle r) {
    bool over = c.hover(r.x, r.y, r.width, r.height);
    DrawRectangleRec(r, over ? c.accent : Fade(WHITE, .07f));
    c.centered(text, r.x + r.width / 2, r.y + (r.height - 15) / 2, 14, over ? c.onAccent() : paper);
    return over && c.click;
}
const char *load(const char *now, float most, const char *unit) {
    return most ? TextFormat("%s / %s %s", now, number(most, most == int(most) ? 0 : 1), unit) : TextFormat("%s %s", now, unit);
}
void arrow(float x, float y, bool open, Color color) {
    if (open)
        DrawTriangle({x - 4, y - 2}, {x, y + 4}, {x + 4, y - 2}, color);
    else
        DrawTriangle({x - 2, y - 4}, {x - 2, y + 4}, {x + 4, y}, color);
}
} // namespace

bool Panels::strong(int side) const {
    return !sides[side].members.empty() || (side == 0 && !sides[1].members.empty());
}
Panels::Frame Panels::frame(const Options &o, int side) const {
    float scale = canvasScale(o), width = GetScreenWidth() / scale, height = GetScreenHeight() / scale;
    float w = std::min(width, float(side ? o.lootW : o.packW)), h = std::min(height, float(side ? o.lootH : o.packH));
    int x = side ? o.lootX : o.packX, y = side ? o.lootY : o.packY;
    float left = x >= 0 ? x : side ? width / 2 : width / 2 - w;
    left = std::clamp(left, 0.f, width - w);
    float top = std::clamp(float(y), 0.f, height - titleH), pane = w - stripW;
    Frame f;
    f.all = {left, top, w, h};
    f.title = {left, top, w, titleH};
    f.foot = {left, top + h - footH, w, footH};
    float low = strong(side) ? controlsH : 0;
    f.controls = {left, f.foot.y - low, w, low};
    f.head = {left, top + titleH, pane, headH};
    f.list = {left, top + titleH + headH, pane, f.controls.y - top - titleH - headH};
    f.strip = {left + pane, top + titleH, stripW, f.controls.y - top - titleH};
    f.split = left + std::clamp(float(side ? o.lootSplit : o.packSplit), iconEnd + 80, pane - 60 - 2 * numW - railW);
    return f;
}
void Panels::drawRow(const Simulation &game, const Canvas &c, const Side &s, const Row &row, Rectangle r, float split, bool dragged) const {
    const Items &items = game.items;
    const Item *item = items.get(row.id);
    if (!item) // Gone in this very frame.
        return;
    const ItemType &t = itemTypes[item->type];
    const bool unit = row.unit >= 0, worn = item->place.kind == Place::Worn && &s == &sides[0];
    const float shift = unit ? 14 : 0, ix = r.x + 20 + shift, iy = r.y + 1, ty = r.y + (r.height - 16) / 2;
    if (!unit && row.count > 1 && !dragged)
        arrow(r.x + 10, r.y + r.height / 2, row.open, paper);
    drawIcon(item->type, ix, iy, r.height - 2);
    if (worn) { // Mark of what is in use.
        DrawCircleV({ix + 17, iy + 16}, 4, BLACK);
        DrawCircleV({ix + 17, iy + 16}, 2.5f, c.accent);
    }
    for (int i = 0; i < Carrier::quickSlots; i++)
        if (seenQuick[i] == row.id && &s == &sides[0]) {
            DrawRectangleRec({ix + 11, iy + 8, 8, 12}, BLACK);
            c.label(quickLabel(i), ix + 12, iy + 8, 12, c.accent);
        }
    if (item->favorite)
        star(ix + 2, iy + 15, c.accent);
    const char *name = !unit && row.count > 1 ? TextFormat("%s (%d)", t.name, row.count) : t.name;
    float x = r.x + iconEnd + 7 + shift;
    fitted(c, name, x, ty, textSize, (dragged ? r.x + r.width : split) - x - 4, unit ? muted : paper);
}
void Panels::drawRows(Simulation &game, const Frame &f, Canvas &c, int side, float scale, bool matching) {
    Side &s = sides[side];
    const Items &items = game.items;
    Carrier &me = game.carrier;
    const float total = s.rows.size() * rowH;
    s.scroll = std::clamp(s.scroll, 0.f, std::max(0.f, total - f.list.height));
    s.over = -1;
    const bool overList = c.hover(f.list.x, f.list.y, f.list.width, f.list.height);
    const bool slides = total > f.list.height;
    Rectangle rail{f.list.x + f.list.width - 10, f.list.y, 10, f.list.height};
    const bool overRail = slides && c.hover(rail.x, rail.y, rail.width, rail.height);
    if (drag == Holding && moved && overList) // Near the edges the list moves on its own.
        s.scroll += (mouse.at.y > f.list.y + f.list.height - 14) * 4.f - (mouse.at.y < f.list.y + 14) * 4.f;
    if (overList && !overRail && !drag) {
        int at = int((mouse.at.y - f.list.y + s.scroll) / rowH);
        s.over = at < int(s.rows.size()) ? at : -1;
    }
    if (drag == Boxing && from == side) {
        float a = std::min(grabbed.y, mouse.at.y), b = std::max(grabbed.y, mouse.at.y);
        s.picked.clear();
        if (std::min(grabbed.x, mouse.at.x) < f.split)
            for (int i = 0; i < int(s.rows.size()); i++) {
                float y = f.list.y + i * rowH - s.scroll;
                if (y < b && y + rowH > a)
                    pick(s, i);
            }
    }
    const Order *job = me.orders().empty() ? nullptr : &me.orders().front();
    clip(f.list, scale);
    bool divided = false;
    for (int i = 0; i < int(s.rows.size()); i++) {
        const Row &row = s.rows[i];
        const Item *item = items.get(row.id);
        Rectangle r{f.list.x + 1, f.list.y + i * rowH - s.scroll, f.list.width - 1, rowH};
        const bool worn = item && item->place.kind == Place::Worn && side == 0;
        if (worn && !divided && i) // What is worn comes last, after a line.
            DrawRectangleRec({r.x, r.y - 1, r.width, c.line}, Fade(WHITE, .14f));
        divided = divided || worn;
        if (!item || r.y + rowH < f.list.y || r.y > f.list.y + f.list.height)
            continue;
        const bool chosen = isPicked(s, row);
        if (chosen && drag == Holding && moved && from == side)
            continue; // Drawn under the mouse.
        if (chosen)
            DrawRectangleRec(r, Fade(c.accent, .25f));
        else if (s.over == i && mouse.at.x < f.split)
            DrawRectangleRec(r, Fade(WHITE, .07f));
        if (matching && !item->favorite && !worn && shares(game, side, item->type))
            DrawRectangleRec(r, Fade(c.accent, .25f));
        bool working = false;
        if (job)
            for (int k = 0; k < row.size; k++)
                working = working || (s.members[row.first + k] == job->item && !(row.unit >= 0 && job->count && row.unit >= job->count));
        working = working && !row.open;
        if (working)
            DrawRectangleRec({r.x, r.y + rowH - 3, r.width * me.progress(), 3}, c.accent);
        drawRow(game, c, s, row, r, f.split, false);
        const float ty = r.y + (rowH - 16) / 2;
        if (working) {
            const bool mine = items.onBody(item->place, me.who);
            const char *what = job->to.kind == Place::Worn ? (inHand(job->to.slot) ? "Holding" : "Wearing") : !mine ? "Taking"
                               : job->to.kind == Place::Floor ? "Dropping" : "Storing";
            fitted(c, what, f.split + 7, ty, textSize, r.x + r.width - f.split - 12, c.accent);
        } else if (!(s.over == i && mouse.at.x >= f.split && !mouse.shift)) { // Room for the buttons.
            const float kgX = r.x + r.width - railW - 2 * numW;
            if (row.unit < 0)
                fitted(c, categoryNames[itemTypes[item->type].category], f.split + 7, ty, textSize, kgX - f.split - 10, muted);
            float kg = 0, litres = 0;
            if (row.unit >= 0)
                kg = items.kg(row.id, 1), litres = items.litres(row.id, 1);
            else
                for (int k = 0; k < row.size; k++)
                    kg += items.kg(s.members[row.first + k]), litres += items.litres(s.members[row.first + k]);
            rightLabel(c, amount(kg), kgX + numW - 4, ty, textSize, row.unit < 0 ? muted : faint);
            rightLabel(c, amount(litres), kgX + 2 * numW - 4, ty, textSize, row.unit < 0 ? muted : faint);
        }
    }
    // Buttons over the second column, for moving with one click.
    bool used = false;
    if (s.over >= 0 && mouse.at.x >= f.split && !mouse.shift) {
        const Row row = s.rows[s.over];
        const bool bag = side == 0 && s.place.kind == Place::Inside, many = row.count > 1;
        const Item *item = items.get(row.id);
        const bool stuck = side == 0 && item && item->favorite;
        struct {
            const char *name;
            Place to;
            bool one;
        } acts[3] = {};
        int n = 0;
        if (side == 1) {
            acts[n++] = {many ? "Take all" : "Take", sides[0].place, false};
            if (many)
                acts[n++] = {"Take one", sides[0].place, true};
        } else {
            if (bag)
                acts[n++] = {"Remove", Place::pockets(), false};
            if (!stuck)
                acts[n++] = {many ? "Drop all" : "Drop", floorPlace, false};
            if (!stuck && many)
                acts[n++] = {"Drop one", floorPlace, true};
        }
        float x = f.split + 1, y = f.list.y + s.over * rowH - s.scroll;
        for (int i = 0; i < n && item; i++) {
            float w = c.width(acts[i].name, 14) + 12;
            if (small(c, acts[i].name, {x, y, w, rowH})) {
                std::vector<Order> orders;
                gatherRow(game, s, s.over, orders);
                if (acts[i].one)
                    orders.resize(1), orders[0].count = items.get(orders[0].item)->count > 1 ? 1 : 0;
                send(game, orders, acts[i].to);
                used = true;
            }
            x += w + 1;
        }
    }
    if (drag == Boxing && from == side) {
        Rectangle box{std::min(grabbed.x, mouse.at.x), std::min(grabbed.y, mouse.at.y), fabsf(grabbed.x - mouse.at.x), fabsf(grabbed.y - mouse.at.y)};
        DrawRectangleRec(box, Fade(c.accent, .1f));
        DrawRectangleLinesEx(box, c.line, Fade(c.accent, .7f));
    }
    EndScissorMode();
    if (slides) {
        float tall = std::max(16.f, f.list.height * f.list.height / total), room = f.list.height - tall;
        float y = f.list.y + s.scroll / (total - f.list.height) * room;
        if (overRail && c.click) {
            drag = Scrolling, from = side;
            grabbed.y = mouse.at.y >= y && mouse.at.y < y + tall ? mouse.at.y - y : tall / 2;
        }
        if (drag == Scrolling && from == side)
            s.scroll = std::clamp((mouse.at.y - grabbed.y - f.list.y) / room, 0.f, 1.f) * (total - f.list.height);
        DrawRectangleRec({rail.x + 6, y, 3, tall}, overRail || drag == Scrolling ? muted : faint);
    }
    if (used || !overList || overRail)
        return;
    if (s.over >= 0 && mouse.at.x < f.split)
        hovered = s.rows[s.over].id;
    if (mouse.menu && s.over >= 0 && !drag)
        openMenu(game, side, s.over, s.rows[s.over].id);
    else if (c.click && s.over >= 0 && mouse.at.x < f.split)
        press(game, side, s.over, mouse.at.x < f.list.x + iconEnd);
    else if (c.click) {
        if (!mouse.ctrl && !mouse.shift)
            s.picked.clear(), s.anchor = -1;
        drag = Boxing, from = side;
        grabbed = mouse.at;
    }
}
void Panels::drawSide(Simulation &game, Options &o, Canvas &c, int side, float scale) {
    Side &s = sides[side];
    const Frame f = frame(o, side);
    int &pinned = side ? o.lootPinned : o.packPinned;
    const Button &shownButton = s.buttons[s.current];
    const Rectangle body = s.collapsed ? f.title : f.all;
    DrawRectangleRec(body, Fade(BLACK, o.inventoryOpacity * .0085f)); // Lighter than the big window.
    // Title: close, help, name, load and pin.
    const float b = titleH, right = f.title.x + f.title.width, ty = f.title.y + 5;
    auto corner = [&](float x) { return c.hover(x, f.title.y, b, b); };
    const bool overClose = corner(f.title.x), overHelp = corner(f.title.x + b), overPin = corner(right - b);
    const float cx = f.title.x + b / 2, cy = f.title.y + b / 2;
    DrawLineEx({cx - 4, cy - 4}, {cx + 4, cy + 4}, 2, overClose ? c.accent : muted);
    DrawLineEx({cx + 4, cy - 4}, {cx - 4, cy + 4}, 2, overClose ? c.accent : muted);
    DrawRing({cx + b, cy}, 6, 7, 0, 360, 24, overHelp || s.help ? c.accent : muted);
    c.centered("i", cx + b, cy - 7, 14, overHelp || s.help ? c.accent : muted);
    Color pin = overPin || pinned ? c.accent : muted;
    const float px = right - b / 2;
    if (pinned) { // Shrink again.
        DrawTriangle({px, cy - 5}, {px - 5, cy + 2}, {px + 5, cy + 2}, pin);
        DrawRectangleRec({px - 5, cy + 4, 10, 2}, pin);
    } else {
        DrawRectangleRec({px - 3, cy - 6, 6, 6}, pin);
        DrawRectangleRec({px - 5, cy, 10, 2}, pin);
        DrawRectangleRec({px - .75f, cy + 2, 1.5f, 5}, pin);
    }
    const bool body0 = shownButton.place.kind == Place::Body, ground = shownButton.place.kind == Place::Floor || shownButton.place.kind == Place::Nearby;
    const char *text = load(number(shownButton.litres, 1), shownButton.capacity, body0 || ground ? "kg" : "L");
    const bool full = shownButton.capacity && shownButton.litres > shownButton.capacity * .95f;
    float loadW = c.width(text, textSize);
    c.label(text, right - b - 6 - loadW, ty, textSize, full ? warning : muted);
    if (shownButton.capacity) { // How full it is, along the bottom of the title.
        float part = std::min(1.f, shownButton.litres / shownButton.capacity);
        DrawRectangleRec({f.title.x, f.title.y + titleH - 2, f.title.width, 2}, Fade(WHITE, .08f));
        DrawRectangleRec({f.title.x, f.title.y + titleH - 2, f.title.width * part, 2}, full ? warning : muted);
    }
    // Name at the left, then the search box in the room left before the load. The box grows when the name is
    // short and never gets narrower than two words: a long name is cut instead.
    const float nameX = f.title.x + b * 2 + 6, room = right - b - 16 - loadW - (nameX + 10);
    const float boxW = std::max(room - c.width(shownButton.name, textSize) - 2, std::min(room, 110.f));
    fitted(c, shownButton.name, nameX, ty, textSize, room - boxW, paper);
    const Rectangle box{right - b - 16 - loadW - boxW, f.title.y + 3, boxW, titleH - 6};
    if (box.width > 50) {
        const bool overBox = c.hover(box.x, box.y, box.width, box.height), active = typing == side;
        const bool clear = s.search.text[0] && c.hover(box.x + box.width - 18, box.y, 18, box.height);
        DrawRectangleRec(box, {0, 0, 0, 150});
        DrawRectangleLinesEx(box, c.line, active ? c.accent : overBox ? muted : edge);
        s.search.draw(c, {box.x, box.y, box.width - 18, box.height}, 14, active, "Search", paper, faint);
        if (s.search.text[0])
            c.label("x", box.x + box.width - 13, box.y, 15, clear ? c.accent : muted);
        if (c.click && overBox) {
            c.click = false;
            if (clear)
                s.search.clear(), dirty = true, typing = -1;
            else
                typing = side;
        }
    }
    if (c.click && c.hover(f.title.x, f.title.y, f.title.width, f.title.height)) {
        c.click = false;
        if (overClose) {
            s.visible = false;
            game.carrier.notice = TextFormat("Panel hidden. Press %s to show it again", keyName(o.keyQuick));
            game.carrier.noticeTime = 4;
        } else if (overHelp)
            s.help = !s.help;
        else if (overPin)
            pinned = !pinned, s.away = 0, layoutChanged = true;
        else {
            drag = Moving, from = side;
            grabbed = {mouse.at.x - f.all.x, mouse.at.y - f.all.y};
        }
    }
    if (s.collapsed) {
        return;
    }
    // Edges for resizing come before the lists.
    const bool overFoot = c.hover(f.foot.x, f.foot.y, f.foot.width, f.foot.height), overGrip = overFoot && mouse.at.x > right - 16;
    if (overFoot && c.click) {
        c.click = false;
        drag = overGrip ? Sizing : Stretching, from = side;
        grabbed = {right - mouse.at.x, f.all.y + f.all.height - mouse.at.y};
    }
    // Buttons below. "Equal items" lights up what it would move.
    bool matching = false;
    if (f.controls.height) {
        float x = f.controls.x + 4, y = f.controls.y + 2;
        auto act = [&](const char *name, int what) {
            float w = c.width(name, 14) + 14;
            Rectangle r{x, y, w, controlsH - 2};
            x += w + 4;
            if (what == 1)
                matching = c.hover(r.x, r.y, r.width, r.height);
            if (small(c, name, r)) {
                transfer(game, side, what);
                c.click = false;
            }
        };
        const bool other = !sides[1 - side].members.empty(), any = !s.members.empty();
        if (side == 0) {
            if (any)
                act("Transfer all", 0);
            if (any && other)
                act("Same type", 1);
            if (any)
                act("Same type, all nearby", 2);
        } else if (any) {
            act("Take all", 0);
            if (other)
                act("Same type", 1);
            if (shownButton.place.kind != Place::Floor)
                act("Move to ground", 2);
        }
    }
    // Columns: open or close every group, order by weight, names and categories.
    const Rectangle &h = f.head;
    const bool overGroups = c.hover(h.x, h.y, headH, h.height), overSort = c.hover(h.x + headH, h.y, headH, h.height);
    const bool overSplit = c.hover(f.split - 4, h.y, 8, h.height);
    const bool overName = !overSplit && c.hover(h.x + iconEnd, h.y, f.split - h.x - iconEnd, h.height);
    const float kgX = h.x + h.width - railW - 2 * numW;
    const bool overKind = !overSplit && c.hover(f.split, h.y, kgX - f.split, h.height);
    const bool overKg = c.hover(kgX, h.y, numW, h.height), overLitres = c.hover(kgX + numW, h.y, numW, h.height);
    auto title = [&](const char *name, float x, bool over, bool sorted) {
        c.label(name, x, h.y + 3, textSize, over ? WHITE : sorted ? paper : muted);
        if (sorted)
            DrawRectangleRec({x, h.y + headH - 2, c.width(name, textSize), c.line}, c.accent);
    };
    title("Item", h.x + iconEnd + 7, overName, s.order <= NameDown);
    title("Category", f.split + 7, overKind, s.order == KindUp || s.order == KindDown);
    // Weight and volume: the same columns as in the big window, sorted with a click.
    for (int k : {0, 1}) {
        const char *name = k ? "L" : "kg";
        const bool over = k ? overLitres : overKg, sorted = k ? s.order >= LitresUp : s.order == KgUp || s.order == KgDown;
        const float x = kgX + (k + 1) * numW - 4 - c.width(name, textSize);
        title(name, x, over, sorted);
        if (sorted) {
            const bool up = s.order == KgUp || s.order == LitresUp;
            const float ax = x - 8, ay = h.y + 11;
            if (up)
                DrawTriangle({ax, ay - 3}, {ax - 4, ay + 3}, {ax + 4, ay + 3}, muted);
            else
                DrawTriangle({ax - 4, ay - 3}, {ax, ay + 3}, {ax + 4, ay - 3}, muted);
        }
    }
    if (overSplit || (drag == Splitting && from == side))
        DrawRectangleRec({f.split, h.y, c.line, f.list.y + f.list.height - h.y}, c.accent);
    if (s.order < KgUp) {
        bool kind = s.order >= KindUp, up = s.order == NameUp || s.order == KindUp;
        float ax = (kind ? f.split : h.x + iconEnd) + 18 + c.width(kind ? "Category" : "Item", textSize), ay = h.y + 11;
        if (up)
            DrawTriangle({ax, ay - 3}, {ax - 4, ay + 3}, {ax + 4, ay + 3}, muted);
        else
            DrawTriangle({ax - 4, ay - 3}, {ax, ay + 3}, {ax + 4, ay - 3}, muted);
    }
    const bool anyOpen = !s.opened.empty();
    for (float dy : {-3.f, 4.f})
        arrow(h.x + headH / 2, h.y + headH / 2 + dy - .5f, anyOpen, overGroups ? c.accent : muted);
    for (int i = 0; i < 3; i++)
        DrawRectangleRec({h.x + headH + 4 + i * 1.5f, h.y + 5 + i * 4.f, 10 - i * 3.f, 2}, overSort || s.order >= KgUp ? c.accent : muted);
    if (c.click && c.hover(h.x, h.y, h.width, h.height)) {
        c.click = false;
        if (overSplit)
            drag = Splitting, from = side;
        else if (overGroups) {
            if (anyOpen)
                s.opened.clear();
            else
                for (const Row &row : s.rows)
                    if (row.count > 1)
                        s.opened.push_back(row.key);
        } else if (overSort)
            sortMenu = side, sortAt = {h.x + headH, h.y + h.height};
        else if (overName)
            s.order = s.order == NameUp ? NameDown : NameUp;
        else if (overKind)
            s.order = s.order == KindUp ? KindDown : KindUp;
        else if (overKg)
            s.order = s.order == KgDown ? KgUp : KgDown;
        else if (overLitres)
            s.order = s.order == LitresDown ? LitresUp : LitresDown;
        dirty = true;
    }
    // Strip of containers.
    clip(f.strip, scale);
    float shift = 0, tall = s.buttons.size() * stripW;
    if (tall > f.strip.height) // Keeps the one on show in sight.
        shift = std::clamp((s.current + .5f) * stripW - f.strip.height / 2, 0.f, tall - f.strip.height);
    for (int i = 0; i < int(s.buttons.size()); i++) {
        const Button button = s.buttons[i];
        Rectangle r{f.strip.x, f.strip.y + i * stripW - shift, stripW, stripW};
        const bool over = c.hover(f.strip.x, f.strip.y, stripW, f.strip.height) && CheckCollisionPointRec(mouse.at, r);
        DrawRectangleRec(r, Fade(WHITE, i == s.current ? .12f : over ? .07f : 0));
        if (i == s.current)
            DrawRectangleRec({r.x, r.y, 2, r.height}, c.accent);
        if (everything(button.place))
            drawListIcon(r.x + stripW / 2, r.y + 4, c.accent, i == s.current || over ? 1 : .6f);
        else
            drawIcon(button.icon, r.x + 4, r.y + 3, stripW - 6, i == s.current || over ? 1 : .6f);
        if (!over)
            continue;
        tip = button.name;
        if (button.place.kind == Place::Furniture)
            under = button.place.id;
        else if (button.place.kind == Place::Inside)
            hovered = button.place.id;
        if (c.click)
            show(side, i);
        if (mouse.menu && !drag && button.place.kind == Place::Inside)
            openMenu(game, side, -1, button.place.id);
    }
    EndScissorMode();
    if (!dirty) // A new container is listed first.
        drawRows(game, f, c, side, scale, matching);
    for (int i = 0; i < 2; i++)
        DrawLineEx({right - 4 - i * 4.f, f.foot.y + footH - 2}, {right - 2, f.foot.y + footH - 4 - i * 4.f}, 1, overGrip ? c.accent : faint);
    if (overFoot && !overGrip)
        DrawRectangleRec({f.foot.x, f.foot.y + footH - 2, f.foot.width, 2}, c.accent);
    DrawRectangleLinesEx(f.all, c.line, Fade(WHITE, .12f));
    if (s.help) {
        static const char *const lines[] = {"Double-click to take or use an item", "Drag to the other panel, an icon or the ground",
                                            "Ctrl or Shift+click to select multiple items", "Scroll over icons or Ctrl+scroll to switch containers",
                                            "Right-click for more options", "Pin to keep the panel open"};
        Rectangle box{f.all.x, f.all.y + f.all.height + 2, f.all.width, 8 + 6 * 19};
        DrawRectangleRec(box, {0, 0, 0, 215});
        DrawRectangleLinesEx(box, c.line, edge);
        for (int i = 0; i < 6; i++)
            fitted(c, lines[i], box.x + 8, box.y + 5 + i * 19, textSize, box.width - 14, paper);
    }
}
// The lines that follow the mouse, red where they do not fit.
void Panels::drawHeld(const Simulation &game, const Canvas &c, const Options &o) {
    target = {};
    bool over = false;
    for (int i : {0, 1}) {
        if (!sides[i].visible)
            continue;
        Frame f = frame(o, i);
        if (!CheckCollisionPointRec(mouse.at, f.all))
            continue;
        over = true;
        if (c.hover(f.strip.x, f.strip.y, f.strip.width, f.strip.height)) {
            for (const Button &b : sides[i].buttons)
                if (tip == b.name && (b.place.kind != Place::Furniture || b.place.id == under) && (b.place.kind != Place::Inside || b.place.id == hovered))
                    target = b.place;
        } else if (mouse.at.y >= f.head.y && mouse.at.y < f.controls.y)
            target = sides[i].place;
    }
    const bool quick = quickUnder(mouse.at, canvasScale(o), o, quickShown(o, game, true)) >= 0;
    if (!over && !quick)
        target = floorPlace;
    if (!heldFor.same(target) || heldVersion != game.items.version()) {
        heldFor = target, heldVersion = game.items.version();
        std::vector<Order> orders;
        gather(game, sides[from], orders);
        prepare(game, orders, target);
    }
    const Side &s = sides[from];
    const Frame f = frame(o, from);
    const char *why = nullptr;
    int shown = 0, left = 0;
    for (int i = 0; i < int(s.rows.size()); i++) {
        const Row &row = s.rows[i];
        if (!isPicked(s, row))
            continue;
        if (shown >= 12) {
            left += row.unit < 0 || !row.open;
            continue;
        }
        // Keeps the place under the mouse that was pressed.
        float y = f.list.y + pressed * rowH - s.scroll;
        Rectangle r{f.all.x + mouse.at.x - grabbed.x, y + mouse.at.y - grabbed.y + (i - pressed) * rowH, f.split - f.all.x, rowH};
        if (abs(i - pressed) > 11)
            continue;
        const char *reason = nullptr;
        for (const Held &h : held)
            for (int k = 0; k < row.size; k++)
                if (h.order.item == s.members[row.first + k] && h.why)
                    reason = h.why;
        why = why ? why : reason;
        DrawRectangleRec(r, {0, 0, 0, 215});
        DrawRectangleRec(r, reason ? Fade(warning, .3f) : Fade(WHITE, .1f));
        DrawRectangleRec({r.x, r.y, 2, r.height}, reason ? warning : c.accent);
        drawRow(game, c, s, row, r, f.split, true);
        shown++;
    }
    if (why || left) {
        const char *text = why ? why : TextFormat("and %d more", left);
        float w = c.width(text, textSize) + 14;
        float x = mouse.at.x + 14, y = mouse.at.y - 26;
        if (x + w > GetScreenWidth() / canvasScale(o))
            x = std::max(0.f, mouse.at.x - w - 14);
        if (y < 0)
            y = mouse.at.y + 12;
        DrawRectangleRec({x, y, w, 20}, {8, 8, 8, 240});
        c.label(text, x + 7, y + 2, textSize, why ? warning : paper);
    }
}
void Panels::drawTip(const Simulation &game, const Canvas &c, float scale) const {
    const Items &items = game.items;
    const float width = GetScreenWidth() / scale;
    char lines[5][80];
    int n = 0;
    if (tip)
        snprintf(lines[n++], 80, "%s", tip);
    else if (const Item *item = items.get(hovered)) {
        const ItemType &t = itemTypes[item->type];
        snprintf(lines[n++], 80, "%s", t.name);
        snprintf(lines[n++], 80, "Weight: %s kg", amount(items.kg(hovered, t.capacity ? 0 : 1)));
        snprintf(lines[n++], 80, "Volume: %s L, %d cm", amount(items.litres(hovered, t.capacity ? 0 : 1)), t.length);
        if (item->count > 1)
            snprintf(lines[n++], 80, "Total: %s kg", amount(items.kg(hovered)));
        if (t.capacity)
            snprintf(lines[n++], 80, "Fits: %s of %s L, up to %d cm", number(items.held(Place::inside(hovered)), 1), number(t.capacity, 0), t.opening);
    }
    if (!n)
        return;
    float w = 0;
    for (int i = 0; i < n; i++)
        w = std::max(w, c.width(lines[i], textSize) + 16);
    float x = std::min(mouse.at.x + 18, width - w - 2), y = mouse.at.y + 18;
    DrawRectangleRec({x, y, w, n * 18.f + 8}, {0, 0, 0, 225});
    DrawRectangleLinesEx({x, y, w, n * 18.f + 8}, c.line, edge);
    for (int i = 0; i < n; i++)
        c.label(lines[i], x + 8, y + 4 + i * 18, textSize, i ? muted : paper);
}
void Panels::drawSort(const Canvas &c) {
    const char *names[] = {"Weight, lightest first", "Weight, heaviest first"};
    const float w = c.width(names[0], textSize) + 24;
    DrawRectangleRec({sortAt.x, sortAt.y, w, 48}, {8, 8, 8, 250});
    for (int i : {0, 1}) {
        Rectangle r{sortAt.x, sortAt.y + i * 24, w, 24};
        bool over = CheckCollisionPointRec(mouse.at, r);
        if (over)
            DrawRectangleRec(r, c.accent);
        c.label(names[i], r.x + 12, r.y + 4, textSize, over ? c.onAccent() : paper);
        if (over && mouse.pressed)
            sides[sortMenu].order = i ? KgDown : KgUp, dirty = true;
    }
    DrawRectangleLinesEx({sortAt.x, sortAt.y, w, 48}, c.line, edge);
    if (mouse.pressed)
        sortMenu = -1;
}
void Panels::draw(Simulation &game, Options &o, Font font) {
    hovered = 0, under = 0, tip = nullptr;
    if (!on)
        return;
    rebuild(game); // The simulation ran after the input.
    const float scale = canvasScale(o);
    const bool menuOpen = menu.item, sortOpen = sortMenu >= 0, busy = menuOpen || sortOpen;
    int *unused = nullptr;
    Canvas c{font, mouse.at, mouse.pressed && !busy, busy, unused, std::max(1.f, 1 / scale), accentOf(o)};
    BeginMode2D({{0, 0}, {0, 0}, 0, scale});
    for (int i : {0, 1})
        if (sides[i].visible)
            drawSide(game, o, c, i, scale);
    if (drag == Holding && moved) {
        drawHeld(game, c, o);
        tip = nullptr;
        hovered = 0;
    } else if (!drag && !busy)
        drawTip(game, c, scale);
    if (mouse.released)
        release(game, scale, o);
    if (menuOpen)
        menu.draw(game, c, mouse, scale);
    if (sortOpen)
        drawSort(c);
    EndMode2D();
}
