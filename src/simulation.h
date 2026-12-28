#pragma once
#include "carrier.h"
#include "combat.h"
#include "condition.h"
#include "health.h"
#include "jobs.h"
#include "lifts.h"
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
    std::vector<Rooms> rooms = std::vector<Rooms>(houseStoreys);
    bool switching = false;
    int nearbySwitch() const { return rooms[world.level].nearby(world, player.x, player.z); }
    Player player;
    Items items;
    Carrier carrier; // What the player does with them.
    Health health;
    Condition condition;
    Skills skills;
    std::vector<Dummy> dummies;
    Dice dice;        // Of the wounds.
    int practice = 0; // Steps until the next XP.
    float before = 0; // Speed before the last step.
    std::string named; // Of the character, as the player typed it. Empty when nobody chose one.
    ObjectId flight = 0; // The flight the body is on, see climb.
    int well = -1;       // The stairwell it is in, by number, and whether it is on the lane that goes down.
    bool sinking = false;
    Lifts lifts;

    // What the hands show, from the items on them. Kept until the items change.
    struct Hands {
        unsigned version = 0;
        int hold = FreeHands, held = 0, other = 0;
        float tempo[2] = {}; // Zero has nothing to hit with.
        bool knife[2] = {};
    } hands;
    // A blow lands when the head of the weapon passes in front, on the nearest one ahead with nothing in between.
    void land(int hand) {
        const int type = (player.hold == BothHands || !hand ? player.held : player.other) - 1;
        if (type < 0 || !itemTypes[type].force)
            return;
        Hurt blow;
        blow.harm = itemTypes[type].harm, blow.force = itemTypes[type].force;
        blow.low = player.low > .5f;
        blow.reach = blowReach(itemTypes[type], player.scale);
        if (player.hold == BothHands)
            blow.fromRight = player.swing == FromRight;
        else {
            blow.path = player.path[hand];
            blow.fromRight = (blow.path == ClubBack || blow.path == KnifeBack) == bool(hand);
        }
        Dummy *struck = nullptr;
        float nearest = blow.reach;
        for (Dummy &d : dummies) {
            const float dx = d.player.x - player.x, dz = d.player.z - player.z, far = hypotf(dx, dz);
            if (d.solid() && far <= nearest && fabsf(wrap(atan2f(dx, dz) - player.angle)) <= blowWidth(blow.path) &&
                world.clearReach(player.x, player.z, d.player.x, d.player.z))
                struck = &d, nearest = far;
        }
        if (struck)
            struck->take(blow, player.x, player.z, dice);
    }
    // Bodies do not cross. Sliding around one never pushes into a wall.
    void keepApart(Ground before) {
        for (const Dummy &d : dummies) {
            const float dx = player.x - d.player.x, dz = player.z - d.player.z, far = hypotf(dx, dz);
            const float most = player.stance(&StanceInfo::radius) + bodyRadius;
            if (!d.solid() || far >= most || far < .001f)
                continue;
            const float nx = dx / far, nz = dz / far, into = std::min(0.f, player.vx * nx + player.vz * nz);
            player.x = d.player.x + nx * most, player.z = d.player.z + nz * most;
            player.vx -= into * nx, player.vz -= into * nz;
            if (!world.fits(player.x, player.z, player.stance(&StanceInfo::radius), world.limits))
                player.x = before.x, player.z = before.z, player.vx = player.vz = 0;
            player.speed = hypotf(player.vx, player.vz);
        }
    }
    void raiseDummies() {
        dummies.clear();
        for (const World::Post &p : world.posts) {
            dummies.emplace_back();
            dummies.back().player = standing({}, p.x, p.z, p.aim);
        }
    }
    void takeHold() {
        if (hands.version == items.version())
            return;
        hands = {items.version()};
        const Items::Grip grip = items.grip(carrier.who);
        const ItemId in[2] = {grip.main, grip.off};
        int show[2];
        for (int j : {0, 1}) {
            show[j] = in[j] && items.type(in[j]).hold ? items.get(in[j])->type + 1 : 0;
            if (!show[j])
                continue;
            const ItemType &type = items.type(in[j]);
            const bool both = !j && grip.both; // What needs two hands and has one is only carried.
            hands.knife[j] = type.knife;
            const float kg = std::min(type.kg, 5.5f);
            // From .9 s, a cane, to 1.3 s, a sledgehammer. In one hand from .8 s, a knife. No slower.
            hands.tempo[j] = !type.force ? 0 : both ? 1 / (.86f + .08f * kg) : type.twoHanded ? 0 : 1 / (.80f + .08f * kg);
        }
        hands.held = show[0], hands.other = show[1];
        hands.hold = show[0] && show[1] ? int(TwoWeapons) : show[1] ? int(OtherHand) : !show[0] ? int(FreeHands)
                     : grip.off ? int(OneHand) : items.type(grip.main).hold;
    }
    bool pressing = false;
    Ground moved{}; // How far the last floor change moved the character, for the camera.
    float movedUp = 0; // And how much higher its floor lies now than the one it left.
    ObjectId interaction() const {
        if (lifts.inside >= 0)
            return 0; // There the use key is for the buttons.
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
            o.flags = o.flags & Solid ? unsigned(Cutaway) : doorFlags(o);
        } else if (o.piece == LiftDoor + 1) {
            lifts.call(world, id);
            return;
        } else if (o.piece == Pane + 1) {
            o.flags ^= Opaque; // Curtains change sight only. The fixed pane still blocks passage and reach.
        } else
            return;
        world.replace(id, o); // Invalidates the shadow mask, keeping the same ID.
    }
    // The character passes to the same spot of another storey, seen from one of its pieces.
    void enter(int to, Ground from, Ground there, float up) {
        moved = {there.x - from.x, there.z - from.z};
        movedUp = up;
        player.shift(moved.x, moved.z);
        carrier.x = player.x;
        carrier.z = player.z;
        world.selectLevel(to);
    }
    // Stairwells of tall buildings (wellLift in build.h). On the landing, crossing from the lane that goes up to the
    // one that goes down is being on the storey above, and the other way round.
    void climbWell(int k) {
        Fixture here = world.get(world.wells[world.level][k]);
        Ground at = stairLocal(here, player.x, player.z);
        // A small dead band, as in the flights.
        const bool down = at.x >= (k == well ? sinking ? .4995f : .5005f : .5f);
        if (k == well && down != sinking && at.z < wellLanding + .1f) {
            const int to = down ? world.above(world.level) : world.below(world.level);
            if (to >= 0 && k < int(world.wells[to].size())) {
                enter(to, here.center(), world.get(world.wells[to][k]).center(), down ? -flightRise : flightRise);
                here = world.get(world.wells[to][k]);
                at = stairLocal(here, player.x, player.z);
            }
        }
        well = k;
        sinking = down;
        at.x = down ? 1.f : 0.f; // The lane chosen above decides, also inside the dead band.
        player.lift = wellLift(at);
    }
    // Stairs: the body goes down or up with the flight. Past its middle the character is moved to the same
    // point of the flight on the other floor (see flightDepth in build.h), still walking. Where two flights are
    // stacked (stackFlights) the body stays on the one it came in by: going down when it entered from behind.
    void climb() {
        player.lift = 0;
        const int k = wellAt(world, player.x, player.z);
        if (k >= 0) {
            flight = 0;
            climbWell(k);
            return;
        }
        well = -1;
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
            int to = going ? world.below(world.level) : world.above(world.level);
            flight = going ? world.up[to] : world.down[to];
            enter(to, here.center(), world.get(flight).center(), going ? flightRise : -flightRise);
            going = !going;
        }
        player.lift = flightRise * (going ? -depth : 1 - depth);
    }
    void findRooms() {
        rooms.assign(world.storeys(), {});
        Jobs::shared().each(world.storeys(), 1, [&](int i) {
            if (world.has(i))
                rooms[i].build(world, world.levels[i]);
        });
    }
    // Standing player, in metres, looking at an angle in degrees. Keeps the stats.
    void start(float x, float z, float aim) {
        if (rooms[0].labels.empty() && world.house)
            findRooms();
        for (int i = 0; i < world.storeys(); ++i)
            if (world.has(i) && x >= world.levels[i].x && x <= world.levels[i].right &&
                z >= world.levels[i].z && z <= world.levels[i].front)
                world.selectLevel(i);
        player = standing(Stats(player.stats), x, z, aim);
        carrier.x = x;
        carrier.z = z;
        carrier.angle = player.angle;
        flight = 0;
        well = -1;
        if (lifts.all.empty() && world.tower())
            lifts.find(world);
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
        if (c.use && !pressing)
            if (ObjectId target = interaction())
                interact(target);
        pressing = c.use;
        before = player.speed;
        takeHold();
        Intent intent{c.stance, c.action, c.reach, c.ready, hands.hold, hands.held, hands.other, {hands.tempo[0], hands.tempo[1]},
                      {hands.knife[0], hands.knife[1]}};
        if (c.hold) // Asked for by a route: only the pose.
            intent.hold = c.hold, intent.tempo[0] = intent.tempo[1] = 1;
        const Ground was{player.x, player.z};
        const float stroke[2] = {player.stroke[0], player.stroke[1]};
        player.step(c.x, c.z, c.aim * pi / 180, c.pace, &world, intent);
        keepApart(was);
        if (player.action == Swinging && !c.hold)
            for (int j : {0, 1})
                if (stroke[j] < swingHit && player.stroke[j] >= swingHit && player.stroke[j] < 1)
                    land(j);
        for (Dummy &d : dummies)
            d.step(player);
        climb();
        if (!lifts.all.empty()) {
            if (c.lift != Lifts::nowhere && lifts.inside >= 0)
                lifts.send(world, lifts.inside, c.lift);
            const int from = world.level, k = lifts.inside;
            const int to = lifts.step(world, player.x, player.z, player.stance(&StanceInfo::radius), dt);
            if (to >= 0 && k >= 0)
                enter(to, world.get(world.stops[from][k].cabin).center(), world.get(world.stops[to][k].cabin).center(), 0);
        }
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
        if (p.speed > std::max({p.stats.sprint, p.stats.run, p.stats.walk, before}) + .05f)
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
