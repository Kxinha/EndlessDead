#pragma once
// What the arms carry. It is a layer over any movement: the legs and the trunk walk, run, sprint, crouch or limp as
// always, and only the arms change. A new kind of weapon is a line here, with no new walk or run to animate.
enum Hold { FreeHands, OneHand, BothHands, LongGun, Holds };
// Place of the main hand, the right one, and where the weapon points. Seen from the chest, in arm lengths from the
// middle of the shoulders: to the right, up and ahead. So every body keeps the same bend of the elbows.
// The edge is the side of the weapon that hits: only its part across the weapon counts.
struct Grip {
    float x, y, z;
    float alongX, alongY, alongZ;
    float edgeX = 0, edgeY = 0, edgeZ = 1;
};
struct HoldInfo {
    const char *name; // Also the word in a route.
    float span;       // From the main hand to the other one, along the weapon, negative if it is behind. Zero leaves the other arm free.
    float swing;      // How much the hands still rock with the steps.
    bool handle;      // The fists close around a handle: they turn with it. Otherwise only the wrists are placed.
    Grip carry, run, ready; // Walking or still, running or sprinting, and in the combat stance or crouched.
};
constexpr HoldInfo holdTable[Holds] = {
    {"", 0, 1, false, {}, {}, {}},
    // Machete, axe, pistol: beside the thigh, pointing ahead and down.
    {"onehand", 0, 1, true, {.42f, -.88f, .22f, 0, -.35f, 1}, {.40f, -.62f, .34f, -.2f, .5f, 1}, {.30f, -.30f, .52f, -.2f, 1, .5f}},
    // Bats, axes, shovels: across the body, the head up to the right and the other hand lower, on the handle.
    // Ready, over the right shoulder.
    {"bothhands", -.28f, .5f, true, {.26f, -.62f, .48f, .62f, .78f, .14f, .3f, -.2f, 1}, {.26f, -.52f, .50f, .50f, .88f, .10f, .3f, 0, 1},
     {.22f, -.32f, .46f, .38f, 1, -.30f, .25f, 0, 1}},
    // Rifle, shotgun: stock by the right ribs, barrel down to the left. Ready, at the shoulder.
    {"longgun", .48f, .35f, false, {.20f, -.62f, .28f, -1, -.45f, .55f}, {.20f, -.52f, .32f, -1, .30f, .50f}, {.15f, -.17f, .37f, -.36f, .04f, 1}},
};
// A blow with a weapon in both hands, at the height of a head: back over the right shoulder, then across with the arms
// thrown ahead, and around to the left. The reach, the heights and the turn of the trunk were measured on the swing of
// Project Zomboid that hits nobody, see docs/personagens.md.
// Moments from 0 to 1 of the action, so a heavy weapon only makes it slower. It starts and ends in the ready pose.
// The grips are seen from where the chest was before the blow: they do not turn with it.
struct SwingKey {
    float at;
    Grip grip;
    float turn; // Of the chest, in radians: positive to the left. The hips follow a part of it.
    float lean; // Of the trunk, ahead. The hips go with it.
    float open; // The elbows leave the ribs, from 0 to 1.
};
constexpr SwingKey swingKeys[] = {
    {0, holdTable[BothHands].ready, 0, 0, 0},
    {.19f, {.42f, .20f, .04f, .06f, .78f, -.62f, .8f, -.1f, .5f}, -.70f, -.06f, .8f},
    {.28f, {.60f, .06f, .36f, .95f, .42f, -.20f, .2f, 0, 1}, -.36f, .02f, 1},
    {.36f, {.02f, .11f, 1.02f, .16f, .30f, .95f, -1, 0, .2f}, .22f, .13f, 1},
    {.44f, {-.36f, .09f, .92f, -.82f, .30f, .50f, -.6f, 0, -.8f}, .58f, .15f, 1},
    {.56f, {-.46f, -.04f, .66f, -.95f, .46f, .02f, 0, .3f, -1}, .70f, .13f, .9f},
    {.72f, {-.26f, -.24f, .62f, -.66f, .74f, .38f, -.5f, .3f, .7f}, .40f, .07f, .5f},
    {.87f, {.08f, -.34f, .54f, .08f, .95f, .16f, -.1f, .1f, 1}, .10f, .02f, .1f},
    {1, holdTable[BothHands].ready, 0, 0, 0},
};
constexpr int swingKeyCount = sizeof swingKeys / sizeof *swingKeys;
constexpr float swingHit = .39f; // When the head of the weapon passes in front.
