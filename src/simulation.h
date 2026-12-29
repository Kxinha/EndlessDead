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
#include "sounds.h"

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
    // What made a noise since somebody last listened (src/listener.cpp, which empties it). Nobody has to: it stops growing.
    std::vector<Noise> noises;
    void noise(sound::Id id, float x, float z, float power = 1) {
        if (noises.size() < 64)
            noises.push_back({id, x, z, power});
    }
    void noise(sound::Id id, float power = 1) { noise(id, player.x, player.z, power); }
    void say(const Dummy &d, sound::Id id, float power = 1) { // Only the zombies have a mouth.
        if (d.undead && noises.size() < 64)
            noises.push_back({id, d.player.x, d.player.z, power, d.look});
    }

    // What the hands show, from the items on them. Kept until the items change.
    struct Hands {
        unsigned version = 0;
        int hold = FreeHands, held = 0, other = 0;
        float tempo[2] = {}; // Zero has nothing to hit with.
        int blows[2] = {};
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
        deliver(blow);
    }
    void deliver(const Hurt &blow) {
        Dummy *struck = nullptr;
        float nearest = blow.reach;
        for (Dummy &d : dummies) {
            const float dx = d.player.x - player.x, dz = d.player.z - player.z, far = hypotf(dx, dz);
            if (d.solid() && far <= nearest && fabsf(wrap(atan2f(dx, dz) - player.angle)) <= blowWidth(blow.path) &&
                world.clearReach(player.x, player.z, d.player.x, d.player.z))
                struck = &d, nearest = far;
        }
        if (struck) {
            const float x = struck->player.x, z = struck->player.z;
            struck->take(blow, player.x, player.z, dice);
            if (struck->undead && spills.size() < 64)
                spills.push_back({int(struck - dummies.data()), blow.low ? .55f : blow.bare == FrontKick - Jab || blow.path == SpikeUp ? 1.1f : 1.5f,
                                  (x - player.x) / std::max(nearest, .01f), (z - player.z) / std::max(nearest, .01f),
                                  blow.harm == Blunt ? blow.force : .5f + .5f * blow.force, struck->health.life <= 0});
            const bool deep = blow.harm == Pierce || stabs(blow.path);
            noise(deep ? sound::HitStab : blow.harm == Cut ? sound::HitCut : blow.bare >= 0 ? sound::HitFist : sound::HitBlunt, x, z, .5f + .5f * blow.force);
            if (blow.harm == Blunt && blow.force > .45f)
                noise(sound::Bone, x, z, blow.force);
            say(*struck, struck->health.life <= 0 ? sound::Death : sound::Hurt, .6f + .4f * blow.force);
            struck->zombie.quiet = std::max(struck->zombie.quiet, 1.1f);
        } else { // The end of the weapon goes into what is ahead.
            const float reach = blow.reach - bodyRadius, sx = sinf(player.angle), sz = cosf(player.angle);
            if (const Hit hit = world.trace(player.x, player.z, player.x + sx * reach, player.z + sz * reach, Solid); hit.id) {
                const sound::Id made = struckSound(world.get(hit.id));
                noise(made, player.x + sx * hit.distance, player.z + sz * hit.distance, .35f + .65f * blow.force);
            }
        }
    }
    // The finishing moves (src/finish.h). Who is in the hands of the player, or -1, and what was asked for a moment ago.
    int victim = -1, wish = NoAction;
    float wished = 0, from = 0; // Seconds left of the wish, and where the player was facing.
    // The nearest zombie that the player could finish now, or -1. The one ahead comes first.
    int broken() const {
        int found = -1;
        float best = finishReach;
        if (victim >= 0 || isFinish(player.action))
            return -1;
        for (size_t i = 0; i < dummies.size(); i++) {
            const Player &p = dummies[i].player;
            const float dx = p.x - player.x, dz = p.z - player.z, far = hypotf(dx, dz);
            if (dummies[i].broken() && far <= best && fabsf(wrap(atan2f(dx, dz) - player.angle)) < 1.7f &&
                world.clearReach(player.x, player.z, p.x, p.z))
                found = int(i), best = far;
        }
        return found;
    }
    // Is there floor for it? A body that swings needs some all around.
    bool roomFor(int move) const {
        const float around = finishOf(move).room;
        return around == 0 || world.fits(player.x, player.z, around, world.limits);
    }
    void seize(int i, int move) {
        victim = i;
        const Player &p = dummies[i].player;
        from = player.angle;
        dummies[i].player.grasp = {move, 0, player.x, player.z, atan2f(p.x - player.x, p.z - player.z), player.scale};
        dummies[i].since = 9; // No bar over it.
    }
    // After the step of the player: turns it, and does what the move does at each moment.
    void finishing() {
        if (victim < 0)
            return;
        Dummy &d = dummies[victim];
        const Player::Grasp &g = d.player.grasp;
        if (player.action != g.by) {
            victim = -1;
            return;
        }
        const Finisher &move = finishOf(g.by);
        const float t = player.actionTime, was = t - dt;
        auto now = [&](float at) { return t >= at && was < at; };
        player.angle = wrap(from + wrap(g.angle - from) * smooth(t / .22f) + spun(g.by, t));
        player.turnVelocity = 0;
        for (const Finisher::Cue &c : move.cues)
            if (c.power > 0 && now(c.at))
                noise(c.sound, d.player.x, d.player.z, c.power);
        for (const Finisher::Cue &c : move.voices)
            if (c.power > 0 && now(c.at)) {
                if (c.sound == sound::Effort || c.sound == sound::Shout)
                    noise(c.sound, c.power);
                else
                    say(d, c.sound, c.power);
            }
        if (now(move.kill))
            d.finish();
        if (g.by == HammerSpin && t > spinFrom + .3f && t < move.loose)
            for (Dummy &o : dummies) { // What the swung body meets.
                const float dx = o.player.x - player.x, dz = o.player.z - player.z, far = hypotf(dx, dz);
                if (!o.solid() || far > spinReach || fabsf(wrap(atan2f(dx, dz) - player.angle)) > .5f)
                    continue;
                Hurt blow;
                blow.force = 1, blow.fromRight = true;
                o.take(blow, player.x, player.z, dice);
                if (o.undead)
                    o.finish(), o.player.daze.kickX = dx / far * .5f + dz / far, o.player.daze.kickZ = dz / far * .5f - dx / far, o.player.daze.kick = 1;
                if (spills.size() < 64)
                    spills.push_back({int(&o - dummies.data()), 1.3f, o.player.daze.kickX, o.player.daze.kickZ, 1, true});
                noise(sound::HitBlunt, o.player.x, o.player.z), noise(sound::Bone, o.player.x, o.player.z);
                say(o, sound::Death);
            }
    }
    // The zombies that have the player (src/clinch.h). The first one is face to face with it.
    int holders[clinch::most] = {-1, -1, -1};
    int turn = 0;           // Of the one that bites next.
    float freedom = 0, teeth = 0, grace = 0;
    bool kicking = false;   // The key was down in the step before: holding it is not enough.
    float chew = 0;         // Seconds until the next sound of them eating the dead player.
    bool tame = false;      // For the tests of everything else: the zombies only walk.
    Infection infection;
    enum Cause { Alive, Eaten, Infected } cause = Alive;
    bool dead() const { return player.daze.dead >= 0; }
    int held() const { return (holders[0] >= 0) + (holders[1] >= 0) + (holders[2] >= 0); }
    void release() {
        for (int &h : holders) {
            if (h >= 0)
                dummies[h].zombie.holding = false, dummies[h].zombie.rests = clinch::missed;
            h = -1;
        }
        freedom = teeth = 0;
    }
    void die(Cause why, float pushX, float pushZ, float kick) {
        cause = why;
        Player::Daze &d = player.daze;
        d.dead = 0, d.kickX = pushX, d.kickZ = pushZ, d.kick = kick, d.zone = Zombie::HighBlow;
        release();
        carrier.cancel();
        noise(sound::Dying);
    }
    void grabbed(int i) {
        const int n = held();
        Dummy &d = dummies[i];
        if (n == clinch::most || dead() || victim >= 0 || grace > 0)
            return;
        holders[n] = i;
        d.zombie.holding = true;
        d.player.clutch = {};
        d.player.clutch.mouth = true;
        if (!n) {
            const bool behind = fabsf(wrap(atan2f(d.player.x - player.x, d.player.z - player.z) - player.angle)) > 1.9f;
            freedom = 0, teeth = behind ? clinch::surprise : 0, turn = 0;
            player.clutch = {};
            player.clutch.side = dice.roll() < .5f ? 1.f : -1.f;
            player.vx = player.vz = 0;
            player.action = wish = NoAction; // Whatever it was doing ends here.
            player.stroke[0] = player.stroke[1] = 1;
            carrier.cancel();
        }
        d.player.clutch.side = player.clutch.side;
        noise(sound::Cloth, d.player.x, d.player.z);
        say(d, sound::Groan);
        d.zombie.quiet = 1.4f;
    }
    void injure(Layer layer, int place, float severity) {
        health.hurt(layer, place, severity);
        if (health.life > 0)
            noise(sound::Pain, .55f + .45f * severity);
    }
    void bite() {
        Dummy &d = dummies[holders[turn]];
        // Where: the neck, or what is in the way of the mouth. The left side has odd numbers.
        const float at = dice.roll();
        const int side = player.clutch.side > 0;
        const int place = at < .30f ? int(part::Neck) : at < .62f ? part::UpperArm + side : at < .84f ? part::Forearm + side : part::Hand + side;
        injure(SkinLayer, place, .28f + .22f * dice.roll());
        infection.bitten();
        teeth = -clinch::chewing;
        player.clutch.bite = d.player.clutch.bite = 0;
        const float dx = d.player.x - player.x, dz = d.player.z - player.z, far = std::max(hypotf(dx, dz), .01f);
        if (spills.size() < 64)
            spills.push_back({-1 - holders[turn], 1.42f, dx / far, dz / far, .8f, false});
        noise(sound::Bite, d.player.x, d.player.z), noise(sound::GutPull, player.x, player.z, .7f);
        turn = (turn + 1) % held();
        if (health.life <= 0)
            die(Eaten, -dx / far, -dz / far, .35f);
        else
            noise(sound::Shout);
    }
    void breakFree() {
        for (int h : holders)
            if (h >= 0) {
                Player &z = dummies[h].player;
                const float dx = z.x - player.x, dz = z.z - player.z, far = std::max(hypotf(dx, dz), .01f);
                dummies[h].zombie.holding = false;
                dummies[h].zombie.hit(z, dx / far, dz / far, .5f, .85f, Zombie::BellyBlow, false);
                z.clutch.shove = 0;
                say(dummies[h], sound::Hurt, .8f);
            }
        release();
        grace = clinch::grace;
        player.clutch.shove = 0;
        noise(sound::HitFist, .6f), noise(sound::Shout, .7f);
    }
    // One step in their arms. Pushed: the key went down in this one.
    void struggle(bool pushed) {
        const int n = held();
        Player::Clutch &c = player.clutch;
        auto fade = [&](Player::Clutch &k, bool on) {
            k.time += dt, k.bite += dt, k.shove += dt;
            k.push = std::max(0.f, k.push - 5 * dt);
            k.hold = std::clamp(k.hold + dt * (on ? 7.f : k.shove < .22f ? 0.f : -4.f), 0.f, 1.f);
        };
        grace = std::max(0.f, grace - dt);
        fade(c, n > 0);
        for (Dummy &d : dummies)
            if (d.undead && (d.zombie.holding || d.player.clutch.hold > 0))
                fade(d.player.clutch, d.zombie.holding);
        if (!n)
            return;
        if (pushed) {
            const float weak = (1 - .35f * player.effort) * (1 - .3f * infection.progress);
            freedom += clinch::press * clinch::strength[n] * weak;
            teeth = std::max(std::min(teeth, 0.f), teeth - clinch::back);
            c.push = 1;
            for (int h : holders)
                if (h >= 0)
                    dummies[h].player.clutch.push = 1;
            noise(sound::Effort, .8f);
        }
        if (freedom >= 1) {
            breakFree();
            return;
        }
        freedom = std::max(0.f, freedom - clinch::tires * dt);
        teeth += clinch::hunger[n] * dt;
        // While it chews the mouth stays there.
        for (int i = 0; i < n; i++) {
            Player::Clutch &k = dummies[holders[i]].player.clutch;
            const float near = i != turn && n > 1 ? .25f : k.bite < .4f ? 1.f : std::max(0.f, teeth);
            k.teeth += .12f * (near - k.teeth);
            if (i == 0)
                c.teeth += .12f * ((c.bite < .4f ? 1.f : std::max(0.f, teeth)) - c.teeth);
        }
        if (teeth >= 1)
            bite();
    }
    // The place of each one around the player. The first one keeps its side, and the others go to the shoulders.
    Ground besides(int i) const {
        const Player &first = dummies[holders[0]].player, &z = dummies[holders[i]].player;
        const float main = atan2f(first.x - player.x, first.z - player.z);
        float a = atan2f(z.x - player.x, z.z - player.z);
        if (i) {
            const float to = i == 1 ? wrap(a - main) : -wrap(atan2f(dummies[holders[1]].player.x - player.x, dummies[holders[1]].player.z - player.z) - main);
            a = main + copysignf(1.45f, to);
        }
        const float away = (i ? 1.12f : 1.f) * clinch::away * player.scale / bodyScale;
        const Ground at{player.x + sinf(a) * away, player.z + cosf(a) * away};
        return world.fits(at.x, at.z, .2f, world.limits) ? at : Ground{z.x, z.z};
    }
    // Where the zombies go: the player, and the middle of the body once it lies there.
    Ground prey() const {
        const float lies = dead() ? .75f * std::min(1.f, player.daze.dead) : 0;
        return {player.x + player.daze.kickX * lies, player.z + player.daze.kickZ * lies};
    }
    // The nearest ones kneel around the dead player, three on each side.
    void serve() {
        if (!dead() || player.daze.dead < .8f)
            return;
        const Ground body = prey();
        const float ax = player.daze.kickX, az = player.daze.kickZ;
        for (int plate = 0; plate < 6; plate++) {
            const float along = .55f * (plate / 2 - 1) + .10f, out = plate % 2 ? .52f : -.52f;
            const Ground place{body.x + ax * along - az * out, body.z + az * along + ax * out};
            Dummy *nearest = nullptr;
            float best = 9;
            for (Dummy &d : dummies) {
                if (d.zombie.plate == plate) {
                    nearest = nullptr;
                    break;
                }
                const float far = hypotf(d.player.x - place.x, d.player.z - place.z);
                if (d.undead && d.solid() && d.zombie.plate < 0 && far < best)
                    nearest = &d, best = far;
            }
            if (nearest && world.fits(place.x, place.z, bodyRadius, world.limits) && world.clearReach(body.x, body.z, place.x, place.z))
                nearest->zombie.plate = plate, nearest->zombie.place = place;
        }
    }
    // The living dead do not walk into each other: the one behind goes around, so they end up on every side.
    void spread() {
        const Ground to = prey();
        for (Dummy &d : dummies) {
            d.zombie.feeding = dead();
            if (!d.undead || !d.solid() || d.zombie.holding)
                continue;
            Player &a = d.player;
            const float dx = to.x - a.x, dz = to.z - a.z, far = std::max(hypotf(dx, dz), .001f);
            float aside = 0;
            for (Dummy &o : dummies) {
                if (&o == &d || !o.undead || !o.solid())
                    continue;
                float ex = o.player.x - a.x, ez = o.player.z - a.z, apart = hypotf(ex, ez);
                if (apart < .001f)
                    ex = d.look > o.look ? .001f : -.001f, apart = .001f;
                constexpr float room = .56f;
                if (apart < room) {
                    const float back = (o.zombie.holding ? .30f : .15f) * (room - apart) / apart;
                    if (world.fits(a.x - ex * back, a.z - ez * back, bodyRadius, world.limits))
                        a.shift(-ex * back, -ez * back);
                }
                // In the way, and nearer: to the side where there is more room.
                const float ahead = (ex * dx + ez * dz) / far, across = (ex * dz - ez * dx) / far;
                if (ahead > 0 && ahead < far && apart < 1.1f && fabsf(across) < .5f)
                    aside = across > 0 || (across == 0 && d.look & 1) ? -1.f : 1.f;
            }
            d.zombie.aside += .03f * (aside * 1.1f - d.zombie.aside);
        }
    }
    void sicken() {
        const bool coughs = infection.step(dt, infection.cough > dt ? 0 : dice.roll());
        if (!infection.caught)
            return;
        health.sicken(infection.taken());
        condition.level[need::Immunity] = 100 * (1 - infection.progress);
        condition.level[need::Feverless] = 100 - 90 * infection.fever();
        std::fill(condition.celsius, condition.celsius + region::Count, Condition::normal + 4.2f * infection.fever());
        player.effort = std::max(player.effort, .8f * infection.progress); // Short of breath.
        if (coughs) {
            noise(sound::Cough);
            player.sink.rate += .9f, player.tiltX.rate += 1.3f * sinf(player.angle), player.tiltZ.rate += 1.3f * cosf(player.angle);
        }
        if (health.life <= 0 && !dead())
            held() ? die(Eaten, -sinf(player.angle), -cosf(player.angle), .30f) : die(Infected, sinf(player.angle), cosf(player.angle), .12f);
    }
    // Blood that a blow took out since the last picture, for src/gore.cpp, which empties it.
    struct Spill {
        int who; // Of the dummies. Below zero, of the player, bitten by number -1 - who.
        float y, goX, goZ, force;
        bool dies;
    };
    std::vector<Spill> spills;
    // The feet that came down in this step, by what they stepped on.
    void soundSteps(const bool (&was)[2]) {
        for (int j : {0, 1})
            if (!was[j] && player.feet[j].planted) {
                const bool running = player.speed > player.stats.walk + .3f;
                const int floor = world.tileAt(int(floorf(player.x / World::tile)), int(floorf(player.z / World::tile)));
                // The flights of houses are wood. The stairwells of buildings are concrete.
                const int tone = flight ? int(Oak) : well >= 0 ? int(Concrete) : floor;
                float power = .25f + .5f * std::min(1.f, player.speed / player.stats.sprint) + (running ? .25f : 0);
                if (player.speed < .3f) // Turning on the spot.
                    power = .12f;
                noise(stepSound(tone, running), power * (1 - .65f * player.posture[Crouching]));
            }
    }
    // What the lifts did in this step, heard at their doors on this storey.
    void soundLifts() {
        const auto &stops = world.stops[world.level];
        liftWas.resize(lifts.all.size(), Lifts::Closed);
        for (size_t k = 0; k < lifts.all.size(); ++k) {
            const Lifts::Lift &l = lifts.all[k];
            const Lifts::State before = liftWas[k];
            liftWas[k] = l.state;
            if (k >= stops.size())
                continue;
            // The bell first, and the doors when they really start to slide.
            const bool parting = l.state == Lifts::Opening && l.at == world.heights[world.level] &&
                                 (before == Lifts::Closing || (l.clock >= Lifts::settle && l.clock - dt < Lifts::settle));
            if (parting) {
                const Ground at = world.get(stops[k].door).center();
                noise(sound::LiftOpen, at.x, at.z);
            }
            if (l.state == before)
                continue;
            const bool aboard = int(k) == lifts.inside;
            const Ground at = world.get(stops[k].door).center();
            if (l.state == Lifts::Moving && aboard)
                noise(sound::LiftStart, at.x, at.z);
            if (l.at != world.heights[world.level])
                continue;
            if (l.state == Lifts::Opening && before == Lifts::Moving)
                noise(sound::LiftBell, at.x, at.z);
            else if (l.state == Lifts::Closing)
                noise(sound::LiftClose, at.x, at.z);
        }
    }
    std::vector<Lifts::State> liftWas;
    // The hands at work: opening the place an item comes from, and the item itself when it gets there.
    void soundCarrier(const Order &o, Place from, bool waiting, bool moved) {
        const Item *item = items.get(o.item);
        if (waiting && carrier.progress() > 0) {
            if (from.kind == Place::Inside)
                noise(sound::Zip, .6f);
            else if (from.kind == Place::Furniture)
                noise(sound::Rummage, .7f);
        }
        if (!moved)
            return;
        const ItemType &type = itemTypes[handled];
        const Place now = item && !item->place.same(from) ? item->place : o.to; // A part of a stack leaves the rest behind.
        const float heavy = std::min(1.f, .45f + type.kg * .12f);
        noise(itemSound(type), heavy);
        if (now.kind == Place::Floor)
            noise(sound::ItemFloor, now.x, now.z, heavy);
    }
    int handled = 0; // Item type of the order in progress.

    // Bodies do not cross. Sliding around one never pushes into a wall.
    void keepApart(Ground before) {
        for (const Dummy &d : dummies) {
            const float dx = player.x - d.player.x, dz = player.z - d.player.z, far = hypotf(dx, dz);
            const float most = player.stance(&StanceInfo::radius) + bodyRadius;
            if (!d.solid() || d.zombie.holding || far >= most || far < .001f)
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
        spills.clear();
        victim = -1, wish = NoAction;
        for (int &h : holders)
            h = -1;
        freedom = teeth = grace = chew = 0;
        noises.clear();
        cause = Alive;
        kicking = false;
        for (const World::Post &p : world.posts) {
            if (p.called)
                continue;
            dummies.emplace_back();
            dummies.back().player = standing({}, p.x, p.z, p.aim);
            if (p.undead)
                raise(dummies.back(), int(&p - world.posts.data()));
        }
    }
    unsigned risen = 0; // Zombies so far.
    void raise(Dummy &d, int post) {
        const World::Post &p = world.posts[post];
        d = {};
        d.player = standing({}, p.x, p.z, p.aim);
        d.undead = true, d.post = post, d.look = ++risen;
        d.zombie.rise(d.player);
        d.zombie.mood = d.look * 2654435761u;
    }
    // One more from this post. The bodies stay, up to a few of each post: then the oldest goes.
    void send(int post) {
        constexpr int bodies = 5;
        int count = 0;
        Dummy *oldest = nullptr;
        for (Dummy &o : dummies)
            if (o.undead && o.post == post && ++count && (!oldest || o.look < oldest->look))
                oldest = &o;
        if (count < bodies)
            oldest = &dummies.emplace_back();
        raise(*oldest, post);
    }
    bool crowded(int post) const { return hypotf(player.x - world.posts[post].x, player.z - world.posts[post].z) < 1.5f; }
    // The post that would send a zombie if the player called now, or -1: one at a time, and never on top of the player.
    int caller() const {
        for (const Dummy &d : dummies)
            if (d.undead && d.player.daze.dead < 0)
                return -1;
        for (size_t i = 0; i < world.posts.size(); i++)
            if (world.posts[i].called && world.level == Street && !crowded(int(i)))
                return int(i);
        return -1;
    }
    // Another zombie comes some seconds after one dies, except where they are called.
    void refill() {
        for (size_t i = 0; i < dummies.size(); i++) {
            const Dummy &d = dummies[i];
            const int post = d.post;
            if (!d.undead || d.zombie.followed || d.player.daze.dead < Zombie::rest || world.posts[post].called || crowded(post))
                continue;
            dummies[i].zombie.followed = true;
            send(post);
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
            hands.blows[j] = type.blows;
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
            const bool opening = o.flags & Solid, glass = o.visual & glassDoor, steel = o.visual & fireDoor;
            o.flags = opening ? unsigned(Cutaway) : doorFlags(o);
            noise(glass ? opening ? sound::GlassOpen : sound::GlassClose
                  : steel ? opening ? sound::MetalOpen : sound::MetalClose
                  : opening ? sound::DoorOpen : sound::DoorClose, o.center().x, o.center().z, 1 - .6f * player.posture[Crouching]);
        } else if (o.piece == LiftDoor + 1) {
            lifts.call(world, id);
            noise(sound::SwitchOn, o.center().x, o.center().z, .7f);
            return;
        } else if (o.piece == Pane + 1) {
            o.flags ^= Opaque; // Curtains change sight only. The fixed pane still blocks passage and reach.
            noise(sound::Curtain, o.center().x, o.center().z);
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
    void step(const Command &asked) {
        Command c = asked;
        const bool kick = c.action == FrontKick || c.action == LowKick, pushed = kick && !kicking;
        kicking = kick;
        if (dead() || held()) { // Nothing to do but push, and the dead do not even do that.
            c = {};
            c.aim = player.angle * 180 / pi;
            c.reach = 1;
            if (!dead()) {
                const Player &z = dummies[holders[0]].player;
                c.aim = atan2f(z.x - player.x, z.z - player.z) * 180 / pi;
            } else
                player.daze.dead += dt;
        } else if (infection.progress > .6f) // The legs give in at the end.
            c.pace = std::min(c.pace, infection.progress > .85f ? int(Walking) : int(Running));
        if (c.light && !switching) {
            auto &floor = rooms[world.level];
            if (int room = nearbySwitch()) {
                auto &lamp = floor.lamps[room];
                lamp.on = !lamp.on;
                noise(lamp.on ? sound::SwitchOn : sound::SwitchOff, lamp.plate.x, lamp.plate.z);
                floor.dirty = true;
            }
        }
        switching = c.light;
        if (c.use && !pressing)
            if (ObjectId target = interaction())
                interact(target);
        pressing = c.use;
        if (c.call)
            if (const int post = caller(); post >= 0)
                send(post);
        before = player.speed;
        takeHold();
        Intent intent{c.stance, c.action, c.reach, c.ready, hands.hold, hands.held, hands.other, {hands.tempo[0], hands.tempo[1]},
                      {hands.blows[0], hands.blows[1]}};
        if (held()) // Both hands on it. What they held goes away for a moment.
            intent.hold = FreeHands, intent.held = intent.other = 0;
        if (c.hold) // Asked for by a route: only the pose.
            intent.hold = c.hold, intent.tempo[0] = intent.tempo[1] = 1;
        // A finishing move waits for the end of a punch.
        if (isFinish(c.action))
            wish = c.action, wished = .5f, intent.action = NoAction;
        wished -= dt;
        if (wish && (wished <= 0 || !player.action)) {
            if (const int i = broken(); i >= 0 && wished > 0)
                seize(i, intent.action = roomFor(wish) ? wish : int(BodySlam));
            wish = NoAction;
        }
        const Ground was{player.x, player.z};
        const float stroke[2] = {player.stroke[0], player.stroke[1]};
        const bool planted[2] = {player.feet[0].planted, player.feet[1].planted};
        player.step(c.x, c.z, c.aim * pi / 180, c.pace, &world, intent);
        if (held())
            player.shift(was.x - player.x, was.z - player.z), player.vx = player.vz = 0;
        else if (victim < 0 && !dead())
            keepApart(was);
        finishing();
        if (!dead())
            struggle(pushed);
        if (player.action == Swinging && !c.hold)
            for (int j : {0, 1}) {
                constexpr float air = swingHit - .1f; // The weapon is at its fastest just before it lands.
                if (stroke[j] < air && player.stroke[j] >= air && player.stroke[j] < 1)
                    if (const int type = (player.hold == BothHands || !j ? player.held : player.other) - 1; type >= 0) {
                        const ItemType &t = itemTypes[type];
                        noise(t.harm == Cut || t.blows != ClubBlows ? sound::SwingBlade : t.kg > 2 ? sound::SwingHeavy : sound::SwingLight,
                              .5f + .5f * std::min(1.f, t.kg / 4));
                    }
                if (stroke[j] < swingHit && player.stroke[j] >= swingHit && player.stroke[j] < 1)
                    land(j);
            }
        if (isBare(player.action)) {
            const float all = actionTable[player.action].seconds, hit = bareMoves[player.action - Jab].hit * all, at = player.actionTime;
            const bool kick = player.action >= FrontKick;
            if (at >= hit - .07f && at - dt < hit - .07f)
                noise(kick ? sound::SwingHeavy : sound::SwingLight, kick ? .55f : .4f);
            if (at >= hit && at - dt < hit)
                deliver(bareHurt(player.action, player.scale));
        }
        for (Dummy &d : dummies) {
            const bool falling = d.fallen < 1 && !d.undead;
            int seat = -1;
            for (int i = 0; i < clinch::most; i++)
                seat = holders[i] == int(&d - dummies.data()) ? i : seat;
            if (seat >= 0)
                d.since += dt, d.zombie.cling(d.player, player, besides(seat), &world);
            else {
                const float was = d.zombie.ready;
                d.step(prey(), &world, !tame && !dead() && victim < 0 && grace <= 0 && held() < clinch::most);
                if (d.zombie.ready > 0 && was == 0 && d.zombie.quiet < 1.6f) // It tells what it is about to do.
                    say(d, sound::Groan), d.zombie.quiet = 2.2f;
                if (d.zombie.grabs)
                    grabbed(int(&d - dummies.data()));
            }
            if (d.undead && d.solid())
                if (const float far = hypotf(d.player.x - player.x, d.player.z - player.z); d.zombie.groans(far))
                    say(d, sound::Groan, far < 3 ? .9f : .7f);
            if (d.undead && !d.player.grasp.by && d.player.daze.dead >= .5f && d.player.daze.dead - dt < .5f)
                noise(sound::Fall, d.player.x, d.player.z);
            if (falling && d.fallen >= 1)
                noise(sound::Fall, d.player.x, d.player.z);
        }
        spread();
        if (!dead())
            sicken();
        else if (serve(); (chew -= dt) <= 0) {
            chew = .5f + .9f * dice.roll();
            const Ground body = prey();
            for (const Dummy &d : dummies)
                if (d.player.daze.feed > .8f && d.solid()) {
                    noise(dice.roll() < .5f ? sound::GutDig : sound::Chew, body.x, body.z, .45f);
                    break;
                }
        }
        refill();
        climb();
        soundSteps(planted);
        if (!lifts.all.empty()) {
            if (c.lift != Lifts::nowhere && lifts.inside >= 0 && lifts.send(world, lifts.inside, c.lift))
                noise(sound::SwitchOn, .7f);
            const int from = world.level, k = lifts.inside;
            const int to = lifts.step(world, player.x, player.z, player.stance(&StanceInfo::radius), dt);
            if (to >= 0 && k >= 0)
                enter(to, world.get(world.stops[from][k].cabin).center(), world.get(world.stops[to][k].cabin).center(), 0);
            soundLifts();
        }
        if (carrier.orders().empty())
            carrier.step(items, world, player.x, player.z, player.angle);
        else {
            const Order o = carrier.orders().front();
            const Item *item = items.get(o.item);
            const Place from = item ? item->place : Place{};
            handled = item ? item->type : handled;
            const bool waiting = carrier.progress() == 0;
            const unsigned version = items.version();
            carrier.step(items, world, player.x, player.z, player.angle);
            if (item)
                soundCarrier(o, from, waiting, items.version() != version);
        }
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
