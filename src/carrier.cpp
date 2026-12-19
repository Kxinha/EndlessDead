#include "carrier.h"

namespace {
constexpr float stepTime = 1 / 120.f;
// Bags first, then pockets, or the other way. Hands take what is too long for everything else.
constexpr Slot packing[2][8] = {{Back, Pouch, Vest, Coat, Legs, LegsOver, OverBelt, Belt},
                                  {Coat, Legs, LegsOver, Vest, Back, Pouch, OverBelt, Belt}};
} // namespace
void Carrier::order(const Order &o) {
    if (int(queue.size()) < longest)
        queue.push_back(o);
}
void Carrier::cancel() {
    queue.clear();
    total = elapsed = 0;
}
void Carrier::fail(const Items &items, const char *why) {
    const Item *item = items.get(queue.front().item);
    notice = (item ? std::string(itemTypes[item->type].name) + ": " : std::string()) + why;
    noticeTime = 4;
    queue.erase(queue.begin());
    total = elapsed = 0;
}
Storage Carrier::storage(const World &world, Place place) {
    if (place.kind != Place::Furniture)
        return {};
    int piece = world.get(place.id).piece;
    return piece ? Storage{catalog[piece - 1].litres, catalog[piece - 1].opening} : Storage{};
}
bool Carrier::reaches(const Items &items, const World &world, Place place) const {
    place = items.root(place);
    if (place.kind == Place::Worn)
        return place.id == who;
    if (place.kind == Place::Floor)
        return hypotf(place.x - x, place.z - z) <= floorReach && world.clearSight(x, z, place.x, place.z);
    if (place.kind != Place::Furniture)
        return false;
    auto near = world.get(place.id).nearest(x, z);
    return hypotf(near.x - x, near.z - z) <= furnitureReach && world.clearSight(x, z, near.x, near.z, place.id);
}
Place Carrier::spot(const World &world) const {
    // A small spiral in front of the feet keeps dropped items apart.
    float r = .35f + .12f * (drops % 4), a = angle + (drops % 9 - 4) * .3f;
    float px = x + sinf(a) * r, pz = z + cosf(a) * r;
    const Box &room = world.limits;
    bool free = px > room.x + .1f && px < room.right - .1f && pz > room.z + .1f && pz < room.front - .1f;
    world.visit({px - .1f, pz - .1f, px + .1f, pz + .1f}, [&](ObjectId, const Fixture &o) {
        free = free && !(o.flags & Solid);
    });
    return free && world.clearSight(x, z, px, pz) ? Place::floor(px, pz) : Place::floor(x, z);
}
Place Carrier::choose(const Items &items, const World &world, const Order &o, const char *&why) const {
    why = nullptr;
    const Item *item = items.get(o.item);
    if (!item)
        why = "não está mais lá";
    if (!item || (o.to.kind != Place::Body && o.to.kind != Place::Nearby && o.to.kind != Place::Floor))
        return item ? o.to : Place{};
    if (o.to.kind == Place::Floor)
        return spot(world);
    if (o.to.kind == Place::Body) {
        // Taking something out of a bag must not put it in another one.
        const bool out = o.to.slot && item->place.kind == Place::Inside && items.onBody(item->place, who);
        for (Slot slot : packing[o.to.slot != 0])
            if (ItemId bag = items.worn(slot, who))
                if (items.type(bag).capacity && !(out && items.type(bag).category == Bag)) {
                    const char *reason = items.refuse(o.item, o.count, Place::inside(bag));
                    if (!reason)
                        return Place::inside(bag);
                    why = why ? why : reason;
                }
        const char *reason = items.refuse(o.item, o.count, Place::worn(Hands, who));
        if (!reason) {
            why = nullptr;
            return Place::worn(Hands, who);
        }
        why = why ? why : reason;
        return {};
    }
    Place best;
    float closest = INFINITY;
    Box area{x - furnitureReach, z - furnitureReach, x + furnitureReach, z + furnitureReach};
    world.visit(area, [&](ObjectId id, const Fixture &f) {
        Place p = Place::furniture(id);
        auto near = f.nearest(x, z);
        float d = hypotf(near.x - x, near.z - z);
        if (d < closest && storage(world, p).litres && reaches(items, world, p) &&
            !items.refuse(o.item, o.count, p, storage(world, p)))
            best = p, closest = d;
    });
    return best.kind ? best : spot(world);
}
const char *Carrier::refuse(const Items &items, const World &world, const Order &o) const {
    const char *why;
    Place to = choose(items, world, o, why);
    if (why)
        return why;
    if (!reaches(items, world, items.get(o.item)->place) || !reaches(items, world, to))
        return "longe demais";
    // A used place on the body is emptied first.
    ItemId other = to.kind == Place::Worn ? items.worn(Slot(to.slot), who) : 0;
    if (other && other != o.item && (to.slot == Hands || items.type(o.item).wear == to.slot))
        return nullptr;
    return items.refuse(o.item, o.count, to, storage(world, to));
}
float Carrier::seconds(const Items &items, ItemId id, int count, Place to) {
    auto access = [&](const Place &p) {
        return p.kind == Place::Inside ? items.type(p.id).access : p.kind == Place::Floor ? .25f
               : p.kind == Place::Furniture ? .12f : p.slot == Hands ? .05f : .6f; // Clothes take longer.
    };
    const ItemType &t = items.type(id);
    float time = .15f + .07f * items.kg(id, count) + .012f * items.litres(id, count) + .002f * t.length;
    return std::min(4.f, time + access(items.get(id)->place) + access(to));
}
Place Carrier::stow(const Items &items, const World &world, ItemId id, Place wish) const {
    for (const Place &p : {home, wish})
        if (p.kind && p.kind != Place::Floor && !p.same(items.get(id)->place) && reaches(items, world, p) &&
            !items.refuse(id, 0, p, storage(world, p)))
            return p;
    const char *why;
    Place p = choose(items, world, {id, 0, {Place::Body, 0, 0, 0, 0}}, why);
    return p.kind == Place::Inside ? p : spot(world);
}
bool Carrier::begin(Items &items, const World &world) {
    Order o = queue.front();
    if (const char *why = refuse(items, world, o)) {
        fail(items, why);
        return false;
    }
    const char *why;
    target = choose(items, world, o, why);
    const Place from = items.get(o.item)->place;
    if (target.same(from) || (target.kind == Place::Floor && from.kind == Place::Floor)) {
        queue.erase(queue.begin());
        return false;
    }
    ItemId other = target.kind == Place::Worn ? items.worn(Slot(target.slot), who) : 0;
    if (other) {
        Place back = target.slot == Hands ? stow(items, world, other, {}) : from;
        // The old piece may not fit where the new one was.
        if (back.kind == Place::Floor || !reaches(items, world, back) ||
            items.refuse(other, 0, back, storage(world, back)))
            back = target.slot == Hands ? spot(world) : stow(items, world, other, {});
        queue.insert(queue.begin(), {other, 0, back});
        return false;
    }
    elapsed = 0;
    total = seconds(items, o.item, o.count, target);
    return true;
}
void Carrier::finish(Items &items, const World &world) {
    Order o = queue.front();
    if (const char *why = items.refuse(o.item, o.count, target, storage(world, target)))
        return fail(items, why);
    const Place from = items.get(o.item)->place;
    bool whole = o.count <= 0 || o.count >= items.get(o.item)->count;
    ItemId now = items.put(o.item, o.count, target);
    drops += target.kind == Place::Floor;
    if (target.kind == Place::Worn && target.slot == Hands)
        home = from;
    if (whole) // Joined to another stack: the shortcut follows it.
        for (ItemId &q : quick)
            q = q == o.item ? now : q;
    queue.erase(queue.begin());
    total = elapsed = 0;
}
void Carrier::step(Items &items, const World &world, float px, float pz, float facing) {
    x = px, z = pz, angle = facing;
    noticeTime = std::max(0.f, noticeTime - stepTime);
    if (seen != items.version()) { // Shortcuts only for what is on the body.
        seen = items.version();
        for (ItemId &q : quick)
            if (const Item *item = items.get(q); !item || !items.onBody(item->place, who))
                q = 0;
    }
    if (queue.empty())
        return;
    if (!total && !begin(items, world))
        return;
    const Item *item = items.get(queue.front().item);
    if (!item)
        return fail(items, "não está mais lá");
    if (!reaches(items, world, item->place) || !reaches(items, world, target))
        return fail(items, "longe demais");
    elapsed += stepTime;
    if (elapsed >= total)
        finish(items, world);
}
void Carrier::use(const Items &items, int slot) {
    const Item *item = items.get(quick[slot]);
    if (!item)
        return;
    for (auto &o : queue) // Ignore repeated presses.
        if (o.item == quick[slot])
            return;
    bool out = item->place.same(Place::worn(Hands, who));
    Place back = home.kind && home.kind != Place::Floor && items.onBody(home, who) && !items.refuse(quick[slot], 0, home)
                     ? home : Place{Place::Body, 0, 0, 0, 0};
    order({quick[slot], 0, out ? back : Place::worn(Hands, who)});
}
void Carrier::assign(const Items &items, int slot, ItemId id) {
    const Item *item = items.get(id);
    if (id && (!item || !items.onBody(item->place, who))) {
        notice = "A barra rápida só aceita o que está com você";
        noticeTime = 4;
        return;
    }
    for (ItemId &q : quick) // One shortcut per item: moving it swaps the two.
        if (id && q == id)
            q = quick[slot];
    quick[slot] = id;
}
