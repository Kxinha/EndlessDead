#pragma once
#include "motion.h"
#include "sounds.h"

// The five finishing moves on a zombie that is stunned and nearly dead: when each thing happens, for the simulation and for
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
    Cue cues[16];
    Cue voices[8]; // Effort and Shout are of the one who does it. The others are of the zombie, until it dies.
};
constexpr int finishCount = Actions - BodySlam;
constexpr Finisher finishTable[finishCount] = {
    {"Body slam", .66f, false, .26f, 1.76f, 2.06f, 0,
     {{.12f, sound::Cloth, .9f}, {.44f, sound::HitBlunt, .8f}, {.66f, sound::Cloth, .9f}, {1.02f, sound::Cloth, .7f}, {1.66f, sound::SwingHeavy, 1},
      {1.76f, sound::HitSkull, 1}, {1.66f, sound::NeckSnap, 1}, {1.77f, sound::GutSplat, 1}, {2.50f, sound::Fall, .9f}},
     {{.10f, sound::Effort, .7f}, {.45f, sound::Hurt, 1}, {.72f, sound::Effort, 1}, {.95f, sound::Choke, .7f}, {1.42f, sound::Shout, 1}}},
    {"Head job", .52f, true, .50f, 2.52f, 2.95f, 0,
     {{.12f, sound::Cloth, .9f}, {.85f, sound::Fall, .45f}, {1.28f, sound::NeckCrack, .75f}, {1.34f, sound::GutDig, .5f}, {1.70f, sound::NeckCrack, .9f},
      {1.76f, sound::GutDig, .6f}, {2.04f, sound::NeckCrack, 1}, {2.40f, sound::NeckSnap, 1}, {2.52f, sound::Bone, 1}, {2.52f, sound::GutPull, 1},
      {2.54f, sound::HitCut, .8f}, {2.90f, sound::GutDig, .5f}, {3.25f, sound::Fall, .8f}, {3.74f, sound::GutSplat, .6f}},
     {{.16f, sound::Hurt, .8f}, {.70f, sound::Effort, .8f}, {1.02f, sound::Choke, .8f}, {1.40f, sound::Effort, 1}, {1.74f, sound::Choke, 1}, {2.20f, sound::Shout, 1}}},
    {"Hammer spin", .82f, false, .32f, 2.45f, 2.45f, 1.55f,
     {{.25f, sound::Cloth, .9f}, {.72f, sound::Fall, .8f}, {.76f, sound::HitSkull, .8f}, {1.45f, sound::SwingHeavy, .5f}, {1.85f, sound::SwingHeavy, .7f},
      {2.12f, sound::SwingHeavy, .8f}, {2.36f, sound::SwingHeavy, 1}, {2.85f, sound::Fall, 1}, {2.86f, sound::NeckCrack, .9f}, {2.88f, sound::GutSplat, .7f}},
     {{.30f, sound::Effort, .8f}, {.78f, sound::Hurt, 1}, {1.20f, sound::Effort, .9f}, {1.50f, sound::Groan, .8f}, {2.20f, sound::Shout, 1}, {2.46f, sound::Death, 1}}},
    {"Disembowel", .78f, false, .30f, 1.32f, 2.32f, 0,
     {{.30f, sound::SwingHeavy, .7f}, {.40f, sound::GutStab, 1}, {.41f, sound::HitBlunt, .6f}, {.62f, sound::GutDig, .9f}, {.84f, sound::GutDig, 1},
      {1.08f, sound::GutStab, .8f}, {1.20f, sound::GutPull, 1}, {1.32f, sound::GutSplat, 1}, {1.50f, sound::GutDig, .6f}, {1.80f, sound::GutPull, .8f},
      {2.18f, sound::SwingHeavy, .8f}, {2.27f, sound::HitBlunt, 1}, {2.42f, sound::GutStab, .9f}, {2.80f, sound::Fall, 1}, {3.20f, sound::GutSplat, .9f}},
     {{.28f, sound::Effort, .9f}, {.42f, sound::Hurt, 1}, {.86f, sound::Choke, .9f}, {1.06f, sound::Shout, 1}, {1.34f, sound::Death, .9f}, {2.10f, sound::Effort, 1}}},
    {"German suplex", .45f, true, .48f, 1.65f, 1.78f, 1.65f,
     {{.12f, sound::Cloth, .9f}, {.68f, sound::Cloth, .8f}, {1.28f, sound::SwingHeavy, .9f}, {1.55f, sound::NeckSnap, 1},
      {1.65f, sound::HitSkull, 1}, {1.66f, sound::Fall, 1}, {2.12f, sound::Fall, .75f}, {2.55f, sound::Cloth, .7f}},
     {{.16f, sound::Hurt, .9f}, {.62f, sound::Effort, 1}, {.88f, sound::Groan, .9f}, {1.18f, sound::Shout, 1}, {2.45f, sound::Effort, .7f}}},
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
