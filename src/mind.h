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
};
// Of whom they are after. Away: on another storey.
struct Quarry {
    Ground at{};
    float vx = 0, vz = 0;
    bool crouched = false, away = false;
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
    Ground last{};         // Where it believes the prey is.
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
    float again = 0;       // Seconds until the way is looked for again.
    float stuck = 0;       // Seconds without getting anywhere.
    Ground from{};         // Where that began.
    ObjectId door = 0;     // Closed, in front of it.
    float knock = 0;       // Seconds until it bangs again.

    float roll() {
        dice = dice * 1664525u + 1013904223u;
        return float(dice >> 8) / 16777216.f;
    }
    bool hunts() const { return state == Hunting; }
    void go(Ground to) {
        goal = to, settled = planned = false;
    }
    // It knows where somebody is, from now on.
    void find(const Quarry &q) {
        news = news || state != Hunting;
        state = Hunting, notice = 1, lost = 0;
        last = q.at, goX = q.vx, goZ = q.vz;
    }
    // A noise, or somebody who struck it. Sure: it was so near that there is no doubt about the place.
    void hear(Ground at, bool sure = false) {
        if (state == Hunting) {
            if (lost > instinct)
                last = at;
            return;
        }
        const float off = sure ? 0 : 1.2f, a = 2 * pi * roll();
        state = Curious;
        last = {at.x + off * sinf(a), at.z + off * cosf(a)};
        left = doubt;
        go(last);
    }
    // Is it in sight from here? Who crouches is hidden by furniture, by the dark of the distance and by not moving much.
    static bool clear(const World &w, Ground eyes, const Quarry &q) {
        const unsigned mask = q.crouched ? Opaque | Solid : unsigned(Opaque);
        return !w.traceFiltered(eyes.x, eyes.z, q.at.x, q.at.z, mask, 0, [&](const Fixture &o, float, float) {
            return (o.flags & Opaque) || (q.crouched && (o.flags & Solid) && !(o.flags & Glass) && o.rise >= .7f);
        }).id;
    }
    // Eyes and ears. Asked a few times a second, so elapsed is more than a step.
    void look(const World &w, Ground here, float angle, const Quarry &q, float elapsed) {
        const float dx = q.at.x - here.x, dz = q.at.z - here.z, far = hypotf(dx, dz), off = fabsf(wrap(atan2f(dx, dz) - angle));
        const float limit = sight * (q.crouched ? .5f : 1.f) * (off > .85f ? .6f : 1.f) * (state >= Curious ? 1.15f : 1.f);
        sees = !q.away && (far < limit && off < side ? clear(w, here, q) : far < touch * (q.crouched && off > 1.9f ? .55f : 1.f) && clear(w, here, q));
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
        float most = 1;
        for (const Stir &s : stirs) {
            if (s.who == me)
                continue;
            const float far = hypotf(s.x - here.x, s.z - here.z);
            if (far >= s.reach)
                continue;
            const float muffled = w.clearSight(here.x, here.z, s.x, s.z) ? 1 : .6f; // Walls and doors.
            if (const float loud = s.reach * muffled / std::max(far, .3f); loud > most)
                most = loud, loudest = &s;
        }
        // One of its own kind does not take it from what it saw itself.
        if (loudest && !(loudest->who && state == Hunting))
            hear({loudest->x, loudest->z}, most > 4);
    }
    // Decides, once per step. May: there is time in this step to look for a way, which is what costs.
    void think(Paths &paths, const World &w, Ground here, float angle, const Quarry &q, float dt, bool &may) {
        lost = sees ? 0 : lost + dt;
        again -= dt, pause -= dt, knock -= dt, left -= state == Searching ? dt : 0;
        if (state == Hunting) {
            if (sees || (!q.away && lost < instinct)) // It also saw which way it went.
                last = q.at, goX = q.vx, goZ = q.vz;
            if (hypotf(last.x - goal.x, last.z - goal.z) > .3f)
                go(last);
        }
        const bool there = hypotf(goal.x - here.x, goal.z - here.z) < .45f || (planned && next >= way.size());
        if (there && !settled && (state != Hunting || lost > instinct)) {
            settled = true;
            pause = state == Idle ? 2.5f + 5 * roll() : state == Hunting ? .5f + .5f * roll() : .8f + 1.2f * roll();
            face = angle + (roll() - .5f) * 3;
        }
        if (settled && pause <= 0) {
            if (state == Hunting || state == Curious)
                left = state == Hunting ? patience : doubt, state = Searching;
            if (state == Searching && left <= 0)
                state = Idle, notice = 0;
            if (may) { // Where it went to first, and then all around.
                may = false;
                const bool fresh = state == Searching && left > .6f * patience && hypotf(goX, goZ) > .3f;
                state == Searching ? roam(paths, last, 4.5f, atan2f(goX, goZ), fresh ? .9f : pi, here) : roam(paths, here, 4, angle, 2.6f, here);
            }
        }
        // The way again, when the goal moves and when a door changes it.
        if (!settled && may && again <= 0 && (!planned || version != w.version() || again < -2)) {
            may = false, planned = true, version = w.version();
            again = .35f + .2f * roll();
            if (!paths.find(here, goal, state != Idle, way))
                settled = true, pause = 1;
            next = 0;
        }
        while (next < way.size() && hypotf(way[next].x - here.x, way[next].z - here.z) < (next + 1 < way.size() ? .2f : .3f))
            next++;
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
        if (state != Idle && !settled && next < way.size()) {
            const float dx = way[next].x - here.x, dz = way[next].z - here.z, far = std::max(hypotf(dx, dz), .001f), arm = std::min(far + .3f, .75f);
            const Hit hit = w.trace(here.x, here.z, here.x + dx / far * arm, here.z + dz / far * arm, Solid);
            if (hit.id && w.get(hit.id).piece == Door + 1)
                door = hit.id;
        }
    }
    Ground via() const { return next < way.size() ? way[next] : goal; }

  private:
    unsigned version = 0;
    bool planned = false;
    // Somewhere near a place, that can be reached without breaking a door.
    void roam(Paths &paths, Ground center, float wide, float to, float spread, Ground here) {
        for (int tries = 0; tries < 6; tries++) {
            const float a = to + (2 * roll() - 1) * spread, r = wide * (.3f + .7f * roll());
            const Ground p{center.x + r * sinf(a), center.z + r * cosf(a)};
            if (paths.at(p.x, p.z) != Paths::Free)
                continue;
            go(p);
            return;
        }
        pause = .5f;
    }
};
