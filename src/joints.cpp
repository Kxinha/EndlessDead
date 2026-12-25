#include "joints.h"
#include "build.h"
#include <algorithm>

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
            spans[id] = {int(all.size()), int(found.size())};
            all.insert(all.end(), found.begin(), found.end());
        });
    }
}
