#pragma once
#include "clinch.h"
#include "finish.h"
#include "mind.h"

// A zombie: how it walks, and what a blow does to it. It only moves its Player, the same body as everybody's. What is
// seen comes from Player::daze, in src/pose.cpp while it stands and in src/ragdoll.cpp when it falls. No Raylib.
struct Zombie {
    enum Zone { HighBlow, BellyBlow, LegBlow };
    static constexpr float rest = 5;       // Seconds on the floor before another one comes.
    static constexpr float near = 1.0f;    // As close as it walks.
    static constexpr float pace = .78f, stumble = 2.1f; // Metres per second: on its own, and pushed.
    float stun = 0;                        // Seconds left without knowing where it is.
    float shove = 0, shoveX = 0, shoveZ = 0; // Seconds stumbling, and where to.
    bool followed = false;                 // Another one already came in its place.
    float quiet = .5f;                     // Seconds until it groans again.
    unsigned mood = 0;                     // Its own dice, apart from the ones of the wounds.

    // Where its feet go now, from its mind. Direct: it has the prey before it, with nothing in between.
    struct Route {
        bool direct = true, rests = false, bangs = false;
        Ground via{};
        float face = 0, pace = 1;
    } route;

    void rise(Player &p) {
        p.daze = {};
        p.daze.undead = 1;
        p.stats.walk = p.stats.side = pace;
        p.stats.limp = p.limp = .4f;
    }
    // The attack: it gets ready, throws itself forward and, if it arrives, holds.
    float ready = 0, lunging = 0, rests = 0; // Seconds: of getting ready so far, left of the jump and until the next one.
    float aside = 0;                         // Radians off the straight way, to go around another zombie.
    float own = pace;                        // Its own pace: no two walk the same.
    bool joins = false;                      // Another one has the player: it goes straight in.
    bool yields = false;                     // Another one has just begun to attack.
    bool grabs = false, holding = false;     // Its hands have arrived, and it has the player.
    bool feeding = false;                    // There is a dead body to eat.
    int plate = -1;                          // Its place beside the body, or none: then it only stands near.
    Ground place{};                          // Where that is.
    // Does it groan now? More often when it is close to someone, and when it does not know where it is.
    bool groans(float far) {
        if ((quiet -= dt) > 0)
            return false;
        mood = mood * 1664525u + 1013904223u;
        const float roll = float(mood >> 8) / 16777216.f;
        quiet = stun > 0 ? 1.6f + 1.2f * roll : far < 3 ? 2 + 1.6f * roll : 3 + 3.5f * roll;
        return true;
    }
    // Along is where the blow pushes, a unit vector. Push in metres, force from 0 to 1.
    void hit(Player &p, float alongX, float alongZ, float force, float push, Zone zone, bool dies) {
        Player::Daze &d = p.daze;
        const float s = std::clamp(.35f + 1.6f * force, 0.f, 1.f);
        const float back = -(alongX * sinf(p.angle) + alongZ * cosf(p.angle)), left = alongX * cosf(p.angle) - alongZ * sinf(p.angle);
        const float to = left < 0 ? -1.f : 1.f;
        if (zone == HighBlow) { // The head goes first, and the trunk after it.
            d.neck.rate += 21 * s * back;
            d.neckRoll.rate += 17 * s * left;
            d.back.rate += 5.5f * s * back;
            d.twist.rate += to * (5 + 7 * fabsf(left)) * s;
        } else if (zone == BellyBlow) { // It folds over the foot.
            d.back.rate -= 7.5f * s * back;
            d.neck.rate -= 10 * s * back;
            d.neckRoll.rate += 4 * to * s;
        } else { // The knee gives in.
            d.buckle.rate += 4.6f * s;
            d.side = to;
            d.roll.rate += 3.4f * s * to;
            d.neckRoll.rate -= 7 * s * to;
        }
        stun = std::max(stun, .45f + 1.15f * s);
        shove = push > .5f ? .10f + .55f * push : .45f * push, shoveX = alongX, shoveZ = alongZ;
        const float speed = zone == LegBlow ? .6f : .5f + 2.8f * push;
        p.vx += alongX * speed, p.vz += alongZ * speed;
        if (dies)
            d.dead = 0, d.kickX = alongX, d.kickZ = alongZ, d.kick = s, d.zone = zone;
    }
    // Another one was thrown against it: it loses its balance, and what it was about to do.
    void bump(Player &p, float alongX, float alongZ) {
        Player::Daze &d = p.daze;
        const float back = -(alongX * sinf(p.angle) + alongZ * cosf(p.angle)), left = alongX * cosf(p.angle) - alongZ * sinf(p.angle);
        d.back.rate += 3.2f * back, d.neck.rate += 7 * back;
        d.roll.rate += 2 * left, d.neckRoll.rate += 6 * left, d.buckle.rate += 1.2f;
        stun = std::max(stun, .75f);
        shove = .22f, shoveX = alongX, shoveZ = alongZ;
        p.vx += 1.1f * alongX, p.vz += 1.1f * alongZ;
    }
    // In the hands of someone: it is pulled to its place and turned, and from the grab on it only hangs (src/grapple.cpp).
    void caught(Player &p, const World *world) {
        Player::Grasp &g = p.grasp;
        Player::Daze &d = p.daze;
        g.time += dt;
        if (d.dead >= 0)
            d.dead += dt;
        const Finisher &move = finishOf(g.by);
        if (g.time >= move.grab)
            return;
        d.back.follow(0, 7.5f, .42f), d.roll.follow(0, 7, .4f), d.twist.follow(0, 9, .45f);
        d.neck.follow(0, 12, .30f), d.neckRoll.follow(0, 11, .30f), d.buckle.follow(0, 5.5f, .7f);
        d.reach -= .05f * d.reach;
        const float away = move.away * g.scale / bodyScale, part = std::min(1.f, 16 * dt);
        const float goX = g.x + sinf(g.angle) * away - p.x, goZ = g.z + cosf(g.angle) * away - p.z;
        p.vx = p.vz = 0;
        p.step(0, 0, g.angle + (move.behind ? 0 : pi), Walking, world);
        p.shift(goX * part, goZ * part);
    }
    // Holding someone. To is its place beside the prey.
    void cling(Player &p, const Player &prey, Ground to, const World *world) {
        Player::Daze &d = p.daze;
        for (auto spring : {&Player::Daze::back, &Player::Daze::roll, &Player::Daze::twist, &Player::Daze::neck, &Player::Daze::neckRoll,
                            &Player::Daze::buckle})
            (d.*spring).follow(0, 9, .5f);
        d.reach += .05f * (1 - d.reach), d.stun -= .1f * d.stun;
        stun = shove = 0;
        p.clutch.over = p.scale / prey.scale - 1;
        p.stats.walk = p.stats.side = pace;
        p.vx = p.vz = 0;
        p.step(0, 0, atan2f(prey.x - p.x, prey.z - p.z), Walking, world);
        const float goX = to.x - p.x, goZ = to.z - p.z; // On its feet: it does not slide there.
        const float part = std::min(14 * dt, 2.4f * dt / std::max(hypotf(goX, goZ), .001f));
        p.shift(goX * part, goZ * part);
    }
    // Hungry: it may attack now.
    void step(Player &p, Ground prey, const World *world, bool hungry = false) {
        grabs = false;
        if (p.grasp.by) {
            caught(p, world);
            return;
        }
        Player::Daze &d = p.daze;
        if (d.dead >= 0) {
            d.dead += dt;
            return;
        }
        // It draws back a little before the jump, and goes head first.
        d.back.follow(lunging > 0 ? -.34f : .24f * smooth(ready / .3f), 7.5f, .42f), d.roll.follow(0, 7, .4f), d.twist.follow(0, 9, .45f);
        d.neck.follow(0, 12, .30f), d.neckRoll.follow(0, 11, .30f), d.buckle.follow(0, 5.5f, .7f);
        const float left = hypotf(place.x - p.x, place.z - p.z);
        const bool eats = feeding && plate >= 0 && stun == 0 && left < (d.feed > .1f ? .25f : .10f);
        d.feed += .025f * (eats - d.feed);
        stun = std::max(0.f, stun - dt), shove = std::max(0.f, shove - dt);
        d.stun += (stun > 0 ? .10f : .022f) * ((stun > 0) - d.stun);
        const float dx = prey.x - p.x, dz = prey.z - p.z, far = std::max(hypotf(dx, dz), .001f);
        d.reach += .02f * ((((route.direct && far < 2.4f) || route.bangs) && stun == 0) - d.reach);
        float goX = 0, goZ = 0, aim = p.angle;
        const bool stumbling = shove > 0;
        p.stats.walk = p.stats.side = stumbling ? stumble : joins && far < 3 ? 1.35f * own : own * route.pace;
        p.stats.limp = stumbling ? 0.f : .4f;
        if (stumbling) {
            const float fade = .35f + .65f * std::min(1.f, shove / .25f);
            goX = shoveX * fade, goZ = shoveZ * fade;
        } else if (lunging > 0) {
            lunging -= dt;
            p.stats.walk = clinch::speed, p.stats.limp = 0;
            goX = sinf(p.angle), goZ = cosf(p.angle);
            aim = p.angle + std::clamp(wrap(atan2f(dx, dz) - p.angle), -.02f, .02f); // It cannot turn after someone who dodges.
            if (hungry && far < clinch::reach && fabsf(wrap(atan2f(dx, dz) - p.angle)) < .9f)
                grabs = true, lunging = 0;
            else if (lunging <= 0)
                rests = clinch::missed;
        } else if (stun == 0) {
            const bool goes = feeding && plate >= 0 && !eats;
            const float lurch = .72f + .28f * sinf(2.6f * p.time); // Not at an even pace.
            if (!route.direct) {
                const float to = route.rests ? route.face : atan2f(route.via.x - p.x, route.via.z - p.z) + aside, off = wrap(to - p.angle);
                aim = p.angle + std::clamp(off, route.rests ? -.02f : -.085f, route.rests ? .02f : .085f);
                if (!route.rests) // In a tight turn it takes shorter steps.
                    goX = sinf(p.angle) * lurch * (fabsf(off) > 1 ? .25f : 1.f), goZ = cosf(p.angle) * lurch * (fabsf(off) > 1 ? .25f : 1.f);
            } else {
                aim = p.angle + std::clamp(wrap((goes && left > .3f ? atan2f(place.x - p.x, place.z - p.z) : atan2f(dx, dz) + aside) - p.angle), -.085f, .085f);
                if (goes)
                    goX = (place.x - p.x) / left, goZ = (place.z - p.z) / left;
                else if (feeding ? far > 1.35f : far > (joins ? .55f : near) || fabsf(aside) > .3f)
                    goX = sinf(p.angle) * lurch, goZ = cosf(p.angle) * lurch;
            }
        }
        // A blow, a push or a step back spoils it.
        rests -= dt;
        const bool facing = far < clinch::reach && fabsf(wrap(atan2f(dx, dz) - p.angle)) < 1.5f;
        const bool set = hungry && route.direct && !joins && !(yields && ready == 0) && stun == 0 && !stumbling && lunging <= 0 && rests <= 0 && far < clinch::from &&
                         fabsf(wrap(atan2f(dx, dz) - p.angle)) < .6f && (!world || world->clearReach(p.x, p.z, prey.x, prey.z));
        if (stun > 0 || stumbling)
            ready = lunging = 0;
        const bool joining = hungry && route.direct && joins && facing && stun == 0 && !stumbling;
        ready = set || joining ? ready + dt : std::max(0.f, ready - 2 * dt);
        if (joining && ready >= clinch::join)
            ready = 0, grabs = true;
        else if (ready >= clinch::windup)
            ready = 0, lunging = clinch::lunge;
        Intent intent;
        intent.reach = far;
        const float wasX = p.x, wasZ = p.z;
        p.step(goX, goZ, aim, Walking, world, intent);
        const float nx = p.x - prey.x, nz = p.z - prey.z, gap = hypotf(nx, nz);
        if (!feeding && gap < .5f && gap < hypotf(wasX - prey.x, wasZ - prey.z)) // Never into the other body.
            p.shift(wasX - p.x, wasZ - p.z);
    }
};
