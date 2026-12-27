#include "joints.h"
#include "build.h"
#include "paints.h"
#include "props.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float probe = .06f, margin = .08f; // In front of the face, and past the edge of what covers it.
bool masonry(int piece) { return isWall(piece) || piece == Jamb + 1 || piece == Column + 1; }
bool blocked(const World &world, Ground p) {
    bool hit = false;
    world.visit({p.x - .01f, p.z - .01f, p.x + .01f, p.z + .01f}, [&](ObjectId, const Fixture &o) {
        hit |= masonry(o.piece);
    });
    return hit;
}
} // namespace

void Joints::build(const World &world) {
    spans.clear();
    all.clear();
    skirts.clear();
    std::vector<Joint> found;
    for (Box bounds : world.levels) {
        if (bounds.x >= bounds.right)
            continue;
        world.visit(bounds, [&](ObjectId id, const Fixture &o) {
            int k = o.piece - 1;
            if (!isWall(o.piece) && k != Pane && k != Door && k != Arch && k != Jamb && k != LiftDoor)
                return;
            const bool z = o.turn; // The wall runs along Z.
            const float from = z ? o.box.z : o.box.x, to = z ? o.box.front : o.box.right;
            const float face = z ? o.box.right : o.box.front;
            auto spot = [&](float along, float out) {
                return z ? Ground{face + out, along} : Ground{along, face + out};
            };
            const Box strip = z ? Box{face, from, face + probe, to} : Box{from, face, to, face + probe};
            found.clear();
            world.visit(strip, [&](ObjectId other, const Fixture &w) {
                if (other == id || !masonry(w.piece))
                    return;
                float reach = z ? w.box.right : w.box.front;
                float lo = std::max(from, z ? w.box.z : w.box.x), hi = std::min(to, z ? w.box.front : w.box.right);
                if (hi - lo > .001f && reach > face + .001f)
                    // The stub beside an opening shades a sliver of wall that reads as a stripe when it is lowered.
                    found.push_back({lo, hi, {}, {}, reach - face < .6f ? .35f : margin});
            });
            std::sort(found.begin(), found.end(), [](const Joint &a, const Joint &b) { return a.lo < b.lo; });
            size_t kept = 0;
            for (const Joint &j : found)
                if (kept && j.lo <= found[kept - 1].hi + .01f)
                    found[kept - 1].hi = std::max(found[kept - 1].hi, j.hi),
                    found[kept - 1].margin = std::min(found[kept - 1].margin, j.margin);
                else
                    found[kept++] = j;
            found.resize(kept);
            for (Joint &j : found) {
                j.left = spot(j.lo - j.margin, probe);
                j.right = spot(j.hi + j.margin, probe);
                bool left = !blocked(world, j.left), right = !blocked(world, j.right);
                // Past the end of the wall may be another room or the yard: only without a choice.
                if (j.lo - j.margin < from && right)
                    left = false;
                else if (j.hi + j.margin > to && left)
                    right = false;
                if (!left && right)
                    j.left = j.right;
                if (!right && left)
                    j.right = j.left;
            }
            if (found.empty())
                return;
            if (id >= spans.size())
                spans.resize(id + 1);
            spans[id].first = int(all.size()), spans[id].count = int(found.size());
            all.insert(all.end(), found.begin(), found.end());
        });
    }
    addSkirts(world);
}

// What the foot of the walls gets in each painted area, which is a room or a piece of it. Tiles, bare concrete and brick
// go down to the floor, as do the walls over a floor that is washed or has machines on it. Wood goes with wood and with
// the carpets of a home. Everything else, kitchens, offices and corridors of buildings, has white PVC.
namespace {
enum { None, Wood, White };
int footOf(const World &world, const World::PaintArea &a) {
    if (paints[a.paint].material != Plaster)
        return None;
    int washed = 0, wood = 0, white = 0;
    for (float z = a.area.z + World::tile / 2; z < a.area.front; z += World::tile)
        for (float x = a.area.x + World::tile / 2; x < a.area.right; x += World::tile)
            switch (world.tileAt(int(floorf(x / World::tile)), int(floorf(z / World::tile)))) {
            case Tile: case Slate: case WhiteTile: case DarkTile: case Marble: case OfficeCarpet: case Terrazzo: ++white; break;
            case Concrete: case Epoxy: case SteelPlate: case Dirt: case Roofing: case Asphalt: ++washed; break;
            case Rug: case Runner: case Mat: break; // Whatever is under it.
            default: ++wood;
            }
    return washed > wood + white ? None : white > wood ? White : Wood;
}
} // namespace
void Joints::addSkirts(const World &world) {
    constexpr float step = .1f;
    struct Area {
        Box box;
        int foot;
    };
    std::vector<Area> areas;
    std::vector<const Area *> near;
    for (Box bounds : world.levels) {
        if (bounds.x >= bounds.right)
            continue;
        areas.clear();
        for (const World::PaintArea &a : world.paintAreas)
            if (a.area.overlaps(bounds))
                areas.push_back({a.area, footOf(world, a)});
        world.visit(bounds, [&](ObjectId id, const Fixture &o) {
            if ((!isWall(o.piece) && o.piece != Pane + 1) || o.visual & (o.turn ? OutdoorX : OutdoorZ))
                return;
            const bool z = o.turn;
            const float from = z ? o.box.z : o.box.x, to = z ? o.box.front : o.box.right;
            const float face = (z ? o.box.right : o.box.front) + probe;
            const Box strip = z ? Box{face - .01f, from, face + .01f, to} : Box{from, face - .01f, to, face + .01f};
            near.clear();
            for (const Area &a : areas)
                if (a.box.overlaps(strip))
                    near.push_back(&a);
            const int first = int(skirts.size()), count = std::max(1, int(lroundf((to - from) / step)));
            int last = None;
            for (int i = 0; i < count; ++i) {
                const float lo = from + (to - from) * i / count, hi = from + (to - from) * (i + 1) / count, at = (lo + hi) / 2;
                int foot = Wood; // The later area covers the earlier ones, as in the paint map.
                for (const Area *a : near)
                    if (z ? at >= a->box.z && at < a->box.front && face >= a->box.x && face < a->box.right
                          : at >= a->box.x && at < a->box.right && face >= a->box.z && face < a->box.front)
                        foot = a->foot;
                if (foot != None && foot == last)
                    skirts.back().hi = hi;
                else if (foot != None)
                    skirts.push_back({lo, hi, foot == White});
                last = foot;
            }
            if (int(skirts.size()) == first)
                return;
            if (id >= spans.size())
                spans.resize(id + 1);
            spans[id].skirtFirst = first, spans[id].skirtCount = int(skirts.size()) - first;
        });
    }
}
