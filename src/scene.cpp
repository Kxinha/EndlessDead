#include "scene.h"
#include "carrier.h"
#include "paints.h"
#include "stance.h"
#include <algorithm>
#include <sstream>
namespace {
unsigned mix(unsigned v) {
    v = (v ^ (v >> 16)) * 0x45d9f3bu;
    v = (v ^ (v >> 16)) * 0x45d9f3bu;
    return v ^ (v >> 16);
}
// Furniture that comes in sets: every piece of a set in one scene shares its colours.
int setOf(int kind) {
    if (applianceFinish(kind))
        return 2;
    switch (kind) {
    case Sink: case Counter: case Island: case UpperSink: case UpperCounter: case CounterCorner: case UpperCorner: return 1;
    case Chair: case Stool: return 3;
    case Tub: case Toilet: return 4;
    }
    return 0;
}
} // namespace

std::string readScene(const std::string &text, World &world, Start &start, Items *items) {
    Items unused;
    Items &things = items ? *items : unused;
    Place holder; // Where "inside" puts things.
    constexpr int step = grid::tileCm;
    std::istringstream lines(text);
    std::string line;
    bool room = false, entry = false;
    int storey = Street;
    const std::string regions[storeys] = {"room", "basement", "upper"};
    int x0 = 0, z0 = 0, x1 = 0, z1 = 0;
    ObjectId styled = 0; // The last piece of furniture, for "style".
    world.style = 2166136261u;
    for (char c : text)
        world.style = (world.style ^ (unsigned char)c) * 16777619u;
    for (int number = 1; std::getline(lines, line); number++) {
        auto fail = [&](const std::string &why) { return "scene, line " + std::to_string(number) + ": " + why; };
        std::istringstream in(line.substr(0, line.find('#')));
        std::string word, name;
        if (!(in >> word))
            continue;
        if (!room && word != "room")
            return fail("first line must be room X Z X Z");
        int region = int(std::find(regions, regions + storeys, word) - regions);
        if (region < storeys) {
            if (region == Street ? room : world.has(region))
                return fail("duplicate room");
            // Compare the floor gap in whole centimeters. On x87, 700 * .01f can be less than 7.
            const int lastRight = x1;
            if (!(in >> x0 >> z0 >> x1 >> z1))
                return fail("use " + word + " X Z X Z");
            if (x0 % step || z0 % step || x1 % step || z1 % step)
                return fail("room boundaries must be multiples of 50");
            // The view mask covers the whole room in one texture.
            if (int64_t(x1) - x0 < 200 || int64_t(z1) - z0 < 200 || int64_t(x1) - x0 > 10000 || int64_t(z1) - z0 > 10000)
                return fail("each side must be between 2 and 100 m");
            if (region && (!entry || !(region == Cellar ? world.down : world.up)[Street] ||
                           int64_t(x0) < int64_t(lastRight) + 200))
                return fail(word + " requires a start, stairs on the ground floor and a gap of 2 m to the right");
            storey = region;
            holder = {};
            world.limits = world.levels[storey] = {x0 * .01f, z0 * .01f, x1 * .01f, z1 * .01f};
            for (int j = 0; j < (z1 - z0) / step; j++)
                for (int i = 0; i < (x1 - x0) / step; i++)
                    world.setTile(x0 / step + i, z0 / step + j,
                                  84 + (i / 2 * 13 + j / 2 * 57 + i / 2 * j / 2 * 7) % 8);
            room = true;
        } else if (word == "start") {
            if (entry)
                return fail("duplicate start");
            if (storey != Street)
                return fail("start must be on the ground floor");
            float x, z, aim;
            if (!(in >> x >> z >> aim))
                return fail("use start X Z AIM");
            if (x < x0 + 32 || x > x1 - 32 || z < z0 + 32 || z > z1 - 32)
                return fail("start outside room");
            start = {x * .01f, z * .01f, aim};
            entry = true;
        } else if (word == "showroom") {
            // All 241 numeric tones, sixteen per row. The white end fills the last row.
            int x, z;
            if (!(in >> x >> z) || world.showroom || storey != Street || x % step || z % step ||
                x < x0 || z < z0 || x > x1 - 16 * step || z > z1 - 16 * step)
                return fail("showroom X Z needs an 8 m square on the ground floor");
            world.showroom = true;
            for (int n = 0; n < 256; ++n)
                world.setTile(x / step + n % 16, z / step + n / 16, std::min(n, 240));
        } else if (word == "floor") {
            int x, z, w, d, tone;
            if (!(in >> x >> z >> w >> d >> name))
                return fail("use floor X Z WIDTH DEPTH TONE");
            tone = -1;
            for (int i = Lawn; i < SurfaceEnd; ++i)
                if (name == surfaceNames[i - Lawn])
                    tone = i, world.house = true;
            if (tone < 0) {
                std::istringstream number(name);
                if (!(number >> tone) || !number.eof() || tone < 0 || tone > 240)
                    return fail("unknown floor");
            }
            if (x % step || z % step || w % step || d % step || w <= 0 || d <= 0)
                return fail("floor requires multiples of 50 and a tone from 0 to 240");
            if (x < x0 || z < z0 || int64_t(x) + w > x1 || int64_t(z) + d > z1)
                return fail("floor outside room");
            for (int j = 0; j < d / step; j++)
                for (int i = 0; i < w / step; i++)
                    world.setTile(x / step + i, z / step + j, tone);
        } else if (word == "wall" || word == "facade") {
            int a, b, c, d, thick = 0;
            if (!(in >> a >> b >> c >> d))
                return fail("use " + word + " X Z X Z [THICKNESS]");
            if (!(in >> thick))
                in.clear(), thick = 0;
            if (!grid::on(a) || !grid::on(b) || !grid::on(c) || !grid::on(d))
                return fail("walls must follow the 10 cm grid");
            if (thick && (thick < 5 || thick > 40 || thick % 5))
                return fail("thickness must be 5 to 40 cm in increments of 5");
            Kind kind = word == "wall" ? Wall : Facade;
            float t = (thick ? thick : catalog[kind].depth) * .005f + .001f;
            const Box &r = world.limits;
            if (std::min(a, c) * .01f < r.x - t || std::max(a, c) * .01f > r.right + t ||
                std::min(b, d) * .01f < r.z - t || std::max(b, d) * .01f > r.front + t)
                return fail("wall outside room");
            if (!addWall(world, kind, a, b, c, d, thick))
                return fail("walls must be horizontal or vertical and clear of furniture");
        } else if (word == "door" || word == "window" || word == "sash" || word == "doorway") {
            int x, z, width = 0;
            if (!(in >> x >> z))
                return fail("use " + word + (word == "door" ? " X Z" : " X Z [WIDTH]"));
            if (word != "door" && !(in >> width))
                in.clear(), width = 0;
            if (!grid::on(x) || !grid::on(z) || !grid::on(width) || width < 0 || width > (word == "doorway" ? 600 : 400))
                return fail("doors and windows must follow the 10 cm grid");
            if (word == "doorway" && width && width < 60)
                return fail("doorways are at least 60 cm wide");
            auto id = word == "door"     ? addDoor(world, x, z)
                      : word == "sash" ? addWindow(world, x, z, width ? width : 90, true)
                      : word == "window" ? addWindow(world, x, z, width)
                                         : ObjectId(addDoorway(world, x, z, width ? width : 120));
            if (!id)
                return fail("center the opening on a wall that spans its full width");
            holder = {};
            styled = 0;
        } else if (word == "furniture" || word == "rotated") {
            int x, z, width = 0, depth = 0;
            float turn = 0;
            if (!(in >> name >> x >> z))
                return fail("use " + word + " NAME X Z [TURN [WIDTH DEPTH]]");
            if (in >> turn)
                if (in >> width && !(in >> depth))
                    return fail("missing depth");
            if (width < 0 || depth < 0 || width > 10000 || depth > 10000)
                return fail("invalid dimension");
            if (!grid::on(x) || !grid::on(z) || !grid::on(width) || !grid::on(depth))
                return fail("positions and dimensions must follow the 10 cm grid");
            int kind = 0;
            while (kind < KindCount && name != catalog[kind].name)
                kind++;
            if (kind == KindCount)
                return fail("unknown furniture '" + name + "'");
            if (kind == Wall || kind == Facade || kind == Door || kind == Pane || kind == Jamb || kind == Arch)
                return fail("use wall X Z X Z, door X Z, doorway X Z or window X Z");
            bool angled = word == "rotated";
            if (!angled && (turn != int(turn) || turn < 0 || turn > 3))
                return fail("use 0 to 3 quarter turns for furniture or rotated for other angles");
            if (kind == Stairs || kind == Steps) {
                int w = width ? width : catalog[kind].width, d = depth ? depth : catalog[kind].depth;
                // Preserve the 70 cm clear stair width independently of the walking hitbox.
                if (w < 2 * railCm + 70 || d < 100)
                    return fail("stair flight too narrow or short");
            }
            auto id = angled ? placeAngled(world, Kind(kind), x, z, turn, width, depth)
                             : place(world, Kind(kind), x, z, int(turn), width, depth);
            if (!id)
                return fail("space occupied or unsupported angle");
            if (kind == Stairs || kind == Steps) {
                ObjectId &flight = (kind == Stairs ? world.down : world.up)[storey];
                if (flight || storey == (kind == Stairs ? Cellar : Upstairs))
                    return fail("each floor has one downstairs and one upstairs at most, towards a floor that exists");
                flight = id;
            }
            // Colours: a set shares the scene's choice, other pieces pick by their place. "style" may change it.
            unsigned position = unsigned(x) * 7919u + unsigned(z) * 104729u + kind;
            unsigned pick = setOf(kind) ? mix(world.style * 31 + setOf(kind)) : mix(world.style ^ mix(position));
            if (kind > Steps)
                world.setVisual(id, uint16_t(pick & 255));
            styled = kind > Steps ? id : 0;
            auto b = world.get(id).box;
            constexpr float slack = .001f;
            if (b.x < world.limits.x - slack || b.z < world.limits.z - slack ||
                b.right > world.limits.right + slack || b.front > world.limits.front + slack)
                return fail("furniture outside room");
            holder = Place::furniture(id);
        } else if (word == "wood") {
            int number;
            if (!world.showroom || !styled || !(in >> number) || number < 1 || number > timberCount)
                return fail("wood needs a showroom furniture sample and a valid finish number");
            world.setVisual(styled, uint16_t((world.get(styled).visual & 255) | (number << 8)));
        } else if (word == "style") {
            int variant;
            if (!(in >> variant) || variant < 0 || variant > 255)
                return fail("use style N, from 0 to 255");
            if (!styled)
                return fail("style must follow furniture");
            world.setVisual(styled, uint16_t((world.get(styled).visual & 0xff00) | variant));
        } else if (word == "paint") {
            int x, z, w, d;
            if (!(in >> x >> z >> w >> d >> name))
                return fail("use paint X Z WIDTH DEPTH NAME");
            if (!grid::on(x) || !grid::on(z) || !grid::on(w) || !grid::on(d) || w <= 0 || d <= 0)
                return fail("paint areas must follow the 10 cm grid");
            if (x < x0 || z < z0 || int64_t(x) + w > x1 || int64_t(z) + d > z1)
                return fail("paint outside room");
            int paint = 0;
            while (paint < paintCount && name != paints[paint].name)
                paint++;
            if (paint == paintCount)
                return fail("unknown paint '" + name + "'");
            world.paintAreas.push_back({{x * .01f, z * .01f, (x + w) * .01f, (z + d) * .01f}, uint8_t(paint)});
        } else if (word == "item" || word == "wear" || word == "inside") {
            int count = 1;
            float x = 0, z = 0;
            if (!(in >> name) || (word == "item" && !(in >> x >> z)))
                return fail(word == "item" ? "use item NAME X Z [COUNT]" : "use " + word + " NAME [COUNT]");
            int type = findItemType(name);
            if (type < 0)
                return fail("unknown item '" + name + "'");
            if (!(in >> count))
                in.clear(), count = 1;
            const ItemType &t = itemTypes[type];
            if (count < 1 || count > (t.stacks() ? Items::maxCount : 1))
                return fail("invalid count");
            if (word == "item" && (x < x0 || x > x1 || z < z0 || z > z1))
                return fail("item outside room");
            if (word == "inside" && !holder.kind)
                return fail("inside must follow furniture or a container");
            // It starts on the floor and then follows the same rules as in the game.
            ItemId id = things.add(type, count, Place::floor(x * .01f, z * .01f));
            if (word != "item") {
                Place to = word == "wear" ? Place::worn(t.wear == NoSlot ? MainHand : things.spot(type)) : holder;
                if (const char *why = things.refuse(id, 0, to, Carrier::storage(world, to)))
                    return fail(name + ": " + why);
                things.put(id, 0, to);
            }
            if (t.capacity)
                holder = Place::inside(id);
        } else
            return fail("unknown word '" + word + "'");
        in.clear();
        if (in >> word)
            return fail("unexpected '" + word + "'");
    }
    if (!room)
        return "scene has no room";
    if (!entry)
        return "scene has no start";
    for (int low : {int(Cellar), int(Street)}) { // One flight seen from both floors, see flightDepth in build.h.
        ObjectId top = world.down[storeyAbove(low)], bottom = world.up[low];
        if (!top && !bottom)
            continue;
        if (!top || !bottom)
            return low == Cellar ? "missing basement stairs" : "missing stairs of the upper floor";
        const Fixture &a = world.get(top), &b = world.get(bottom);
        float aw = a.box.right - a.box.x, ad = a.box.front - a.box.z, bw = b.box.right - b.box.x, bd = b.box.front - b.box.z;
        if (fabsf(aw - bw) > .001f || fabsf(ad - bd) > .001f || ((a.turn + 2) & 3) != b.turn)
            return "upstairs must have the size of downstairs and half a turn more";
    }
    // Validate after placement so furniture added later cannot block a spawn or a return trip.
    auto canStand = [&](Ground p, Box bounds) {
        return world.fits(p.x, p.z, stanceTable[Standing].radius, bounds);
    };
    if (!canStand({start.x, start.z}, world.levels[0]))
        return "blocked start";
    for (int n = 0; n < storeys; ++n)
        for (ObjectId id : {world.down[n], world.up[n]})
            if (id && !canStand(landing(world.get(id)), world.levels[n]))
                return "blocked stair landing";
    world.selectLevel(0);
    return {};
}
