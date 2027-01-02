#pragma once
#include "paths.h"
#include "sounds.h"

// What a zombie knows: it sees, hears, remembers for a while, searches and gives up. It only decides where to go. How it
// walks and attacks is in src/zombie.h, and who asks is src/simulation.h. No Raylib.

// How far a noise is heard by them, in metres, when it is made with full power. Zero: nobody cares.
constexpr float carries(sound::Id id) {
    switch (id) {
    case sound::StepCarpet: case sound::RunCarpet: return 6;
    case sound::StepGrass: case sound::RunGrass: case sound::StepDirt: case sound::RunDirt: return 8;
    case sound::StepGravel: case sound::RunGravel: case sound::StepMetal: case sound::RunMetal: return 12;
    case sound::HitMetal: case sound::HitGlass: return 13;
    case sound::HitWall: case sound::HitWood: case sound::MetalOpen: case sound::MetalClose: return 10;
    case sound::HitThud: case sound::Fall: case sound::Bone: case sound::LiftBell: return 7;
    case sound::DoorOpen: case sound::DoorClose: case sound::GlassOpen: case sound::GlassClose: case sound::LiftOpen: case sound::LiftClose: return 8;
    case sound::SwingLight: case sound::SwingHeavy: case sound::SwingBlade: case sound::Cloth: case sound::SwitchOn: case sound::SwitchOff: return 2.5f;
    case sound::Curtain: case sound::Zip: return 3;
    case sound::Shout: return 16;
    case sound::Cough: return 9;
    case sound::Pain: case sound::Dying: case sound::Bite: return 8;
    case sound::Effort: return 4;
    case sound::Hurt: case sound::Death: return 5;
    case sound::Groan: return 9; // Only of one that is after somebody. The others groan all the time.
    case sound::Choke: case sound::Chew: return 3;
    default: break;
    }
    return id <= sound::RunMetal ? 10 : id >= sound::HitBlunt && id <= sound::HitStab ? 8 : id >= sound::GutStab && id <= sound::NeckSnap ? 4
           : id < sound::UiMove ? 4 : 0;
}
// Something that can be heard in this step, and which zombie made it, by Dummy::look.
struct Stir {
    float x, z, reach;
    unsigned who = 0;
    int on = 0; // Storey.
};
// Of whom they are after, as one of them could know it. On a flight of stairs it belongs to the storeys of both ends
// (Simulation::quarry). Away: on another storey.
struct Quarry {
    Ground at{};
    float vx = 0, vz = 0;
    bool crouched = false, away = false;
    int on = 0;          // Storey.
    ObjectId flight = 0; // The stairs it is on, as seen from the storey of the one that asks.
};

struct Mind {
    enum State : uint8_t { Idle, Curious, Hunting, Searching };
    static constexpr float sight = 13, side = 1.4f; // Metres, and radians to each side of where it looks.
    static constexpr float touch = 1.05f;           // This close it notices without looking.
    static constexpr float instinct = .8f;          // Seconds it still knows, after the last sight.
    static constexpr float patience = 15, doubt = 7; // Seconds of search: of somebody seen, and of a noise.
    State state = Idle;
    float notice = 0;      // How sure it is of what it sees, from 0 to 1.
    bool sees = false;     // Now.
    float lost = 99;       // Seconds since it saw.
    int on = 0;            // Its own storey, and the stairs it is on: the simulation says.
    ObjectId flight = 0;
    Ground last{};         // Where it believes the prey is.
    int where = 0;         // On which storey.
    float goX = 0, goZ = 0; // Where the prey was going.
    float left = 0;        // Seconds of search left.
    bool settled = true;   // It got where it was going, and stands there.
    float pause = 1;       // Seconds until it goes on.
    float face = 0;        // Where it looks meanwhile.
    bool news = false;     // It has just found somebody: it groans, and the others hear.
    unsigned dice = 1;

    // The way: where to put the feet now, and whether anything is in between.
    std::vector<Ground> way;
    size_t next = 0;
    Ground goal{};
    int goalOn = 0;        // Storey of the goal.
    Ground seen[6]{};      // Where it already searched, the last ones.
    int visits = 0;
    float again = 0;       // Seconds until the way is looked for again.
    float glance = 0;      // Seconds until it looks for a shortcut.
    float patient = 0;     // Seconds it has waited behind another one. Below zero, it pushes on.
    float stuck = 0;       // Seconds without getting anywhere.
    Ground from{};         // Where that began.
    ObjectId door = 0;     // Closed, in front of it.
    float knock = 0;       // Seconds until it bangs again.

    float roll() {
        dice = dice * 1664525u + 1013904223u;
        return float(dice >> 8) / 16777216.f;
    }
    bool hunts() const { return state == Hunting; }
    void go(Ground to, int storey) {
        goal = to, goalOn = storey, settled = planned = false;
    }
    // It knows where somebody is, from now on.
    void find(const Quarry &q) {
        news = news || state != Hunting;
        state = Hunting, notice = 1, lost = 0;
        last = q.at, where = q.on, goX = q.vx, goZ = q.vz;
    }
    // A noise, or somebody who struck it. Sure: it was so near that there is no doubt about the place.
    void hear(Ground at, int storey, bool sure = false) {
        if (state == Hunting) {
            if (lost > instinct)
                last = at, where = storey;
            return;
        }
        const float off = sure ? 0 : 1.2f, a = 2 * pi * roll();
        state = Curious;
        last = {at.x + off * sinf(a), at.z + off * cosf(a)};
        where = storey, left = doubt, visits = 0;
        go(last, where);
    }
    // Is it in sight from here? Who crouches is hidden by furniture, by the dark of the distance and by not moving much.
    static bool clear(const World &w, Ground eyes, const Quarry &q) {
        const unsigned mask = q.crouched ? Opaque | Solid : unsigned(Opaque);
        return !w.traceFiltered(eyes.x, eyes.z, q.at.x, q.at.z, mask, 0, [&](const Fixture &o, float, float) {
            return (o.flags & Opaque) || (q.crouched && (o.flags & Solid) && !(o.flags & Glass) && o.rise >= .7f);
        }).id;
    }
    // How far it sees somebody who is this far off to a side.
    float reach(const Quarry &q, float off) const { return sight * (q.crouched ? .5f : 1.f) * (off > .85f ? .6f : 1.f) * (state >= Curious ? 1.15f : 1.f); }
    bool spots(const World &w, Ground here, float angle, const Quarry &q) const {
        const float dx = q.at.x - here.x, dz = q.at.z - here.z, far = hypotf(dx, dz), off = fabsf(wrap(atan2f(dx, dz) - angle));
        return !q.away && (far < reach(q, off) && off < side ? clear(w, here, q) : far < touch * (q.crouched && off > 1.9f ? .55f : 1.f) && clear(w, here, q));
    }
    // Eyes and ears. Asked a few times a second, so elapsed is more than a step.
    void look(const World &w, Ground here, float angle, const Quarry &q, float elapsed) {
        const float dx = q.at.x - here.x, dz = q.at.z - here.z, far = hypotf(dx, dz), off = fabsf(wrap(atan2f(dx, dz) - angle)), limit = reach(q, off);
        sees = spots(w, here, angle, q);
        if (!sees) {
            notice = std::max(0.f, notice - .3f * elapsed);
            return;
        }
        // At once when near. From far, a moment that the prey may use.
        const float slow = (.18f + 1.5f * powf(far / limit, 1.5f)) * (state >= Curious ? .45f : 1.f);
        notice = std::min(1.f, notice + elapsed / slow);
        if (state == Hunting || notice >= 1)
            find(q);
        else if (state == Idle) // It turns to what moved.
            face = atan2f(dx, dz), settled = true, pause = std::max(pause, .5f);
    }
    void listen(const World &w, Ground here, unsigned me, const std::vector<Stir> &stirs) {
        const Stir *loudest = nullptr;
        const Flight ends[] = {flightFrom(w, on, true), flightFrom(w, on, false)};
        float most = 1;
        for (const Stir &s : stirs) {
            if (s.who == me)
                continue;
            Ground at{s.x, s.z};
            const Flight *through = nullptr; // It comes down the stairs, or through the floor.
            for (const Flight &f : ends)
                if (s.on != on && f.to == s.on)
                    through = &f, at = {s.x - f.moved.x, s.z - f.moved.z};
            if (s.on != on && !through)
                continue;
            const float far = hypotf(at.x - here.x, at.z - here.z) + (through ? 2.f : 0.f);
            if (far >= s.reach)
                continue;
            const float muffled = !through && w.clearSight(here.x, here.z, s.x, s.z) ? 1 : .6f; // Walls and doors.
            if (const float loud = s.reach * muffled / std::max(far, .3f); loud > most)
                most = loud, loudest = &s;
        }
        // One of its own kind does not take it from what it saw itself.
        if (loudest && !(loudest->who && state == Hunting))
            hear({loudest->x, loudest->z}, loudest->on, most > 4);
    }
    // Decides, once per step. May: there is time in this step to look for a way, which is what costs.
    void think(Paths &paths, const World &w, Ground here, float angle, const Quarry &q, float dt, bool &may) {
        lost = sees ? 0 : lost + dt;
        again -= dt, pause -= dt, knock -= dt, left -= state == Searching ? dt : 0;
        if (state == Hunting) {
            if (sees || lost < instinct) // It also saw which way it went, up or down the stairs too.
                last = q.at, where = q.on, goX = q.vx, goZ = q.vz;
            if (hypotf(last.x - goal.x, last.z - goal.z) > .3f || goalOn != where)
                go(last, where);
        }
        stairs(w, here, q);
        const bool walks = !flight && !mounts;
        const bool there = !leads && walks && (hypotf(goal.x - here.x, goal.z - here.z) < .45f || (planned && next >= way.size()));
        if (there && !settled && (state != Hunting || lost > instinct)) {
            settled = true;
            pause = state == Idle ? 2.5f + 5 * roll() : state == Hunting ? .5f + .5f * roll() : .8f + 1.2f * roll();
            face = angle + (roll() - .5f) * 3;
        }
        if (settled && pause <= 0) {
            if (state == Hunting || state == Curious)
                left = state == Hunting ? patience : doubt, state = Searching, visits = 0;
            if (state == Searching && left <= 0)
                state = Idle, notice = 0;
            if (may) { // Where it went to first, and then all around.
                may = false;
                const bool fresh = state == Searching && left > .6f * patience && hypotf(goX, goZ) > .3f;
                const float wide = 4 + 4 * (1 - left / patience); // Further and further from there.
                state == Searching ? roam(paths, w, where == on ? last : here, wide, atan2f(goX, goZ), fresh ? .9f : pi, here) : roam(paths, w, here, 4, angle, 2.6f, here);
            }
        }
        // The way again, when the goal moves and when a door changes it.
        if (!settled && walks && may && again <= 0 && (!planned || version != w.version() || again < -2)) {
            may = false, planned = true, version = w.version();
            again = .35f + .2f * roll();
            if (!paths.find(here, target, state != Idle, way))
                settled = true, pause = 1;
            next = 0;
        }
        while (next < way.size() && hypotf(way[next].x - here.x, way[next].z - here.z) < (next + 1 < way.size() ? .2f : .3f))
            next++;
        // It does not touch every corner: it turns to the one after it as soon as that one is free to reach.
        if ((glance -= dt) <= 0) {
            glance = .12f;
            if (next + 1 < way.size() && paths.straight(here, way[next + 1], .15f))
                next++;
        }
        // Against something for a while: another way, or somewhere else.
        stuck += dt;
        if (settled || door || hypotf(here.x - from.x, here.z - from.z) > .2f)
            from = here, stuck = 0;
        else if (stuck > 1.6f) {
            stuck = 0, planned = false, again = 0;
            if (state != Hunting)
                settled = true, pause = .4f;
        }
        // A closed door right in front of it.
        door = 0;
        if (state != Idle && !settled && walks && next < way.size()) {
            const float dx = way[next].x - here.x, dz = way[next].z - here.z, far = std::max(hypotf(dx, dz), .001f), arm = std::min(far + .3f, .75f);
            const Hit hit = w.trace(here.x, here.z, here.x + dx / far * arm, here.z + dz / far * arm, Solid);
            if (hit.id && w.get(hit.id).piece == Door + 1)
                door = hit.id;
        }
    }
    // Metres still to walk.
    float remains(Ground here) const {
        if (flight || mounts)
            return 0;
        float sum = 0;
        for (size_t i = next; i < way.size(); i++)
            sum += hypotf(way[i].x - here.x, way[i].z - here.z), here = way[i];
        return sum;
    }
    Ground via() const { return flight || mounts ? climbs : next < way.size() ? way[next] : target; }

  private:
    unsigned version = 0;
    bool planned = false;
    bool leads = false;    // It needs the stairs first, and it is right before them.
    bool mounts = false;
    Ground target{};       // Where its feet go on this storey: the goal, or the foot of the stairs.
    Ground climbs{};       // And where to on the stairs.
    // The part of the way that goes up or down: to the storey of the goal, or after somebody who stands on the stairs.
    void stairs(const World &w, Ground here, const Quarry &q) {
        const bool chases = state == Hunting && q.flight && lost < instinct;
        const Flight f = goalOn != on ? flightTo(w, on, goalOn) : chases ? flightFrom(w, on, q.flight == w.up[on]) : Flight{};
        leads = f.id;
        if (flight) {
            const Flight mine = flightFrom(w, on, flight == w.up[on]);
            mounts = false;
            climbs = chases && q.flight == flight ? q.at : f.id == flight ? f.inner : mine.entry;
            planned = false;
            return;
        }
        if (goalOn != on && !f.id) // No stairs lead there.
            goal = here, goalOn = on, settled = false;
        const Ground to = f.id ? f.entry : goal;
        if (hypotf(to.x - target.x, to.z - target.z) > .3f)
            planned = false;
        target = to;
        // Once at the foot of the stairs, onto them. In between it may be pushed a little.
        mounts = f.id && !settled && hypotf(f.entry.x - here.x, f.entry.z - here.z) < (mounts ? .7f : .35f);
        if (mounts)
            climbs = f.inner;
    }
    // Somewhere near a place. In a search, best where it has not been yet and what it does not see from here.
    void roam(Paths &paths, const World &w, Ground center, float wide, float to, float spread, Ground here) {
        Ground best{};
        float most = -1;
        for (int tries = 0; tries < 10; tries++) {
            const float a = to + (2 * roll() - 1) * spread, r = wide * (.3f + .7f * roll());
            const Ground p{center.x + r * sinf(a), center.z + r * cosf(a)};
            if (!paths.open(p.x, p.z))
                continue;
            float worth = 3;
            if (state == Searching) {
                for (int i = 0; i < std::min(visits, 6); i++)
                    worth = std::min(worth, hypotf(p.x - seen[i].x, p.z - seen[i].z));
                worth += w.clearSight(here.x, here.z, p.x, p.z) ? 0 : 1.5f;
            }
            if (worth > most)
                most = worth, best = p;
            if (state != Searching)
                break;
        }
        if (most < 0) {
            pause = .5f;
            return;
        }
        seen[visits++ % 6] = best;
        go(best, on);
    }
};
