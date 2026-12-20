#pragma once
#include "carrier.h"
#include "condition.h"
#include "health.h"
#include "motion.h"
#include "route.h"
#include "skills.h"

// A character at rest, with both feet on the ground. Aim in degrees.
inline Player standing(const Stats &stats, float x, float z, float aim) {
    Player player;
    player.stats = stats;
    player.scale = stats.height / modelHeight;
    player.x = x;
    player.z = z;
    player.angle = player.lowerYaw = player.lastAngle = wrap(aim * pi / 180);
    for (int i : {0, 1}) {
        auto &foot = player.feet[i];
        float side = i ? .098f : -.098f;
        foot.x = x / player.scale + side * cosf(player.angle);
        foot.z = z / player.scale - side * sinf(player.angle);
        foot.heading = player.angle;
    }
    return player;
}
// World and character without window, keyboard or drawing. The game and the tests use the same code.
struct Simulation {
    World world;
    Player player;
    Items items;
    Carrier carrier; // What the player does with them.
    Health health;
    Condition condition;
    Skills skills;
    int practice = 0; // Steps until the next XP.
    float before = 0; // Speed before the last step.

    // Standing player, in metres, looking at an angle in degrees. Keeps the stats.
    void start(float x, float z, float aim) {
        player = standing(Stats(player.stats), x, z, aim);
    }
    void step(const Command &c) {
        before = player.speed;
        player.step(c.x, c.z, c.aim * pi / 180, c.run, &world, {c.stance, c.action, c.reach, c.ready});
        carrier.step(items, world, player.x, player.z, player.angle);
        if (++practice >= 120) {
            practice = 0;
            practise();
        }
    }
    // Once a second: moving is the only thing that teaches for now. About the pace of Project Zomboid.
    void practise() {
        constexpr float pace = 1 / 12.f;
        if (player.speed < .3f)
            return;
        if (player.speed > player.stats.walk + .3f)
            skills.earn(skill::Running, pace), skills.earn(skill::Fitness, pace);
        else if (player.posture[Crouching] > .5f)
            skills.earn(skill::Lightfoot, pace);
        else if (player.ready > .5f)
            skills.earn(skill::Nimble, pace);
        if (items.carried(carrier.who) > Items::carryLimit * .5f)
            skills.earn(skill::Strength, 2 * pace);
    }
    // Rules that must hold after every step. Returns an empty text or what broke.
    std::string check() const {
        const Player &p = player;
        constexpr float slack = .02f;
        const float radius = p.stance(&StanceInfo::radius);
        if (!std::isfinite(p.x + p.z + p.vx + p.vz + p.angle))
            return "valor inválido";
        // Someone who just lost top speed may still be slowing down.
        if (p.speed > std::max({p.stats.run, p.stats.walk, before}) + .05f)
            return "rápido demais";
        auto &room = world.limits;
        if (p.x < room.x + radius - slack || p.x > room.right - radius + slack ||
            p.z < room.z + radius - slack || p.z > room.front - radius + slack)
            return "fora da sala";
        std::string error;
        world.visit({p.x - radius, p.z - radius, p.x + radius, p.z + radius}, [&](ObjectId, const Fixture &o) {
            auto near = o.nearest(p.x, p.z);
            if ((o.flags & Solid) && hypotf(near.x - p.x, near.z - p.z) < radius - slack)
                error = "dentro de um objeto";
        });
        return error;
    }
};
