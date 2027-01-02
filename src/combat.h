#pragma once
#include "bare.h"
#include "health.h"
#include "items.h"
#include "motion.h"
#include "zombie.h"

// What a blow does to the body it reaches. No Raylib, so a server can decide it too.
struct Hurt {
    float reach = 0; // From the middle of who hits to the middle of who is hit, in metres.
    int harm = Blunt;
    float force = 0; // From 0 to 1, see ItemType::force.
    int path = -1;   // SideBlow of a weapon in one hand. Minus one: the sweep of a weapon in both.
    bool fromRight = true; // Side of the attacker it comes from.
    bool low = false;      // Given crouching, or a low kick: at the legs.
    int bare = -1;         // Without a weapon: which of bareMoves.
};
constexpr float bodyRadius = .25f;
// The fists end about 75 cm ahead of the body, with the trunk leaning. Of the longest weapons only a part counts, as in
// tests/body.cpp: the head of a paddle passes far, but one is hit by the shaft too.
inline float blowReach(const ItemType &type, float scale) {
    const float handle = type.twoHanded ? .30f : .12f;
    return .75f * scale / bodyScale + std::clamp(type.length * .01f - handle, 0.f, 1.25f) + bodyRadius * .8f;
}
// How far from straight ahead it still hits, in radians. A stab is narrow.
inline float blowWidth(int path) { return path == KnifeThrust ? .38f : stabs(path) ? .5f : .85f; }

// The blow of an action from Jab on.
inline Hurt bareHurt(int action, float scale) {
    const int i = action - Jab;
    Hurt blow;
    blow.reach = (action >= FrontKick ? 1.28f : action == Hook ? 1.0f : 1.12f) * scale / bodyScale;
    blow.force = bareMoves[i].force, blow.fromRight = bareMoves[i].fromRight, blow.low = bareMoves[i].low, blow.bare = i;
    return blow;
}

// Fixed seed: the same orders always give the same wounds.
struct Dice {
    unsigned state = 9;
    float roll() { // From 0 up to 1.
        state = state * 1664525u + 1013904223u;
        return float(state >> 8) / 16777216.f;
    }
    int of(int n) { return std::min(int(roll() * n), n - 1); }
};
// Where it lands. The share of each part follows the height of the blow: a sweep passes at the head (docs/personagens.md).
inline int struckPart(const Hurt &blow, bool rightSide, Dice &dice) {
    struct Share {
        uint8_t place, share; // In pairs, the first one: the side comes from where the blow does.
    };
    static constexpr Share tables[][5] = {
        {{part::Head, 45}, {part::Neck, 10}, {part::Chest, 25}, {part::UpperArm, 20}, {}},                      // Sweep.
        {{part::Head, 20}, {part::Neck, 10}, {part::Chest, 35}, {part::UpperArm, 20}, {part::Forearm, 15}},     // Club, machete.
        {{part::Neck, 15}, {part::Chest, 35}, {part::Belly, 25}, {part::Forearm, 25}, {}},                      // Slash.
        {{part::Neck, 10}, {part::Chest, 50}, {part::Belly, 40}, {}, {}},                                       // Thrust.
        {{part::Belly, 25}, {part::Thigh, 50}, {part::Shin, 25}, {}, {}},                                       // Crouched.
        {{part::Head, 15}, {part::Neck, 25}, {part::Chest, 45}, {part::UpperArm, 15}, {}},                      // Spike, from above.
        {{part::Belly, 65}, {part::Chest, 25}, {part::Forearm, 10}, {}, {}},                                    // Spike, from the hip.
        {{part::Head, 65}, {part::Neck, 10}, {part::Chest, 25}, {}, {}},                                        // Punch.
        {{part::Belly, 70}, {part::Chest, 30}, {}, {}, {}},                                                     // Front kick.
    };
    const int row = blow.low ? 4 : blow.bare == FrontKick - Jab ? 8 : blow.bare >= 0 ? 7 : blow.path < 0 ? 0 : blow.path == KnifeThrust ? 3 : blow.path == SpikeDown ? 5 : blow.path == SpikeUp ? 6 : blow.path >= KnifeSlash ? 2 : 1;
    float at = dice.roll() * 100;
    for (const Share &s : tables[row]) {
        if (at < s.share)
            return s.place + (s.place >= part::UpperArm && !rightSide);
        at -= s.share;
    }
    return part::Chest;
}
// The wounds of one blow: always the skin, and under it what a hard one breaks and a deep one reaches.
inline void wound(Health &health, const Hurt &blow, bool rightSide, Dice &dice) {
    const int place = struckPart(blow, rightSide, dice), side = !rightSide;
    const float force = blow.force * (.85f + .3f * dice.roll());
    int bone = -1, organ = -1;
    switch (place) {
    case part::Head: bone = bone::Skull, organ = organ::Brain; break;
    case part::Neck: bone = bone::Cervical, organ = organ::Trachea; break;
    case part::Chest: bone = bone::Rib + 2 * dice.of(10) + side, organ = dice.of(5) ? organ::Lung + side : int(organ::Heart); break;
    case part::Belly: bone = bone::Lumbar, organ = organ::Liver + dice.of(5); break;
    case part::Hips: bone = bone::Pelvis, organ = organ::Bladder; break;
    default: bone = (place < part::Forearm ? bone::Humerus : place < part::Hand ? bone::Ulna
                     : place < part::Shin ? bone::Femur : bone::Tibia) + side;
    }
    const bool pierces = blow.harm == Pierce || stabs(blow.path);
    health.hurt(SkinLayer, place, force * (blow.harm == Blunt ? .6f : pierces ? 1.f : 1.3f));
    if (const float broken = blow.harm == Blunt ? force > .22f ? force * .9f : 0 : force - .5f; broken > 0)
        health.hurt(BoneLayer, bone, broken);
    if (const float deep = pierces ? force * .8f : blow.harm == Blunt && place == part::Head ? force - .25f : 0; deep > 0 && organ >= 0)
        health.hurt(OrganLayer, organ, deep);
}

// A training dummy: it sways with each blow, falls when its life ends and gets up whole a while later. An undead one is a
// zombie: it walks, and what it does and how it dies is in src/zombie.h.
struct Dummy {
    static constexpr float rest = 4; // Seconds on the floor.
    Player player;
    Health health;
    float fallen = 0, falling = 0; // From 0, standing, to 1, on the floor, and its speed.
    float fallX = 0, fallZ = 1;    // Where to.
    float down = 0;                // Seconds on the floor.
    float since = 99;              // Seconds after the last blow.
    bool undead = false;
    Zombie zombie;
    Mind mind;
    int post = 0;      // Where it comes from, in World::posts.
    int storey = Street;  // Where it is, and the flight of stairs its body is on.
    ObjectId flight = 0;
    unsigned look = 0; // Which of the zombies on file it looks like. Another number is another body.
    // With friends (src/guest.h), by number: whom it goes for or holds, and who finishes it.
    int prey = 0, by = 0;
    uint8_t grab = 0;  // Guest::grabs, when it got hold of that one.
    // What its own computer says, where it is only a picture: who it has, who has it in the hands, and if it is stunned.
    int has = -1, taken = -1;
    bool stood[2] = {true, true}; // Its feet in the step before.
    bool solid() const { return fallen == 0 && health.life > 0 && !player.grasp.by; }
    // Stunned and nearly dead: it can be finished.
    bool broken() const { return undead && solid() && zombie.stun > 0 && health.life <= finishLife; }
    void weaken(float life) { // Broken ribs, until this is what is left.
        for (int i = 0; health.life > life && i < 96; i++)
            health.hurt(BoneLayer, bone::Rib + i % 24, .05f);
    }
    void finish() { // Whatever is left of its life.
        for (int place : {int(bone::Skull), int(bone::Cervical), int(bone::Jaw)})
            health.hurt(BoneLayer, place, 1);
        health.hurt(OrganLayer, organ::Brain, 1);
        since = 9, player.daze.dead = 0;
    }
    void take(const Hurt &blow, float fromX, float fromZ, Dice &dice) {
        const float dx = player.x - fromX, dz = player.z - fromZ, far = std::max(hypotf(dx, dz), .001f);
        // Right of the attacker, who looks here, and of the dummy.
        const float side = blow.fromRight ? 1.f : -1.f, rightX = -dz / far * side, rightZ = dx / far * side;
        const float mine = rightX * -cosf(player.angle) + rightZ * sinf(player.angle);
        wound(health, blow, mine >= 0, dice);
        reel(blow, fromX, fromZ);
    }
    // Only how it moves with the blow.
    void reel(const Hurt &blow, float fromX, float fromZ) {
        const float dx = player.x - fromX, dz = player.z - fromZ, far = std::max(hypotf(dx, dz), .001f);
        const float side = blow.fromRight ? 1.f : -1.f, rightX = -dz / far * side, rightZ = dx / far * side;
        since = 0;
        // Pushed away and to the side the weapon was going.
        const float push = stabs(blow.path) || blow.bare == FrontKick - Jab ? 0.f : blow.bare >= 0 && blow.bare < Hook - Jab ? .25f : .8f;
        float px = dx / far - rightX * push, pz = dz / far - rightZ * push;
        const float size = hypotf(px, pz);
        px /= size, pz /= size;
        if (undead) {
            const bool belly = blow.bare == FrontKick - Jab || blow.path == SpikeUp;
            zombie.hit(player, px, pz, blow.force, blow.bare >= 0 ? bareMoves[blow.bare].push : .08f + .45f * blow.force,
                       blow.low ? Zombie::LegBlow : belly ? Zombie::BellyBlow : Zombie::HighBlow, health.life <= 0);
            if (health.life <= finishLife) // Nearly dead, it takes long to know where it is.
                zombie.stun = std::max(zombie.stun, 4.5f);
            return;
        }
        const float kick = 1.6f + 2.6f * blow.force;
        player.tiltX.rate += px * kick;
        player.tiltZ.rate += pz * kick;
        player.sink.rate += .5f * blow.force;
        if (health.life <= 0)
            fallX = px, fallZ = pz, falling = .8f + blow.force;
    }
    void step(Ground near, const World *world = nullptr, bool hungry = false) {
        since += dt;
        if (undead) {
            zombie.step(player, near, world, hungry);
            return;
        }
        player.tiltX.follow(0, 11, .22f); // On a post: it swings a few times.
        player.tiltZ.follow(0, 11, .22f);
        player.sink.follow(0, 15, .5f);
        if (health.life <= 0) {
            falling += 7 * dt;
            fallen = std::min(1.f, fallen + falling * dt);
            // Never under the feet of someone.
            if (fallen == 1 && (down += dt) > rest && hypotf(near.x - player.x, near.z - player.z) > .8f)
                health = {}, down = falling = 0;
        } else if (fallen > 0)
            fallen = std::max(0.f, fallen - 1.6f * dt);
    }
};
