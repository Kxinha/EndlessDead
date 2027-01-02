#pragma once
#include "gait.h"
#include "stance.h"
#include "stats.h"
#include "world.h"
struct Player : Gait {
    static constexpr float growth = .25f; // Metres of height per second.
    Stats stats;
    float x = 0, z = 0, vx = 0, vz = 0, angle = 0, twist = 0, speed = 0, phase = 0, time = 0, move = 0,
          run = 0, dash = 0, travelX = 0, travelZ = 0;
    float turnVelocity = 0, turnLoad = 0, accelX = 0, accelZ = 0;
    float posture[Stances] = {1, 0, 0}; // Share of each stance. The sum is 1.
    // The head follows the pointer by itself: turn from the body, and downward tilt.
    static constexpr float neckTurn = 1.2f, neckDrop = .7f, aimHeight = .85f;
    float lookTurn = 0, lookDrop = 0;
    float ready = 0; // Combat stance, from 0 to 1.
    // What the arms carry and how settled they are on it, from 0 to 1. To change weapons the arms let go first.
    int hold = FreeHands, held = 0, other = 0; // How, and the weapon of the main hand and of the other one: the item type plus one.
    bool hits = false; // Something in the hands can give a blow.
    float grip = 0;
    // Weight of the body, only seen in the pose. Each one follows its cause with some delay and overshoot:
    // the trunk leans into an acceleration, the knees give under it and loose arms trail a turn.
    struct Spring {
        float at = 0, rate = 0;
        // Stiffness in radians per second. Damping 1 never overshoots.
        void follow(float goal, float stiffness, float damping) {
            rate += (stiffness * stiffness * (goal - at) - 2 * damping * stiffness * rate) * dt;
            at += rate * dt;
        }
    };
    Spring tiltX, tiltZ, sink, drag;
    // The slack body of a zombie, and what blows do to it: see src/zombie.h. Everything is zero for the living.
    struct Daze {
        float undead = 0, reach = 0, stun = 0; // How much of each, from 0 to 1. Reach raises the arms.
        float feed = 0;                        // On its knees, eating somebody.
        Spring back, roll, twist, neck, neckRoll, buckle; // Radians, positive to the back and to the left.
        float side = 1;                                  // The knee that gives in.
        float dead = -1;                                 // Seconds since it died.
        float kickX = 0, kickZ = 0, kick = 0;            // The last blow: where to, and how hard.
        int zone = 0;
    } daze;
    // A zombie in the hands of someone who finishes it: the move, its time, and where that one stands (src/finish.h).
    struct Grasp {
        int by = NoAction;
        float time = 0, x = 0, z = 0, angle = 0, scale = 1;
    } grasp;
    // Someone in the arms of a zombie, and a zombie that has someone in them: see src/clinch.h. All of it only to be seen.
    struct Clutch {
        float hold = 0;           // How much of it, from 0 to 1.
        float time = 0;           // Seconds, for the swaying.
        float teeth = 0;          // How near the mouth is, from 0 to 1.
        float push = 0;           // The last effort of the one who is held, fading.
        float bite = 9, shove = 9; // Seconds since the last bite, and since it was pushed off.
        float side = 1;           // Of the neck: 1 is the left of the one who is held.
        float over = 0;           // How much taller this one is, as a part of the other.
        bool mouth = false;       // This one is the zombie.
    } clutch;
    float ease = 0; // Standing still for a while, from 0 to 1.
    float effort = 0, breath = 0; // Out of breath after running, from 0 to 1, and the phase of the breathing.
    float lift = 0;  // Height of the feet above the floor, in metres: stairs. Set by the simulation.
    int action = NoAction, asked = NoAction;
    float actionTime = 0;
    // Blows: the hand of the last one, and the moment and the tempo of each hand. With two weapons one starts before the
    // other has come back.
    int arm = 1;
    float stroke[2] = {1, 1}, tempo[2] = {1, 1};
    int path[2] = {}; // SideBlow of each hand, with a weapon in one hand.
    int swing = 0, sameSwing = 0;    // The last blow (Swing in hold.h), and how many in a row were like it.
    unsigned swingDice = 5;
    int punch = Hook;      // The last one: they follow each other, jab, cross and hook.
    float punched = 9;     // Seconds since it.

    // Average of a number of the stance table.
    float stance(float StanceInfo::*value) const {
        float sum = 0;
        for (int i = 0; i < Stances; i++)
            sum += posture[i] * stanceTable[i].*value;
        return sum;
    }
    // Eases the action in and out.
    float actionBlend() const {
        return smooth(std::min(actionTime / .18f, (actionTable[action].seconds - actionTime) / .25f));
    }
    // How much a blow slows the legs, from 0 to 1.
    static float effortOf(float stroke) { return smooth(std::min(stroke / .2f, (1 - stroke) / .3f)); }
    // Within the reach of the neck. When the body does not turn to the pointer, the head gives up on
    // what is behind and eases back to the front, so it never swings from one shoulder to the other.
    void look(float pointer, float reach, float rotation, bool bodyFollows) {
        float away = wrap(pointer - angle), ahead = bodyFollows ? 1.f : 1 - smooth((fabsf(away) - 1.75f) / 1.1f);
        // The mouse points at the plane of the waist, the one that also turns the body.
        float eyes = scale * (1.69f - .42f * (1 - posture[Standing]));
        float drop = reach > 0 ? std::clamp(atan2f(eyes - aimHeight, reach), 0.f, neckDrop) : 0.f;
        if (actionTable[action].whole)
            drop = 0; // The action already bends the neck.
        float turn = std::clamp(away, -neckTurn, neckTurn) * ahead;
        lookTurn = std::clamp(lookTurn - rotation, -neckTurn, neckTurn);
        lookTurn += std::clamp((turn - lookTurn) * (bodyFollows ? .30f : .10f), -.06f, .06f);
        lookDrop += std::clamp((drop * ahead - lookDrop) * .09f, -.03f, .03f);
    }
    // Takes the change of velocity of this step, in m/s.
    void carryWeight(float dvx, float dvz) {
        dvx /= dt;
        dvz /= dt;
        const float push = hypotf(dvx, dvz);
        float brake = std::max(0.f, -(dvx * vx + dvz * vz) / std::max(speed, .3f));
        tiltX.follow(.021f * dvx, 13, .62f);
        tiltZ.follow(.021f * dvz, 13, .62f);
        sink.follow(.0022f * push + .0034f * brake, 15, .55f);
        drag.follow(std::clamp(.034f * yawRate, -.19f, .19f), 11, .5f);
        const bool still = speed < .05f && stepping < 0 && ready < .1f;
        ease = std::clamp(ease + dt * (still ? 1.1f : -4.f), 0.f, 1.f);
        effort = std::clamp(effort + dt * (speed > 2.4f ? .055f + .075f * dash : -.06f), 0.f, 1.f);
        breath = wrap(breath + dt * (2.35f + 2.9f * effort));
    }
    // Moves the body and both feet in the world without any motion, as when a flight of stairs takes the
    // character to the same point seen from the other floor.
    void shift(float dx, float dz) {
        x += dx;
        z += dz;
        for (auto &foot : feet) {
            foot.x += dx / scale;
            foot.z += dz / scale;
            foot.startX += dx / scale;
            foot.startZ += dz / scale;
        }
    }
    // Goes on by itself from a pose that came without what the legs remember (src/bodies.h).
    void resume() {
        lastAngle = angle, turnVelocity = yawRate = accelX = accelZ = 0;
        cycle = phase / (2 * pi) - floorf(phase / (2 * pi));
        hipGoal = lowerYaw, hipGap = hipGapRate = hipRate = 0, hipsInPlace = speed < .15f;
        stepping = -1, fastPivot = braking = false;
        for (StepFoot &foot : feet)
            foot.startX = foot.x, foot.startZ = foot.z, foot.startHeading = foot.heading, foot.landing = foot.pitch, foot.span = .4f;
    }
    bool armed() const { return hits && holdTable[hold].handle && (held || other) && grip == 1; }
    void step(float dx, float dz, float aim, int pace, const World *world = nullptr, Intent intent = {}) {
        time += dt;
        const float pointer = aim;
        for (int j : {0, 1})
            stroke[j] = std::min(stroke[j] + dt * tempo[j], 1.f);
        if (action && (actionTime += dt * (action == Swinging ? tempo[arm] : 1)) >= actionTable[action].seconds)
            action = NoAction;
        // Empty hands hit too. After a pause the series starts again.
        punched = action >= Jab && action <= Hook ? 0 : punched + dt;
        if (intent.action == Swinging && !intent.hold && !hold && grip == 0)
            intent.action = action >= Jab && action <= Hook ? action : punched > .8f || punch == Hook ? int(Jab) : punch + 1;
        const bool same = intent.hold == hold && intent.held == held && intent.other == other;
        const bool busy = grip > 0 && (holdTable[hold].span != 0 || holdTable[hold].hands == 3); // No free hand to wave with.
        // The hands take turns, if both can hit.
        auto strikes = [&](int j) { return holdTable[hold].handle && holdTable[hold].hands >> j & 1 && intent.tempo[j] > 0; };
        const int next = strikes(1 - arm) ? 1 - arm : arm;
        const bool able = intent.action == Swinging ? ready > .6f && grip == 1 && same && strikes(next)
                          : isFinish(intent.action)    ? true
                          : intent.action >= FrontKick ? posture[Standing] > .9f && speed < 2.4f
                          : intent.action >= Jab       ? ready > .6f && grip == 0
                                                       : intent.action != Waving || !busy;
        const bool chained = action == Swinging && intent.action == Swinging && next != arm && actionTime >= swingChain;
        if (intent.action && (!action || chained) && able && (intent.action != asked || actionTable[intent.action].repeats)) {
            action = intent.action;
            actionTime = 0;
            if (action == Swinging) { // By chance, never the same one three times in a row.
                arm = next, stroke[arm] = 0, tempo[arm] = intent.tempo[arm];
                swingDice = swingDice * 1664525u + 1013904223u;
                const int blows = hold == BothHands ? int(ClubBlows) : intent.blows[arm];
                const bool point = blows != ClubBlows;
                int side = int(swingDice >> 31);
                if (hold == TwoWeapons) // Each hand from its own side, or the weapons would meet.
                    side = point && side && (swing != Thrust || sameSwing < 2) ? int(Thrust) : arm ? int(FromLeft) : int(FromRight);
                else if (point)
                    side = (swingDice >> 16) % 3, side = side == swing && sameSwing >= 2 ? (side + 1) % 3 : side;
                else if (sameSwing >= 2)
                    side = swing == FromLeft ? FromRight : FromLeft;
                sameSwing = side == swing ? sameSwing + 1 : 1;
                swing = side;
                // The second blow comes from the other side, but both of a spike stay on their own.
                const bool second = hold == TwoWeapons && blows == SpikeBlows ? swingDice >> 16 & 1 : side != (arm ? FromLeft : FromRight);
                path[arm] = side == Thrust ? int(KnifeThrust) : blows + second;
            }
        }
        if (action == Swinging) {
            if (grip == 0)
                action = NoAction, stroke[0] = stroke[1] = 1; // The weapon left the hands: the blow fades with the grip.
            else
                intent.ready = true; // A blow is always finished.
        }
        if (isFinish(action)) // Standing, and with both hands: what they held goes away for a moment.
            intent.stance = Standing, intent.hold = FreeHands, intent.held = intent.other = 0;
        if (isBare(action)) {
            intent.ready = true;
            if (action <= Hook)
                punch = action;
        }
        asked = intent.action;
        if (actionTable[action].whole) {
            dx = dz = 0;
            aim = angle;
        }
        // The body has the last word on the pace. The combat stance wins over running, so Shift may stay pressed, but
        // not with a weapon that can hit: it runs with it raised, and hits, where it is going. Never in a sprint.
        pace = intent.ready && !(pace == Running && armed()) ? int(Walking) : std::min(pace, stats.fastest);
        bool hurry = pace != Walking;
        if (grip == 0)
            hold = intent.hold, held = intent.held, other = intent.other;
        if (!intent.held)
            held = 0; // Put away or dropped: it is already somewhere else.
        if (!intent.other)
            other = 0;
        hits = intent.tempo[0] > 0 || intent.tempo[1] > 0;
        grip = std::clamp(grip + dt * (hold == intent.hold && held == intent.held && other == intent.other && hold ? 5.f : -5.f), 0.f, 1.f);
        ready += .055f * (intent.ready - ready);
        if (fabsf(intent.ready - ready) < .0005f)
            ready = intent.ready;
        // Running stands up first.
        if (hurry && (dx || dz))
            intent.stance = Standing;
        // A wider stance must fit before the blend starts. Keep moving through a narrow aisle
        // in the current stance and retry as soon as the player reaches open floor.
        float wantedRadius = stanceTable[intent.stance].radius;
        bool roomToChange = !world || wantedRadius <= stance(&StanceInfo::radius) + .0001f ||
                            world->fits(x, z, wantedRadius, world->limits);
        bool settled = roomToChange;
        for (int i = 0; roomToChange && i < Stances; i++) {
            posture[i] += .045f * ((i == intent.stance) - posture[i]);
            settled = settled && fabsf((i == intent.stance) - posture[i]) < .0005f;
        }
        if (settled)
            for (int i = 0; i < Stances; i++)
                posture[i] = i == intent.stance;
        hurry = hurry && posture[Standing] > .75f;
        low = smooth(1 - posture[Standing]);
        limp += std::clamp(stats.limp - limp, -1.5f * dt, 1.5f * dt);
        // Tolerant comparison: 32-bit builds keep extra digits. The last step lands exactly on the target.
        float size = stats.height / modelHeight, gap = size - scale, most = growth / modelHeight * dt;
        if (fabsf(gap) > 1e-6f)
            resize(fabsf(gap) <= most ? size : scale + copysignf(most, gap));
        // Running owns the heading only while there is a movement command.
        bool running = hurry && (dx || dz), sprinting = running && pace == Sprinting;
        const float fast = sprinting ? std::max(stats.sprint, stats.run) : stats.run;
        if (running)
            aim = atan2f(dx, dz);
        float delta = wrap(aim - angle);
        bool stationary = speed < .01f && !dx && !dz;
        if (stationary && stepping < 0 && fabsf(delta) > 2.55f && !fastPivot) {
            fastPivot = true;
            pivotGoal = aim;
        }
        if (!stationary || fabsf(wrap(aim - pivotGoal)) > .32f)
            fastPivot = false;
        if (fastPivot)
            pivotGoal = aim;
        float input = std::max(1.f, hypotf(dx, dz));
        dx /= input;
        dz /= input;
        // Keep the standing pivot. At speed the head leads a turn, followed by
        // the shoulders and hips. Limit angular acceleration as well as speed.
        float mobility = smooth((speed - 1.1f) / 3.5f);
        float angularLimit = 4.68f - 1.03f * smooth(speed / 1.25f) - 1.52f * mobility;
        if (running)
            angularLimit += (6.65f - angularLimit) * (1 - mobility);
        angularLimit -= .35f * dash; // A sprint turns wide.
        if (fabsf(delta) > pi - .19f && delta * turnVelocity < 0 && fabsf(turnVelocity) > 1.f)
            delta = copysignf(fabsf(delta), turnVelocity);
        float desired = std::clamp(delta * 19.f, -angularLimit, angularLimit);
        const float turned = turnVelocity * dt;
        float angularStep = dt * (44.f - 20.f * mobility + (running ? 35.f * (1 - mobility) : 0.f));
        turnVelocity += std::clamp(desired - turnVelocity, -angularStep, angularStep);
        turnVelocity = std::clamp(turnVelocity, -angularLimit, angularLimit);
        float rotation = turnVelocity * dt;
        if (fabsf(rotation) > fabsf(delta) && rotation * delta > 0) {
            rotation = delta;
            turnVelocity = 0;
        }
        if (stationary) {
            rotation = std::clamp(delta * .29f, -.054f, .054f);
            if (rotation * turned < 0) // At once, but not from one side to the other within a step.
                rotation = turned + std::clamp(rotation - turned, -.02f, .02f);
            turnVelocity = rotation / dt;
        }
        angle = wrap(angle + rotation);
        float toTwist = twist + .135f * (std::clamp(delta, -.47f, .47f) - twist);
        if (stationary)
            toTwist = std::clamp(toTwist, std::min(0.f, delta - rotation), std::max(0.f, delta - rotation));
        twist += std::clamp(toTwist - twist, -.065f, .065f); // A pointer that crosses over does not jerk the shoulders.
        look(pointer, intent.reach, rotation, !running && !actionTable[action].whole);
        float facing = dx * sinf(angle) + dz * cosf(angle);
        float alignment = (vx * dx + vz * dz) / std::max(.1f, speed);
        // A runner bends the path through turns of up to about 45 degrees without slowing down.
        float carry = running ? smooth((speed - stats.walk) / std::clamp(.44f * (fast - stats.walk), .1f, 1.2f)) *
                                    smooth((std::min(facing, alignment) - .50f) / .17f)
                              : 0;
        // Sustained turns and big aim changes consume the sprint until alignment returns.
        float strain = std::max(smooth((fabsf(delta) - .36f) / 1.02f),
                                smooth((fabsf(turnVelocity) - 1.45f) / 2.25f));
        strain *= 1 - carry;
        turnLoad += (strain - turnLoad) * (strain > turnLoad ? .115f : .044f);
        float top = stats.walk, share = stance(&StanceInfo::speed);
        if (!running)
            share *= 1 - (1 - readyPace) * ready * posture[Standing]; // Crouching is already slow.
        if (action == Swinging && !running)
            share *= 1 - (1 - swingPace) * std::max(effortOf(stroke[0]), effortOf(stroke[1]));
        if (action >= Jab && action <= Hook)
            share *= punchPace;
        // Sideways: a quick shuffle with a short flight phase. See README for the sources.
        float lateral = smooth((fabsf(dx * cosf(angle) - dz * sinf(angle)) - .72f) / .25f);
        top += lateral * (stats.side - top);
        // Brake through reversals and accelerate only as the torso aligns with travel.
        if (running)
            top = std::min(fast, 1.75f) * smooth((facing + .10f) / .55f) +
                  std::max(0.f, fast - 1.75f) * std::max(carry, smooth((facing - .74f) / .24f));
        top *= share;
        float goal = top + (std::min(top, 1.37f) - top) * turnLoad;
        float oldX = vx, oldZ = vz;
        float ax = dx * goal - vx, az = dz * goal - vz;
        // Brake before reversing. Lateral acceleration is limited on fast cuts.
        bool decelerating = vx * ax + vz * az < 0;
        float acceleration = decelerating ? 10.5f : (speed < 1.85f ? 9.5f : 7.5f);
        if (sprinting && !decelerating && speed > stats.run * .97f)
            acceleration = 4.5f; // The last bit of speed takes longer.
        if (speed > 1.85f && alignment < .8f && (dx || dz)) {
            float lateral = std::clamp(alignment, 0.f, .8f) / .8f;
            acceleration = 11.f + 3.5f * lateral;
            if (alignment < 0) {
                ax = -vx;
                az = -vz;
            }
        }
        // Push sideways only, so the path curves at full speed. Facing well ahead of the travel
        // means a wall is in the way, and there the speed must drop.
        float along = (vx * ax + vz * az) / std::max(.01f, speed * speed);
        if (carry > 0 && along < 0) {
            float keep = carry * (1 - smooth((facing - alignment - .06f) / .14f));
            keep *= 1 - smooth((speed - fast) / .02f); // Slow down after losing top speed.
            ax -= vx * along * keep;
            az -= vz * along * keep;
            acceleration += (14.5f - acceleration) * keep;
        }
        // Muscles build force over a few frames, so acceleration itself is eased.
        float need = hypotf(ax, az), k = std::min(18.f, acceleration / std::max(.001f, need));
        float jerkX = ax * k - accelX, jerkZ = az * k - accelZ;
        float jerk = alignment < 0 && speed > 1.85f ? 300.f : 150.f;
        float ease = std::min(1.f, jerk * dt / std::max(.001f, hypotf(jerkX, jerkZ)));
        accelX += jerkX * ease;
        accelZ += jerkZ * ease;
        vx += accelX * dt;
        vz += accelZ * dt;
        // The eased push lags behind the curve, which would add a little speed.
        float now = hypotf(vx, vz), fastest = std::max(fast, speed);
        if (carry > 0 && now > fastest) {
            vx *= fastest / now;
            vz *= fastest / now;
        }
        if (!dx && !dz && hypotf(vx, vz) < .03f)
            vx = vz = accelX = accelZ = 0;
        const Ground origin{x, z};
        x += vx * dt;
        z += vz * dt;
        if (world) {
            const float radius = stance(&StanceInfo::radius);
            auto axis = [radius](float &p, float &v, float lo, float hi) {
                float bounded = std::clamp(p, lo + radius, hi - radius);
                if (p != bounded) {
                    p = bounded;
                    v = 0;
                }
            };
            // A second contact can push the body back into the first one. Resolve short slides,
            // then reject the step if wedged between two surfaces. Free movement takes one query.
            for (int pass = 0; pass < 3; ++pass) {
                Ground before{x, z};
                world->collide(x, z, vx, vz, radius);
                axis(x, vx, world->limits.x, world->limits.right);
                axis(z, vz, world->limits.z, world->limits.front);
                if ((x == before.x && z == before.z) || world->fits(x, z, radius, world->limits))
                    break;
                if (pass == 2) {
                    x = origin.x;
                    z = origin.z;
                    vx = vz = 0;
                }
            }
        }
        speed = hypotf(vx, vz);
        float inverse = 1.f / std::max(.5f, speed);
        travelX += .18f * (vx * inverse - travelX);
        travelZ += .18f * (vz * inverse - travelZ);
        // The pose depends on speed relative to the legs, not on this character's top speed.
        float stride = speed * (bodyScale / scale);
        move += std::clamp(.11f * (std::min(1.f, stride / (1.3f - .61f * lateral)) - move), -.045f, .045f);
        // The same run and the same sprint serve a slow and a fast character: what counts is how close each one is
        // to its own top speed. Below a jog the legs walk, whatever is asked.
        auto near = [&](float from, float to) { return std::clamp((speed - from) / std::max(to - from, .3f), 0.f, 1.f); };
        const float jog = running ? smooth((stride - 1.75f) / .55f) : 0.f;
        const float shown = std::max(std::clamp((stride - 1.85f) / 2.75f, 0.f, 1.f), jog * near(stats.walk, stats.run));
        run += std::clamp(.12f * (shown - run), -.04f, .04f); // A wall ends the speed at once, not the pose.
        dash += .06f * ((sprinting ? run * near(stats.walk, stats.sprint) : 0.f) - dash);
        // A wall stops the body at once. Its pose must not jump with it: nothing else pushes this hard.
        float pushX = vx - oldX, pushZ = vz - oldZ;
        const float part = std::min(1.f, 15 * dt / std::max(hypotf(pushX, pushZ), .0001f));
        pushX *= part;
        pushZ *= part;
        leanX += .075f * (pushX * 4 - leanX);
        leanZ += .075f * (pushZ * 4 - leanZ);
        float unit = 1 / scale;
        animate(x * unit, z * unit, vx * unit, vz * unit, angle, speed * unit, run, dash,
                running && facing > .80f - .25f * carry);
        phase = cycle * 2 * pi;
        carryWeight(pushX, pushZ);
    }
};
