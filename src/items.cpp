#include "items.h"
#include "condition.h"
#include <algorithm>
#include <cmath>

static constexpr ItemType treating(ItemType type, uint16_t needs) {
    type.treats = needs;
    return type;
}
// Percent stopped of cold, wind, water, bullets and cuts, in every region it covers.
static constexpr ItemType covering(ItemType type, uint32_t regions, uint8_t cold, uint8_t wind, uint8_t water,
                                   uint8_t bullets, uint8_t cuts) {
    type.covers = regions;
    type.guards[guard::Cold] = cold, type.guards[guard::Wind] = wind, type.guards[guard::Water] = water;
    type.guards[guard::Bullets] = bullets, type.guards[guard::Cuts] = cuts;
    return type;
}
static constexpr uint32_t trunk = region::bit(region::Chest) | region::bit(region::Belly),
                          shortSleeves = trunk | region::both(region::Shoulder) | region::both(region::UpperArm),
                          longSleeves = shortSleeves | region::both(region::Elbow) | region::both(region::Forearm),
                          trousers = region::bit(region::Groin) | region::both(region::Thigh) | region::both(region::Knee) | region::both(region::Shin);
// Add new items here. Weights and sizes are rounded from real products.
const ItemType itemTypes[] = {
    // id, name, category, kg, litres, length cm, worn on, capacity L, opening cm, access s
    covering({"camiseta", "Camiseta", Clothing, .2f, 1, 30, Torso}, shortSleeves, 10, 5, 2, 0, 2),
    covering({"jaqueta", "Jaqueta", Clothing, 1.1f, 6, 50, Coat, 3, 22, .15f}, longSleeves, 45, 60, 50, 0, 25),
    covering({"calca", "Calça jeans", Clothing, .7f, 3, 40, Legs, 2.5f, 18, .1f}, trousers, 15, 20, 5, 0, 12),
    covering({"botas", "Botas", Clothing, 1.4f, 7, 32, Feet}, region::both(region::Foot), 40, 70, 85, 0, 40),
    covering({"bone", "Boné", Clothing, .1f, 1.5f, 26, Cap}, region::bit(region::Head), 10, 10, 10, 0, 3),
    covering({"capacete", "Capacete balístico", Clothing, 1.5f, 6, 28, Cap}, region::bit(region::Head), 15, 40, 90, 45, 70),
    covering({"balaclava", "Balaclava", Clothing, .08f, .4f, 22, HeadUnder},
             region::bit(region::Head) | region::bit(region::Face) | region::bit(region::Neck), 35, 25, 5, 0, 4),
    covering({"cachecol", "Cachecol", Clothing, .2f, 1.2f, 25, Neck}, region::bit(region::Neck), 40, 35, 8, 0, 8),
    covering({"colete", "Colete balístico", Clothing, 2.8f, 7, 48, Vest}, trunk, 20, 30, 40, 60, 50),
    covering({"luvas", "Luvas de couro", Clothing, .15f, .5f, 24, Gloves}, region::both(region::Hand), 30, 55, 45, 0, 30),
    {"cinto", "Cinto de ferramentas", Bag, .5f, 1.2f, 30, Belt, 4, 45, .05f},
    {"pochete", "Pochete", Bag, .3f, 1, 28, Pouch, 3, 24, .1f},
    {"mochila", "Mochila de trilha", Bag, 1.4f, 8, 60, Back, 35, 60, .35f},
    {"mochila_escolar", "Mochila escolar", Bag, .7f, 4, 45, Back, 18, 42, .3f},
    treating({"agua", "Garrafa de água", Food, 1.05f, 1.1f, 28}, need::bit(need::Water)),
    treating({"feijao", "Feijão enlatado", Food, .46f, .45f, 11}, need::bit(need::Food)),
    treating({"barra", "Barra de cereal", Food, .03f, .05f, 12}, need::bit(need::Food)),
    treating({"arroz", "Saco de arroz", Food, 5, 6, 38}, need::bit(need::Food)),
    treating({"bandagem", "Bandagem", Medical, .04f, .15f, 8}, need::bit(need::Wounds)),
    treating({"gaze", "Gaze", Medical, .02f, .08f, 10}, need::bit(need::Wounds)),
    treating({"atadura", "Atadura", Medical, .05f, .2f, 12}, need::bit(need::Wounds)),
    treating({"torniquete", "Torniquete", Medical, .08f, .2f, 17}, need::bit(need::Wounds)),
    treating({"tala", "Tala", Medical, .12f, .5f, 23}, need::bit(need::Wounds)),
    treating({"antisseptico", "Antisséptico", Medical, .25f, .3f, 15}, need::bit(need::Wounds)),
    treating({"analgesico", "Analgésico", Medical, .03f, .1f, 11}, need::bit(need::Painless) | need::bit(need::Feverless)),
    treating({"betabloqueador", "Betabloqueador", Medical, .03f, .1f, 11}, need::bit(need::Courage)),
    treating({"sonifero", "Remédio para dormir", Medical, .03f, .1f, 11}, need::bit(need::Sleep) | need::bit(need::Breath)),
    treating({"calmante", "Calmante", Medical, .05f, .1f, 10}, need::bit(need::Calm)),
    treating({"antidepressivo", "Antidepressivo", Medical, .03f, .1f, 11}, need::bit(need::Mood)),
    treating({"antibiotico", "Antibiótico", Medical, .03f, .1f, 11}, need::bit(need::Immunity)),
    treating({"antiemetico", "Remédio para enjoo", Medical, .03f, .1f, 11}, need::bit(need::Stomach)),
    treating({"manta", "Manta térmica", Medical, .06f, .3f, 12}, need::bit(need::Warmth)),
    treating({"toalha", "Toalha", Supply, .4f, 2, 30}, need::bit(need::Dryness)),
    {"martelo", "Martelo", Tool, .9f, 1.2f, 33},
    {"serrote", "Serrote", Tool, .5f, 1.5f, 50},
    {"chave_fenda", "Chave de fenda", Tool, .15f, .2f, 22},
    {"lanterna", "Lanterna", Tool, .3f, .4f, 18},
    {"pe_de_cabra", "Pé de cabra", Tool, 2, 1.5f, 60},
    {"machado", "Machado", Weapon, 1.6f, 3, 70},
    {"faca", "Faca", Weapon, .25f, .4f, 28},
    {"taco", "Taco de beisebol", Weapon, .95f, 2.5f, 84},
    {"espingarda", "Espingarda", Weapon, 3.4f, 6, 115, Shoulder},
    {"cartucho", "Cartucho calibre 12", Ammo, .045f, .03f, 7},
    {"prego", "Prego", Supply, .004f, .002f, 7},
    {"tabua", "Tábua", Supply, 3, 6, 120},
    {"fita", "Fita adesiva", Supply, .2f, .4f, 11},
    {"pilha", "Pilha", Supply, .024f, .008f, 5},
    {"corda", "Corda", Supply, 1.2f, 3, 30},
    {"galao", "Galão de gasolina", Supply, 4.6f, 6.5f, 32},
};
const int itemTypeCount = sizeof(itemTypes) / sizeof(*itemTypes);
const char *const slotNames[Slots] = {"Nas mãos", "Cabeça", "Camisa", "Casaco", "Calça", "Calçado", "Costas", "Ombro",
                                      "Cinto", "Pochete", "Touca", "Acessório da cabeça", "Olhos", "Máscara", "Pescoço",
                                      "Camisa de baixo", "Colete", "Acessório do colete", "Luvas", "Luvas de baixo",
                                      "Calça de baixo", "Calça de cima", "Meias", "Sobrecinto"};
// The window draws them in this order: top, five on the left, five on the right, bottom.
const WearGroup wearGroups[wearGroupCount] = {
    {"Cabeça", {Cap, HeadGear, HeadUnder, NoSlot}},
    {"Rosto", {Eyes, Mask, NoSlot, NoSlot}},
    {"Tronco", {Torso, Coat, TorsoUnder, NoSlot}},
    {"Colete", {Vest, VestGear, NoSlot, NoSlot}},
    {"Luvas", {Gloves, GlovesUnder, NoSlot, NoSlot}},
    {"Pernas", {Legs, LegsOver, LegsUnder, NoSlot}},
    {"Pescoço", {Neck, NoSlot, NoSlot, NoSlot}},
    {"Costas", {Back, NoSlot, NoSlot, NoSlot}},
    {"Ombro", {Shoulder, NoSlot, NoSlot, NoSlot}},
    {"Cintura", {Belt, OverBelt, Pouch, NoSlot}},
    {"Mãos", {Hands, NoSlot, NoSlot, NoSlot}},
    {"Pés", {Feet, Socks, NoSlot, NoSlot}},
};
const char *const categoryNames[Categories] = {"Comida", "Saúde", "Ferramenta", "Arma", "Munição", "Material", "Roupa", "Recipiente"};
static constexpr float slack = .001f; // Litres and kilograms lost to rounding.

int findItemType(const std::string &id) {
    for (int i = 0; i < itemTypeCount; i++)
        if (id == itemTypes[i].id)
            return i;
    return -1;
}
ItemId Items::add(int type, int count, Place place) {
    size_t i = list.size();
    if (spare.empty())
        list.emplace_back();
    else {
        i = spare.back();
        spare.pop_back();
    }
    Item &item = list[i];
    item.type = uint16_t(type);
    item.count = uint16_t(std::clamp(count, 1, itemTypes[type].stacks() ? maxCount : 1));
    item.favorite = false;
    item.place = place;
    revision++;
    return idAt(i);
}
const Item *Items::get(ItemId id) const {
    size_t i = (id & 0xfffff) - size_t(1);
    return id && i < list.size() && list[i].count && idAt(i) == id ? &list[i] : nullptr;
}
void Items::erase(ItemId id) {
    size_t i = (id & 0xfffff) - 1;
    list[i].count = 0;
    list[i].generation = (list[i].generation + 1) & 0xfff;
    spare.push_back(uint32_t(i));
}
void Items::favorite(ItemId id, bool on) {
    if (Item *item = edit(id)) {
        item->favorite = on;
        revision++;
    }
}
float Items::kg(ItemId id, int count) const {
    const Item &item = *get(id);
    const ItemType &t = itemTypes[item.type];
    return t.kg * (count ? count : item.count) + (t.capacity ? heldKg(Place::inside(id)) : 0);
}
float Items::litres(ItemId id, int count) const {
    const Item &item = *get(id);
    const ItemType &t = itemTypes[item.type];
    return t.litres * (count ? count : item.count) + (t.capacity ? held(Place::inside(id)) : 0);
}
float Items::held(Place place) const {
    float sum = 0;
    each([&](ItemId id, const Item &item) {
        if (item.place.same(place))
            sum += litres(id);
    });
    return sum;
}
float Items::heldKg(Place place) const {
    float sum = 0;
    each([&](ItemId id, const Item &item) {
        if (place.kind == Place::Body ? item.place.kind == Place::Worn && item.place.id == place.id
                                      : item.place.same(place))
            sum += kg(id);
    });
    return sum;
}
ItemId Items::worn(Slot slot, uint32_t who) const {
    ItemId found = 0;
    each([&](ItemId id, const Item &item) {
        if (item.place.same(Place::worn(slot, who)))
            found = id;
    });
    return found;
}
Place Items::root(Place place) const {
    while (place.kind == Place::Inside) {
        const Item *bag = get(place.id);
        place = bag ? bag->place : Place{};
    }
    return place;
}
bool Items::onBody(Place place, uint32_t who) const {
    place = root(place);
    return place.kind == Place::Worn && place.id == who;
}
const char *Items::refuse(ItemId id, int count, Place to, Storage storage) const {
    const Item *item = get(id);
    if (!item || to.kind == Place::None)
        return "não está mais lá";
    const ItemType &t = itemTypes[item->type];
    // From outside in: every bag around the target must also have room for the new volume.
    float extra = litres(id, count);
    for (Place p = to; p.kind == Place::Inside;) {
        const Item *bag = get(p.id);
        if (!bag)
            return "não está mais lá";
        if (p.id == id)
            return "não cabe dentro de si mesmo";
        p = bag->place;
    }
    auto holds = [&](Place place) { // The item is already somewhere inside.
        for (Place p = item->place;; p = get(p.id)->place) {
            if (p.same(place))
                return true;
            if (p.kind != Place::Inside)
                return false;
        }
    };
    for (Place p = to; p.kind == Place::Inside || p.kind == Place::Furniture;) {
        bool bag = p.kind == Place::Inside;
        const ItemType *c = bag ? &type(p.id) : nullptr;
        if (p.same(to) && t.length > (bag ? c->opening : storage.opening))
            return "não cabe pelo comprimento";
        float room = bag ? c->capacity : storage.litres;
        if (!holds(p) && held(p) + extra > room + slack)
            return "sem espaço";
        if (!bag)
            break;
        p = get(p.id)->place;
    }
    if (to.kind == Place::Worn) {
        if (to.slot != Hands && t.wear != to.slot)
            return "não se usa aí";
        ItemId other = worn(Slot(to.slot), to.id);
        if (other && other != id)
            return "o lugar está ocupado";
    }
    Place end = root(to);
    if (end.kind == Place::Worn && !onBody(item->place, end.id) && carried(end.id) + kg(id, count) > carryLimit + slack)
        return "peso demais para carregar";
    return nullptr;
}
ItemId Items::put(ItemId id, int count, Place to) {
    Item item = *get(id);
    count = count <= 0 ? item.count : std::min<int>(count, item.count);
    ItemId twin = 0;
    if (itemTypes[item.type].stacks() && (to.kind == Place::Inside || to.kind == Place::Furniture))
        each([&](ItemId other, const Item &o) {
            if (!twin && other != id && o.type == item.type && o.favorite == item.favorite && o.place.same(to) &&
                o.count + count <= maxCount)
                twin = other;
        });
    revision++;
    if (twin) {
        edit(twin)->count += count;
        if (count == item.count)
            erase(id);
        else
            edit(id)->count -= count;
        return twin;
    }
    if (count == item.count) {
        edit(id)->place = to;
        return id;
    }
    edit(id)->count -= count;
    ItemId part = add(item.type, count, to);
    edit(part)->favorite = item.favorite;
    return part;
}
std::string Items::check() const {
    std::string error;
    int used[Slots] = {};
    each([&](ItemId id, const Item &item) {
        const ItemType &t = itemTypes[item.type];
        const Place &p = item.place;
        if (!t.stacks() && item.count != 1)
            error = std::string("pilha de ") + t.id;
        if (p.kind == Place::None || p.kind >= Place::Body)
            error = std::string("sem lugar: ") + t.id;
        if (p.kind == Place::Worn && p.id == 0 && (++used[p.slot] > 1 || (p.slot != Hands && t.wear != p.slot)))
            error = std::string("vestido errado: ") + t.id;
        if (p.kind == Place::Inside) {
            const Item *bag = get(p.id);
            if (!bag || itemTypes[bag->type].opening < t.length)
                error = std::string("recipiente errado: ") + t.id;
        }
        if (t.capacity && held(Place::inside(id)) > t.capacity + .01f)
            error = std::string("cheio demais: ") + t.id;
    });
    return error.empty() && carried() > carryLimit + .01f ? "peso demais" : error;
}
