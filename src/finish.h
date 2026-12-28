#pragma once
#include "motion.h"
#include "sounds.h"

// The four finishing moves on a zombie that is stunned and nearly dead: when each thing happens, for the simulation and for
// the drawing. How the two bodies move is in src/grapple.cpp, and the blood in src/gore.cpp. No Raylib.
struct Finisher {
    struct Cue {
        float at;
        sound::Id sound;
        float power;
    };
    const char *title;
    float away;   // Metres between the two bodies while it lasts.
    bool behind;  // The zombie is turned around first.
    float grab;   // From here on it no longer stands by itself.
    float kill;
    float loose;  // Nothing holds it any more.
    float room;   // Free floor it needs around the player, in metres. Zero only needs the zombie.
    Cue cues[9];
};
constexpr int finishCount = Actions - BodySlam;
constexpr Finisher finishTable[finishCount] = {
    {"Body slam", .66f, false, .26f, 1.76f, 2.06f, 0,
     {{.12f, sound::Cloth, .9f}, {.44f, sound::HitBlunt, .8f}, {.66f, sound::Cloth, .9f}, {1.02f, sound::Cloth, .7f}, {1.66f, sound::SwingHeavy, 1},
      {1.76f, sound::HitSkull, 1}, {1.76f, sound::Bone, 1}, {1.78f, sound::HitStab, 1}, {2.50f, sound::Fall, .9f}}},
    {"Head job", .52f, true, .50f, 2.52f, 2.95f, 0,
     {{.12f, sound::Cloth, .9f}, {.85f, sound::Fall, .45f}, {1.32f, sound::Bone, .5f}, {1.72f, sound::HitStab, .6f}, {2.10f, sound::Bone, .8f},
      {2.52f, sound::HitCut, 1}, {2.54f, sound::Bone, 1}, {3.25f, sound::Fall, .8f}}},
    {"Hammer spin", .82f, false, .32f, 2.45f, 2.45f, 1.55f,
     {{.25f, sound::Cloth, .9f}, {.72f, sound::Fall, .8f}, {1.45f, sound::SwingHeavy, .5f}, {1.85f, sound::SwingHeavy, .7f}, {2.12f, sound::SwingHeavy, .8f},
      {2.36f, sound::SwingHeavy, 1}, {2.85f, sound::Fall, 1}, {2.86f, sound::Bone, .9f}}},
    {"Disembowel", .78f, false, .32f, 1.16f, 1.86f, 0,
     {{.33f, sound::SwingLight, .6f}, {.42f, sound::HitStab, 1}, {.70f, sound::HitStab, .5f}, {.90f, sound::HitStab, .6f}, {1.12f, sound::HitCut, 1},
      {1.14f, sound::HitStab, 1}, {2.30f, sound::Fall, .9f}}},
};
constexpr const Finisher &finishOf(int action) { return finishTable[action - BodySlam]; }
constexpr float finishLife = 45;     // Percent of the life. Under it a stunned zombie can be finished.
constexpr float finishReach = 1.55f; // Metres.
constexpr float spinFrom = .85f, spinTurns = 1.75f * 2 * pi; // The hammer spin: when it begins and how far it goes before letting go.
constexpr float spinReach = 1.95f; // Of the head of the body that is swung.
// Radians turned so far, to the left. Faster and faster, and a last bit of a turn after letting go.
inline float spun(int action, float t) {
    if (action != HammerSpin || t <= spinFrom)
        return 0;
    const float whole = finishOf(HammerSpin).loose - spinFrom, u = (t - spinFrom) / whole;
    constexpr float grows = 1.5f, stop = .10f;
    return u < 1 ? spinTurns * powf(u, grows) : spinTurns * (1 + grows * stop / whole * (1 - expf((1 - u) * whole / stop)));
}
