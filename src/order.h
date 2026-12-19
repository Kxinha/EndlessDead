#pragma once
#include "world.h"

// Back-to-front drawing order. Straight boxes only need a sort by front edge. Turned ones
// also need pairwise checks, which run only while one of them is on screen.
struct DrawOrder {
    std::vector<ObjectId> ids;

    void sort(const World &world) {
        std::sort(ids.begin(), ids.end(), [&](ObjectId a, ObjectId b) {
            auto az = world.get(a).box.front, bz = world.get(b).box.front;
            return az == bz ? a < b : az < bz;
        });
        if (std::none_of(ids.begin(), ids.end(), [&](ObjectId id) { return world.get(id).turned(); }))
            return;
        sorted.clear();
        done.assign(ids.size(), 0);
        for (size_t i = 0; i < ids.size(); i++)
            emit(world, i);
        ids.swap(sorted);
    }
    // Disjoint footprints keep the same order along every vertical line they share.
    static bool behind(const Fixture &a, const Fixture &b) {
        float left = std::max(a.box.x, b.box.x), right = std::min(a.box.right, b.box.right);
        return right - left > .001f && a.middle((left + right) / 2) < b.middle((left + right) / 2);
    }

  private:
    std::vector<ObjectId> sorted; // Both buffers are reused between frames.
    std::vector<char> done;
    void emit(const World &world, size_t i) {
        if (done[i])
            return;
        done[i] = 1; // Also stops cycles if someone adds overlapping footprints.
        const auto &item = world.get(ids[i]);
        for (size_t j = 0; j < ids.size(); j++)
            if (!done[j] && behind(world.get(ids[j]), item))
                emit(world, j);
        sorted.push_back(ids[i]);
    }
};
