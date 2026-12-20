#include "itemui.h"
#include <algorithm>
#include <cstring>

bool sameContainer(const Place &a, const Place &b) { return a.kind == b.kind && (a.kind == Place::Floor || a.same(b)); }
bool isBag(const Item &item, uint32_t who) {
    const ItemType &t = itemTypes[item.type];
    return t.capacity && item.place.kind == Place::Worn && item.place.id == who && (t.category == Bag || inHand(item.place.slot));
}
const char *number(float v, int digits) {
    char text[32];
    snprintf(text, sizeof text, "%.*f", digits, v);
    if (char *dot = strchr(text, '.'))
        *dot = ',';
    return TextFormat("%s", text);
}
const char *amount(float v) { return number(v, v < .0095f ? 3 : v < 99.95f ? 2 : 1); }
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
const char *quickLabel(int slot) {
    static const char *const labels[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"};
    static_assert(sizeof labels / sizeof *labels == Carrier::quickSlots, "a key for each place of the quick bar");
    return labels[slot];
}
int quickKey(int slot) { return slot < 9 ? KEY_ONE + slot : KEY_ZERO; }
unsigned quickShown(const Options &o, const Simulation &game, bool dragging) {
    unsigned shown = 0;
    for (int i = 0; i < Carrier::quickSlots; i++)
        if (!(o.quickHidden >> i & 1) && (!o.quickEmpty || dragging || game.items.get(game.carrier.quick[i])))
            shown |= 1u << i;
    return shown;
}
Rectangle quickPlace(int slot, float scale, const Options &o, unsigned shown) {
    if (!(shown >> slot & 1))
        return {-1000, -1000, 0, 0};
    const float k = quickSizes[o.quickSize], w = quickW * k, h = quickH * k;
    int count = 0, before = 0;
    for (int i = 0; i < Carrier::quickSlots; i++)
        if (shown >> i & 1)
            count++, before += i < slot;
    float left = (GetScreenWidth() / scale - w * count) / 2;
    return {left + before * w + 2, GetScreenHeight() / scale - h - 8, w - 4, h};
}
int quickUnder(Vector2 at, float scale, const Options &o, unsigned shown) {
    for (int i = 0; i < Carrier::quickSlots; i++)
        if (CheckCollisionPointRec(at, quickPlace(i, scale, o, shown)))
            return i;
    return -1;
}
void ItemMenu::open(ItemId id, Vector2 at) {
    item = id;
    corner = at;
    picks.clear();
    targets.clear();
}
void ItemMenu::send(Simulation &game, Place to, bool half) {
    // Places on the body take one item.
    size_t n = to.kind == Place::Worn ? std::min<size_t>(1, picks.size()) : picks.size();
    for (size_t i = 0; i < n; i++)
        if (const Item *it = game.items.get(picks[i].item))
            game.carrier.order({picks[i].item, half ? (it->count + 1) / 2 : picks[i].count, to});
}
void ItemMenu::draw(Simulation &game, const Canvas &c, const Pointer &mouse, float scale) {
    Items &items = game.items;
    Carrier &me = game.carrier;
    if (!items.get(item)) {
        item = 0;
        return;
    }
    const Item it = *items.get(item);
    const ItemType &t = itemTypes[it.type];
    bool mine = items.onBody(it.place, me.who), worn = it.place.kind == Place::Worn && !inHand(it.place.slot);
    bool stuck = strict && mine && it.favorite;
    enum { Wear, WearAlt, Hold, OffHold, OneHand, Other, Half, One, Drop, Quick, Star, Count };
    constexpr int most = Count + 16;
    const char *names[most] = {};
    if (picks.size() == 1) {
        const bool there = it.place.kind == Place::Worn && it.place.id == me.who;
        const Slot spot = items.spot(it.type, me.who);
        if (t.wear != NoSlot && !(there && !inHand(it.place.slot) && slotKind(it.place.slot) == slotKind(t.wear)))
            names[Wear] = t.category == Clothing ? "Vestir" : TextFormat("Equipar: %s", slotNames[spot]);
        if (t.alt != NoSlot && !(there && it.place.slot == t.alt))
            names[WearAlt] = TextFormat("Usar como: %s", slotNames[t.alt]);
        const Items::Grip g = items.grip(me.who);
        if (g.main != item || (t.twoHanded && g.off))
            names[Hold] = t.twoHanded ? "Segurar com as duas mãos" : "Segurar na mão principal";
        if (g.off != item)
            names[OffHold] = "Segurar na mão secundária";
        if (t.twoHanded && g.main != item && g.off && g.off != item)
            names[OneHand] = "Segurar com uma mão só";
        if (it.count > 1 && !picks[0].count && !stuck)
            names[Half] = mine ? "Guardar metade perto" : "Pegar metade", names[One] = mine ? "Guardar 1 perto" : "Pegar 1";
        if (mine)
            names[Quick] = "Barra rápida";
    }
    // Containers offered by name replace the general "put away".
    if (!mine || worn || (targets.empty() && !stuck))
        names[Other] = mine ? (worn ? "Tirar e guardar com você" : "Guardar perto") : "Pegar";
    if (it.place.kind != Place::Floor && !stuck)
        names[Drop] = "Largar no chão";
    names[Star] = it.favorite ? "Tirar dos favoritos" : strict ? "Favoritar (não sai de você)" : "Favoritar (fica fora das ações em grupo)";
    for (size_t i = 0; i < targets.size() && Count + i < most; i++) {
        const Place &p = targets[i].place;
        if (!sameContainer(p, it.place) && (!stuck || items.onBody(p, me.who)) && !me.refuse(items, game.world, {item, picks[0].count, p}))
            names[Count + i] = targets[i].name;
    }
    constexpr const char *into = "Pôr em: ";
    constexpr float box = 21; // One number of the quick bar, inside its line.
    const float row = 28, lead = c.width(into, 17), boxes = box * Carrier::quickSlots + 10;
    int quickPick = -1;
    const char *swap = nullptr; // Item that a click on the number under the mouse replaces.
    int n = 0;
    float w = 0;
    for (int i = 0; i < most; i++)
        if (names[i])
            n++, w = std::max(w, c.width(names[i], 17) + (i >= Count ? lead : 0) + (i == Quick ? boxes : 0) + 28);
    float x = std::min(corner.x, GetScreenWidth() / scale - w - 4), y = std::min(corner.y, GetScreenHeight() / scale - n * row - 4);
    DrawRectangleRec({x, y, w, n * row}, {8, 8, 8, 250});
    int picked = -1;
    for (int i = 0, k = 0; i < most; i++) {
        if (!names[i])
            continue;
        Rectangle r{x, y + k++ * row, w, row};
        bool over = CheckCollisionPointRec(mouse.at, r);
        if (i == Quick) { // The ten numbers: filled ones in the colour of the theme, this item's one solid.
            c.label(names[i], r.x + 12, r.y + 5, 17, paper);
            for (int q = 0; q < Carrier::quickSlots; q++) {
                const Rectangle b{r.x + r.width - 8 - (Carrier::quickSlots - q) * box, r.y + 4, box - 2, row - 8};
                const ItemId there = items.get(me.quick[q]) ? me.quick[q] : 0;
                const bool on = CheckCollisionPointRec(mouse.at, b);
                DrawRectangleRec(b, there == item ? c.accent : on ? Fade(WHITE, .25f) : Fade(WHITE, .06f));
                DrawRectangleLinesEx(b, c.line, there ? c.accent : faint);
                c.centered(quickLabel(q), b.x + b.width / 2, b.y + 2, 15, there == item ? c.onAccent() : there ? c.accent : muted);
                if (on)
                    quickPick = q, swap = there && there != item ? items.type(there).name : nullptr;
            }
            if (over && mouse.pressed && quickPick >= 0)
                picked = i;
            continue;
        }
        if (over)
            DrawRectangleRec(r, c.accent);
        if (i >= Count)
            c.label(into, r.x + 12, r.y + 5, 17, over ? c.onAccent() : muted);
        c.label(names[i], r.x + 12 + (i >= Count ? lead : 0), r.y + 5, 17, over ? c.onAccent() : paper);
        if (over && mouse.pressed)
            picked = i;
    }
    DrawRectangleLinesEx({x, y, w, n * row}, c.line, faint);
    if (swap) { // What leaves the quick bar.
        const char *text = TextFormat("Troca: %s", swap);
        DrawRectangleRec({x, y + n * row, c.width(text, 15) + 16, 22}, {8, 8, 8, 250});
        c.label(text, x + 8, y + n * row + 2, 15, muted);
    }
    Place there = mine ? away : take;
    if (picked >= Count)
        send(game, targets[picked - Count].place);
    switch (picked) {
    case Wear: send(game, Place::worn(items.spot(it.type, me.who), me.who)); break;
    case WearAlt: send(game, Place::worn(t.alt, me.who)); break;
    case Hold: send(game, Place::worn(MainHand, me.who)); break;
    case OffHold: send(game, Place::worn(OffHand, me.who)); break;
    case OneHand: me.order({item, 0, Place::worn(MainHand, me.who), true}); break;
    case Other: send(game, worn ? bodyPlace : there); break;
    case Half: send(game, there, true); break;
    case One: me.order({item, 1, there}); break;
    case Drop: send(game, floorPlace); break;
    case Quick: me.assign(items, quickPick, item); break;
    case Star:
        for (const Order &o : picks)
            items.favorite(o.item, !it.favorite);
    }
    if (mouse.pressed)
        item = 0;
}

bool searchMatch(const ItemType &t, const char *wanted) {
    if (!wanted[0])
        return true;
    char name[96];
    fold(t.name, name, sizeof name);
    if (strstr(name, wanted))
        return true;
    fold(categoryNames[t.category], name, sizeof name);
    return strstr(name, wanted);
}
static int previous(const char *t, int at) {
    do
        at--;
    while (at > 0 && (t[at] & 0xC0) == 0x80);
    return std::max(at, 0);
}
static int following(const char *t, int at) {
    if (!t[at])
        return at;
    do
        at++;
    while ((t[at] & 0xC0) == 0x80);
    return at;
}
static bool pressed(int key) { return IsKeyPressed(key) || IsKeyPressedRepeat(key); }

bool SearchField::type() {
    bool edited = false;
    int n = int(strlen(text)), letters = 0;
    for (int i = 0; text[i]; i++)
        letters += (text[i] & 0xC0) != 0x80;
    for (int key; (key = GetCharPressed());) {
        int bytes = 0;
        const char *utf = CodepointToUTF8(key, &bytes);
        if (key >= 32 && key < 256 && letters < most && n + bytes < int(sizeof text)) {
            memmove(text + caret + bytes, text + caret, n - caret + 1);
            memcpy(text + caret, utf, bytes);
            caret += bytes, n += bytes, letters++, edited = true;
        }
    }
    if (pressed(KEY_BACKSPACE) && caret) {
        int at = previous(text, caret);
        memmove(text + at, text + caret, n - caret + 1);
        caret = at, edited = true;
    }
    if (pressed(KEY_DELETE) && text[caret]) {
        int end = following(text, caret);
        memmove(text + caret, text + end, n - end + 1);
        edited = true;
    }
    if (pressed(KEY_LEFT))
        caret = previous(text, caret);
    if (pressed(KEY_RIGHT))
        caret = following(text, caret);
    if (IsKeyPressed(KEY_HOME))
        caret = 0;
    if (IsKeyPressed(KEY_END))
        caret = int(strlen(text));
    if (edited)
        fold(text, wanted, sizeof wanted);
    return edited;
}

void SearchField::draw(const Canvas &c, Rectangle box, float size, bool active, const char *hint, Color ink,
                       Color faint) {
    const float x = box.x + 6, room = box.width - 12, y = box.y + (box.height - size) / 2 - 1;
    if (!text[0]) {
        caret = first = 0;
        fitted(c, hint, x, y, size, room, faint);
    }
    char part[sizeof text];
    auto span = [&](int from, int to) { // Width of the bytes from..to.
        memcpy(part, text + from, to - from);
        part[to - from] = 0;
        return c.width(part, size);
    };
    // The caret stays in sight, and deleting brings back what was hidden at the left.
    first = std::min(first, caret);
    while (first < caret && span(first, caret) > room)
        first = following(text, first);
    while (first > 0 && span(previous(text, first), int(strlen(text))) <= room)
        first = previous(text, first);
    int last = first;
    while (text[last] && span(first, following(text, last)) <= room)
        last = following(text, last);
    span(first, last);
    c.label(part, x, y, size, ink);
    if (active && int(GetTime() * 2) % 2 == 0)
        DrawRectangleRec({x + span(first, caret), box.y + 4, 1.5f, box.height - 8}, ink);
    if (c.click && c.hover(box.x, box.y, box.width, box.height)) { // Nearest gap between letters.
        caret = first;
        for (int at = first; at < last;) {
            int next = following(text, at);
            if (c.mouse.x < x + (span(first, at) + span(first, next)) / 2)
                break;
            caret = at = next;
        }
    }
}
