#pragma once
#include "hold.h"
#include <cmath>
// Postures and actions that the simulation knows. Their names are also the names of the clips in the
// models: "crouch_idle" and "crouch_walk" replace the built-in crouch, "wave" is an action.
enum Stance { Standing, Crouching, Crawling, Stances };
struct StanceInfo {
    const char *name;
    float speed;  // Of the walking speed.
    float radius; // Collision, in metres.
};
constexpr StanceInfo stanceTable[Stances] = {{"standing", 1, .25f}, {"crouch", .55f, .25f}, {"crawl", .28f, .40f}};
constexpr float readyPace = .80f; // Walking speed in the combat stance.
// How fast the legs are asked to go. The speed of each pace belongs to the character: see Stats.
enum Pace { Walking, Running, Sprinting };
// From Jab on, the blows without a weapon, in the order of src/bare.h, and after them the finishing moves of src/finish.h.
enum Action { NoAction, Waving, Swinging, Jab, Cross, Hook, FrontKick, LowKick, BodySlam, HeadJob, HammerSpin, Disembowel, Suplex, Actions };
constexpr bool isBare(int action) { return action >= Jab && action <= LowKick; }
constexpr bool isFinish(int action) { return action >= BodySlam && action < Actions; }
struct ActionInfo {
    const char *name;
    float seconds;
    bool whole; // Uses the legs, so the character stops. Otherwise only the torso and the arms.
    bool repeats = false; // Starts again while it is asked for.
};
// A blow lasts a second at tempo 1 (Intent::tempo) and follows swingKeys. It only starts in the combat stance, with
// a weapon in the hands.
constexpr ActionInfo actionTable[Actions] = {{"", 0, false}, {"wave", 2.2f, false}, {"swing", 1, false, true},
    {"jab", .46f, false, true}, {"cross", .60f, false, true}, {"hook", .66f, false, true}, {"frontkick", .92f, true}, {"lowkick", .90f, true},
    {"bodyslam", 3.1f, true}, {"headjob", 3.8f, true}, {"hammerspin", 3.1f, true}, {"disembowel", 3.7f, true}, {"suplex", 3.1f, true}};
constexpr float punchPace = .7f; // Of the speed, while punching.
constexpr float swingPace = .55f; // Of the speed, in the middle of a blow.
// What the character is asked to do besides moving.
struct Intent {
    Stance stance = Standing;
    int action = NoAction; // Starts when it changes.
    float reach = 0;       // Metres to the point being looked at. Zero is far away, level with the eyes.
    bool ready = false;    // Combat stance while held: faces the aim, guard up, no running.
    int hold = FreeHands;  // What the arms carry, see hold.h.
    int held = 0;          // The weapon in the main hand, or in both: its item type plus one.
    int other = 0;         // The same in the other hand, with OtherHand and TwoWeapons.
    float tempo[2] = {1, 1}; // Of a blow with each hand. A heavy weapon is slower. Zero cannot hit.
    int blows[2] = {};       // Of each hand, see Blows in hold.h.
};
