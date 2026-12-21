#pragma once
#include "regions.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

// How the character is, besides the life. Every bar is in percent and full is good. Nothing in the game
// changes them yet: only the screen exists.
namespace need {
enum { Food, Water, Sleep, Breath, Calm, Courage, Painless, Mood, Warmth, Dryness, Stomach, Immunity, Feverless, Load, Count,
       Wounds = Count }; // Not a bar: only for what an item treats.
constexpr uint16_t bit(int i) { return uint16_t(1 << i); }
}
constexpr const char *needNames[need::Count] = { // Short: the same name for the bar and for its effect.
    "Hunger", "Thirst", "Sleepiness", "Fatigue", "Stress", "Panic", "Pain", "Sadness", "Temperature", "Wetness", "Nausea", "Infection",
    "Fever", "Load"};
constexpr int needParts = 5; // Sections of a bar.

struct Condition {
    float level[need::Count];
    // Temperature of each region. Nothing changes it yet either, and it is not tied to need::Warmth.
    static constexpr float normal = 36.5f, coldest = 28, hottest = 42;
    float celsius[region::Count];
    Condition() {
        std::fill(level, level + need::Count, 100.f);
        std::fill(celsius, celsius + region::Count, normal);
    }
    float heat(int r) const { // In percent: 100 is normal, zero is the limit of cold or heat.
        const float t = celsius[r], limit = t < normal ? coldest : hottest;
        return std::clamp(100 * fabsf(limit - t) / fabsf(limit - normal), 0.f, 100.f);
    }
    // Sections lost, from 0 to 4. The effect appears from 1, below 80%.
    int effect(int i) const { return std::clamp(needParts - 1 - int(floorf(level[i] * needParts / 100)), 0, needParts - 1); }
};
inline int findNeed(const char *name) { // -1 if unknown.
    for (int i = 0; i < need::Count; i++)
        if (!strcmp(name, needNames[i]))
            return i;
    return -1;
}
