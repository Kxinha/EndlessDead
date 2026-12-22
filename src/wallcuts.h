#pragma once
#include "bubble.h"
#include "rooms.h"

// Store only timing between frames. Collision, light and sight still see the original fixture.
struct WallCuts {
    struct State {
        double until = 0;
        float open = 0;
        unsigned frame = 0;
    };
    struct Span {
        size_t first = 0;
        int count = 0;
    };
    std::vector<Span> spans;
    std::vector<State> states;
    unsigned frame = 0;
    double now = 0;
    float delay = Look().cutDelay;

    void prepare(const World &world) {
        now = frame = 0;
        spans.clear();
        states.clear();
        size_t total = 0;
        for (Box bounds : world.levels) {
            if (bounds.x >= bounds.right)
                continue;
            world.visit(bounds, [&](ObjectId id, const Fixture &o) {
                if (id >= spans.size())
                    spans.resize(id + 1);
                float length = o.turn ? o.box.front - o.box.z : o.box.right - o.box.x;
                int count = isWall(o.piece) ? int(ceilf(length * 2 - .0001f)) : 1;
                spans[id] = {total, count};
                total += count;
            });
        }
        states.resize(total);
    }
    void step(float elapsed, float wait = Look().cutDelay) {
        delay = wait;
        ++frame;
        now += elapsed;
    }
    float update(State &s, bool lower, float ease, bool reset) const {
        if (reset || s.frame + 1 != frame) {
            s.open = lower;
            s.until = 0;
        }
        s.frame = frame;
        if (lower)
            s.until = now + delay;
        s.open += (float(lower || now < s.until) - s.open) * ease;
        if (s.open < .0004f || s.open > .9996f)
            s.open = roundf(s.open);
        return s.open;
    }
    static Fixture slice(const Fixture &o, int first, int end) {
        Fixture part = o;
        auto &b = part.box;
        float &lo = o.turn ? b.z : b.x, &hi = o.turn ? b.front : b.right;
        hi = std::min(hi, lo + .5f * end);
        lo += .5f * first;
        return part;
    }
    // Update only the local interval, then merge adjacent equal heights into a single draw.
    template<class Draw>
    void draw(ObjectId id, const Fixture &wall, const Rooms &rooms, int room, const Bubble &cut,
              float ease, bool reset, Draw emit) {
        auto span = spans[id];
        float pos = wall.turn ? cut.z - wall.box.z : cut.x - wall.box.x;
        auto near = wall.nearest(cut.x, cut.z);
        float radius = cut.reach + 2;
        // The camera ray only travels towards +X and +Z. A rear wall cannot cover
        // the player, even when the endpoint of a short slice projects over the body.
        bool behind = wall.turn ? wall.box.right <= cut.x : wall.box.front <= cut.z;
        if (behind || hypotf(near.x - cut.x, near.z - cut.z) > radius) {
            emit(wall);
            return;
        }
        int start = std::max(0, int(floorf((pos - radius) * 2)));
        int end = std::min(span.count, int(ceilf((pos + radius) * 2)));
        int first = 0;
        float open = 0;
        auto flush = [&](int i, float value) {
            if (i > first) {
                Fixture part = slice(wall, first, i);
                part.open = open;
                emit(part);
            }
            first = i;
            open = value;
        };
        for (int i = start; i < end; ++i) {
            Fixture part = slice(wall, i, i + 1);
            auto c = part.center();
            // Open a little more floor inside the current room, leaving distant windows intact.
            bool local = rooms.front(part, room) && hypotf(c.x - cut.x, c.z - cut.z) < cut.roomRadius;
            float value = update(states[span.first + i], local || cut.covers(part), ease, reset);
            if (value != open)
                flush(i, value);
        }
        if (open && end < span.count)
            flush(end, 0);
        flush(span.count, 0);
    }
};
