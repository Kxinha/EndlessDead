#include "itemui.h"
#include <cstring>

bool sameContainer(const Place &a, const Place &b) { return a.kind == b.kind && (a.kind == Place::Floor || a.same(b)); }
bool isBag(const Item &item, uint32_t who) {
    const ItemType &t = itemTypes[item.type];
    return t.capacity && item.place.kind == Place::Worn && item.place.id == who && (t.category == Bag || item.place.slot == Hands);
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
Rectangle quickPlace(int slot, float scale) {
    float left = (GetScreenWidth() / scale - quickW * Carrier::quickSlots) / 2;
    return {left + slot * quickW + 2, GetScreenHeight() / scale - quickH - 8, quickW - 4, quickH};
}
int quickUnder(Vector2 at, float scale) {
    for (int i = 0; i < Carrier::quickSlots; i++)
        if (CheckCollisionPointRec(at, quickPlace(i, scale)))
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
    bool mine = items.onBody(it.place, me.who), worn = it.place.kind == Place::Worn && it.place.slot != Hands;
    bool stuck = strict && mine && it.favorite;
    enum { Wear, Hold, Other, Half, One, Drop, Quick, Star, Count };
    constexpr int most = Count + 16;
    const char *names[most] = {};
    if (picks.size() == 1) {
        if (t.wear != NoSlot && !worn)
            names[Wear] = t.category == Clothing ? "Vestir" : "Equipar";
        if (!it.place.same(Place::worn(Hands, me.who)))
            names[Hold] = "Segurar nas mãos";
        if (it.count > 1 && !picks[0].count && !stuck)
            names[Half] = mine ? "Guardar metade perto" : "Pegar metade", names[One] = mine ? "Guardar 1 perto" : "Pegar 1";
        if (mine)
            names[Quick] = "Pôr na barra rápida";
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
    const float row = 28, lead = c.width(into, 17);
    int n = 0;
    float w = 0;
    for (int i = 0; i < most; i++)
        if (names[i])
            n++, w = std::max(w, c.width(names[i], 17) + (i >= Count ? lead : 0) + 28);
    float x = std::min(corner.x, GetScreenWidth() / scale - w - 4), y = std::min(corner.y, GetScreenHeight() / scale - n * row - 4);
    DrawRectangleRec({x, y, w, n * row}, {8, 8, 8, 250});
    int picked = -1;
    for (int i = 0, k = 0; i < most; i++) {
        if (!names[i])
            continue;
        Rectangle r{x, y + k++ * row, w, row};
        bool over = CheckCollisionPointRec(mouse.at, r);
        if (over)
            DrawRectangleRec(r, c.accent);
        if (i >= Count)
            c.label(into, r.x + 12, r.y + 5, 17, over ? c.onAccent() : muted);
        c.label(names[i], r.x + 12 + (i >= Count ? lead : 0), r.y + 5, 17, over ? c.onAccent() : paper);
        if (over && mouse.pressed)
            picked = i;
    }
    DrawRectangleLinesEx({x, y, w, n * row}, c.line, faint);
    Place there = mine ? away : take;
    int free = 0;
    while (free < Carrier::quickSlots - 1 && items.get(me.quick[free]))
        free++;
    if (picked >= Count)
        send(game, targets[picked - Count].place);
    switch (picked) {
    case Wear: send(game, Place::worn(t.wear, me.who)); break;
    case Hold: send(game, Place::worn(Hands, me.who)); break;
    case Other: send(game, worn ? bodyPlace : there); break;
    case Half: send(game, there, true); break;
    case One: me.order({item, 1, there}); break;
    case Drop: send(game, floorPlace); break;
    case Quick: me.assign(items, free, item); break;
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
bool typeText(char *text, size_t size) {
    bool edited = false;
    size_t n = strlen(text);
    for (int key; (key = GetCharPressed());) {
        int bytes = 0;
        const char *utf = CodepointToUTF8(key, &bytes);
        if (key >= 32 && key < 256 && n + bytes < size) {
            memcpy(text + n, utf, bytes);
            text[n += bytes] = 0;
            edited = true;
        }
    }
    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && n) {
        do
            n--;
        while (n && (text[n] & 0xC0) == 0x80);
        text[n] = 0;
        edited = true;
    }
    return edited;
}
