#include "carrier.h"

namespace {
constexpr float stepTime = 1 / 120.f;
// Bags first, then pockets, or the other way. The hands take what is too long for everything else.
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
    answer = Nothing;
}
void Carrier::fail(const Items &items, const char *why) {
    const Item *item = items.get(queue.front().item);
    notice = (item ? std::string(itemTypes[item->type].name) + ": " : std::string()) + why;
    noticeTime = 4;
    queue.erase(queue.begin());
    total = elapsed = 0;
    answer = Nothing;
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
        return hypotf(place.x - x, place.z - z) <= floorReach && world.clearReach(x, z, place.x, place.z);
    if (place.kind != Place::Furniture)
        return false;
    auto near = world.get(place.id).nearest(x, z);
    return hypotf(near.x - x, near.z - z) <= furnitureReach && world.clearReach(x, z, near.x, near.z, place.id);
}
Place Carrier::spot(const World &world) const {
    // A small spiral in front of the feet keeps dropped items apart.
    float r = .35f + .12f * (drops % 4), a = angle + (int(drops % 9) - 4) * .3f;
    float px = x + sinf(a) * r, pz = z + cosf(a) * r;
    const Box &room = world.limits;
    bool free = px > room.x + .1f && px < room.right - .1f && pz > room.z + .1f && pz < room.front - .1f;
    world.visit({px - .1f, pz - .1f, px + .1f, pz + .1f}, [&](ObjectId, const Fixture &o) {
        free = free && !(o.flags & Solid);
    });
    return free && world.clearReach(x, z, px, pz) ? Place::floor(px, pz) : Place::floor(x, z);
}
Place Carrier::choose(const Items &items, const World &world, const Order &o, const char *&why) const {
    why = nullptr;
    const Item *item = items.get(o.item);
    if (!item)
        why = "no longer there";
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
                    if (!reason) {
                        why = nullptr; // A previous bag may have refused it.
                        return Place::inside(bag);
                    }
                    why = why ? why : reason;
                }
        for (Slot hand : {MainHand, OffHand}) {
            const char *reason = items.refuse(o.item, o.count, Place::worn(hand, who));
            if (!reason) {
                why = nullptr;
                return Place::worn(hand, who);
            }
            why = why ? why : reason;
        }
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
        return "out of reach";
    // A used place on the body is emptied first.
    ItemId other = to.kind == Place::Worn ? items.worn(Slot(to.slot), who) : 0;
    if (other && other != o.item && items.type(o.item).fits(to.slot))
        return nullptr;
    return items.refuse(o.item, o.count, to, storage(world, to));
}
float Carrier::reach(int slot) {
    switch (slot) {
    case MainHand:
    case OffHand: return .05f;
    case Holster:
    case HolsterLeft:
    case BladeRight:
    case BladeLeft:
    case BeltLight:
    case MagPouch: return .08f;
    case Shoulder: return .2f;  // On the chest with a sling.
    case BackWeapon:
    case BackWeapon2: return .7f;
    default: return .6f;        // Clothes take longer.
    }
}
float Carrier::seconds(const Items &items, ItemId id, int count, Place to) {
    const Place from = items.get(id)->place;
    // Drawing from a holster or a sling into the hands, or back: only the reach, the weight barely counts.
    if (from.kind == Place::Worn && to.kind == Place::Worn && (inHand(from.slot) != inHand(to.slot)))
        if (const int slot = inHand(from.slot) ? to.slot : from.slot; reach(slot) < .5f)
            return reach(slot) + .05f + .02f * items.kg(id, count);
    auto access = [&](const Place &p) {
        return p.kind == Place::Inside ? items.type(p.id).access : p.kind == Place::Floor ? .25f
               : p.kind == Place::Furniture ? .12f : reach(p.slot);
    };
    const ItemType &t = items.type(id);
    float time = .15f + .07f * items.kg(id, count) + .012f * items.litres(id, count) + .002f * t.length;
    return std::min(4.f, time + access(items.get(id)->place) + access(to));
}
Place Carrier::stow(const Items &items, const World &world, ItemId id, Place wish) const {
    for (const Place &p : {origin(items.get(id)->place), wish})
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
    // A two-handed item takes the other hand too, unless the order asks for one hand.
    if (!other && target.kind == Place::Worn && target.slot == MainHand && items.type(o.item).twoHanded && !o.alone)
        other = items.worn(OffHand, who);
    other = other == o.item ? 0 : other;
    if (other) {
        Place back = inHand(target.slot) ? stow(items, world, other, {}) : from;
        // The old piece may not fit where the new one was.
        if (back.kind == Place::Floor || !reaches(items, world, back) ||
            items.refuse(other, 0, back, storage(world, back)))
            back = inHand(target.slot) ? spot(world) : stow(items, world, other, {});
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
    if (asks) {
        answer = Wanted, waited = 0;
        return;
    }
    const Place from = items.get(o.item)->place;
    bool whole = o.count <= 0 || o.count >= items.get(o.item)->count;
    const ItemId now = items.put(o.item, o.count, target);
    finished(o, now, from, whole);
}
void Carrier::finished(const Order &o, ItemId now, Place from, bool whole) {
    drops += target.kind == Place::Floor;
    if (target.kind == Place::Worn && inHand(target.slot))
        handOrigin[target.slot == OffHand] = from.kind == Place::Worn && inHand(from.slot) ? origin(from) : from;
    if (whole) // Joined to another stack: the shortcut follows it.
        for (ItemId &q : quick)
            q = q == o.item ? now : q;
    queue.erase(queue.begin());
    total = elapsed = 0;
    answer = Nothing;
}
void Carrier::granted(ItemId now, Place from, bool whole) {
    if (answer == Waiting)
        finished(Order(queue.front()), now, from, whole);
}
void Carrier::refused(const Items &items, const char *why) {
    if (answer == Waiting)
        fail(items, why);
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
        return fail(items, "no longer there");
    if (answer != Nothing) {
        if ((waited += stepTime) > 8)
            fail(items, "no answer");
        return;
    }
    if (!reaches(items, world, item->place) || !reaches(items, world, target))
        return fail(items, "out of reach");
    elapsed += stepTime;
    if (elapsed >= total)
        finish(items, world);
}
void Carrier::use(const Items &items, int slot, bool other) {
    const Item *item = items.get(quick[slot]);
    if (!item)
        return;
    for (auto &o : queue) // Ignore repeated presses.
        if (o.item == quick[slot])
            return;
    bool out = item->place.kind == Place::Worn && item->place.id == who && inHand(item->place.slot);
    if (other && !out) { // Into the other hand: what the main hand holds stays, with one hand if it needs two.
        order({quick[slot], 0, Place::worn(OffHand, who)});
        return;
    }
    const Place home = origin(item->place);
    Place back = home.kind && home.kind != Place::Floor && items.onBody(home, who) && !items.refuse(quick[slot], 0, home)
                     ? home : Place{Place::Body, 0, 0, 0, 0};
    order({quick[slot], 0, out ? back : Place::worn(MainHand, who)});
}
void Carrier::assign(const Items &items, int slot, ItemId id) {
    const Item *item = items.get(id);
    if (id && (!item || !items.onBody(item->place, who))) {
        notice = "Only items you carry can go on the quick bar";
        noticeTime = 4;
        return;
    }
    for (ItemId &q : quick) // One shortcut per item: moving it swaps the two.
        if (id && q == id)
            q = quick[slot];
    quick[slot] = id;
}
