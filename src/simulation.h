#pragma once
#include "motion.h"
#include "route.h"

// World and character without window, keyboard or drawing. The game and the tests use the same code.
struct Simulation {
    World world;
    Player player;

    // Standing player, in metres, looking at an angle in degrees.
    void start(float x, float z, float aim) {
        player = {};
        player.x = x;
        player.z = z;
        player.angle = player.lowerYaw = player.lastAngle = wrap(aim * pi / 180);
        for (int i : {0, 1}) {
            auto &foot = player.feet[i];
            float side = i ? .098f : -.098f;
            foot.x = x / bodyScale + side * cosf(player.angle);
            foot.z = z / bodyScale - side * sinf(player.angle);
            foot.heading = player.angle;
        }
    }
    void step(const Command &c) { player.step(c.x, c.z, c.aim * pi / 180, c.run, &world); }
    // Rules that must hold after every step. Returns an empty text or what broke.
    std::string check() const {
        const Player &p = player;
        constexpr float slack = .02f;
        if (!std::isfinite(p.x + p.z + p.vx + p.vz + p.angle))
            return "valor inválido";
        if (p.speed > 4.65f)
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
