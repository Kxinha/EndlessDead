#include "joints.h"
#include "build.h"
#include <algorithm>

namespace {
constexpr float probe = .06f, margin = .08f; // In front of the face, and past the edge of what covers it.
bool masonry(int piece) { return isWall(piece) || piece == Jamb + 1 || piece == Column + 1; }
bool blocked(const World &world, Ground p) {
    bool hit = false;
    world.visit({p.x - .01f, p.z - .01f, p.x + .01f, p.z + .01f}, [&](ObjectId, const Fixture &o) {
        hit |= masonry(o.piece) || (o.piece > Steps + 1 && o.flags & Opaque);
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
            if (!isWall(o.piece) && k != Pane && k != Door && k != Arch && k != Jamb)
                return;
            const bool z = o.turn; // The wall runs along Z.
            const float from = z ? o.box.z : o.box.x, to = z ? o.box.front : o.box.right;
            const float face = z ? o.box.right : o.box.front;
            auto spot = [&](float along, float out) {
                return z ? Ground{face + out, along} : Ground{along, face + out};
            };
            auto strip = [&](float depth) {
                return z ? Box{face, from, face + depth, to} : Box{from, face, to, face + depth};
            };
            found.clear();
            world.visit(strip(probe), [&](ObjectId other, const Fixture &w) {
                if (other == id || !masonry(w.piece))
                    return;
                float reach = z ? w.box.right : w.box.front;
                float lo = std::max(from, z ? w.box.z : w.box.x), hi = std::min(to, z ? w.box.front : w.box.right);
                if (hi - lo > .001f && reach > face + .001f)
                    // The stub beside an opening shades a sliver of wall that reads as a stripe when it is lowered.
                    found.push_back({lo, hi, {}, {}, reach - face < .6f ? .35f : margin, true});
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
            world.visit(strip(.12f), [&](ObjectId, const Fixture &f) {
                if (f.piece <= Steps + 1 || !(f.flags & Opaque) || f.turned())
                    return;
                float lo = std::max(from, z ? f.box.z : f.box.x), hi = std::min(to, z ? f.box.front : f.box.right);
                for (const Joint &j : found) { // Each covered stretch has one source.
                    if (j.lo <= lo && j.hi > lo)
                        lo = j.hi;
                    else if (j.lo < hi && j.lo > lo)
                        hi = j.lo;
                }
                if (hi - lo < .02f)
                    return;
                float out = (z ? f.box.right : f.box.front) - face + margin, in = std::min(margin, (hi - lo) / 2);
                Ground left = spot(lo + in, out), right = spot(hi - in, out);
                // Same spot as drawWallBehind: the aisle in front of the piece, the ground most often seen.
                constexpr float ax[] = {0, -1, 0, 1}, az[] = {1, 0, -1, 0};
                Ground c = f.center();
                int turn = f.turn & 3;
                Ground aisle{c.x + ax[turn] * (f.box.right - f.box.x) * .75f,
                             c.z + az[turn] * (f.box.front - f.box.z) * .75f};
                if (!blocked(world, aisle))
                    left = right = aisle;
                bool a = blocked(world, left), b = blocked(world, right);
                if (a && b)
                    return;
                found.push_back({lo, hi, a ? right : left, b ? left : right, margin, false});
            });
            if (found.empty())
                return;
            std::sort(found.begin(), found.end(), [](const Joint &a, const Joint &b) { return a.lo < b.lo; });
            // Furniture placed a few centimetres from a corner leaves a gap too narrow to be lit: cover it.
            for (size_t i = 1; i < found.size(); i++) {
                Joint &a = found[i - 1], &b = found[i];
                if (b.lo - a.hi < 2 * margin && !(a.wall && b.wall))
                    (b.wall ? a.hi : b.lo) = b.wall ? b.lo : a.hi;
            }
            // A corner with furniture right beside it takes the light from the front of that furniture.
            for (size_t i = 0; i < found.size(); i++) {
                Joint &j = found[i];
                bool left = j.lo - j.margin >= from && !blocked(world, j.left);
                bool right = j.hi + j.margin <= to && !blocked(world, j.right);
                if (!j.wall || left || right)
                    continue;
                if (i + 1 < found.size() && !found[i + 1].wall)
                    j.left = j.right = found[i + 1].left;
                else if (i && !found[i - 1].wall)
                    j.left = j.right = found[i - 1].right;
            }
            if (id >= spans.size())
                spans.resize(id + 1);
            spans[id] = {int(all.size()), int(found.size())};
            all.insert(all.end(), found.begin(), found.end());
        });
    }
}
