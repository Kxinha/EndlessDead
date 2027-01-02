#pragma once
#include "between.h"
#include "bytes.h"
#include "guest.h"
#include "paths.h"

// What travels of a body, many times a second: everything that is seen of it, in about 60 bytes. Each exchange works both
// ways: with a Encoder it writes, and with a Decoder it fills the same things (src/bytes.h). No Raylib.
struct BodyShot {
    Player player;
    int storey = Street;
    enum Stairs : uint8_t { Floor, Down, Up, Well } stairs = Floor; // The flight it is on, or the stairwell, by number.
    uint8_t well = 0;
    float life = 100;
};
struct PersonShot : BodyShot {
    float sick = 0, turned = 0;
    uint8_t freed = 0;
    int victim = -1;
    bool safe = false;
};
// A zombie, or a training dummy.
struct DeadShot : BodyShot {
    unsigned look = 0;
    bool undead = true, stunned = false;
    int has = -1, taken = -1; // Dummy::has and taken.
    uint8_t grab = 0;
    float fallen = 0, fallX = 0, fallZ = 1;
};

template <class S> void exchange(S &s, BodyShot &b, const World &world) {
    enum Part : uint16_t { OnStairs = 1, Arms = 2, Acting = 4, Slack = 8, Clutched = 16, Grasped = 32, Dead = 64, Left = 128, Right = 256, Strokes = 512 };
    Player &p = b.player;
    s.number(b.storey, uint32_t(world.storeys()));
    if (s.bad || !world.has(b.storey)) {
        s.bad = true;
        return;
    }
    uint16_t parts = 0;
    if (S::writes)
        parts = uint16_t((b.stairs != BodyShot::Floor || p.lift != 0 ? OnStairs : 0) | (p.hold || p.held || p.other || p.grip > 0 || p.ready > 0 ? Arms : 0) | (p.action ? Acting : 0) |
                         (p.daze.undead > 0 ? Slack : 0) | (p.clutch.hold > 0 ? Clutched : 0) | (p.grasp.by ? Grasped : 0) | (p.daze.dead >= 0 ? Dead : 0) |
                         (p.feet[0].planted ? Left : 0) | (p.feet[1].planted ? Right : 0) | (p.stroke[0] < 1 || p.stroke[1] < 1 ? Strokes : 0));
    s.u16(parts);
    const Box r = world.levels[b.storey];
    auto place = [&](float &x, float &z) { s.fine(x, r.x - 2, r.right + 2), s.fine(z, r.z - 2, r.front + 2); };
    auto share = [&](float &v) { s.near(v, 0, 1); };
    auto index = [&](int &v, int most) {
        uint8_t n = uint8_t(v);
        s.u8(n);
        v = n < most ? n : (s.bad = true, 0);
    };
    s.fine(p.scale, .5f, 1.5f);
    place(p.x, p.z);
    s.turn(p.angle), s.turn(p.lowerYaw);
    for (StepFoot &foot : p.feet) {
        float x = foot.x * p.scale, z = foot.z * p.scale;
        place(x, z);
        foot.x = x / std::max(p.scale, .5f), foot.z = z / std::max(p.scale, .5f);
        s.near(foot.heading = wrap(foot.heading), -pi, pi), s.near(foot.lift, 0, .7f), s.near(foot.pitch, -1, 2.4f), share(foot.progress);
    }
    p.feet[0].planted = parts & Left, p.feet[1].planted = parts & Right;
    s.near(p.vx, -8, 8), s.near(p.vz, -8, 8);
    s.near(p.twist, -1, 1), s.near(p.hipTurn, -1.6f, 1.6f);
    share(p.move), share(p.run), share(p.dash), share(p.launch), share(p.ease), share(p.effort), share(p.posture[Crouching]);
    s.near(p.travelX, -1.2f, 1.2f), s.near(p.travelZ, -1.2f, 1.2f);
    s.near(p.phase = wrap(p.phase), -pi, pi);
    s.near(p.lookTurn, -1.3f, 1.3f), s.near(p.lookDrop, 0, .8f);
    for (auto key : {&Player::tiltX, &Player::tiltZ, &Player::sink, &Player::drag})
        s.near((p.*key).at, -.8f, .8f);
    s.near(p.leanX, -.8f, .8f), s.near(p.leanZ, -.8f, .8f);
    s.near(p.pivotWeight, -1.2f, 1.2f), s.near(p.limp, -1, 1);
    if (parts & OnStairs) {
        uint8_t how = b.stairs;
        s.u8(how), s.u8(b.well);
        b.stairs = BodyShot::Stairs(how & 3);
        s.fine(p.lift, -4, 4);
    }
    if (parts & Arms) {
        index(p.hold, Holds);
        s.number(p.held, uint32_t(itemTypeCount)), s.number(p.other, uint32_t(itemTypeCount));
        share(p.grip), share(p.ready);
    }
    if (parts & Acting) {
        index(p.action, Actions);
        s.fine(p.actionTime, 0, 4.2f);
    }
    if (parts & (Acting | Strokes)) {
        uint8_t how = uint8_t(p.arm | p.swing << 1 | p.path[0] << 3), other = uint8_t(p.path[1]);
        s.u8(how), s.u8(other);
        p.arm = how & 1, p.swing = std::min(how >> 1 & 3, int(Thrust)), p.path[0] = std::min(how >> 3 & 7, SideBlows - 1), p.path[1] = std::min(other & 7, SideBlows - 1);
        share(p.stroke[0]), share(p.stroke[1]);
    }
    if (parts & Slack) {
        Player::Daze &d = p.daze;
        share(d.reach), share(d.stun), share(d.feed);
        for (auto key : {&Player::Daze::back, &Player::Daze::roll, &Player::Daze::twist, &Player::Daze::neck, &Player::Daze::neckRoll, &Player::Daze::buckle})
            s.near((d.*key).at, -2, 2);
        bool left = d.side > 0;
        s.flag(left);
        d.side = left ? 1.f : -1.f, d.undead = 1;
    }
    if (parts & Dead) {
        Player::Daze &d = p.daze;
        d.dead = std::min(d.dead, 99.f);
        s.fine(d.dead, 0, 100);
        s.near(d.kickX, -1.5f, 1.5f), s.near(d.kickZ, -1.5f, 1.5f), share(d.kick), index(d.zone, 3);
    }
    if (parts & Clutched) {
        Player::Clutch &c = p.clutch;
        share(c.hold), share(c.teeth), share(c.push);
        for (auto key : {&Player::Clutch::bite, &Player::Clutch::shove}) {
            c.*key = std::min(c.*key, 5.f);
            s.near(c.*key, 0, 5);
        }
        c.time = fmodf(c.time, 100);
        s.fine(c.time, 0, 100), s.near(c.over, -.5f, .5f);
        uint8_t how = uint8_t(c.side > 0) | uint8_t(c.mouth) << 1;
        s.u8(how);
        c.side = how & 1 ? 1.f : -1.f, c.mouth = how & 2;
    }
    if (parts & Grasped) {
        Player::Grasp &g = p.grasp;
        index(g.by, Actions);
        if (!isFinish(g.by))
            s.bad = true, g.by = BodySlam;
        g.time = std::min(g.time, 99.f);
        s.fine(g.time, 0, 100);
        place(g.x, g.z), s.turn(g.angle = wrap(g.angle)), s.fine(g.scale, .5f, 1.5f);
    }
    float life = b.life > 0 ? std::max(b.life, .5f) : 0; // Alive is never rounded to dead.
    s.near(life, 0, 100);
    b.life = life;
    if (!S::writes) { // What the rest says by itself.
        p.posture[Standing] = 1 - p.posture[Crouching], p.posture[Crawling] = 0;
        p.low = smooth(1 - p.posture[Standing]);
        p.speed = hypotf(p.vx, p.vz);
    }
}
template <class S> void exchange(S &s, PersonShot &b, const World &world) {
    exchange(s, static_cast<BodyShot &>(b), world);
    s.near(b.sick, 0, 1), s.u8(b.freed), s.flag(b.safe);
    uint32_t victim = uint32_t(b.victim + 1);
    s.number(victim, 4096);
    b.victim = int(victim) - 1;
    if (victim)
        s.turn(b.turned = wrap(b.turned));
}
template <class S> void exchange(S &s, DeadShot &b, const World &world) {
    exchange(s, static_cast<BodyShot &>(b), world);
    s.number(b.look);
    uint8_t how = uint8_t(b.undead | b.stunned << 1 | (b.fallen > 0) << 2 | (b.has >= 0 || b.taken >= 0) << 3);
    s.u8(how);
    b.undead = how & 1, b.stunned = how & 2;
    if (how & 4)
        s.near(b.fallen, 0, 1), s.near(b.fallX, -1, 1), s.near(b.fallZ, -1, 1);
    if (how & 8) {
        uint8_t has = uint8_t(b.has + 1), taken = uint8_t(b.taken + 1);
        s.u8(has), s.u8(taken), s.u8(b.grab);
        if (has > Guest::most || taken > Guest::most)
            s.bad = true, has = taken = 0;
        b.has = has - 1, b.taken = taken - 1;
    }
}

// From a place of one storey to the same place of another one: over the stairs, through a stairwell or in a lift. Up is how
// much higher the feet are over the new floor. False: nothing joins them there.
inline bool passage(const World &w, int from, int to, Ground at, Ground &moved, float &up) {
    if (!w.has(from) || !w.has(to) || from == to)
        return false;
    up = w.heights[to] > w.heights[from] ? -flightRise : flightRise;
    auto gap = [&](ObjectId a, ObjectId b) {
        const Ground here = w.get(a).center(), there = w.get(b).center();
        moved = {there.x - here.x, there.z - here.z};
        return hypotf(at.x - here.x, at.z - here.z);
    };
    const auto &wells = w.wells[from];
    for (size_t k = 0; k < wells.size() && k < w.wells[to].size(); k++)
        if (wells[k] && w.wells[to][k] && std::abs(w.heights[to] - w.heights[from]) == 1 && gap(wells[k], w.wells[to][k]) < 3.5f)
            return true;
    const auto &stops = w.stops[from];
    for (size_t k = 0; k < stops.size() && k < w.stops[to].size(); k++)
        if (stops[k].cabin && w.stops[to][k].cabin && gap(stops[k].cabin, w.stops[to][k].cabin) < 1.6f)
            return up = 0, true;
    if (const Flight f = flightTo(w, from, to); f.id && f.to == to && hypotf(at.x - w.get(f.id).center().x, at.z - w.get(f.id).center().z) < 3.5f)
        return moved = f.moved, true;
    return false;
}
// One body between two pictures of it, seconds apart.
inline void between(const World &w, const BodyShot &a, const BodyShot &b, float t, float seconds, BodyShot &out) {
    Ground moved{};
    float up = 0;
    if (a.storey == b.storey && hypotf(a.player.x - b.player.x, a.player.z - b.player.z) < 3)
        out.player = between(a.player, b.player, t, seconds), out.storey = b.storey;
    else if (a.storey != b.storey && passage(w, a.storey, b.storey, {a.player.x, a.player.z}, moved, up)) {
        Player here = a.player;
        here.shift(moved.x, moved.z);
        here.lift += up;
        out.player = between(here, b.player, t, seconds), out.storey = b.storey;
    } else // Somewhere else at once: a new life.
        out.player = (t < .5f ? a : b).player, out.storey = (t < .5f ? a : b).storey;
    const BodyShot &near = out.storey == a.storey && t < .5f ? a : b;
    out.stairs = near.stairs, out.well = near.well;
    out.life = t < .5f ? a.life : b.life;
}
