#pragma once
#include "hold.h"
#include <algorithm>
#include <cmath>

// A zombie that gets hold of the player, and what its bite does. Only the numbers and the rules: who does what is in
// src/simulation.h, the attack of each zombie in src/zombie.h and the two bodies in src/grapple.cpp. No Raylib.
namespace clinch {
constexpr int most = 3;            // Zombies that hold at once.
constexpr float from = 1.35f;      // Metres. This close, it gets ready to throw itself.
constexpr float windup = .75f;     // Seconds of that, with a groan: time to step back or to hit it.
constexpr float lunge = .45f, speed = 2.6f; // Seconds and metres per second of the jump.
constexpr float reach = .80f;      // Metres. Its hands arrive.
constexpr float missed = 1.3f;     // Seconds until it tries again.
constexpr float away = .50f;       // Metres between the two while it lasts.
constexpr float join = .28f;       // Seconds with its hands on a player that another one already holds: no warning and no jump.
constexpr float apart = .35f;      // Seconds between two that get ready, so there is time to answer each one.
constexpr float grace = 1.4f;      // Seconds after breaking free without being held again.
// Each press pushes it. Both numbers go from 0 to 1: full freedom lets go, and full teeth bite.
constexpr float press = .115f, tires = .22f; // Freedom of each press, and lost per second.
constexpr float back = .045f;      // The teeth go back with each press.
constexpr float hunger[most + 1] = {0, .31f, .50f, .66f}; // Teeth per second, by how many hold.
constexpr float strength[most + 1] = {1, 1, .74f, .58f};
constexpr float surprise = .45f;   // Where the teeth start when it comes from behind.
constexpr float chewing = .28f;    // How far they go back after a bite.
}

// What a bite leaves in the blood. Nothing cures it: it takes the life away little by little, and the wounds add to it.
struct Infection {
    static constexpr float course = 240; // Seconds from the first bite to death, without another wound.
    static constexpr float again = .08f; // Each bite after the first one brings the end closer.
    bool caught = false;
    float progress = 0; // From 0 to 1.
    float cough = 14;   // Seconds until the next one.
    void bitten() { progress = std::min(1.f, progress + (caught ? again : 0)), caught = true; }
    // How much of the life it has taken, in percent. Slow at first.
    float taken() const { return 100 * powf(progress, 1.5f); }
    float fever() const { return std::clamp((progress - .08f) / .6f, 0.f, 1.f); }
    // True when the character coughs.
    bool step(float dt, float dice) {
        if (!caught)
            return false;
        progress = std::min(1.f, progress + dt / course);
        if (progress < .15f || (cough -= dt) > 0)
            return false;
        cough = (4 + 14 * (1 - progress)) * (.7f + .6f * dice);
        return true;
    }
};
