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
static constexpr ItemType alsoOn(ItemType type, Slot slot) {
    type.alt = slot;
    return type;
}
static constexpr ItemType withMounts(ItemType type) {
    type.mounts = true;
    return type;
}
static constexpr ItemType bothHands(ItemType type) {
    type.twoHanded = true;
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
    covering(withMounts({"capacete", "Capacete balístico", Clothing, 1.5f, 6, 28, Cap}), region::bit(region::Head), 15, 40, 90, 45, 70),
    covering({"balaclava", "Balaclava", Clothing, .08f, .4f, 22, Face},
             region::bit(region::Head) | region::bit(region::Face) | region::bit(region::Neck), 35, 25, 5, 0, 4),
    covering({"cachecol", "Cachecol", Clothing, .2f, 1.2f, 25, Neck}, region::bit(region::Neck), 40, 35, 8, 0, 8),
    covering(withMounts({"colete", "Colete balístico", Clothing, 2.8f, 7, 48, Vest}), trunk, 20, 30, 40, 60, 50),
    covering({"luvas", "Luvas de couro", Clothing, .15f, .5f, 24, Gloves}, region::both(region::Hand), 30, 55, 45, 0, 30),
    covering(alsoOn({"shemagh", "Shemagh", Clothing, .25f, 1, 30, Neck}, Face),
             region::bit(region::Neck) | region::bit(region::Face), 30, 40, 10, 0, 6),
    covering({"oculos_protecao", "Óculos de proteção", Clothing, .1f, .5f, 18, Goggles}, region::bit(region::Face), 0, 40, 30, 5, 30),
    covering({"protetor_pescoco", "Protetor de pescoço balístico", Clothing, .6f, 1.5f, 30, NeckGuard},
             region::bit(region::Neck), 10, 20, 10, 40, 60),
    covering({"ombreiras", "Ombreiras anti-tumulto", Clothing, .6f, 3, 28, Shoulders}, region::both(region::Shoulder), 5, 10, 0, 5, 60),
    covering({"cotoveleiras", "Cotoveleiras", Clothing, .3f, 1.2f, 22, Elbows}, region::both(region::Elbow), 5, 5, 0, 0, 50),
    covering({"antebraco_revista", "Protetor de antebraço de revista", Clothing, .4f, 1, 26, Forearms},
             region::both(region::Forearm), 5, 10, 0, 0, 45),
    covering({"joelheiras", "Joelheiras táticas", Clothing, .4f, 1.5f, 24, Knees}, region::both(region::Knee), 5, 5, 0, 0, 55),
    covering({"caneleiras", "Caneleiras", Clothing, .5f, 2, 38, Shins}, region::both(region::Shin), 5, 10, 0, 0, 60),
    {"porta_carregador", "Porta-carregadores", Bag, .2f, .6f, 20, MagPouch, 1.2f, 20, .05f},
    {"bornal_coxa", "Bornal de perna", Bag, .4f, 1, 30, ThighBag, 2.5f, 24, .1f},
    withMounts({"cinto", "Cinto de ferramentas", Bag, .5f, 1.2f, 30, Belt, 4, 45, .05f}),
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
    {"lanterna", "Lanterna", Tool, .3f, .4f, 18, BeltLight},
    {"pe_de_cabra", "Pé de cabra", Tool, 2, 1.5f, 60},
    bothHands({"machado", "Machado", Weapon, 1.6f, 3, 70, BladeRight}),
    {"faca", "Faca", Weapon, .25f, .4f, 28, BladeRight},
    bothHands({"taco", "Taco de beisebol", Weapon, .95f, 2.5f, 84}),
    bothHands({"espingarda", "Espingarda", Weapon, 3.4f, 6, 115, BackWeapon}),
    {"pistola", "Pistola", Weapon, .9f, .6f, 20, Holster},
    {"cartucho", "Cartucho calibre 12", Ammo, .045f, .03f, 7},
    {"prego", "Prego", Supply, .004f, .002f, 7},
    {"tabua", "Tábua", Supply, 3, 6, 120},
    {"fita", "Fita adesiva", Supply, .2f, .4f, 11},
    {"pilha", "Pilha", Supply, .024f, .008f, 5},
    {"corda", "Corda", Supply, 1.2f, 3, 30},
    {"galao", "Galão de gasolina", Supply, 4.6f, 6.5f, 32},
};
const int itemTypeCount = sizeof(itemTypes) / sizeof(*itemTypes);
const char *const slotNames[Slots] = {
    "Mão principal", "Cabeça", "Camisa", "Casaco", "Calça", "Calçado", "Costas", "Arma no peito", "Cinto", "Pochete frontal",
    "Touca", "Visão noturna", "Óculos", "Máscara", "Pescoço", "Camisa de baixo", "Colete", "Acessório do colete", "Luvas",
    "Luvas de baixo", "Calça de baixo", "Calça de cima", "Meias", "Sobrecinto", "Mão secundária", "Ouvidos",
    "Óculos de proteção", "Rosto", "Protetor de pescoço", "Porta-carregadores", "Ombreiras", "Braçais", "Cotoveleiras",
    "Antebraços", "Pulso", "Virilha", "Coxais", "Joelheiras", "Caneleiras", "Bolsa de peito", "Lanterna do cinto",
    "Coldre direito", "Bornal direito", "Bornal esquerdo", "Arma nas costas 1", "Pochete traseira", "Arma nas costas 2",
    "Arma branca direita", "Arma branca esquerda", "Coldre esquerdo"};
Slot slotNeeds(int slot) {
    switch (slot) {
    case HeadGear: return Cap;
    case VestGear:
    case MagPouch: return Vest;
    case BeltLight:
    case OverBelt:
    case BladeRight:
    case BladeLeft:
    case Holster:
    case HolsterLeft: return Belt;
    default: return NoSlot;
    }
}
uint32_t slotRegions(int slot) {
    namespace r = region;
    switch (slot) {
    case NeckGuard: return r::bit(r::Neck);
    case Shoulders: return r::both(r::Shoulder);
    case UpperArms: return r::both(r::UpperArm);
    case Elbows: return r::both(r::Elbow);
    case Forearms: return r::both(r::Forearm);
    case Groin: return r::bit(r::Groin);
    case Thighs: return r::both(r::Thigh);
    case Knees: return r::both(r::Knee);
    case Shins: return r::both(r::Shin);
    default: return 0;
    }
}
// The window draws them in this order: the head on top, six on the left, six on the right, then the main hand,
// the feet and the other hand at the bottom. The right of the character is the left of the screen.
const WearGroup wearGroups[wearGroupCount] = {
    {"Cabeça", {Cap, HeadGear, HeadUnder, Ears, NoSlot}},
    {"Rosto", {Mask, Eyes, Goggles, Face, NoSlot}},
    {"Pescoço", {Neck, NeckGuard, NoSlot, NoSlot, NoSlot}},
    {"Tronco", {Torso, Coat, TorsoUnder, NoSlot, NoSlot}},
    {"Colete e peito", {Vest, MagPouch, VestGear, ChestBag, Shoulder}},
    {"Braços", {Elbows, Forearms, Shoulders, UpperArms, Wrist}},
    {"Luvas", {Gloves, GlovesUnder, NoSlot, NoSlot, NoSlot}},
    {"Costas", {Back, BackWeapon, BackWeapon2, NoSlot, NoSlot}},
    {"Cintura", {Belt, OverBelt, Pouch, PouchBack, BeltLight}},
    {"Armas do cinto", {BladeRight, BladeLeft, Holster, HolsterLeft, NoSlot}},
    {"Pernas", {Legs, LegsOver, LegsUnder, NoSlot, NoSlot}},
    {"Proteção das pernas", {Knees, Shins, Thighs, Groin, NoSlot}},
    {"Bornais", {ThighBag, LegBag, NoSlot, NoSlot, NoSlot}},
    {"Mão principal", {MainHand, NoSlot, NoSlot, NoSlot, NoSlot}},
    {"Pés", {Feet, Socks, NoSlot, NoSlot, NoSlot}},
    {"Mão secundária", {OffHand, NoSlot, NoSlot, NoSlot, NoSlot}},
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
bool Items::opened(int slot, uint32_t who) const {
    const Slot host = slotNeeds(slot);
    if (host == NoSlot)
        return true;
    const ItemId id = worn(host, who);
    return id && type(id).mounts;
}
Slot Items::spot(int type, uint32_t who) const {
    const ItemType &t = itemTypes[type];
    if (t.wear == NoSlot || (opened(t.wear, who) && !worn(t.wear, who)))
        return t.wear;
    for (int slot = 0; slot < Slots; slot++)
        if (!inHand(slot) && slotKind(slot) == slotKind(t.wear) && opened(slot, who) && !worn(Slot(slot), who))
            return Slot(slot);
    return t.wear;
}
Items::Grip Items::grip(uint32_t who) const {
    Grip g{worn(MainHand, who), worn(OffHand, who)};
    const bool heavy = g.main && type(g.main).twoHanded;
    g.both = heavy && !g.off;
    g.oneHanded = (heavy && g.off) || (g.off && type(g.off).twoHanded);
    return g;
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
    if (item->place.kind == Place::Worn && !item->place.same(to))
        for (int slot = 0; slot < Slots; slot++)
            if (slotNeeds(slot) == item->place.slot && worn(Slot(slot), item->place.id))
                return "tire antes o que está preso nele";
    if (to.kind == Place::Worn) {
        if (!t.fits(to.slot))
            return "não se usa aí";
        if (!opened(to.slot, to.id)) {
            const Slot host = slotNeeds(to.slot);
            return host == Cap ? "precisa de um capacete com encaixe" : host == Vest ? "precisa de um colete com encaixe"
                                                                                   : "precisa de um cinto com encaixe";
        }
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
        if (p.kind == Place::Worn && p.id == 0 && (++used[p.slot] > 1 || !t.fits(p.slot) ||
                                                    !opened(p.slot)))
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
