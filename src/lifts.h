#pragma once
#include "build.h"
#include <cstdlib>
#include <utility>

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
    // The lift behind a door of this storey, or -1.
    static int at(const World &world, ObjectId door) {
        const auto &stops = world.stops[world.level];
        for (size_t k = 0; k < stops.size(); ++k)
            if (stops[k].door == door)
                return int(k);
        return -1;
    }
    // E at a door from outside.
    void call(const World &world, ObjectId door) {
        if (const int k = at(world, door); k >= 0)
            send(world, size_t(k), world.heights[world.level]);
    }
    // Somebody who may be in a cabin or in a doorway.
    struct Rider {
        int storey;
        float x, z, radius;
    };
    static int cabinOf(const World &world, const Rider &r) {
        const auto &stops = world.stops[r.storey];
        int found = -1;
        for (size_t k = 0; k < stops.size(); ++k) {
            const Box &c = world.get(stops[k].cabin).box;
            if (r.x > c.x && r.x < c.right && r.z > c.z && r.z < c.front)
                found = int(k);
        }
        return found;
    }
    // Returns the storey the character has just been taken to, or -1. The character is the first rider, and the others
    // are friends. Follows: another computer moves the lifts (obey), and here they only go on.
    int step(World &world, const Rider *riders, int count, float dt, bool follows = false) {
        inside = cabinOf(world, riders[0]);
        int arrived = follows ? std::exchange(taken, -1) : -1;
        for (size_t k = 0; k < all.size(); ++k) {
            Lift &l = all[k];
            if (l.state == Closed && !l.ordered)
                continue;
            const World::Stop *s = stop(world, l.at, k);
            l.clock += dt;
            if (follows) {
                if (l.state == Opening)
                    paint(world, s, smooth((l.clock - settle) / slide));
                else if (l.state == Closing)
                    paint(world, s, 1 - smooth(l.clock / slide));
                continue;
            }
            // Nobody is ever caught by a door: with the body in the way it waits, or opens again.
            bool clear = true, aboard = false, mine = false;
            for (int i = 0; i < count; i++)
                if (const Rider &r = riders[i]; world.heights[r.storey] == l.at) {
                    if (s) {
                        Ground q = world.get(s->door).nearest(r.x, r.z);
                        clear = clear && hypotf(q.x - r.x, q.z - r.z) >= r.radius + .02f;
                    }
                    const bool in = int(k) == (i ? cabinOf(world, r) : inside);
                    aboard = aboard || in, mine = mine || (in && !i);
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
                    if (mine)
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
    // What the computer with the lifts says of one. Whoever is inside goes with it.
    void obey(World &world, size_t k, const Lift &now) {
        if (k >= all.size() || !stop(world, now.at, k))
            return;
        Lift &l = all[k];
        if (l.at != now.at) {
            paint(world, stop(world, l.at, k), 0);
            if (int(k) == inside && world.heights[world.level] == l.at)
                taken = world.at(now.at);
        }
        l = now;
        paint(world, stop(world, l.at, k), l.state == Open ? 1 : l.state == Opening ? smooth((l.clock - settle) / slide) : l.state == Closing ? 1 - smooth(l.clock / slide) : 0);
    }

  private:
    int taken = -1; // Storey to go to in the next step.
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
