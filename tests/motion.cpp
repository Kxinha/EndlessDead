#undef NDEBUG
#include "../src/motion.h"
#include <cassert>
int main() {
    // Walk front-on through a furniture gap, including a slightly off-centre approach.
    for (float gap : {.40f, .50f, .60f}) {
        World aisle;
        aisle.limits = {-4, -4, 4, 4};
        aisle.add({{-2, 0, -gap / 2, 1}, 1, Solid});
        aisle.add({{gap / 2, 0, 2, 1}, 1, Solid});
        Player walker;
        walker.z = -1;
        walker.x = gap > .5f ? .04f : 0;
        for (int i = 0; i < 240; ++i) {
            walker.step(0, 1, 0, false, &aisle);
            assert(aisle.fits(walker.x, walker.z, radius, aisle.limits));
        }
        assert(gap < .5f ? walker.z < 0 : walker.z > 1.5f);
    }
    World world;
    world.limits = {-10, -8, 10, 8};
    constexpr float pillarHalf = .5f;
    world.add({{-.5f, -.5f, .5f, .5f}, 1.65f, Solid});
    // Approach each face and the rounded collision boundary at each corner.
    for (int i = 0; i < 8; ++i) {
        Player probe;
        float a = i * pi / 4, dx = sinf(a), dz = cosf(a);
        probe.x = -3.5f * dx;
        probe.z = -3.5f * dz;
        for (int j = 0; j < 160; j++) {
            probe.step(dx, dz, a, true, &world);
            float sx = std::max(0.f, fabsf(probe.x) - pillarHalf);
            float sz = std::max(0.f, fabsf(probe.z) - pillarHalf);
            assert(hypotf(sx, sz) >= radius - .0001f);
        }
        assert(hypotf(probe.x, probe.z) < 1.04f);
    }
    world.remove(1);
    Player p, q;
    for (int i = 0; i < 120; i++) {
        p.step(1, 1, 0, false);
        q.step(1, 0, 0, false);
    }
    assert(fabsf(q.speed - Stats().side) < .001f && fabsf(p.speed - 1.85f) < .001f);
    for (int i = 0; i < 600; i++)
        q.step(1, 0, 0, true, &world);
    assert(fabsf(q.x - (world.limits.right - radius)) < 1e-5f && q.vx == 0);
    p.angle = 3.13f;
    p.step(0, 0, -3.13f, false);
    assert(fabs(p.angle) > 3);
    for (int i = 0; i < 200; i++)
        p.step(0, 0, 0, false);
    assert(p.speed < .001 && fabs(p.angle) < .001);
    // Either foot can lead after a pause. The lead knee should rise before touchdown.
    for (float cycle : {0.f, .5f}) {
        Player start;
        start.cycle = cycle;
        float lift = 0, reach = 0;
        for (int i = 0; i < 24; i++) {
            start.step(0, 1, 0, true);
            const auto &foot = start.feet[cycle == 0 ? 1 : 0];
            lift = std::max(lift, foot.lift);
            reach = std::max(reach, foot.z - start.z / bodyScale);
        }
        assert(lift > .105f && reach < .235f);
    }
    // Shift may be pressed at any point in a walk, including late swing.
    for (int delay = 0; delay < 120; delay++) {
        Player p;
        for (int i = 0; i < delay; i++)
            p.step(0, 1, 0, false);
        for (int i = 0; i < 30; i++) {
            auto previous = p;
            p.step(0, 1, 0, true);
            for (int j = 0; j < 2; j++) {
                auto f = p.feet[j];
                if (i >= 9)
                    assert(f.z - p.z / bodyScale < .24f);
                if (f.planted && previous.feet[j].planted)
                    assert(f.z == previous.feet[j].z);
            }
        }
    }
    Player walker;
    for (int i = 0; i < 60; i++)
        walker.step(0, 1, 0, true);
    assert(walker.travelZ > .95f);
    walker.step(0, -1, 0, true);
    assert(walker.travelZ > .9f);
    for (int i = 0; i < 120; i++)
        walker.step(0, 0, 0, false);
    assert(walker.move < .001f && walker.run < .001f);
    for (bool running : {false, true}) {
        Player test;
        int locked = 0, changes = 0;
        for (int i = 0; i < 180; i++) {
            auto prev = test.feet[0];
            test.step(0, 1, 0, running);
            auto foot = test.feet[0];
            if (i < 30) {
                for (auto f : test.feet) {
                    assert(f.z - test.z / bodyScale < (running ? .36f : .30f));
                    assert(test.z / bodyScale - f.z < .42f);
                }
            }
            if (i > 45 && prev.planted && foot.planted) {
                assert(fabsf(foot.z - prev.z) < .0001f);
                locked++;
            }
            if (!prev.planted && foot.planted)
                changes++;
        }
        assert(locked > 20 && changes >= 1);
        for (int i = 0; i < 120; i++)
            test.step(0, 0, 0, false);
        for (auto foot : test.feet)
            assert(foot.planted && foot.lift == 0 && fabsf(foot.z - test.z / bodyScale) < .02f);
    }
    for (int i = 0; i < 8; i++) {
        Player p;
        float a = i * pi / 4;
        for (int j = 0; j < 420; j++) {
            auto previous = p;
            p.step(j < 215 ? sinf(a) : 0, j < 215 ? cosf(a) : 0, j > 140 ? 2.8f : 0, j > 70);
            for (int k = 0; k < 2; k++) {
                auto before = previous.feet[k], after = p.feet[k];
                float delta = hypotf(before.x - after.x, before.z - after.z);
                assert(delta < .095f && fabsf(before.lift - after.lift) < .025f);
                if (before.planted && after.planted)
                    assert(delta < .0001f);
            }
        }
        for (auto foot : p.feet)
            assert(foot.planted && foot.lift == 0);
    }
    for (float target : {-pi, pi}) {
        Player pivot;
        for (int i = 1; i <= 135; ++i) {
            pivot.step(0, 0, target, false);
            assert(pivot.feet[0].planted || pivot.feet[1].planted);
            if (i == 60) {
                assert(fabsf(wrap(target - pivot.angle)) < .035f);
                assert(fabsf(wrap(target - pivot.lowerYaw)) < .04f);
                assert(pivot.feet[0].planted && pivot.feet[1].planted);
            }
            if (i == 45)
                assert(fabsf(wrap(target - pivot.angle)) > .3f);
        }
        assert(pivot.stepping < 0 && fabsf(wrap(target - pivot.lowerYaw)) < .1f);
    }
    Player idle;
    for (int i = 0; i < 120; i++) {
        idle.step(0, 0, .12f * sinf(i * .08f), false);
        assert(idle.feet[0].planted && idle.feet[1].planted);
    }
    int pivots[2] = {};
    for (int i = 0; i < 480; i++) {
        auto prev = idle;
        idle.step(0, 0, wrap(std::min(i, 300) * .032f), false);
        assert(idle.feet[0].planted || idle.feet[1].planted);
        assert(fabsf(wrap(idle.lowerYaw - prev.lowerYaw)) < .08f);
        assert(hypotf(idle.feet[0].x - idle.feet[1].x, idle.feet[0].z - idle.feet[1].z) > .13f);
        for (int j = 0; j < 2; j++) {
            auto a = prev.feet[j], b = idle.feet[j];
            if (a.planted && !b.planted)
                pivots[j]++;
            if (a.planted && b.planted)
                assert(a.x == b.x && a.z == b.z);
            assert(b.lift < .025f);
        }
    }
    assert(pivots[0] && pivots[1] && idle.feet[0].planted && idle.feet[1].planted);
    assert(idle.cycle == 0);
    assert(pivots[0] + pivots[1] <= 13);
    // The mouse can orbit freely while Shift locks travel, gaze and torso to WASD.
    for (int k = 0; k < 8; ++k) {
        float a = k * pi / 4, dx = sinf(a), dz = cosf(a);
        Player runner;
        for (int i = 0; i < 54; ++i)
            runner.step(dx, dz, 0, false);
        for (int i = 0; i < 150; ++i) {
            runner.step(dx, dz, wrap(i * .085f), true);
            if (runner.speed > 2.1f)
                assert(fabsf(wrap(runner.angle - a)) < .62f);
        }
        assert(runner.speed > 4.5f);
        assert(fabsf(wrap(runner.angle + runner.twist - a)) < .01f);
        assert(fabsf(wrap(runner.lowerYaw - a)) < .01f);
        for (int i = 0; i < 155; ++i)
            runner.step(dx, dz, 0, false);
        assert(fabsf(wrap(runner.angle)) < .01f);
    }
    // Adding or releasing a key while running turns 45 degrees at full speed, without a new start.
    // Sharp turns still brake.
    for (int k = 0; k < 8; ++k)
        for (int turn : {-4, -3, -2, -1, 1, 2, 3}) {
            Player runner;
            float a = k * pi / 4, b = a + turn * pi / 4, slowest = 9;
            for (int i = 0; i < 300; ++i)
                runner.step(sinf(a), cosf(a), 0, true);
            for (int i = 0; i < 240; ++i) {
                runner.step(sinf(b), cosf(b), 0, true);
                slowest = std::min(slowest, runner.speed);
                assert(runner.speed < 4.61f);
                if (abs(turn) == 1)
                    assert(runner.sprintBlend < .01f);
                if (abs(turn) == 1 && i > 48)
                    assert(fabsf(wrap(atan2f(runner.vx, runner.vz) - b)) < .05f);
            }
            assert(abs(turn) == 1 ? slowest > 4.5f : slowest < 2);
            assert(runner.speed > 4.55f);
        }
    Player reverseRun;
    for (int i = 0; i < 90; i++)
        reverseRun.step(0, 1, 0, true);
    for (int i = 0; i < 180; i++)
        reverseRun.step(0, -1, 0, true);
    assert(reverseRun.vz < -4.5f && cosf(reverseRun.angle) < -.99f);
    for (int i = 0; i < 160; i++)
        reverseRun.step(0, 0, 0, true);
    assert(fabsf(reverseRun.angle) < .01f);
    for (int direction : {-1, 1}) {
        {
            Player side;
            float narrow = 1, wide = 0;
            int contacts[2] = {};
            for (int i = 0; i < 360; ++i) {
                Player prev = side;
                side.step(direction, 0, 0, false);
                if (i < 100)
                    continue;
                float gap = side.feet[1].x - side.feet[0].x;
                narrow = std::min(narrow, gap);
                wide = std::max(wide, gap);
                for (int j : {0, 1}) {
                    if (side.feet[j].planted && prev.feet[j].planted) {
                        assert(side.feet[j].x == prev.feet[j].x);
                        ++contacts[j];
                    }
                }
            }
            assert(contacts[0] > 45 && contacts[1] > 45);
            assert(narrow > .10f && narrow < .18f && wide > .58f && wide < .68f);
        }
        Player lateral;
        float roll = 0, leadLift = 0, trailingLift = 0;
        for (int i = 0; i < 210; ++i) {
            lateral.step(direction, 0, 0, false);
            if (i < 90)
                continue;
            auto &lead = lateral.feet[direction > 0];
            roll = std::max(roll, lead.pitch);
            leadLift = std::max(leadLift, lead.lift);
            trailingLift = std::max(trailingLift, lateral.feet[direction < 0].lift);
        }
        assert(roll > .18f && roll < .30f);
        assert(leadLift > trailingLift && trailingLift > .06f && leadLift < .13f);
    }
    // Retreating matches the walk, and no diagonal is slower than the side shuffle.
    for (int degrees = 0; degrees <= 180; degrees += 5) {
        Player p;
        float a = degrees * pi / 180;
        for (int i = 0; i < 240; ++i)
            p.step(sinf(a), cosf(a), 0, false);
        assert(p.speed > Stats().side - .001f && p.speed < 1.851f);
        if (degrees <= 45 || degrees >= 135)
            assert(p.speed > 1.849f);
    }
    // A runner pushes off well behind the hips and lands only a little ahead of them.
    for (bool running : {false, true}) {
        Player p;
        float ahead = 0, behind = 0;
        for (int i = 0; i < 400; ++i) {
            p.step(0, 1, 0, running);
            for (auto foot : p.feet)
                if (i > 200 && foot.planted) {
                    ahead = std::max(ahead, foot.z - p.z / bodyScale);
                    behind = std::max(behind, p.z / bodyScale - foot.z);
                }
        }
        assert(ahead > .22f && ahead < .31f && behind > .48f && behind < .60f);
    }
    // At speed, each heel lands close to its own side of the travel line.
    Player straightRun;
    for (int i = 0; i < 180; ++i) {
        straightRun.step(0, 1, 0, true);
        if (i < 90)
            continue;
        for (int j : {0, 1}) {
            auto foot = straightRun.feet[j];
            float lane = (j ? 1.f : -1.f) * (foot.x - straightRun.x / bodyScale);
            if (foot.planted)
                assert(lane > .05f && lane < .065f);
        }
    }
    // Contacts never slide and the sole never snaps, including turns and reversals.
    for (int kind = 0; kind < 9; ++kind) {
        Player p;
        float cycles = 0;
        for (int i = 0; i < 720; ++i) {
            Player prev = p;
            float a = i * .0085f;
            bool right = (i / 60) % 2;
            if (kind < 2)
                p.step(0, 1, 0, kind);
            else if (kind < 4)
                p.step(sinf(a), cosf(a), a, kind == 3);
            else if (kind == 4)
                p.step(0, 1, i * .0125f, false);
            else if (kind == 5)
                p.step(right ? 1 : -1, 1, 0, false);
            else if (kind == 6)
                p.step(0, (i / 180) % 2 ? -1 : 1, 0, true);
            else if (kind == 7)
                p.step(0, (i / 90) % 2, 0, (i / 180) % 2);
            else
                p.step(1, 1, 0, false);
            if (i >= 240)
                cycles += p.cycle - prev.cycle + (p.cycle < prev.cycle ? 1.f : 0.f);
            assert(hypotf(p.vx - prev.vx, p.vz - prev.vz) < 14.6f * dt);
            for (int j : {0, 1}) {
                auto b = prev.feet[j], c = p.feet[j];
                assert(fabsf(c.pitch - b.pitch) < .28f && c.pitch > -.45f && c.pitch < 2.2f);
                if (b.planted && c.planted)
                    assert(b.x == c.x && b.z == c.z && fabsf(c.pitch - b.pitch) < .141f);
            }
        }
        // Human cadence: 150 steps a minute walking, 180 running.
        if (kind < 2)
            assert(fabsf(cycles / 4 - (kind ? 1.5f : 1.25f)) < .02f);
    }
    Player brake;
    for (int i = 0; i < 90; i++)
        brake.step(0, 1, 0, true);
    for (int i = 0; i < 10; i++)
        brake.step(0, -1, 0, true);
    assert(brake.vz > 0 && brake.vz < 4);
}
