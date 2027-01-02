#pragma once
#include "motion.h"

// A body between two moments of it. The first function is for two steps in a row: drawing between them, when the screen is
// faster than the simulation. The second one, for two pictures that came from another computer, seconds apart.
inline Player between(const Player &a, const Player &b, float t) {
    Player v = b;
    auto mix = [t](float x, float y) { return x + (y - x) * t; };
    for (auto key : {&Player::x, &Player::z, &Player::time, &Player::move, &Player::run, &Player::dash,
                     &Player::travelX, &Player::travelZ, &Player::twist, &Player::lookTurn, &Player::lookDrop, &Player::ready, &Player::grip})
        v.*key = mix(a.*key, b.*key);
    v.angle = a.angle + wrap(b.angle - a.angle) * t;
    v.lowerYaw = a.lowerYaw + wrap(b.lowerYaw - a.lowerYaw) * t;
    v.pivotWeight = mix(a.pivotWeight, b.pivotWeight);
    v.phase = a.phase + wrap(b.phase - a.phase) * t;
    v.scale = mix(a.scale, b.scale);
    v.launch = mix(a.launch, b.launch);
    v.limp = mix(a.limp, b.limp);
    v.lift = mix(a.lift, b.lift);
    for (int i = 0; i < Stances; i++)
        v.posture[i] = mix(a.posture[i], b.posture[i]);
    if (a.action == b.action && a.actionTime < b.actionTime) // Not when it has just started again.
        v.actionTime = mix(a.actionTime, b.actionTime);
    for (int j : {0, 1})
        if (a.stroke[j] < b.stroke[j])
            v.stroke[j] = mix(a.stroke[j], b.stroke[j]);
    for (auto key : {&Player::tiltX, &Player::tiltZ, &Player::sink, &Player::drag})
        (v.*key).at = mix((a.*key).at, (b.*key).at);
    v.breath = a.breath + wrap(b.breath - a.breath) * t;
    v.ease = mix(a.ease, b.ease);
    v.effort = mix(a.effort, b.effort);
    v.low = mix(a.low, b.low);
    v.leanX = mix(a.leanX, b.leanX);
    v.leanZ = mix(a.leanZ, b.leanZ);
    for (int i = 0; i < 2; i++) {
        auto &u = a.feet[i], &w = b.feet[i];
        for (auto key : {&StepFoot::x, &StepFoot::z, &StepFoot::lift, &StepFoot::pitch})
            v.feet[i].*key = mix(u.*key, w.*key);
        v.feet[i].heading = u.heading + wrap(w.heading - u.heading) * t;
    }
    return v;
}
// Also what only changes slowly there: the slack body of a zombie, a hold, and the time of each thing. What began between
// the two pictures begins at its moment.
inline Player between(const Player &a, const Player &b, float t, float seconds) {
    Player v = between(a, b, t);
    auto mix = [t](float x, float y) { return x + (y - x) * t; };
    const float left = (1 - t) * seconds, gone = t * seconds; // Until the second one, and since the first one.
    v.vx = mix(a.vx, b.vx), v.vz = mix(a.vz, b.vz), v.speed = hypotf(v.vx, v.vz);
    v.hipTurn = mix(a.hipTurn, b.hipTurn);
    for (int i : {0, 1}) {
        v.feet[i].planted = t < 1 ? a.feet[i].planted : b.feet[i].planted;
        if (!a.feet[i].planted && !b.feet[i].planted && a.feet[i].progress <= b.feet[i].progress)
            v.feet[i].progress = mix(a.feet[i].progress, b.feet[i].progress);
    }
    if (a.action != b.action || a.actionTime > b.actionTime) {
        const bool begun = b.action && b.actionTime >= left;
        v.action = begun ? b.action : a.action;
        v.actionTime = begun ? b.actionTime - left : std::min(a.actionTime + gone, actionTable[a.action].seconds);
        v.arm = begun ? b.arm : a.arm, v.swing = begun ? b.swing : a.swing;
    }
    for (int j : {0, 1})
        if (a.stroke[j] > b.stroke[j]) // A new blow: until it begins, the end of the one before.
            v.stroke[j] = mix(a.stroke[j], 1);
    if (a.hold != b.hold || a.held != b.held || a.other != b.other) { // The arms let go before they change.
        const Player &of = a.grip > 0 && t < .5f ? a : b;
        v.hold = of.hold, v.held = of.held, v.other = of.other;
        v.grip = a.grip > 0 && t < .5f ? a.grip * (1 - 2 * t) : b.grip * (2 * t - 1);
    }
    const Player::Daze &d = a.daze, &e = b.daze;
    for (auto key : {&Player::Daze::undead, &Player::Daze::reach, &Player::Daze::stun, &Player::Daze::feed})
        v.daze.*key = mix(d.*key, e.*key);
    for (auto key : {&Player::Daze::back, &Player::Daze::roll, &Player::Daze::twist, &Player::Daze::neck, &Player::Daze::neckRoll, &Player::Daze::buckle})
        (v.daze.*key).at = mix((d.*key).at, (e.*key).at);
    if (e.dead >= 0)
        v.daze.dead = e.dead >= left ? e.dead - left : -1;
    const Player::Clutch &c = a.clutch, &k = b.clutch;
    for (auto key : {&Player::Clutch::hold, &Player::Clutch::teeth, &Player::Clutch::push, &Player::Clutch::over})
        v.clutch.*key = mix(c.*key, k.*key);
    for (auto key : {&Player::Clutch::time, &Player::Clutch::bite, &Player::Clutch::shove})
        v.clutch.*key = k.*key >= c.*key ? mix(c.*key, k.*key) : k.*key >= left ? k.*key - left : c.*key + gone;
    if (b.grasp.by && (!a.grasp.by || a.grasp.time > b.grasp.time))
        v.grasp = b.grasp.time >= left ? b.grasp : a.grasp, v.grasp.time = std::max(0.f, b.grasp.time - left);
    else if (b.grasp.by)
        v.grasp.time = mix(a.grasp.time, b.grasp.time);
    return v;
}
