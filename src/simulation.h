#pragma once
#include "carrier.h"
#include "condition.h"
#include "health.h"
#include "motion.h"
#include "route.h"
#include "rooms.h"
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
    Rooms rooms[storeys];
    bool switching = false;
    int nearbySwitch() const { return rooms[world.level].nearby(world, player.x, player.z); }
    Player player;
    Items items;
    Carrier carrier; // What the player does with them.
    Health health;
    Condition condition;
    Skills skills;
    int practice = 0; // Steps until the next XP.
    float before = 0; // Speed before the last step.
    ObjectId flight = 0; // The flight the body is on, see climb.

    bool pressing = false, usingFixture = false;
    Ground moved{}; // How far the last floor change moved the character, for the camera.
    float movedUp = 0; // And how much higher its floor lies now than the one it left.
    ObjectId interaction() const {
        const float x = player.x, z = player.z;
        int floor = world.tileAt(int(floorf(x / World::tile)), int(floorf(z / World::tile)));
        return nearbyOpening(world, x, z, floor && !outdoors(floor) && floor != Mat);
    }
    bool inDoor(const Fixture &door) const {
        auto p = door.nearest(player.x, player.z);
        return hypotf(p.x - player.x, p.z - player.z) < player.stance(&StanceInfo::radius);
    }
    void interact(ObjectId id) {
        auto o = world.get(id);
        if (o.piece == Door + 1) {
            if (!(o.flags & Solid) && inDoor(o))
                return;
            o.flags = o.flags & Solid ? unsigned(Cutaway) : catalog[Door].flags;
        } else if (o.piece == Pane + 1) {
            o.flags ^= Opaque; // Curtains change sight only. The fixed pane still blocks passage and reach.
        } else
            return;
        world.replace(id, o); // Invalidates the shadow mask, keeping the same ID.
    }
    // Stairs: the body goes down or up with the flight. Past its middle the character is moved to the same
    // point of the flight on the other floor (see flightDepth in build.h), still walking. Where two flights are
    // stacked (stackFlights) the body stays on the one it came in by: going down when it entered from behind.
    void climb() {
        player.lift = 0;
        const ObjectId down = world.down[world.level], up = world.up[world.level];
        const float lower = down ? flightDepth(world.get(down), player.x, player.z) : -1;
        const float upper = up ? flightDepth(world.get(up), player.x, player.z) : -1;
        if (lower >= 0 && upper >= 0)
            flight = flight == down || flight == up ? flight : lower < .5f ? down : up;
        else
            flight = lower >= 0 ? down : upper >= 0 ? up : 0;
        if (!flight)
            return;
        bool going = flight == down;
        const Fixture &here = world.get(flight);
        float depth = going ? lower : upper;
        // A small dead band prevents roundoff from switching floors while standing on the midpoint.
        if (going ? depth > .5001f : depth < .4999f) {
            int to = going ? storeyBelow(world.level) : storeyAbove(world.level);
            flight = going ? world.up[to] : world.down[to];
            Ground a = here.center(), b = world.get(flight).center();
            moved = {b.x - a.x, b.z - a.z};
            movedUp = going ? flightRise : -flightRise;
            player.shift(moved.x, moved.z);
            carrier.x = player.x;
            carrier.z = player.z;
            world.selectLevel(to);
            going = !going;
        }
        player.lift = flightRise * (going ? -depth : 1 - depth);
    }
    // Standing player, in metres, looking at an angle in degrees. Keeps the stats.
    void start(float x, float z, float aim) {
        if (rooms[0].labels.empty() && world.house)
            for (int i = 0; i < storeys; ++i)
                rooms[i].build(world, world.levels[i]);
        for (int i = 0; i < storeys; ++i)
            if (world.has(i) && x >= world.levels[i].x && x <= world.levels[i].right)
                world.selectLevel(i);
        player = standing(Stats(player.stats), x, z, aim);
        carrier.x = x;
        carrier.z = z;
        carrier.angle = player.angle;
        flight = 0;
        climb();
    }
    void step(const Command &c) {
        if (c.light && !switching) {
            auto &floor = rooms[world.level];
            if (int room = nearbySwitch()) {
                auto &lamp = floor.lamps[room];
                lamp.on = !lamp.on;
                floor.dirty = true;
            }
        }
        switching = c.light;
        if (c.action == PickUp && !pressing) {
            ObjectId target = interaction();
            usingFixture = target != 0;
            if (target)
                interact(target);
        }
        pressing = c.action == PickUp;
        before = player.speed;
        player.step(c.x, c.z, c.aim * pi / 180, c.run, &world,
                    {c.stance, pressing && usingFixture ? NoAction : c.action, c.reach, c.ready});
        climb();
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
            return "invalid value";
        // Someone who just lost top speed may still be slowing down.
        if (p.speed > std::max({p.stats.run, p.stats.walk, before}) + .05f)
            return "too fast";
        auto &room = world.limits;
        if (p.x < room.x + radius - slack || p.x > room.right - radius + slack ||
            p.z < room.z + radius - slack || p.z > room.front - radius + slack)
            return "outside room";
        std::string error;
        world.visit({p.x - radius, p.z - radius, p.x + radius, p.z + radius}, [&](ObjectId, const Fixture &o) {
            auto near = o.nearest(p.x, p.z);
            if ((o.flags & Solid) && hypotf(near.x - p.x, near.z - p.z) < radius - slack)
                error = "inside an object";
        });
        return error;
    }
};
