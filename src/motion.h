#pragma once
#include "gait.h"
#include "world.h"
struct Player : Gait {
    static constexpr float sideSpeed = 1.5f;
    float x = 0, z = 0, vx = 0, vz = 0, angle = 0, twist = 0, speed = 0, phase = 0, time = 0, move = 0,
          run = 0, travelX = 0, travelZ = 0;
    float turnVelocity = 0, turnLoad = 0, accelX = 0, accelZ = 0;
    void step(float dx, float dz, float aim, bool sprint, const World *world = nullptr) {
        time += dt;
        // Running owns the heading only while there is a movement command.
        bool running = sprint && (dx || dz);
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
        if (fabsf(delta) > pi - .19f && delta * turnVelocity < 0 && fabsf(turnVelocity) > 1.f)
            delta = copysignf(fabsf(delta), turnVelocity);
        float desired = std::clamp(delta * 19.f, -angularLimit, angularLimit);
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
            turnVelocity = rotation / dt;
        }
        angle = wrap(angle + rotation);
        twist += .135f * (std::clamp(delta, -.47f, .47f) - twist);
        if (stationary)
            twist = std::clamp(twist, std::min(0.f, delta - rotation), std::max(0.f, delta - rotation));
        // Sustained turns and big aim changes consume the sprint until alignment returns.
        float strain = std::max(smooth((fabsf(delta) - .36f) / 1.02f),
                                smooth((fabsf(turnVelocity) - 1.45f) / 2.25f));
        turnLoad += (strain - turnLoad) * (strain > turnLoad ? .115f : .044f);
        float facing = dx * sinf(angle) + dz * cosf(angle);
        float top = 1.85f;
        // Sideways: a quick shuffle with a short flight phase. See README for the sources.
        float lateral = smooth((fabsf(dx * cosf(angle) - dz * sinf(angle)) - .72f) / .25f);
        top += lateral * (sideSpeed - top);
        // Brake through reversals and accelerate only as the torso aligns with travel.
        if (running)
            top = 1.75f * smooth((facing + .10f) / .55f) + 2.85f * smooth((facing - .74f) / .24f);
        float scale = top + (std::min(top, 1.37f) - top) * turnLoad;
        float oldX = vx, oldZ = vz;
        float ax = dx * scale - vx, az = dz * scale - vz;
        // Brake before reversing. Lateral acceleration is limited on fast cuts.
        float alignment = (vx * dx + vz * dz) / std::max(.1f, speed);
        bool decelerating = vx * ax + vz * az < 0;
        float acceleration = decelerating ? 10.5f : (speed < 1.85f ? 9.5f : 7.5f);
        if (speed > 1.85f && alignment < .8f && (dx || dz)) {
            float lateral = std::clamp(alignment, 0.f, .8f) / .8f;
            acceleration = 11.f + 3.5f * lateral;
            if (alignment < 0) {
                ax = -vx;
                az = -vz;
            }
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
        if (!dx && !dz && hypotf(vx, vz) < .03f)
            vx = vz = accelX = accelZ = 0;
        x += vx * dt;
        z += vz * dt;
        if (world) {
            world->collide(x, z, vx, vz, radius);
            auto axis = [](float &p, float &v, float lo, float hi) {
                float bounded = std::clamp(p, lo + radius, hi - radius);
                if (p != bounded) {
                    p = bounded;
                    v = 0;
                }
            };
            axis(x, vx, world->limits.x, world->limits.right);
            axis(z, vz, world->limits.z, world->limits.front);
        }
        speed = hypotf(vx, vz);
        float inverse = 1.f / std::max(.5f, speed);
        travelX += .18f * (vx * inverse - travelX);
        travelZ += .18f * (vz * inverse - travelZ);
        move += .11f * (std::min(1.f, speed / (1.3f - .61f * lateral)) - move);
        run += .12f * (std::clamp((speed - 1.85f) / 2.75f, 0.f, 1.f) - run);
        leanX += .075f * ((vx - oldX) * 4 - leanX);
        leanZ += .075f * ((vz - oldZ) * 4 - leanZ);
        constexpr float unit = 1 / bodyScale;
        animate(x * unit, z * unit, vx * unit, vz * unit, angle, speed * unit, run,
                running && facing > .80f);
        phase = cycle * 2 * pi;
    }
};
