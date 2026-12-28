#pragma once
#include "stance.h"
#include <algorithm>
#include <cstring>
#include <initializer_list>

// What makes one character different from another. Plain numbers, so a server can send them.
// Player::stats may change at any step: the body and the speed ease into the new values.
struct Stats {
    float height = 1.75f;                         // Metres, footwear included.
    float walk = 1.85f, side = 1.5f, run = 4.6f, sprint = 6.05f; // Top speeds in metres per second.
    float limp = 0;                              // Injured leg: -1 right, 1 left, 0 none.
    int fastest = Sprinting;                      // Fastest pace the body can take: a broken leg only walks.
};
// Limits inside which movement and animation were checked.
struct StatField {
    const char *name; // For the command line.
    float Stats::*value;
    float low, high;
};
constexpr StatField statFields[] = {{"height", &Stats::height, 1.5f, 2.1f},
                                    {"walk", &Stats::walk, .6f, 2.3f},
                                    {"side", &Stats::side, .5f, 1.8f},
                                    {"run", &Stats::run, .6f, 7.f},
                                    {"sprint", &Stats::sprint, .6f, 9.2f},
                                    {"limp", &Stats::limp, -1.f, 1.f}};
// One trait, skill or injury.
struct Effect {
    float height = 0;        // Metres added.
    float walk = 1, run = 1; // Multipliers. The side step follows walk, and the sprint follows run.
    float limp = 0;          // Added. Only the look: the speeds above make it slower.
    int fastest = Sprinting; // The lowest of all effects wins.
};
// Always start again from the base instead of undoing an effect, so nothing accumulates:
//   player.stats = resolve(base, {tall, injuredLeg});
inline Stats resolve(Stats s, std::initializer_list<Effect> effects) {
    for (auto &e : effects) {
        s.height += e.height;
        s.walk *= e.walk;
        s.side *= e.walk;
        s.run *= e.run;
        s.sprint *= e.run;
        s.fastest = std::min(s.fastest, e.fastest);
        s.limp += e.limp;
    }
    for (auto &f : statFields)
        s.*f.value = std::clamp(s.*f.value, f.low, f.high);
    s.run = std::max(s.run, s.walk); // A faster pace never makes anyone slower.
    s.sprint = std::max(s.sprint, s.run);
    return s;
}
