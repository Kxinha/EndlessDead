#pragma once
#include "stance.h"
#include <algorithm>
#include <cmath>
constexpr float radius = stanceTable[Standing].radius, dt = 1.f / 120, pi = 3.14159265f;
// Body and gait are authored for a figure 1.79 m tall when standing. Everything in Gait,
// including foot positions, uses those body units: world metres divided by Gait::scale.
constexpr float modelHeight = 1.79f;
constexpr float bodyScale = 1.75f / modelHeight; // The default character.
inline float wrap(float a) { return std::remainder(a, 2 * pi); }
inline float smooth(float t) {
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3 - 2 * t);
}
// Nine authored samples from toe-off to landing. Cubic tangents match at keys.
inline float swingKey(float progress, const float (&key)[9]) {
    float frame = progress * 8;
    int i = std::min(7, int(frame));
    float t = frame - i, a = key[i], b = key[i + 1];
    float u = i ? .5f * (b - key[i - 1]) : 0;
    float v = i < 7 ? .5f * (key[i + 2] - a) : 0;
    return a + (b - a) * smooth(t) + t * (1 - t) * ((1 - t) * u - t * v);
}
// The ankle moves forward as the foot pitches about the ball or the heel.
inline float ankleShift(float pitch) {
    return (pitch > 0 ? .115f : -.065f) * (1 - cosf(pitch)) + .084f * sinf(pitch);
}
struct StepFoot {
    float x, z = 0, heading = 0, lift = 0, pitch = 0;
    bool planted = true;
    float landing = 0;
    float startX = 0, startZ = 0, startHeading = 0, progress = 0, span = 1;
    void release() {
        startX = x;
        startZ = z;
        startHeading = heading;
        progress = 0;
        planted = false;
    }
};
struct Gait {
    StepFoot feet[2] = {{-.098f}, {.098f}};
    float scale = bodyScale; // Change it with resize only.
    float cycle = 0, leanX = 0, leanZ = 0;
    float lowerYaw = 0, pivotWeight = 0, pivotFrom = 0, pivotTo = 0;
    float pivotTime = 0, yawRate = 0, lastAngle = 0;
    int stepping = -1;
    bool braking = false, fastPivot = false;
    float pivotGoal = 0;
    float hipGoal = 0, hipGap = 0, hipGapRate = 0, hipRate = 0; // Of the pelvis, see face.
    bool hipsInPlace = true;
    float hipTurn = 0; // Pelvis and legs relative to the aim, see animate.
    float limp = 0; // Follows Stats::limp.
    float low = 0;  // Share of the crouch, set by Player::step.
    float launch = 0, sprintTime = 0, sprintBlend = 0;

    // Keeps both feet where they are in the world.
    void resize(float to) {
        for (auto &foot : feet)
            for (auto key : {&StepFoot::x, &StepFoot::z, &StepFoot::startX, &StepFoot::startZ})
                foot.*key *= scale / to;
        scale = to;
    }
    // The pelvis turns with the aim while walking and stays between the feet in place. When it passes from one to the
    // other in the middle of a turn they are far apart: it keeps its speed and gets there in about .2 s, without a jump.
    // The rate is that of the goal.
    void face(float goal, float rate, bool inPlace) {
        if (inPlace != hipsInPlace || fabsf(wrap(goal - hipGoal)) > .12f) {
            hipGapRate = hipRate - rate;
            hipGap = wrap(lowerYaw - goal) + rate * dt;
        }
        hipsInPlace = inPlace, hipGoal = goal;
        hipGapRate -= (hipGap * 24 + hipGapRate * 2) * 24 * dt;
        hipGap += hipGapRate * dt;
        const float to = wrap(goal + hipGap);
        hipRate = wrap(to - lowerYaw) / dt;
        lowerYaw = to;
    }
    void settle() {
        const float left = feet[0].heading + .065f;
        face(wrap(left + .5f * wrap(feet[1].heading - .065f - left)), 0, true);
    }
    // In place, small aim changes belong to the upper body. A larger turn
    // repositions one foot at a time around the centre of the stance.
    void pivot(float x, float z, float angle) {
        if (stepping < 0) {
            // What the chest still has to turn. The feet go around the same way, even if the other one is shorter for them.
            float ahead = fastPivot ? wrap(pivotGoal - angle) : 0;
            if (fabsf(ahead) > pi - .08f)
                ahead = copysignf(fabsf(ahead), yawRate);
            float worst = 0;
            for (int j = 0; j < 2; j++) {
                auto &foot = feet[j];
                float sign = j ? 1.f : -1.f;
                float error = ahead + wrap(angle - (foot.heading - sign * .065f));
                float distance = hypotf(foot.x - x - sign * .098f * cosf(angle),
                                        foot.z - z + sign * .098f * sinf(angle));
                float score =
                    fabsf(error) + (!fastPivot && (braking || distance > .065f) ? distance * 6 : 0);
                float threshold = fastPivot ? .04f : (braking ? .055f : .52f);
                if (score > threshold && score > worst) {
                    worst = score;
                    stepping = j;
                }
            }
            if (stepping < 0) {
                fastPivot = false;
                braking = false;
                pivotWeight *= .83f;
                settle();
                return;
            }
            auto &foot = feet[stepping];
            foot.release();
            pivotFrom = foot.heading - (stepping ? 1.f : -1.f) * .065f;
            if (fabsf(yawRate) > .6f)
                braking = false;
            pivotTime = braking ? .19f
                                : .30f - .075f * smooth(fabsf(yawRate) / 4.6f) -
                                      .045f * smooth((fabsf(yawRate) - 4.6f) / 1.7f);
            pivotTo = pivotFrom +
                      std::clamp(wrap(angle - pivotFrom) + yawRate * pivotTime * .63f, -2.35f, 2.35f);
            if (fastPivot) {
                // Alternate support, limiting the angle between the two feet.
                pivotTime = 15 * dt;
                float other = feet[1 - stepping].heading + (stepping ? .065f : -.065f);
                float remaining = ahead + wrap(angle - other);
                float landing = other + std::clamp(remaining, -1.25f, 1.25f);
                pivotTo = pivotFrom + wrap(landing - pivotFrom);
            }
        }
        auto &foot = feet[stepping];
        float sign = stepping ? 1.f : -1.f;
        foot.progress = std::min(1.f, foot.progress + dt / pivotTime);
        float t = foot.progress, u = smooth(t);
        // Predict the landing early, then commit so a mouse reversal cannot snap the leg.
        if (!fastPivot && t < .65f) {
            float aim = angle + yawRate * pivotTime * (.75f - t);
            float adjust = std::clamp(wrap(aim - pivotTo), -.045f, .045f);
            pivotTo = pivotFrom + std::clamp(pivotTo - pivotFrom + adjust, -2.35f, 2.35f);
        }
        float a = pivotFrom + (pivotTo - pivotFrom) * u;
        float wave = sinf(pi * t);
        float radius = .098f + .006f * wave * wave;
        foot.x =
            x + sign * radius * cosf(a) + (1 - u) * (foot.startX - x - sign * .098f * cosf(pivotFrom));
        foot.z =
            z - sign * radius * sinf(a) + (1 - u) * (foot.startZ - z + sign * .098f * sinf(pivotFrom));
        foot.heading = a + sign * .065f;
        foot.lift = .018f * wave * wave;
        pivotWeight += .14f * (-sign * wave - pivotWeight);
        settle();
        if (t >= 1) {
            foot.planted = true;
            foot.lift = 0;
            stepping = -1;
        }
    }
    void animate(float x, float z, float vx, float vz, float angle, float speed, float run, float dash,
                 bool sprint) {
        yawRate += .12f * (wrap(angle - lastAngle) / dt - yawRate);
        lastAngle = angle;
        float inv = 1 / std::max(speed, .1f);
        // On a diagonal the pelvis turns toward the travel line while the chest keeps the
        // aim, so the legs swing forward (or straight back) instead of crossing.
        float aimed = (vx * sinf(angle) + vz * cosf(angle)) * inv;
        float sideways = (vx * cosf(angle) - vz * sinf(angle)) * inv;
        const float turning = std::clamp(1.1f * aimed * sideways - hipTurn, -.035f, .035f) * .6f;
        hipTurn += turning;
        angle += hipTurn;
        float fx = sinf(angle), fz = cosf(angle);
        float along = (vx * fx + vz * fz) * inv, across = (vx * fz - vz * fx) * inv;
        float strafe = fabsf(across);
        // Shorter, quicker support steps when retreating. Ease the cadence
        // during a braking turn rather than cycling at full walking speed.
        float retreat = std::max(0.f, -along);
        float hz = (1.25f + .48f * run + .19f * strafe + .16f * retreat) *
                   (.76f + .24f * smooth(speed / 1.75f));
        // Human cadence rises little with speed, mostly the flight phase grows. The body
        // passes over each planted foot for about .83 m, which sets the support time.
        float ahead = smooth((along - .45f) / .45f);
        float natural = (1.18f + .32f * run + .10f * dash) * (.78f + .22f * smooth(speed / 1.75f));
        // Beyond the default sprint, also when short legs make it relatively faster, steps get quicker too.
        natural *= 1 + .5f * std::max(0.f, speed / 4.71f - 1);
        hz += ahead * (natural - hz);
        // A steep diagonal opens the legs sideways too, so it takes shorter, quicker steps.
        float oblique = smooth((strafe - .25f) / .35f);
        hz *= 1 + .15f * oblique;
        float shuffle = smooth((strafe - .72f) / .25f);
        float stance = .535f - .265f * run - .08f * strafe - .045f * retreat;
        stance += ahead * (std::min(.60f, (.845f - .005f * run) * (1 - .30f * oblique) * hz / std::max(speed, .1f)) - stance);
        float quick = smooth((speed - .80f) / 1.25f);
        hz += shuffle * (1.75f + .70f * quick - hz);
        stance += shuffle * (.50f - .185f * quick - stance);
        // Crouched, folded knees allow long steps: slow, with most of the time on both feet.
        hz *= 1 - .27f * low;
        stance += low * std::max(0.f, .60f - .05f * shuffle - stance);
        // Everything in the swing of a leg hurries together with the steps.
        const float brisk = std::max(1.f, hz / 1.5f);
        float straight = run * smooth((along - .72f) / .25f);
        float width = .098f + .034f * strafe - .041f * straight;
        bool traveling = speed > .15f;
        // Sprint intent precedes the velocity blend. Keep the first recovery compact
        // even when Shift is pressed in the middle of a walking step.
        sprintTime = sprint && traveling ? std::min(.65f, sprintTime + dt) : 0.f;
        float intent = smooth(sprintTime / .075f) * (1 - smooth((sprintTime - .20f) / .42f));
        sprintBlend = std::max(intent, sprintBlend - dt / .12f);
        float start = sprintBlend * std::max(0.f, along);
        // A standing start begins at mid-support with both feet under the body.
        if (traveling && launch == 0 && feet[0].planted && feet[1].planted)
            cycle = shuffle > .5f ? (across > 0 ? 0.f : .5f) : (cycle >= .5f ? .76f : .26f);
        launch = std::clamp(launch + dt * (traveling ? 1.65f : -4.f), 0.f, 1.f);
        if (!traveling && (stepping >= 0 || (feet[0].planted && feet[1].planted))) {
            for (auto &foot : feet)
                foot.pitch *= .90f;
            pivot(x, z, angle);
            return;
        }
        stepping = -1;
        pivotWeight *= .83f;
        braking = true;
        face(wrap(angle), yawRate + turning / dt, false);
        if (traveling) {
            // The injured leg leaves the ground sooner and the other one stays longer.
            cycle += hz * (1 - .38f * limp * sinf(2 * pi * cycle)) * dt;
            cycle -= floorf(cycle);
        }
        for (int j = 0; j < 2; j++) {
            auto &foot = feet[j];
            float sign = j ? 1.f : -1.f;
            float phase = cycle + (j ? .5f : 0.f);
            if (phase >= 1)
                phase -= 1;
            float baseX = x + fz * width * sign, baseZ = z - fx * width * sign;
            float distance = hypotf(foot.x - baseX, foot.z - baseZ);
            float heading = angle + sign * .065f + across * along * .62f;
            heading += shuffle * (.21f * across + sign * .13f);
            float error = fabsf(wrap(heading - foot.heading));
            bool settle = !traveling;
            // Shorter first contact needs an earlier push-off from the trailing leg.
            float behind = (x - foot.x) * fx + (z - foot.z) * fz;
            float push = start * smooth((behind - .15f) / .17f);
            // A turning foot must leave the ground before it pulls the pelvis down.
            float trail = ((x - foot.x) * vx + (z - foot.z) * vz) * inv;
            float turn = smooth(fabsf(yawRate) / 2.8f);
            float full = ahead * smooth(launch) * (1 - turn);
            float release = .355f + .055f * run - .055f * turn + .20f * full;
            if (trail > 0)
                push = std::max(push, smooth((distance - release + .095f) / .095f));
            if (foot.planted) {

                if (!(traveling && (speed > 2.05f - 1.05f * shuffle || feet[1 - j].planted) &&
                      (phase >= stance || push > .92f || distance > .295f + .175f * smooth(launch) + .15f * full ||
                       error > 1.05f))) {
                    // Roll from heel to sole and raise the heel just before toe-off.
                    float support = std::max(push, std::min(1.f, phase / stance));
                    float strike = .13f + ahead * (.095f - .025f * run);
                    float flat = .13f * (1 - smooth(support * 3.8f)), rise = smooth((support - .62f) / .38f);
                    float rolled = along * (.31f * rise - flat);
                    // Heel rocker, flat sole, then the heel peels off around the ball.
                    float peel = std::max(0.f, (support - .50f) / .50f);
                    float human = (1.02f - .05f * run - .55f * low) * peel * peel -
                                  strike * (1 - .55f * low) * (1 - smooth(support * (8.f - 3.f * run)));
                    float pitch = traveling ? rolled + ahead * (human - rolled) : foot.pitch * .74f;
                    pitch += shuffle * (.086f + .104f * quick) * smooth((support - .58f) / .42f);
                    // A foot held past its turn lowers the heel instead of dropping it.
                    float roll = .06f + .08f * run;
                    foot.pitch += std::clamp(pitch - foot.pitch, -roll, roll);
                    continue;
                }
                foot.landing = foot.pitch;
                foot.release();
                foot.span = std::max(.2f, 1 - phase);
            }
            // Foot contact is stored in world space. During recovery, predict the next
            // heel strike and ease toward it, with a shorter step for a sideways shuffle.
            float duration = settle ? .145f : foot.span / (hz * (1 - sign * .24f * limp));
            // When slowing down, bring the swinging foot down before the
            // support leg reaches full extension.
            const auto &support = feet[1 - j];
            float load = hypotf(support.x - x + fz * width * sign, support.z - z - fx * width * sign);
            float catchUp = support.planted && turn > .1f
                                ? smooth((load - .19f) / .15f) * (1 - smooth((speed - 1.85f) / .9f))
                                : 0;
            foot.progress = std::min(1.f, foot.progress + dt / duration * (1 + 2.1f * catchUp));
            if (traveling && foot.progress > .94f && phase > .9f && catchUp < .1f)
                foot.progress = std::min(.999f, foot.progress);
            if (traveling && phase < .03f && foot.progress > .8f)
                foot.progress = 1;
            float t = foot.progress, u = smooth(t), wave = sinf(pi * t);

            float reach = std::min(.425f, speed * stance / (2 * hz));
            float cruise = run * smooth(launch) * std::max(0.f, along);
            // At speed the heel folds behind the knee sooner and the foot
            // starts travelling back before contact.
            reach *= 1 - .095f * cruise;
            reach = std::min(reach, .322f + .025f * run + .035f * dash - .053f * turn - ahead * (.046f + .013f * run));
            float lateral = across * reach * (1 - .44f * strafe);
            lateral = sign * std::max(sign * lateral, -width + .074f - .033f * straight);
            float forward = along * reach * (.58f + .42f * smooth(launch));
            // The opening foot lands wide. The closing foot lands near the centre.
            // At higher speeds push off before the opposite landing (flight phase).
            float lead = sign * across;
            float track = lead > 0 ? .30f : .073f;
            float sideReach = sign * (track - width);
            lateral += shuffle * (sideReach - lateral);
            forward += shuffle * lead * .044f;
            float targetX = baseX + fx * forward + fz * lateral + vx * (1 - t) * duration;
            float targetZ = baseZ + fz * forward - fx * lateral + vz * (1 - t) * duration;
            // Preserve a predictable target through mid-swing at constant speed.
            float back = run * std::max(0.f, along) * .20f * wave * wave * (1 - t);
            back += cruise * (.046f * wave * wave +
                              .078f * smooth((t - .54f) / .28f) * (1 - smooth((t - .82f) / .18f)));
            // The closing foot waits for space. The opening foot clears the ground early.
            float timing = u + shuffle * (lead * .067f * wave * wave + quick * .79f * (t - u));
            float dx = foot.startX + (targetX - foot.startX) * timing - fx * back - foot.x;
            float dz = foot.startZ + (targetZ - foot.startZ) * timing - fz * back - foot.z;
            // Reduce forward extension only during swing. Leave the planted foot fixed.
            float front = (foot.x + dx - x) * fx + (foot.z + dz - z) * fz;
            float tuck = start * std::max(0.f, front - .13f) * .82f;
            float extended = std::max(0.f, fabsf(front) - (.31f + .05f * run - .05f * turn));
            if (front * along > 0)
                tuck += copysignf(extended * (1 - start) * .85f, front);
            dx -= fx * tuck;
            dz -= fz * tuck;
            // Walking and running forward, the ankle follows the path measured on people:
            // the thigh swings through behind the hip before the foot reaches ahead.
            float guide = settle ? 0.f : ahead, effort = .35f + .65f * smooth(launch);
            float strike = .225f - .025f * run;
            float path = swingKey(t, {0, .015f, .123f, .284f, .475f, .688f, .928f, 1.095f, 1});
            path += run * (swingKey(t, {0, -.175f, -.220f, -.075f, .190f, .440f, .765f, 1.035f, 1}) - path);
            float begin = (foot.startX - x) * fx + (foot.startZ - z) * fz + speed * along * t * duration +
                          ankleShift(foot.landing);
            float want = begin + (forward + ankleShift(-strike) - begin) * path - ankleShift(foot.pitch);
            // While the body is still gathering speed, the foot must not outrun it.
            want -= start * std::max(0.f, want - .13f) * .82f;
            float change = guide * (want - (foot.x + dx - x) * fx - (foot.z + dz - z) * fz);
            dx += fx * change;
            dz += fz * change;
            float k = std::min(1.f, std::max(.052f + .053f * run, 2.8f * speed * dt) / std::max(.0001f, hypotf(dx, dz)));
            foot.x += dx * k;
            foot.z += dz * k;
            foot.heading = foot.startHeading + wrap(heading - foot.startHeading) * u;
            float power = settle ? .045f : (.088f + .202f * run) * (.57f + .43f * smooth(launch));
            float walkLift = swingKey(t, {0, .34f, .79f, 1, .91f, .72f, .49f, .20f, 0});
            float runLift = swingKey(t, {0, .49f, .95f, 1, .72f, .39f, .21f, .08f, 0});
            float reverseLift = swingKey(t, {0, .14f, .45f, .76f, .92f, .8f, .47f, .14f, 0});
            float lift = power * (walkLift + run * (runLift - walkLift));
            lift += retreat * (power * reverseLift - lift);
            float sideLift = lead > 0 ? swingKey(t, {0, .21f, .63f, .96f, 1, .79f, .48f, .17f, 0})
                                      : swingKey(t, {0, .33f, .8f, 1, .89f, .63f, .32f, .09f, 0});
            if (!settle)
                lift += shuffle * (sideLift * (.045f + .005f * lead + .093f * quick) - lift);
            lift += cruise * .088f * wave * wave * (1.5f - 1.6f * t);
            float rise = swingKey(t, {0, .132f, .174f, .156f, .113f, .060f, .026f, .022f, 0});
            rise *= 1 - .55f * low;
            rise += run * (swingKey(t, {0, .225f, .377f, .451f, .404f, .277f, .144f, .066f, 0}) * (1 + .16f * dash) - rise);
            lift += guide * (rise * effort - lift);
            float kneeLead = .152f * wave * wave * (.68f + .62f * t);
            lift += start * std::max(0.f, kneeLead - lift);
            // Measured ankles rise at up to about 1.3 m/s in a walk and 2.9 m/s in a run.
            float climb = .024f + guide * .013f * (std::max(run, start) - 1);
            climb *= brisk;
            // Rounding may end just below zero, which would break the pose for one frame.
            foot.lift = std::max(0.f, foot.lift + std::clamp(lift - foot.lift, -climb, climb));
            float pitch = foot.landing * (1 - u) +
                          along * (wave * wave * ((.58f + run * .87f) * (1 - t) - .42f * t) - .13f * u);
            pitch += shuffle * (.36f + .64f * quick) *
                     swingKey(t, {0, .08f, .16f, .17f, .1f, .02f, -.055f, -.04f, 0});
            // Recovery: toes trail the folded shin, then lift before the next heel strike.
            float human = swingKey(t, {1.015f, 1.331f, 1.261f, .985f, .634f, .253f, -.111f, -.378f, -.225f});
            human += run * (swingKey(t, {.97f, 1.422f, 1.856f, 2.036f, 1.688f, .976f, .309f, -.264f, -.2f}) -
                            human);
            effort *= 1 - .58f * low; // A silent foot stays closer to level and lands almost flat.
            human *= effort;
            human += (foot.landing - (1.015f - .045f * run) * effort) * (1 - smooth(t / .5f));
            pitch += guide * (human - pitch);
            pitch += (1 - ahead) * cruise * .23f * wave * wave * (1 - smooth((t - .28f) / .42f));
            foot.pitch += std::clamp(pitch - foot.pitch, -.125f * brisk, .125f * brisk);
            if (t >= 1 && foot.lift <= .0001f && k >= 1) {
                foot.planted = true;
                foot.lift = 0;
            }
        }
    }
};
