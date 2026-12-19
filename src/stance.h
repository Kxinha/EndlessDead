#pragma once
#include <cmath>
// Postures and actions that the simulation knows. Their names are also the names of the clips in the
// models: "agachado_parado" and "agachado_andar" replace the built-in crouch, "acenar" is an action.
enum Stance { Standing, Crouching, Crawling, Stances };
struct StanceInfo {
    const char *name;
    float speed;  // Of the walking speed.
    float radius; // Collision, in metres.
};
constexpr StanceInfo stanceTable[Stances] = {{"em_pe", 1, .32f}, {"agachado", .55f, .32f}, {"rastejando", .28f, .40f}};
constexpr float readyPace = .80f; // Walking speed in the combat stance.
enum Action { NoAction, Waving, PickUp, Actions };
struct ActionInfo {
    const char *name;
    float seconds;
    bool whole; // Uses the legs, so the character stops. Otherwise only the torso and the arms.
};
constexpr ActionInfo actionTable[Actions] = {{"", 0, false}, {"acenar", 2.2f, false}, {"pegar", 1.5f, true}};
// What the character is asked to do besides moving.
struct Intent {
    Stance stance = Standing;
    int action = NoAction; // Starts when it changes.
    float reach = 0;       // Metres to the point being looked at. Zero is far away, level with the eyes.
    bool ready = false;    // Combat stance while held: faces the aim, guard up, no running.
};
