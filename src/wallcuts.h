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
    template<class Draw>
    void draw(ObjectId id, const Fixture &wall, const Rooms &rooms, int room, const Bubble &cut,
              float ease, bool reset, Draw emit) {
        auto opens = [&](const Fixture &part) {
            auto c = part.center();
            return covers(cut, part) ||
                   (rooms.front(part, room) && hypotf(c.x - cut.x, c.z - cut.z) < cut.roomRadius);
        };
        draw(id, wall, ease, reset, opens, emit);
    }
    // The camera ray only travels towards +X and +Z. A rear wall cannot cover the player, even when
    // the endpoint of a short slice projects over the body.
    static bool covers(const Bubble &cut, const Fixture &wall) {
        bool behind = wall.turn ? wall.box.right <= cut.x : wall.box.front <= cut.z;
        return !behind && cut.covers(wall);
    }
    // Each 50 cm slice asks opens() whether it is down, then adjacent equal heights merge into one draw.
    template<class Opens, class Draw>
    void draw(ObjectId id, const Fixture &wall, float ease, bool reset, Opens opens, Draw emit) {
        auto span = spans[id];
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
        // A lone slice standing between two open ones opens too: sampled sight can miss it by a hair.
        bool prev = false, cur = span.count > 0 && opens(slice(wall, 0, 1));
        for (int i = 0; i < span.count; ++i) {
            Fixture part = slice(wall, i, i + 1);
            bool next = i + 1 < span.count && opens(slice(wall, i + 1, i + 2));
            // And a lone open slice between two standing ones stays up, unless the wall is that short.
            bool down = (cur && (prev || next || span.count < 3)) || (prev && next);
            prev = cur;
            cur = next;
            float value = update(states[span.first + i], down, ease, reset);
            if (value != open)
                flush(i, value);
        }
        flush(span.count, 0);
    }
};
