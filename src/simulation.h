#pragma once
#include "between.h"
#include "carrier.h"
#include "combat.h"
#include "condition.h"
#include "guest.h"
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
    // With friends (src/session.h). Everybody has a number, Carrier::who: the one of this computer is the player, and the
    // others are guests. Number 0 opened the world and has its zombies, doors and items. The others follow it.
    std::vector<Guest> guests; // By number. Empty: nobody else can be here, and everything is as it always was.
    bool follows = false;      // Another computer has the zombies. Here they only go where it says.
    int me() const { return int(carrier.who); }
    int people() const { return guests.empty() ? 1 : int(guests.size()); } // Numbers to look at.
    bool present(int n) const { return n == me() || (n >= 0 && n < int(guests.size()) && guests[n].here); }
    const Player &body(int n) const { return n == me() ? player : guests[n].player; }
    int storeyOf(int n) const { return n == me() ? storeyOfPlayer() : guests[n].storey; }
    ObjectId flightOf(int n) const { return n == me() ? flight : guests[n].flight; }
    int *holdersOf(int n) { return n == me() ? holders : guests[n].holders; }
    const int *holdersOf(int n) const { return n == me() ? holders : guests[n].holders; }
    std::vector<Deed> deeds; // Of this computer, for the others.
    void did(const Deed &d) {
        if (!guests.empty() && deeds.size() < 256)
            deeds.push_back(d);
    }
    // What made a noise since somebody last listened (src/listener.cpp, which empties it). Nobody has to: it stops growing.
    std::vector<Noise> noises;
    std::vector<Noise> told; // The same ones for the ears of the friends, each on its storey. Not the steps: those come with the feet.
    // Who: of the zombie that made it, Dummy::look, so that it does not follow itself.
    void noise(sound::Id id, float x, float z, float power = 1, unsigned who = 0) {
        tell({id, x, z, power});
        stir(id, x, z, power, who);
    }
    // The zombies take their steps one after the other, each one on its storey. This is the one of the player meanwhile.
    int home = -1;
    int storeyOfPlayer() const { return home >= 0 ? home : world.level; }
    void visit(int storey) {
        if (world.level != storey)
            world.selectLevel(storey);
    }
    // For the ears of the player. From the storey above or below it comes through the floor, at the same place.
    void tell(Noise n) {
        const bool own = n.id <= sound::RunMetal || (n.id >= sound::LiftOpen && n.id <= sound::LiftStop); // Each computer makes those.
        if (!guests.empty() && !own && told.size() < 64) {
            told.push_back(n);
            told.back().storey = world.level;
            told.back().who = told.back().who ? told.back().who : uint8_t(1 + me());
        }
        hear(n, world.level);
    }
    void hear(Noise n, int storey) {
        const int mine = storeyOfPlayer();
        if (storey != mine) {
            const Flight f = flightTo(world, storey, mine);
            if (f.to != mine)
                return;
            n.x += f.moved.x, n.z += f.moved.z, n.power *= .45f;
        }
        if (noises.size() < 64)
            noises.push_back(n);
    }
    // The same noises for the zombies. They hear them in the next step.
    std::vector<Stir> stirs, heard;
    void stir(sound::Id id, float x, float z, float power, unsigned who = 0) {
        if (const float reach = carries(id) * power; reach > 1 && stirs.size() < 64)
            stirs.push_back({x, z, reach, who, world.level});
    }
    void noise(sound::Id id, float power = 1) { noise(id, player.x, player.z, power); }
    void say(const Dummy &d, sound::Id id, float power = 1) { // Only the zombies have a mouth.
        if (d.undead)
            tell({id, d.player.x, d.player.z, power, d.look});
        if (id != sound::Groan || d.mind.hunts())
            stir(id, d.player.x, d.player.z, power, d.look);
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
            strike(int(struck - dummies.data()), blow, {player.x, player.z}, me());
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
    // What a blow of somebody does to one of them. Without its noise, which is of who hits.
    void strike(int i, const Hurt &blow, Ground from, int by) {
        Dummy &d = dummies[i];
        const float x = d.player.x, z = d.player.z, far = std::max(hypotf(x - from.x, z - from.z), .01f);
        if (follows) { // The wound is decided where it lives. Meanwhile it is seen to reel.
            reel(i, blow, from);
            did({Deed::Struck, uint32_t(i), int(d.look), blow, from.x, from.z});
        } else {
            d.take(blow, from.x, from.z, dice);
            if (d.zombie.holding && by != d.prey) // A friend gets it off.
                letGo(i);
            if (d.undead)
                d.prey = by;
            d.mind.find(quarry(d));
        }
        if (d.undead)
            spill({i, blow.low ? .55f : blow.bare == FrontKick - Jab || blow.path == SpikeUp ? 1.1f : 1.5f, (x - from.x) / far, (z - from.z) / far,
                   blow.harm == Blunt ? blow.force : .5f + .5f * blow.force, d.health.life <= 0});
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
            const bool level = player.lift == 0 && p.lift == 0; // Not on the stairs.
            if (dummies[i].broken() && level && far <= best && fabsf(wrap(atan2f(dx, dz) - player.angle)) < 1.7f &&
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
        if (dummies[i].zombie.holding) // A friend: no longer.
            letGo(i);
        dummies[i].player.grasp = {move, 0, player.x, player.z, atan2f(p.x - player.x, p.z - player.z), player.scale};
        dummies[i].since = 9; // No bar over it.
        dummies[i].by = me();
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
                sweep(int(&o - dummies.data()), {player.x, player.z});
                noise(sound::HitBlunt, o.player.x, o.player.z), noise(sound::Bone, o.player.x, o.player.z);
                say(o, sound::Death);
            }
    }
    // Hit by the body of another one.
    void sweep(int i, Ground from) {
        Dummy &o = dummies[i];
        const float dx = o.player.x - from.x, dz = o.player.z - from.z, far = std::max(hypotf(dx, dz), .01f);
        Hurt blow;
        blow.force = 1, blow.fromRight = true;
        if (follows)
            did({Deed::Swept, uint32_t(i), int(o.look), blow, from.x, from.z});
        if (o.zombie.holding && !guests.empty())
            letGo(i);
        o.take(blow, from.x, from.z, dice);
        if (o.undead)
            o.finish(), o.player.daze.kickX = dx / far * .5f + dz / far, o.player.daze.kickZ = dz / far * .5f - dx / far, o.player.daze.kick = 1;
        spill({i, 1.3f, o.player.daze.kickX, o.player.daze.kickZ, 1, true});
    }
    // The zombies that have the player (src/clinch.h). The first one is face to face with it.
    int holders[clinch::most] = {-1, -1, -1};
    int turn = 0;           // Of the one that bites next.
    float freedom = 0, teeth = 0, grace = 0;
    bool kicking = false;   // The key was down in the step before: holding it is not enough.
    float chew = 0;         // Seconds until the next sound of them eating the dead player.
    float begun = 0;        // Seconds until another zombie may begin its attack.
    bool tame = false;      // For the tests of everything else: the zombies only walk.
    Infection infection;
    enum Cause { Alive, Eaten, Infected } cause = Alive;
    bool dead() const { return player.daze.dead >= 0; }
    bool dead(int n) const { return body(n).daze.dead >= 0; }
    int held() const { return (holders[0] >= 0) + (holders[1] >= 0) + (holders[2] >= 0); }
    int held(int n) const { const int *h = holdersOf(n); return (h[0] >= 0) + (h[1] >= 0) + (h[2] >= 0); }
    // One of them has let go of whoever it had. The others stay.
    void letGo(int i) {
        for (int n = 0; n < people(); n++) {
            int *h = holdersOf(n), *at = std::find(h, h + clinch::most, i);
            if (at == h + clinch::most)
                continue;
            std::copy(at + 1, h + clinch::most, at);
            h[clinch::most - 1] = -1;
            if (n == me() && !held())
                freedom = teeth = 0, grace = clinch::grace;
            if (n == me())
                turn = held() ? turn % held() : 0;
        }
        dummies[i].zombie.holding = false, dummies[i].zombie.rests = clinch::missed;
    }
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
        // The third one needs the side that is free: it goes around first, and never through the second one.
        if (n == 2 && !follows && beside(d.player) * beside(dummies[holders[1]].player) > 0)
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
        spill({-1 - holders[turn], 1.42f, dx / far, dz / far, .8f, false});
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
                shoved(dummies[h], player);
                say(dummies[h], sound::Hurt, .8f);
                if (follows) // Until the computer of the zombie knows it.
                    freed = dummies[h].grab, haunt(h, behind + .45f);
            }
        release();
        grace = clinch::grace;
        player.clutch.shove = 0;
        noise(sound::HitFist, .6f), noise(sound::Shout, .7f);
    }
    // Thrown off by the one it had.
    void shoved(Dummy &d, const Player &by) {
        Player &z = d.player;
        const float dx = z.x - by.x, dz = z.z - by.z, far = std::max(hypotf(dx, dz), .01f);
        d.zombie.holding = false;
        d.zombie.hit(z, dx / far, dz / far, .5f, .85f, Zombie::BellyBlow, false);
        z.clutch.shove = 0;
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
            if (d.undead && (d.zombie.holding || d.player.clutch.hold > 0) && (d.prey == me() || !d.zombie.holding))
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
    // Radians from the one that is face to face with the player, or with somebody else.
    float beside(const Player &z, int who) const {
        const Player &first = dummies[holdersOf(who)[0]].player, &player = body(who);
        return wrap(atan2f(z.x - player.x, z.z - player.z) - atan2f(first.x - player.x, first.z - player.z));
    }
    float beside(const Player &z) const { return beside(z, me()); }
    // The place of each one around the player. The first one keeps its side, and the others go to the shoulders.
    Ground besides(int i, int who) const {
        const int *holders = holdersOf(who);
        const Player &first = dummies[holders[0]].player, &z = dummies[holders[i]].player, &player = body(who);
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
    Ground prey(int who) const {
        const Player &player = body(who);
        const float lies = dead(who) ? .75f * std::min(1.f, player.daze.dead) : 0;
        return {player.x + player.daze.kickX * lies, player.z + player.daze.kickZ * lies};
    }
    // The nearest ones kneel around the dead player, three on each side.
    void serve(int who) {
        const Player &player = this->body(who);
        if (!dead(who) || player.daze.dead < .8f)
            return;
        const Ground body = prey(who);
        const float ax = player.daze.kickX, az = player.daze.kickZ;
        for (int plate = 0; plate < 6; plate++) {
            const float along = .55f * (plate / 2 - 1) + .10f, out = plate % 2 ? .52f : -.52f;
            const Ground place{body.x + ax * along - az * out, body.z + az * along + ax * out};
            Dummy *nearest = nullptr;
            float best = 9;
            for (Dummy &d : dummies) {
                if (d.prey != who)
                    continue;
                if (d.zombie.plate == plate) {
                    nearest = nullptr;
                    break;
                }
                const float far = hypotf(d.player.x - place.x, d.player.z - place.z);
                if (d.undead && d.solid() && d.storey == world.level && d.mind.hunts() && d.zombie.plate < 0 && far < best)
                    nearest = &d, best = far;
            }
            if (nearest && world.fits(place.x, place.z, bodyRadius, world.limits) && world.clearReach(body.x, body.z, place.x, place.z))
                nearest->zombie.plate = plate, nearest->zombie.place = place;
        }
    }
    // The living dead do not walk into each other: the one behind goes around, so they end up on every side.
    void spread() {
        for (Dummy &d : dummies) {
            const Zombie::Route &route = d.zombie.route;
            const Ground to = route.direct ? quarry(d).at : route.via;
            if (!d.undead || !d.solid() || d.zombie.holding)
                continue;
            visit(d.storey);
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
                if (dead(d.prey) || !route.direct || !o.zombie.route.direct)
                    continue;
                // Thrown against another one, both stumble.
                const Zombie &z = d.zombie;
                if (z.shove > .1f && apart < room + .06f && o.zombie.shove <= 0 && !o.zombie.holding && ex * z.shoveX + ez * z.shoveZ > .5f * apart) {
                    o.zombie.bump(o.player, z.shoveX, z.shoveZ);
                    noise(sound::HitThud, o.player.x, o.player.z, .7f);
                }
                // Close to the player each one looks for a side of its own. The one that is further moves over.
                const float ox = to.x - o.player.x, oz = to.z - o.player.z, other = hypotf(ox, oz);
                if (far < 1.9f && other < 1.9f && (o.zombie.holding || far > other + .02f || (far > other - .02f && d.look > o.look))) {
                    const float gap = wrap(atan2f(-dx, -dz) - atan2f(-ox, -oz));
                    if (fabsf(gap) < 1.15f)
                        aside = gap > 0 || (gap == 0 && d.look & 1) ? -1.f : 1.f;
                }
            }
            // Another one has the player: straight to the shoulder that is free.
            if (d.zombie.joins && far < 3) {
                const int *holders = holdersOf(d.prey);
                const Player &player = body(d.prey);
                const float mine = beside(a, d.prey), taken = held(d.prey) > 1 ? beside(dummies[holders[1]].player, d.prey) : 0;
                if (mine * taken <= 0) {
                    const float side = mine < 0 || (mine == 0 && d.look & 1) ? -1.f : 1.f, away = 1.12f * clinch::away;
                    const float at = atan2f(dummies[holders[0]].player.x - player.x, dummies[holders[0]].player.z - player.z) + 1.45f * side;
                    const float straight = wrap(atan2f(to.x + sinf(at) * away - a.x, to.z + cosf(at) * away - a.z) - atan2f(dx, dz));
                    aside = far < clinch::reach ? 0 : std::clamp(straight / 1.1f, -1.f, 1.f);
                }
            }
            if (d.flight) // Between the railings there is no way around.
                aside = 0;
            d.zombie.aside += (d.zombie.joins ? .08f : .03f) * (aside * (far < 1.15f && !d.zombie.joins ? 1.4f : 1.1f) - d.zombie.aside);
        }
    }
    // What they know and where they go: src/mind.h.
    std::vector<Paths> paths; // Of each storey.
    int tick = 0;
    bool scattered = false;                        // The ones that wander already have a place.
    std::vector<std::pair<ObjectId, float>> worn; // The doors they have been hitting, and how much of each has given in.
    // The one it goes for, as it could know it: on the same storey, or on the stairs between theirs.
    Quarry quarry(const Dummy &d) const { return quarry(d, d.prey); }
    Quarry quarry(const Dummy &d, int who) const {
        const Player &player = body(who);
        const ObjectId flight = flightOf(who);
        Quarry q{prey(who), player.vx, player.vz, player.posture[Crouching] > .5f, false, storeyOf(who), flight};
        if (d.storey == q.on)
            return q;
        if (const Flight f = flight ? flightFrom(world, q.on, flight == world.up[q.on]) : Flight{}; f.id && f.to == d.storey)
            return q.at = {q.at.x + f.moved.x, q.at.z + f.moved.z}, q.on = d.storey, q.flight = flight == world.up[storeyOf(who)] ? world.down[d.storey] : world.up[d.storey], q;
        return q.away = true, q.flight = 0, q;
    }
    // Which of the friends it goes for: the nearest one it sees, and the same one while there is little difference. Rather
    // one that is still free, and who lies dead is the last choice.
    void choose(Dummy &d) {
        int best = -1;
        float least = INFINITY;
        for (int n = 0; n < people(); n++) {
            if (!present(n))
                continue;
            const Quarry q = quarry(d, n);
            const float far = hypotf(q.at.x - d.player.x, q.at.z - d.player.z) + (dead(n) ? 5.f : 1.2f * float(held(n))) - (n == d.prey ? 1.f : 0.f);
            if (!q.away && far < least && d.mind.spots(world, {d.player.x, d.player.z}, d.player.angle, q))
                best = n, least = far;
        }
        if (best < 0 && !present(d.prey)) // Whoever it was has left.
            best = me(), d.mind.lost = 99;
        if (best >= 0 && best != d.prey)
            d.prey = best, d.zombie.plate = -1, d.zombie.joins = false;
    }
    void wake() {
        if (std::none_of(dummies.begin(), dummies.end(), [](const Dummy &d) { return d.undead; }) && !world.roamers)
            return;
        paths.resize(world.storeys());
        for (int i = 0; i < world.storeys(); i++)
            if (world.has(i) && (i == Street || std::any_of(dummies.begin(), dummies.end(), [&](const Dummy &d) { return d.storey == i; }) || !scattered))
                paths[i].use(world, i);
        if (!scattered)
            scattered = true, scatter();
        constexpr int often = 10; // Steps between two looks of the same one. Never all of them at once.
        ++tick;
        heard.clear(), heard.swap(stirs);
        bool may = true;
        // One way is looked for in each step. Everybody gets a turn.
        for (size_t k = 0, n = dummies.size(); k < n; k++) {
            Dummy &d = dummies[(k + size_t(tick)) % n];
            Mind &m = d.mind;
            Zombie &z = d.zombie;
            if (!d.undead || !d.solid() || d.player.daze.dead >= 0)
                continue;
            visit(d.storey);
            if (!guests.empty() && !z.holding && ((unsigned(tick) + d.look) % often == 0 || !present(d.prey)))
                choose(d);
            const Ground here{d.player.x, d.player.z};
            const Quarry q = quarry(d);
            Paths &floor = paths[d.storey];
            m.on = d.storey, m.flight = d.flight;
            z.feeding = dead(d.prey) && m.hunts() && !q.away;
            if (z.holding) {
                m.find(q);
                continue;
            }
            if (!heard.empty() && z.stun == 0)
                m.listen(world, here, d.look, heard);
            if ((unsigned(tick) + d.look) % often == 0 && z.stun == 0)
                m.look(world, here, d.player.angle, q, often * dt);
            if (may) // The others are in the way of its next one.
                for (const Dummy &o : dummies)
                    if (const float near = hypotf(o.player.x - here.x, o.player.z - here.z); &o != &d && o.undead && o.solid() && o.storey == d.storey && near > .4f && near < 6)
                        floor.occupy({o.player.x, o.player.z});
            m.think(floor, world, here, d.player.angle, q, dt, may);
            floor.vacate();
            if (m.news && z.stun == 0) { // It found somebody, and the others hear that.
                m.news = false;
                if (!z.joins)
                    say(d, sound::Groan), z.quiet = 2;
            }
            Zombie::Route &r = z.route;
            const Ground to = z.feeding && z.plate >= 0 ? z.place : q.at;
            const float dx = to.x - here.x, dz = to.z - here.z, far = std::max(hypotf(dx, dz), .001f);
            // Its own square does not count, nor the one of the prey: both may be leaning on furniture.
            const auto along = [&](float metres) { return Ground{here.x + dx / far * metres, here.z + dz / far * metres}; };
            const bool knows = m.hunts() && !q.away && m.lost < Mind::instinct;
            if (!knows || far < 2 || (unsigned(tick) + d.look) % often == 0)
                r.direct = knows && !world.trace(here.x, here.z, to.x, to.z, Solid).id && (far < 1 || floor.straight(along(.3f), along(far - .5f)));
            r.rests = m.settled, r.bangs = m.door && !r.direct, r.face = m.face;
            r.via = m.via();
            r.pace = m.state == Mind::Hunting ? 1 : m.state == Mind::Idle ? .6f : .88f;
            if (r.bangs && z.stun == 0 && z.shove <= 0)
                bang(d);
            else if (!r.direct && !r.rests)
                r.rests = queues(d), r.face = d.player.angle;
        }
        visit(home);
    }
    // Another one goes the same way just ahead, as in a doorway: it waits.
    bool queues(Dummy &d) {
        const Player &a = d.player;
        float &patient = d.mind.patient;
        if (patient < 0) {
            patient = std::min(0.f, patient + dt);
            return false;
        }
        const float mine = d.mind.remains({a.x, a.z});
        const float dx = d.zombie.route.via.x - a.x, dz = d.zombie.route.via.z - a.z, far = std::max(hypotf(dx, dz), .001f);
        for (const Dummy &o : dummies) {
            if (&o == &d || !o.undead || !o.solid())
                continue;
            const float ex = o.player.x - a.x, ez = o.player.z - a.z, near = hypotf(ex, ez);
            // Only behind one that is closer to where it goes, so two never wait for each other.
            const bool same = o.zombie.route.bangs || (!o.zombie.route.direct && !o.mind.settled && cosf(o.player.angle - a.angle) > .3f &&
                                                       o.mind.remains({o.player.x, o.player.z}) < mine - .1f);
            if (near < .72f && same && ex * dx + ez * dz > .75f * near * far) {
                if (!o.zombie.route.bangs && (patient += dt) > 1.2f)
                    patient = -1.5f; // Enough.
                return true;
            }
        }
        patient = std::max(0.f, patient - .5f * dt);
        return false;
    }
    // It throws itself against a closed door until the door gives in. More of them are faster.
    void bang(Dummy &d) {
        Mind &m = d.mind;
        const Fixture &o = world.get(m.door);
        const Ground c = o.center();
        d.zombie.route.rests = true, d.zombie.route.face = o.turn ? (c.x > d.player.x ? .5f : -.5f) * pi : c.z > d.player.z ? 0 : pi;
        if (m.knock > 0 || fabsf(wrap(d.zombie.route.face - d.player.angle)) > .5f)
            return;
        m.knock = .9f + .7f * m.roll();
        const bool glass = o.visual & glassDoor, steel = o.visual & fireDoor;
        d.player.daze.back.rate -= 3.4f, d.player.daze.neck.rate -= 4;
        auto w = std::find_if(worn.begin(), worn.end(), [&](const auto &p) { return p.first == m.door; });
        if (w == worn.end())
            w = worn.insert(w, {m.door, 0.f});
        float weight = 1; // The ones that found no room at the door push from behind.
        for (const Dummy &p : dummies)
            if (&p != &d && p.undead && p.solid() && p.mind.state != Mind::Idle && p.zombie.route.rests && !p.zombie.route.bangs &&
                hypotf(p.player.x - d.player.x, p.player.z - d.player.z) < 1)
                weight = std::min(2.f, weight + .5f);
        w->second += weight * (steel ? .025f : glass ? .13f : .085f) * (.8f + .4f * m.roll());
        noise(glass ? sound::HitGlass : steel ? sound::HitMetal : sound::HitWood, c.x, c.z, .8f, d.look);
        if (w->second < 1)
            return;
        w->second = .5f; // Whoever closes it again has a weaker door.
        Fixture open = o;
        open.flags = unsigned(Cutaway);
        noise(steel ? sound::MetalOpen : glass ? sound::GlassOpen : sound::DoorOpen, c.x, c.z, 1, d.look);
        noise(sound::Fall, c.x, c.z, .8f, d.look);
        world.replace(m.door, open);
        did({Deed::Turned, m.door});
        paths[d.storey].use(world, d.storey);
    }
    // The ones that wander about, in the scenes that ask for them: on any storey, away from the player. The larger
    // storeys get more, but none stays empty while there are enough of them.
    void scatter() {
        Dice place{world.style * 2654435761u + 77};
        std::vector<int> storeys;
        for (int i = 0; i < world.storeys(); i++)
            if (world.has(i) && (i == Street || flightTo(world, i, Street).id))
                storeys.push_back(i);
        for (int n = 0, turn = 0, tries = 0, misses = 0; n < world.roamers && tries < 8000; tries++) {
            if (++misses > 400) // No room there.
                turn++, misses = 0;
            // Two of each three on the ground floor, once there is one for each of the others.
            const int others = int(storeys.size()) - 1, storey = turn < others ? storeys[turn + 1] : others && turn % 3 == 2 ? storeys[1 + turn / 3 % others] : int(Street);
            const Box b = world.levels[storey];
            Paths &paths = this->paths[storey];
            const bool away = storey != storeyOfPlayer();
            const float x = b.x + (b.right - b.x) * place.roll(), z = b.z + (b.front - b.z) * place.roll();
            const int floor = world.tileAt(int(floorf(x / World::tile)), int(floorf(z / World::tile)));
            // Most of them inside, and never in sight nor near when it begins.
            if (!paths.open(x, z) || (!away && hypotf(x - player.x, z - player.z) < 6) || (outdoors(floor) && n % 3) ||
                (!away && hypotf(x - player.x, z - player.z) < 10 && world.clearSight(x, z, player.x, player.z)) ||
                std::any_of(dummies.begin(), dummies.end(), [&](const Dummy &d) { return hypotf(d.player.x - x, d.player.z - z) < 1.5f; }))
                continue;
            dummies.emplace_back();
            raise(dummies.back(), -1, {x, z, 360 * place.roll(), true});
            n++, turn++, misses = 0;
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
        int of = -1; // Below zero, and of a friend: which one.
        int by = -1; // The friend who did it, and so has already seen it.
    };
    std::vector<Spill> spills, shed; // Shed: the same ones, for the friends to see.
    void spill(const Spill &s) {
        if (spills.size() < 64)
            spills.push_back(s);
        if (!guests.empty() && shed.size() < 64)
            shed.push_back(s);
    }
    // The feet that came down in this step, by what they stepped on.
    void soundSteps(const bool (&was)[2]) {
        for (int j : {0, 1})
            if (!was[j] && player.feet[j].planted)
                soundStep(player, flight, well, me());
    }
    void soundStep(const Player &player, ObjectId flight, int well, int who) {
        const bool running = player.speed > player.stats.walk + .3f;
        const int floor = world.tileAt(int(floorf(player.x / World::tile)), int(floorf(player.z / World::tile)));
        // The flights of houses are wood. The stairwells of buildings are concrete.
        const int tone = flight ? int(Oak) : well >= 0 ? int(Concrete) : floor;
        float power = .25f + .5f * std::min(1.f, player.speed / player.stats.sprint) + (running ? .25f : 0);
        if (player.speed < .3f) // Turning on the spot.
            power = .12f;
        power *= 1 - .65f * player.posture[Crouching];
        const sound::Id id = stepSound(tone, running);
        tell({id, player.x, player.z, power, 0, uint8_t(who == me() ? 0 : who + 1)});
        stir(id, player.x, player.z, power);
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
        freedom = teeth = grace = chew = begun = 0;
        for (Guest &g : guests)
            std::fill(g.holders, g.holders + clinch::most, -1), g.victim = -1;
        ghosts.clear(), deeds.clear(), told.clear(), shed.clear();
        noises.clear(), stirs.clear(), worn.clear();
        paths.clear(), home = -1;
        scattered = false;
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
    void raise(Dummy &d, int post) { raise(d, post, world.posts[post]); }
    void raise(Dummy &d, int post, const World::Post &p) {
        d = {};
        d.player = standing({}, p.x, p.z, p.aim);
        for (int i = 0; i < world.storeys(); i++)
            if (world.has(i) && p.x > world.levels[i].x && p.x < world.levels[i].right && p.z > world.levels[i].z && p.z < world.levels[i].front)
                d.storey = i;
        d.undead = true, d.post = post, d.look = ++risen;
        d.zombie.rise(d.player);
        d.zombie.mood = d.mind.dice = d.look * 2654435761u;
        d.mind.face = d.player.angle, d.mind.pause = 1 + 3 * d.mind.roll();
        d.zombie.own = Zombie::pace * (.84f + .32f * float(d.zombie.mood >> 20) / 4096);
    }
    // One more from this post. The bodies stay, up to a few of each post: then the oldest goes.
    void send(int post) { send(post, me()); }
    void send(int post, int who) { // For whom it comes.
        constexpr int bodies = 5;
        int count = 0;
        Dummy *oldest = nullptr;
        for (Dummy &o : dummies)
            if (o.undead && o.post == post && ++count && o.player.daze.dead >= 0 && !o.player.grasp.by && (!oldest || o.look < oldest->look))
                oldest = &o; // Never one that still stands, nor one in the hands of the player.
        if (count < bodies || !oldest)
            oldest = &dummies.emplace_back();
        raise(*oldest, post);
        oldest->prey = who;
        oldest->mind.hear({body(who).x, body(who).z}, storeyOf(who), true); // It comes for the player.
    }
    bool crowded(int post) const {
        for (int n = 0; n < people(); n++)
            if (present(n) && hypotf(body(n).x - world.posts[post].x, body(n).z - world.posts[post].z) < 1.5f)
                return true;
        return false;
    }
    // The post that would send a zombie if the player called now, or -1: a few at a time, and never on top of somebody.
    static constexpr int callable = 4;
    int caller() const { return caller(me()); }
    int caller(int who) const {
        int standing = 0, living = 0;
        for (const Dummy &d : dummies)
            standing += d.undead && d.player.daze.dead < 0;
        for (int n = 0; n < people(); n++)
            living += present(n);
        if (standing >= std::min(callable + 2 * (living - 1), 12)) // With friends there are more.
            return -1;
        for (size_t i = 0; i < world.posts.size(); i++)
            if (world.posts[i].called && storeyOf(who) == Street && !crowded(int(i)) &&
                std::none_of(dummies.begin(), dummies.end(), [&](const Dummy &d) {
                    return d.solid() && d.player.daze.dead < 0 && hypotf(d.player.x - world.posts[i].x, d.player.z - world.posts[i].z) < .9f;
                }))
                return int(i);
        return -1;
    }
    // Another zombie comes some seconds after one dies, except where they are called.
    void refill() {
        for (size_t i = 0; i < dummies.size(); i++) {
            const Dummy &d = dummies[i];
            const int post = d.post;
            if (!d.undead || post < 0 || d.zombie.followed || d.player.daze.dead < Zombie::rest || world.posts[post].called || crowded(post))
                continue;
            dummies[i].zombie.followed = true;
            send(post);
        }
    }
    // One step of all the zombies, in the computer that has them.
    void live() {
        begun -= dt;
        wake();
        for (Dummy &d : dummies) {
            visit(d.storey);
            const int who = d.prey, index = int(&d - dummies.data());
            const int *holders = holdersOf(who);
            float &begun = who == me() ? this->begun : guests[who].begun;
            const bool planted[2] = {d.player.feet[0].planted, d.player.feet[1].planted};
            const bool falling = d.fallen < 1 && !d.undead;
            int seat = -1;
            for (int i = 0; i < clinch::most; i++)
                seat = holders[i] == index ? i : seat;
            if (seat >= 0)
                d.since += dt, d.zombie.cling(d.player, body(who), besides(seat, who), &world);
            else {
                const float was = d.zombie.ready;
                d.zombie.joins = held(who) > 0 && held(who) < clinch::most && d.mind.hunts();
                d.zombie.yields = begun > 0;
                d.step(quarry(d).at, &world, !tame && within(who) && held(who) < clinch::most);
                if (d.zombie.ready > 0 && was == 0)
                    begun = clinch::apart;
                if (d.zombie.ready > 0 && was == 0 && d.zombie.quiet < 1.6f) // It tells what it is about to do.
                    say(d, sound::Groan), d.zombie.quiet = 2.2f;
                if (d.zombie.grabs) {
                    if (d.storey != storeyOf(who)) // Across the middle of the stairs.
                        cross(d, flightTo(world, d.storey, storeyOf(who)));
                    who == me() ? grabbed(index) : caught(index);
                }
            }
            if (d.undead && !d.player.grasp.by && d.player.daze.dead < 0) {
                Ground gone{};
                if (const int to = ride(d.player, d.storey, d.flight, gone, seat < 0 && !d.zombie.holding); to >= 0)
                    d.player.shift(gone.x, gone.z), d.storey = to, visit(to);
            }
            soundFeet(d, planted);
            if (d.undead && d.solid())
                if (const float far = hypotf(d.player.x - body(who).x, d.player.z - body(who).z); d.zombie.groans(far))
                    say(d, sound::Groan, far < 3 ? .9f : .7f);
            if (d.undead && !d.player.grasp.by && d.player.daze.dead >= .5f && d.player.daze.dead - dt < .5f)
                noise(sound::Fall, d.player.x, d.player.z);
            if (falling && d.fallen >= 1)
                noise(sound::Fall, d.player.x, d.player.z);
        }
        spread();
    }
    // The feet of a zombie, for the player: they are heard from below and from above.
    void soundFeet(const Dummy &d, const bool (&planted)[2]) {
        if (!d.undead || !d.solid() || d.zombie.holding)
            return;
        for (int j : {0, 1})
            if (!planted[j] && d.player.feet[j].planted && d.player.speed > .15f) {
                const int floor = world.tileAt(int(floorf(d.player.x / World::tile)), int(floorf(d.player.z / World::tile)));
                tell({stepSound(d.flight ? int(Oak) : floor, false), d.player.x, d.player.z, .5f, d.look});
            }
    }
    // May a zombie get hold of this one now?
    bool within(int who) const { return !dead(who) && (who == me() ? victim < 0 && grace <= 0 : !guests[who].safe); }
    // They eat one that is dead.
    void dine(int who, float &chew) {
        visit(storeyOf(who));
        serve(who);
        if ((chew -= dt) > 0)
            return;
        chew = .5f + .9f * dice.roll();
        const Ground body = prey(who);
        for (const Dummy &d : dummies)
            if (d.prey == who && d.player.daze.feed > .8f && d.solid()) {
                noise(dice.roll() < .5f ? sound::GutDig : sound::Chew, body.x, body.z, .45f);
                break;
            }
    }

    // A zombie has just got hold of a friend. Its computer does the rest, as grabbed does here.
    void caught(int i) {
        Dummy &d = dummies[i];
        Guest &g = guests[d.prey];
        const int n = held(d.prey);
        if (n == clinch::most || (n == 2 && beside(d.player, d.prey) * beside(dummies[g.holders[1]].player, d.prey) > 0))
            return;
        g.holders[n] = i;
        d.grab = ++g.grabs;
        d.zombie.holding = true, d.zombie.quiet = 1.4f;
        d.player.clutch = {};
        d.player.clutch.mouth = true, d.player.clutch.side = g.player.clutch.side;
    }
    // What a friend did since the last step, as it is seen: the body is already where its computer says.
    void tend(int n) {
        Guest &g = guests[n];
        visit(g.storey);
        for (int j : {0, 1}) {
            if (!g.stood[j] && g.player.feet[j].planted && !dead(n))
                soundStep(g.player, g.flight, g.well, n);
            g.stood[j] = g.player.feet[j].planted;
        }
        if (follows)
            return;
        g.begun -= dt;
        if (dead(n))
            dine(n, g.chew);
        // Out of their arms: it broke free, died, or was never caught on its own screen.
        for (int k = clinch::most - 1; k >= 0; k--) {
            const int i = g.holders[k];
            if (i < 0 || (!dead(n) && uint8_t(g.freed - dummies[i].grab) >= 128))
                continue;
            const bool pushed = !dead(n) && g.player.clutch.shove < .5f;
            letGo(i);
            if (pushed)
                shoved(dummies[i], g.player);
        }
        for (int k = 0; k < clinch::most; k++) // The struggle, on the side of the zombies.
            if (const int i = g.holders[k]; i >= 0) {
                const Player::Clutch &c = g.player.clutch;
                Player::Clutch &z = dummies[i].player.clutch;
                z.time += dt, z.hold = std::min(1.f, z.hold + 7 * dt);
                z.push = c.push, z.bite = k ? z.bite + dt : c.bite, z.shove += dt, z.side = c.side;
                z.teeth += .12f * ((k ? .25f : c.teeth) - z.teeth);
            }
        // A finishing move. Only one may do it, and only while the zombie is still there to be finished.
        for (size_t i = 0; i < dummies.size(); i++)
            if (Dummy &d = dummies[i]; d.player.grasp.by && d.by == n && d.player.daze.dead < 0) {
                const bool goes = int(i) == g.victim && g.player.action == d.player.grasp.by;
                if (goes)
                    d.player.grasp.time = g.player.actionTime;
                if (!goes || d.player.grasp.time >= finishOf(d.player.grasp.by).kill)
                    d.finish();
            }
        if (g.victim < 0 || g.victim >= int(dummies.size()) || !isFinish(g.player.action))
            return;
        if (Dummy &d = dummies[g.victim]; d.undead && d.solid() && d.health.life <= finishLife && d.player.daze.dead < 0) {
            letGo(g.victim);
            d.player.grasp = {g.player.action, g.player.actionTime, g.player.x, g.player.z, g.turned, g.player.scale};
            d.since = 9, d.by = n;
        }
    }

    // --- Of the friends, as src/session.cpp tells it. Only in the computer that has the world ---
    // A blow that one gave, as it was seen there.
    void struckBy(int n, int i, const Hurt &blow, Ground from, bool swept) {
        Dummy &d = dummies[i];
        home = world.level;
        visit(d.storey);
        const size_t before = shed.size();
        if (swept)
            sweep(i, from);
        else {
            strike(i, blow, from, n);
            if (d.health.life <= 0) // Before, nobody knew that it dies of it.
                say(d, sound::Death, .6f + .4f * blow.force);
            d.zombie.quiet = std::max(d.zombie.quiet, 1.1f);
        }
        for (size_t k = before; k < shed.size(); k++)
            shed[k].by = shed[k].dies ? -1 : n;
        visit(home);
        home = -1;
    }
    // Whoever comes begins with the same clothes and bags as the first one.
    void dress(int n, const Items &first) {
        std::vector<std::pair<ItemId, ItemId>> bags; // There, and here.
        first.eachIn(Place::Worn, 0, [&](ItemId id, const Item &item) { bags.push_back({id, items.add(item.type, item.count, Place::worn(Slot(item.place.slot), uint32_t(n)))}); });
        for (size_t i = 0; i < bags.size(); i++)
            first.eachIn(Place::Inside, bags[i].first, [&](ItemId id, const Item &item) { bags.push_back({id, items.add(item.type, item.count, Place::inside(bags[i].second))}); });
    }
    // One left. What it was carrying stays there.
    void part(int n) {
        Guest &g = guests[n];
        for (Dummy &d : dummies)
            if (d.player.grasp.by && d.by == n && d.player.daze.dead < 0)
                d.finish();
        while (g.holders[0] >= 0)
            letGo(g.holders[0]);
        for (Dummy &d : dummies)
            if (d.prey == n)
                d.prey = me(), d.zombie.plate = -1, d.mind.lost = 99;
        std::vector<ItemId> things;
        items.eachIn(Place::Worn, uint32_t(n), [&](ItemId id, const Item &) { things.push_back(id); });
        const int level = world.level;
        world.selectLevel(g.storey);
        int k = 0;
        for (ItemId id : things) {
            const float a = 2.4f * float(k), r = .12f + .07f * sqrtf(float(k++)) * 2, x = g.player.x + r * sinf(a), z = g.player.z + r * cosf(a);
            const bool free = world.fits(x, z, .08f, world.limits) && world.clearReach(g.player.x, g.player.z, x, z);
            items.put(id, 0, free ? Place::floor(x, z) : Place::floor(g.player.x, g.player.z));
        }
        world.selectLevel(level);
        g = {};
    }
    // A door or a curtain is like this now. False: it is not one of those, or somebody stands in the way.
    bool set(ObjectId id, unsigned flags, bool checks) {
        if (id >= world.slots())
            return false;
        Fixture o = world.get(id);
        const bool door = o.piece == Door + 1, pane = o.piece == Pane + 1;
        if (!door && !pane)
            return false;
        const unsigned now = pane ? (o.flags & ~unsigned(Opaque)) | (flags & Opaque) : flags & Solid ? doorFlags(o) : unsigned(Cutaway);
        if (now == o.flags)
            return true;
        if (checks && door && (flags & Solid) && (inDoor(o) || blocked(o)))
            return false;
        o.flags = now;
        world.replace(id, o);
        return true;
    }
    bool light(int storey, int room, bool on) {
        if (storey < 0 || storey >= int(rooms.size()) || room < 1 || room >= int(rooms[storey].lamps.size()))
            return false;
        rooms[storey].dirty = rooms[storey].dirty || rooms[storey].lamps[room].on != on;
        rooms[storey].lamps[room].on = on;
        return true;
    }
    void like(ItemId item, bool on) { follows ? did({Deed::Liked, item, on}) : items.favorite(item, on); }
    void stir(const Noise &n) {
        if (const float reach = carries(n.id) * n.power; reach > 1 && stirs.size() < 64)
            stirs.push_back({n.x, n.z, reach, n.look, n.storey});
    }
    // Where number n begins: near the place where the first one does.
    Ground beginning(Ground at, int n) const {
        for (int k = 0; n > 0 && k < 24; k++) {
            const float a = 2.4f * float(n) + 1.1f * float(k), r = .8f + .25f * float(k / 6), x = at.x + r * sinf(a), z = at.z + r * cosf(a);
            if (world.fits(x, z, .3f, world.limits) && world.clearReach(at.x, at.z, x, z) && !world.trace(at.x, at.z, x, z, Solid).id && world.tileAt(int(floorf(x / World::tile)), int(floorf(z / World::tile))))
                return {x, z};
        }
        return at;
    }
    // The player lives again, whole, and the world goes on. For a moment nobody gets hold of it.
    void revive(float x, float z, float aim) {
        health = {}, condition = {}, infection = {};
        release();
        cause = Alive, victim = -1, wish = NoAction, chew = 0;
        start(x, z, aim);
        grace = 4;
    }

    // On the computer of a friend every zombie is a picture of where it was a moment ago: src/session.cpp puts it there
    // before each step. Only the ones that have the player, or that the player has, move here.
    float behind = .1f; // Seconds from doing something to seeing what the other computer makes of it.
    uint8_t freed = 0;  // Guest::freed, of the player.
    struct Ghost {      // One that was struck from here reels at once. Then it becomes the picture again.
        int who;
        float left;
        Dummy dummy;
    };
    std::vector<Ghost> ghosts;
    void haunt(int i, float seconds) {
        ghosts.erase(std::remove_if(ghosts.begin(), ghosts.end(), [&](const Ghost &g) { return g.who == i; }), ghosts.end());
        ghosts.push_back({i, seconds, dummies[i]});
        ghosts.back().dummy.player.resume();
    }
    void reel(int i, const Hurt &blow, Ground from) {
        dummies[i].reel(blow, from.x, from.z);
        haunt(i, behind + .45f);
    }
    void follow() {
        stirs.clear();
        for (size_t i = 0; i < dummies.size(); i++) {
            Dummy &d = dummies[i];
            visit(d.storey);
            d.since += dt;
            const int *at = std::find(holders, holders + clinch::most, int(i));
            const bool mine = at != holders + clinch::most, wants = d.has == me() && uint8_t(freed - d.grab) >= 128;
            if (mine && !wants) { // A friend got it off.
                letGo(int(i)), haunt(int(i), .3f);
            } else if (!mine && wants) {
                const int before = held();
                if (hypotf(d.player.x - player.x, d.player.z - player.z) < 1.5f) // Not when the player was already gone.
                    grabbed(int(i)), d.player.resume();
                if (held() == before)
                    freed = d.grab;
            } else if (mine)
                d.zombie.cling(d.player, player, besides(int(at - holders), me()), &world);
            if (int(i) == victim)
                d.zombie.step(d.player, {player.x, player.z}, &world);
            soundFeet(d, d.stood);
            d.stood[0] = d.player.feet[0].planted, d.stood[1] = d.player.feet[1].planted;
        }
        // The zombie was no longer there to be finished.
        if (victim >= 0 && dummies[victim].taken != me() && player.actionTime > behind + .3f && player.actionTime < behind + .5f)
            player.action = NoAction, dummies[victim].player.grasp = {}, victim = -1;
        for (Ghost &g : ghosts) {
            if ((g.left -= dt) <= 0 || g.who >= int(dummies.size()) || dummies[g.who].look != g.dummy.look || !dummies[g.who].solid() || g.who == victim)
                continue;
            Dummy &d = dummies[g.who];
            visit(g.dummy.storey);
            g.dummy.step({player.x, player.z}, &world);
            if (d.storey == g.dummy.storey && !d.zombie.holding)
                d.player = between(d.player, g.dummy.player, smooth(g.left / .3f), dt);
        }
        ghosts.erase(std::remove_if(ghosts.begin(), ghosts.end(), [](const Ghost &g) { return g.left <= 0; }), ghosts.end());
    }
    // Friends do not stand inside each other, but one always gets past: in a doorway they squeeze through.
    void keepCompany() {
        if (guests.empty() || dead() || held() || victim >= 0)
            return;
        for (const Guest &g : guests) {
            const float dx = player.x - g.player.x, dz = player.z - g.player.z, far = hypotf(dx, dz);
            constexpr float room = .46f;
            if (!g.here || g.storey != world.level || g.player.daze.dead >= 0 || far >= room)
                continue;
            const float push = std::min(1.1f * dt, room - far), a = far > .01f ? atan2f(dx, dz) : float(me());
            const float x = player.x + push * sinf(a), z = player.z + push * cosf(a);
            if (world.fits(x, z, player.stance(&StanceInfo::radius), world.limits))
                player.x = x, player.z = z;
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
    // Some zombie stands in the doorway, or lies there. Or a friend.
    bool blocked(const Fixture &door) const {
        auto in = [&](const Player &b) {
            const Ground p = door.nearest(b.x, b.z);
            return hypotf(p.x - b.x, p.z - b.z) < bodyRadius;
        };
        return std::any_of(dummies.begin(), dummies.end(), [&](const Dummy &d) { return d.undead && in(d.player); }) ||
               std::any_of(guests.begin(), guests.end(), [&](const Guest &g) { return g.here && in(g.player); });
    }
    void interact(ObjectId id) {
        auto o = world.get(id);
        if (o.piece == Door + 1) {
            if (!(o.flags & Solid) && (inDoor(o) || blocked(o)))
                return;
            const bool opening = o.flags & Solid, glass = o.visual & glassDoor, steel = o.visual & fireDoor;
            o.flags = opening ? unsigned(Cutaway) : doorFlags(o);
            noise(glass ? opening ? sound::GlassOpen : sound::GlassClose
                  : steel ? opening ? sound::MetalOpen : sound::MetalClose
                  : opening ? sound::DoorOpen : sound::DoorClose, o.center().x, o.center().z, 1 - .6f * player.posture[Crouching]);
        } else if (o.piece == LiftDoor + 1) {
            follows ? ask(lifts.at(world, id), world.heights[world.level]) : lifts.call(world, id);
            noise(sound::SwitchOn, o.center().x, o.center().z, .7f);
            return;
        } else if (o.piece == Pane + 1) {
            o.flags ^= Opaque; // Curtains change sight only. The fixed pane still blocks passage and reach.
            noise(sound::Curtain, o.center().x, o.center().z);
        } else
            return;
        world.replace(id, o); // Invalidates the shadow mask, keeping the same ID.
        did({Deed::Turned, id});
    }
    // A lift of another computer.
    void ask(int lift, int height) {
        if (lift >= 0)
            did({Deed::Rode, uint32_t(lift), height});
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
        Ground gone{};
        if (const int to = ride(player, world.level, flight, gone); to >= 0) {
            const float lift = player.lift;
            enter(to, {}, gone, lift >= 0 ? flightRise : -flightRise);
            player.lift = lift;
        }
    }
    // The same for any body: its height on the stairs, and the storey where it arrives in this step, or -1. Then gone is how
    // far that one lies from here.
    int ride(Player &body, int storey, ObjectId &flight, Ground &gone, bool crosses = true) const {
        body.lift = 0;
        const ObjectId down = world.down[storey], up = world.up[storey];
        const float lower = down ? flightDepth(world.get(down), body.x, body.z) : -1;
        const float upper = up ? flightDepth(world.get(up), body.x, body.z) : -1;
        if (lower >= 0 && upper >= 0)
            flight = flight == down || flight == up ? flight : lower < .5f ? down : up;
        else
            flight = lower >= 0 ? down : upper >= 0 ? up : 0;
        if (!flight)
            return -1;
        bool going = flight == down;
        const float depth = going ? lower : upper;
        int to = -1;
        // A small dead band prevents roundoff from switching floors while standing on the midpoint.
        if (crosses && (going ? depth > .5001f : depth < .4999f)) {
            const Ground here = world.get(flight).center();
            to = going ? world.below(storey) : world.above(storey);
            flight = going ? world.up[to] : world.down[to];
            const Ground there = world.get(flight).center();
            gone = {there.x - here.x, there.z - here.z};
            going = !going;
        }
        body.lift = flightRise * (going ? -depth : 1 - depth);
        return to;
    }
    // To the same point of the stairs on the other storey.
    void cross(Dummy &d, const Flight &f) {
        if (!f.id)
            return;
        const bool up = d.flight == world.up[d.storey];
        d.player.shift(f.moved.x, f.moved.z);
        d.storey = f.to, d.flight = up ? world.down[f.to] : world.up[f.to];
        d.player.lift += up ? -flightRise : flightRise;
        visit(f.to);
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
                did({Deed::Lit, uint32_t(world.level), room});
            }
        }
        switching = c.light;
        if (c.use && !pressing)
            if (ObjectId target = interaction())
                interact(target);
        pressing = c.use;
        if (c.call)
            if (const int post = caller(); post >= 0)
                follows ? did({Deed::Summoned}) : send(post);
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
        home = world.level;
        if (follows)
            follow();
        else
            live();
        for (int n = 0; n < people(); n++)
            if (n != me() && present(n))
                tend(n);
        visit(home);
        home = -1;
        if (!dead())
            sicken();
        else if (!follows)
            dine(me(), chew);
        keepCompany();
        if (!follows)
            refill();
        climb();
        soundSteps(planted);
        if (!lifts.all.empty()) {
            if (c.lift != Lifts::nowhere && lifts.inside >= 0) {
                if (follows)
                    ask(lifts.inside, c.lift), noise(sound::SwitchOn, .7f);
                else if (lifts.send(world, lifts.inside, c.lift))
                    noise(sound::SwitchOn, .7f);
            }
            const int from = world.level, k = lifts.inside;
            Lifts::Rider riders[Guest::most] = {{world.level, player.x, player.z, player.stance(&StanceInfo::radius)}};
            int count = 1;
            for (const Guest &g : guests)
                if (g.here && count < Guest::most)
                    riders[count++] = {g.storey, g.player.x, g.player.z, g.player.stance(&StanceInfo::radius)};
            const int to = lifts.step(world, riders, count, dt, follows);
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
