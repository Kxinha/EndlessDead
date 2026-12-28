#pragma once
#include "build.h"
#include <cstdlib>

// The lifts of a tall building. Number k is the same shaft on every storey (World::stops). E at a closed door calls
// that lift. Inside, an order (Command::lift) closes the doors and takes the cabin to another storey: halfway the
// character changes storey with it. No input and no drawing here, so a server runs the same.
struct Lifts {
    static constexpr int nowhere = -1000; // No order: heights are storeys above the ground.
    static constexpr float slide = .95f, patience = 5; // Seconds: a door moving, and waiting open with nobody near.
    static constexpr float pause = .35f, settle = .45f;  // Between the closed doors and the ride, and the other way round.
    static constexpr float gather = 1.1f;                // To reach full speed, and to lose it.
    static constexpr float smooth(float t) { return t <= 0 ? 0 : t >= 1 ? 1 : t * t * (3 - 2 * t); }
    enum State : uint8_t { Closed, Opening, Open, Closing, Moving };
    struct Lift {
        State state = Closed;
        int at = 0, to = 0;         // Heights.
        float clock = 0, total = 0; // Seconds in this state, and of the whole ride.
        bool ordered = false;       // There is somewhere to go.
        // Against full speed, from 0 to 1. It starts and stops gently.
        float speed() const {
            const float a = std::min(gather, total / 2);
            return state == Moving && a > 0 ? smooth(std::min(clock, total - clock) / a) : 0;
        }
        // Height it is at, in storeys. The integral of the speed above.
        float height() const {
            if (state != Moving || total <= 0)
                return float(at);
            const float a = std::min(gather, total / 2), t = std::min(clock, total), way = total - a;
            auto start = [&](float s) { const float u = s / a; return a * u * u * u * (1 - u / 2); };
            const float done = t < a ? start(t) : t > total - a ? way - start(total - t) : t - a / 2;
            return at + (to - at) * done / way;
        }
        // Storey it is passing now, for the panel.
        int passing() const { return int(std::lround(height())); }
    };
    std::vector<Lift> all;
    int inside = -1; // The one the character stands in.

    static constexpr float rideTime(int storeys) { return std::min(7.5f, 2.2f + .28f * storeys); }
    void find(const World &world) {
        size_t most = 0;
        for (auto &s : world.stops)
            most = std::max(most, s.size());
        all.assign(most, {});
        inside = -1;
    }
    static const World::Stop *stop(const World &world, int height, size_t k) {
        const int n = world.at(height);
        return n >= 0 && k < world.stops[n].size() ? &world.stops[n][k] : nullptr;
    }
    // Storey the character is being taken to, or -1. Its pictures are made during the ride.
    int bound(const World &world) const {
        return inside >= 0 && all[inside].ordered ? world.at(all[inside].to) : -1;
    }
    bool send(const World &world, size_t k, int height) {
        if (k >= all.size() || !stop(world, height, k))
            return false;
        Lift &l = all[k];
        if (l.state == Moving || (l.ordered && int(k) == inside))
            return false; // One ride at a time.
        if (height == l.at) {
            if (l.state == Closing)
                reopen(l);
            else if (l.state == Closed)
                turn(l, Opening), l.clock = settle; // It is already here: nothing to wait for.
            l.ordered = false;
            return true;
        }
        l.to = height;
        l.ordered = true;
        if (l.state == Open)
            turn(l, Closing);
        return true;
    }
    // E at a door from outside.
    void call(const World &world, ObjectId door) {
        const auto &stops = world.stops[world.level];
        for (size_t k = 0; k < stops.size(); ++k)
            if (stops[k].door == door)
                send(world, k, world.heights[world.level]);
    }
    // Returns the storey the character has just been taken to, or -1. x and z are the character.
    int step(World &world, float x, float z, float radius, float dt) {
        inside = -1;
        const int here = world.heights[world.level];
        const auto &stops = world.stops[world.level];
        for (size_t k = 0; k < stops.size(); ++k) {
            const Box &c = world.get(stops[k].cabin).box;
            if (x > c.x && x < c.right && z > c.z && z < c.front)
                inside = int(k);
        }
        int arrived = -1;
        for (size_t k = 0; k < all.size(); ++k) {
            Lift &l = all[k];
            if (l.state == Closed && !l.ordered)
                continue;
            const bool aboard = int(k) == inside && here == l.at;
            const World::Stop *s = stop(world, l.at, k);
            l.clock += dt;
            // Nobody is ever caught by a door: with the body in the way it waits, or opens again.
            bool clear = true;
            if (s && here == l.at) {
                Ground q = world.get(s->door).nearest(x, z);
                clear = hypotf(q.x - x, q.z - z) >= radius + .02f;
            }
            switch (l.state) {
            case Closed:
                if (l.clock < pause)
                    break;
                turn(l, Moving);
                l.total = rideTime(std::abs(l.to - l.at));
                break;
            case Opening:
                if (l.clock > settle)
                    paint(world, s, smooth((l.clock - settle) / slide));
                if (l.clock >= settle + slide)
                    turn(l, Open);
                break;
            case Open:
                if (clear && (l.ordered || (!aboard && l.clock > patience)))
                    turn(l, Closing);
                break;
            case Closing:
                if (!clear) {
                    reopen(l);
                    break;
                }
                paint(world, s, 1 - smooth(l.clock / slide));
                if (l.clock >= slide)
                    turn(l, Closed);
                break;
            case Moving:
                if (l.clock >= l.total) {
                    if (aboard)
                        arrived = world.at(l.to);
                    l.at = l.to;
                    l.ordered = false;
                    turn(l, Opening);
                }
                break;
            }
        }
        return arrived;
    }

  private:
    static void turn(Lift &l, State s) {
        l.state = s;
        l.clock = 0;
    }
    // The leaves go back from where they are.
    static void reopen(Lift &l) {
        l.clock = settle + slide - std::min(slide, l.clock);
        l.state = Opening;
    }
    // Moves the leaves. The way is free, for the body and for the eyes, as soon as they start to open.
    static void paint(World &world, const World::Stop *s, float open) {
        if (!s)
            return;
        Fixture door = world.get(s->door);
        const unsigned flags = open > 0 ? unsigned(Cutaway) : catalog[LiftDoor].flags;
        door.visual = uint16_t((door.visual & 1023) | int(std::lround(open * slideSteps)) << 10);
        if (door.flags != flags) {
            door.flags = flags;
            world.replace(s->door, door);
        } else
            world.setVisual(s->door, door.visual);
    }
};
