#undef NDEBUG
#include "../src/scene.h"
#include "../src/selection.h"
#include "../src/protection.h"
#include "../src/simulation.h"
#include "../src/treatment.h"
#include <cassert>
#include <cstring>
#include <map>
#include <random>
static int T(const char *id) { int t = findItemType(id); assert(t >= 0); return t; }
static const char *room = "sala -500 -500 500 500\ninicio 0 0 90\nmovel armario -50 -120\n";
struct Game : Simulation {
    ObjectId cabinet = 0;
    Game(const std::string &extra = "") {
        Start s;
        std::string error = readScene(room + extra, world, s, &items);
        if (!error.empty()) printf("%s\n", error.c_str());
        assert(error.empty());
        start(0, 0, 90);
        world.visit({-1, -2, 1, 0}, [&](ObjectId id, const Fixture &) { cabinet = id; });
        assert(cabinet);
        step({});
    }
    ItemId find(const char *id) {
        ItemId found = 0;
        items.each([&](ItemId i, const Item &o) { if (o.type == T(id)) found = i; });
        return found;
    }
    int settle() { // Steps until the queue ends.
        int n = 0;
        for (; !carrier.orders().empty(); n++) { step({}); assert(n < 100000); }
        assert(items.check().empty());
        return n;
    }
    void stay(const Order &o) { carrier.order(o); settle(); }
    std::map<int, int> census() {
        std::map<int, int> all;
        items.each([&](ItemId, const Item &o) { all[o.type] += o.count; });
        return all;
    }
};
static void selectUnits() {
    Items items;
    const ItemId cans = items.add(T("feijao"), 6, Place::floor(0, 0)), rope = items.add(T("corda"), 1, Place::floor(0, 0));
    Selection s;
    s.only(cans);
    assert(s.has(cans) && !s.part(cans) && s.has(cans, 4)); // The whole stack lights every unit.
    s.remove(cans, 4, 6);
    assert(s.part(cans) == 5 && !s.has(cans, 4) && !s.has(cans, 0) && s.has(cans, 5));
    s.add(cans);
    assert(!s.part(cans) && s.items.size() == 1);
    s.range(cans, 5, 3);
    s.add(cans, 3);
    s.add(rope);
    assert(s.part(cans) == 3 && s.items.size() == 2);
    items.put(cans, 2, Place::floor(1, 0)); // Four left: the fifth gives its place to another one.
    s.shrink(items);
    assert(s.part(cans) == 3 && s.has(cans, 2) && s.has(cans, 3) && s.has(cans, 4) && !s.has(cans, 5));
    s.forgetParts();
    assert(!s.has(cans) && s.has(rope) && s.units.empty());
    s.only(cans, 1);
    s.remove(cans, 1, 4);
    assert(s.items.empty() && s.units.empty());
}
static void treatments() {
    Condition c;
    Health h;
    auto &water = itemTypes[T("agua")], &pills = itemTypes[T("analgesico")], &gauze = itemTypes[T("gaze")];
    assert(!Urgency(c, h).any() && Urgency(c, h).reason(itemTypes[T("martelo")]) == -1);
    for (int n = 0; n <= need::Count; n++) { // Every need has something for it, except the weight carried.
        int found = 0;
        for (int i = 0; i < itemTypeCount; i++)
            found += (itemTypes[i].treats & need::bit(n)) != 0;
        assert(!found == (n == need::Load));
    }
    c.level[need::Water] = 80; // Still no effect.
    assert(!Urgency(c, h).any());
    c.level[need::Water] = 45, c.level[need::Feverless] = 30;
    Urgency u(c, h);
    assert(u.reason(water) == need::Water && u.of[need::Water] == 55 && u.reason(pills) == need::Feverless);
    assert(u.reason(gauze) == need::Wounds && !u.of[need::Wounds]);
    c.level[need::Painless] = 10; // The worst of the two.
    h.hurt(BoneLayer, bone::Skull, .5f);
    u = Urgency(c, h);
    assert(u.reason(pills) == need::Painless && u.of[need::Wounds] == 50);
}
static void protections() {
    Items items;
    assert(Protection(items, 0).of[guard::Cold][region::Chest] == 0);
    items.add(T("camiseta"), 1, Place::worn(Torso));
    items.add(T("jaqueta"), 1, Place::worn(Coat));
    items.add(T("colete"), 1, Place::worn(MainHand)); // Only carried.
    Protection p(items, 0);
    auto is = [](float a, float b) { return fabsf(a - b) < .01f; };
    assert(is(p.of[guard::Cold][region::Chest], 100 * (1 - .9f * .55f)) && is(p.of[guard::Cold][region::Forearm + 1], 45));
    assert(!p.of[guard::Bullets][region::Chest] && !p.of[guard::Cold][region::Hand] && !p.of[guard::Cold][region::Head]);
    assert(is(p.of[guard::Water][region::Chest], 51) && is(p.of[guard::Water][region::Forearm], 50));
    assert(Protection(items, 1).of[guard::Cold][region::Chest] == 0); // Someone else.
    for (int i = 0; i < itemTypeCount; i++) {
        const ItemType &t = itemTypes[i];
        assert(!t.covers || t.wear < Slots);
        for (int g : t.guards)
            assert(g < 100 && (t.covers || !g));
    }
    Condition c;
    assert(is(c.heat(region::Hand), 100));
    c.celsius[region::Hand] = 28, c.celsius[region::Head] = 39.25f;
    assert(is(c.heat(region::Hand), 0) && is(c.heat(region::Head), 50));
    for (int i = 0; i < region::Count; i++)
        assert(findRegion(regionNames[i]) == i);
    assert(findRegion("Asa") < 0);
}
int main() {
    selectUnits();
    protections();
    treatments();
    const std::string outfit = "veste calca\nveste cinto\nveste mochila\n";
    const Place body{Place::Body, 0, 0, 0, 0}, nearby{Place::Nearby, 0, 0, 0, 0};
    for (int i = 0; i < itemTypeCount; i++) {
        auto &t = itemTypes[i];
        assert(t.kg > 0 && t.litres > 0 && t.length && findItemType(t.id) == i);
        assert(!t.capacity == !t.opening);
    }
    for (int slot = 0; slot < Slots; slot++) { // Every place appears once in the window.
        int seen = 0;
        for (auto &g : wearGroups)
            seen += g.has(slot);
        assert(seen == 1 && slotNames[slot]);
    }
    { // Layers: a coat over a shirt, a pouch with a belt, but never two of the same.
        Game g("veste camiseta\nveste jaqueta\nveste cinto\nveste pochete\nitem camiseta 30 0\n");
        ItemId other = g.find("camiseta"), old = g.items.worn(Torso);
        g.stay({other, 0, Place::worn(Torso)});
        assert(g.items.worn(Torso) == other && g.items.worn(Coat) && g.items.worn(Belt) && g.items.worn(Pouch));
        assert(g.items.get(old)->place.kind != Place::Worn || g.items.get(old)->place.slot == MainHand);
        assert(!strcmp(g.items.refuse(old, 0, Place::worn(TorsoUnder)), "não se usa aí"));
    }
    { // Mistakes in scenes.
        World w; Start s;
        for (auto bad : {"item nada 0 0", "item prego 0", "item prego 900 0", "item mochila 0 0 2", "dentro tabua 0",
                         "item prego 0 0 0", "dentro galao 99"})
            assert(!readScene(std::string(room) + bad, w = World(), s).empty());
    }
    { // Capacity, length, weight and bags inside bags.
        Game g(outfit + "item espingarda 30 0\nitem arroz 30 0 12\nitem mochila_escolar 30 10\n");
        ItemId bag = g.items.worn(Back), gun = g.find("espingarda"), rice = g.find("arroz"), small = g.find("mochila_escolar");
        assert(!strcmp(g.items.refuse(gun, 0, Place::inside(bag)), "não cabe pelo comprimento"));
        assert(!strcmp(g.items.refuse(bag, 0, Place::inside(bag)), "não cabe dentro de si mesmo"));
        assert(!strcmp(g.items.refuse(rice, 6, Place::inside(bag)), "sem espaço"));
        assert(!g.items.refuse(rice, 5, Place::inside(bag)));
        assert(!strcmp(g.items.refuse(rice, 12, Place::worn(MainHand)), "peso demais para carregar"));
        assert(!strcmp(g.items.refuse(gun, 0, Place::worn(Cap)), "não se usa aí"));
        g.stay({small, 0, Place::inside(bag)});
        assert(!strcmp(g.items.refuse(bag, 0, Place::inside(small)), "não cabe dentro de si mesmo"));
        g.stay({rice, 2, Place::inside(small)}); // The outer bag grows with it.
        assert(g.items.held(Place::inside(bag)) == 16 && g.items.get(rice)->count == 10);
        g.stay({rice, 3, Place::inside(bag)});
        assert(!strcmp(g.items.refuse(rice, 1, Place::inside(small)), "sem espaço")); // Full outside, not inside.
        float kg = g.items.carried();
        assert(fabsf(kg - (.7f + .5f + 1.4f + .7f + 25)) < .01f);
        g.stay({gun, 0, body}); // Too long for bags: the hands.
        assert(g.items.worn(MainHand) == gun);
        g.stay({gun, 0, Place::worn(Shoulder)});
        assert(g.items.worn(Shoulder) == gun && !g.items.worn(MainHand));
        g.stay({gun, 0, nearby});
        assert(g.items.get(gun)->place.same(Place::furniture(g.cabinet)));
    }
    { // Stacks split and join. Times grow with weight and size. Distance stops a move.
        Game g(outfit + "item prego 30 0 60\nitem galao 30 10\nitem agua 30 0\n");
        ItemId nails = g.find("prego"), fuel = g.find("galao"), bag = g.items.worn(Back);
        float quickOne = Carrier::seconds(g.items, nails, 1, Place::inside(bag));
        float heavy = Carrier::seconds(g.items, fuel, 0, Place::inside(bag));
        assert(quickOne > .3f && quickOne < .9f && heavy > quickOne + .3f && heavy < 2);
        g.stay({nails, 20, Place::inside(bag)});
        assert(g.items.get(nails)->count == 40);
        int steps = 0;
        g.carrier.order({nails, 0, Place::inside(bag)});
        steps = g.settle();
        assert(steps > 40 && !g.items.get(nails) && g.items.get(g.find("prego"))->count == 60);
        g.carrier.order({fuel, 0, body});
        g.step({});
        g.start(4, 4, 0);
        g.settle();
        assert(g.items.get(fuel)->place.kind == Place::Floor && g.carrier.notice.find("longe") != std::string::npos);
        g.stay({g.find("prego"), 0, {Place::Floor, 0, 0, 0, 0}});
        Place p = g.items.get(g.find("prego"))->place;
        assert(p.kind == Place::Floor && hypotf(p.x - 4, p.z - 4) < 1);
    }
    { // Clothes swap places. Shortcuts draw, put back, and vanish with the item.
        Game g(outfit + "item mochila_escolar 30 0\nitem martelo 30 0\nitem faca 30 0\n");
        ItemId old = g.items.worn(Back), fresh = g.find("mochila_escolar"), hammer = g.find("martelo"), knife = g.find("faca");
        g.stay({fresh, 0, Place::worn(Back)});
        assert(g.items.worn(Back) == fresh && !g.items.onBody(g.items.get(old)->place));
        g.carrier.assign(g.items, 0, hammer);
        assert(!g.carrier.quick[0]);
        ItemId belt = g.items.worn(Belt);
        g.stay({hammer, 0, Place::inside(belt)});
        g.stay({knife, 0, Place::inside(belt)});
        g.carrier.assign(g.items, 0, hammer);
        g.carrier.assign(g.items, 1, knife);
        g.carrier.use(g.items, 0), g.settle();
        assert(g.items.worn(MainHand) == hammer);
        g.carrier.use(g.items, 1), g.settle(); // Puts the hammer back on its own.
        assert(g.items.worn(MainHand) == knife && g.items.get(hammer)->place.same(Place::inside(belt)));
        g.carrier.use(g.items, 1), g.settle();
        assert(!g.items.worn(MainHand) && g.items.get(knife)->place.same(Place::inside(belt)));
        g.carrier.assign(g.items, 3, hammer); // Moved, not copied.
        assert(!g.carrier.quick[0] && g.carrier.quick[3] == hammer);
        g.stay({hammer, 0, nearby});
        g.step({});
        assert(!g.carrier.quick[3] && g.carrier.quick[1] == knife);
    }
    { // Pockets before bags. Taking out of a bag never ends in another bag.
        Game g(outfit + "item prego 30 0 5\nitem mochila_escolar 30 0\nveste pochete\n");
        ItemId bag = g.items.worn(Back), nails = g.find("prego"), small = g.find("mochila_escolar");
        g.stay({nails, 0, Place::pockets()});
        assert(g.items.get(nails)->place.same(Place::inside(g.items.worn(Legs))));
        g.stay({small, 0, Place::inside(bag)});
        g.stay({small, 0, Place::pockets()}); // Too big for pockets.
        assert(g.items.get(small)->place.same(Place::worn(MainHand)));
    }
    { // Two hands: a rifle takes both, a second item makes it one-handed, the hands are separate places.
        Game g(outfit + "item espingarda 30 0\nitem faca 30 0\nitem lanterna 30 0\nitem porta_carregador 30 0\n");
        ItemId gun = g.find("espingarda"), knife = g.find("faca"), lamp = g.find("lanterna"), pouch = g.find("porta_carregador");
        g.stay({knife, 0, Place::worn(OffHand)});
        g.stay({gun, 0, Place::worn(MainHand)}); // Both hands: the knife goes away.
        Items::Grip grip = g.items.grip();
        assert(grip.main == gun && !grip.off && grip.both && !grip.oneHanded && g.items.onBody(g.items.get(knife)->place));
        g.stay({knife, 0, Place::worn(OffHand)}); // Forced into the other hand: the rifle stays, with one hand.
        grip = g.items.grip();
        assert(grip.main == gun && grip.off == knife && !grip.both && grip.oneHanded);
        g.stay({gun, 0, Place::pockets()});
        g.stay({gun, 0, Place::worn(MainHand), true}); // One hand on purpose keeps the knife.
        assert(g.items.grip().off == knife && g.items.grip().oneHanded);
        // Pieces held by another: pouches need a vest, the lamp a belt, and the belt stays while the lamp is on it.
        assert(!strcmp(g.items.refuse(pouch, 0, Place::worn(MagPouch)), "precisa de um colete com encaixe"));
        g.stay({lamp, 0, Place::worn(BeltLight)});
        assert(g.items.worn(BeltLight) == lamp);
        assert(!strcmp(g.items.refuse(g.items.worn(Belt), 0, Place::pockets()), "tire antes o que está preso nele"));
        assert(itemTypes[T("shemagh")].fits(Face) && itemTypes[T("shemagh")].fits(Neck) && !itemTypes[T("faca")].fits(Neck));
        // Night vision exists only on a helmet with a rail: a cap has none.
        assert(!g.items.opened(HeadGear) && g.items.opened(Holster) && g.items.opened(BladeLeft));
        // Twins: a knife on each side of the belt, the second one finds the free side by itself.
        assert(g.items.spot(T("faca")) == BladeRight && itemTypes[T("faca")].fits(BladeLeft));
        g.stay({knife, 0, Place::worn(BladeRight)});
        assert(g.items.worn(BladeRight) == knife && g.items.spot(T("faca")) == BladeLeft);
        assert(g.items.spot(T("espingarda")) == BackWeapon && itemTypes[T("espingarda")].fits(BackWeapon2) &&
               itemTypes[T("espingarda")].fits(Shoulder) && itemTypes[T("pistola")].fits(HolsterLeft));
        assert(itemTypes[T("bornal_coxa")].fits(LegBag) && itemTypes[T("pochete")].fits(PouchBack));
    }
    { // Rigid pieces protect exactly the regions of their place, the ones of the protection maps.
        for (int i = 0; i < itemTypeCount; i++)
            if (const ItemType &t = itemTypes[i]; t.wear != NoSlot && slotRegions(t.wear))
                assert(t.covers == slotRegions(t.wear) && (t.guards[guard::Bullets] || t.guards[guard::Cuts]));
    }
    { // Drawing: a holster or a sling is almost instant, a backpack is slow. Ten shortcuts.
        Game g(outfit + "item pistola 30 0\nitem espingarda 30 0\n");
        ItemId pistol = g.find("pistola"), gun = g.find("espingarda"), bag = g.items.worn(Back);
        g.stay({pistol, 0, Place::worn(Holster)});
        float holster = Carrier::seconds(g.items, pistol, 0, Place::worn(MainHand));
        g.stay({pistol, 0, Place::inside(bag)});
        float backpack = Carrier::seconds(g.items, pistol, 0, Place::worn(MainHand));
        assert(holster < .2f && backpack > holster * 3);
        g.stay({gun, 0, Place::worn(Shoulder)});
        float sling = Carrier::seconds(g.items, gun, 0, Place::worn(MainHand));
        g.stay({gun, 0, Place::worn(BackWeapon)});
        float back = Carrier::seconds(g.items, gun, 0, Place::worn(MainHand));
        assert(sling < .4f && back > sling * 2);
        g.carrier.assign(g.items, 9, gun);
        g.carrier.use(g.items, 9), g.settle(); // The key 0 draws it and puts it back where it was.
        assert(g.items.worn(MainHand) == gun);
        g.carrier.use(g.items, 9), g.settle();
        assert(g.items.worn(BackWeapon) == gun);
    }
    // Any order, from anywhere, while walking: nothing appears, vanishes or breaks a rule.
    for (unsigned seed = 1; seed <= 60; seed++) {
        std::mt19937 rng(seed);
        Game g(outfit + "dentro pochete\ndentro pilha 9\nveste jaqueta\nitem prego 30 0 300\nitem arroz 20 20 9\nitem tabua -30 0 3\n"
                        "item mochila_escolar 0 30\ndentro fita 4\nitem espingarda 10 10\nitem machado 0 0\nitem mochila -20 20\n"
                        "item jaqueta 10 -10\nitem galao 20 -20 4\nitem cinto 0 20\n");
        auto before = g.census();
        std::vector<ItemId> all;
        for (int i = 0; i < 4000; i++) {
            if (i % 7 == 0) {
                all.clear();
                g.items.each([&](ItemId id, const Item &) { all.push_back(id); });
                auto any = [&] { return all[rng() % all.size()]; };
                Order o{any(), int(rng() % 4), {}};
                switch (rng() % 7) {
                case 0: o.to = Place::worn(Slot(rng() % Slots)); break;
                case 1: o.to = Place::furniture(g.cabinet); break;
                case 2: o.to = body; break;
                case 3: o.to = nearby; break;
                case 4: o.to = {Place::Floor, 0, 0, 0, 0}; break;
                default: o.to = Place::inside(any());
                }
                g.carrier.order(o);
                g.carrier.assign(g.items, rng() % 5, any());
                if (rng() % 3 == 0) g.carrier.use(g.items, rng() % 5);
                if (rng() % 40 == 0) g.carrier.cancel();
            }
            g.step({float(int(rng() % 200 == 0)), 0, 0, false});
            if (g.carrier.orders().size() > 20) for (int k = 0; k < 40; k++) g.step({});
            std::string error = g.items.check();
            if (!error.empty()) { printf("semente %u passo %d: %s\n", seed, i, error.c_str()); return 1; }
        }
        assert(g.census() == before);
        assert(g.items.held(Place::furniture(g.cabinet)) <= 250.01f);
    }
}
