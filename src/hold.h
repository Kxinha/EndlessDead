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
// The two blows with a weapon in both hands, at the height of a head: back over a shoulder, across with the arms thrown
// ahead, and around to the other side. Then the weapon comes back through the front, turning little by little. The reach,
// the heights and the way back were measured on the swing of Project Zomboid that hits nobody, see docs/personagens.md.
// Moments from 0 to 1 of the action, so a heavy weapon only makes it slower. They start and end in the ready pose.
// The grips are seen from where the chest was before the blow: they do not turn with it. From one key to the next the
// weapon must turn less than half a circle, or it goes around the other way.
struct SwingKey {
    float at;
    Grip grip;
    float turn; // Of the chest, in radians: positive to the left. The hips follow a part of it.
    float lean; // Of the trunk, ahead. The hips go with it.
    float open; // The elbows leave the ribs, from 0 to 1.
};
enum Swing { FromRight, FromLeft, Swings };
constexpr int swingKeyCount = 11;
constexpr SwingKey swingKeys[Swings][swingKeyCount] = {
    {
        {0, holdTable[BothHands].ready, 0, 0, 0},
        {.15f, {.40f, .16f, .08f, .10f, .80f, -.60f, .8f, -.1f, .5f}, -.60f, -.06f, .8f},
        {.27f, {.60f, .06f, .52f, .93f, .42f, -.05f, 0, 0, 1}, -.38f, .05f, 1},
        {.34f, {.34f, .10f, .98f, .72f, .30f, .62f, -.6f, 0, .75f}, -.04f, .15f, 1},
        {.40f, {.06f, .12f, 1.12f, .10f, .24f, .97f, -1, 0, .1f}, .27f, .20f, 1},
        {.47f, {-.22f, .10f, 1.08f, -.70f, .22f, .68f, -.7f, 0, -.7f}, .50f, .22f, 1},
        {.56f, {-.42f, 0, .92f, -.93f, .36f, .12f, -.1f, .2f, -1}, .62f, .20f, .95f},
        {.68f, {-.34f, -.22f, .76f, -.75f, .55f, .35f, -.4f, 0, -.9f}, .50f, .13f, .7f},
        {.79f, {-.10f, -.36f, .66f, -.20f, .75f, .62f, -.95f, -.2f, 0}, .27f, .06f, .35f},
        {.90f, {.12f, -.36f, .54f, .22f, .97f, .10f, -.5f, .1f, .85f}, .08f, .01f, .1f},
        {1, holdTable[BothHands].ready, 0, 0, 0},
    },
    {
        {0, holdTable[BothHands].ready, 0, 0, 0},
        {.15f, {-.06f, 0, .66f, -.24f, .95f, .14f, -.1f, .1f, 1}, .30f, -.05f, .5f},
        {.26f, {-.40f, .08f, .56f, -.84f, .50f, -.12f, -.2f, 0, .95f}, .52f, .03f, .8f},
        {.34f, {-.28f, .10f, .90f, -.86f, .32f, .40f, .4f, 0, .9f}, .26f, .14f, 1},
        {.41f, {.04f, .12f, 1.10f, -.10f, .24f, .97f, 1, 0, .1f}, -.10f, .20f, 1},
        {.48f, {.36f, .10f, 1.06f, .65f, .24f, .70f, .7f, 0, -.7f}, -.38f, .22f, 1},
        {.57f, {.64f, .02f, .82f, .93f, .36f, .12f, .1f, .2f, -1}, -.56f, .19f, .95f},
        {.69f, {.56f, -.20f, .68f, .78f, .58f, .30f, .4f, 0, -.9f}, -.44f, .12f, .7f},
        {.80f, {.38f, -.34f, .60f, .45f, .80f, .45f, .9f, -.3f, -.2f}, -.22f, .05f, .35f},
        {.90f, {.27f, -.35f, .51f, .40f, .95f, 0, .8f, -.2f, .6f}, -.07f, .01f, .1f},
        {1, holdTable[BothHands].ready, 0, 0, 0},
    },
};
constexpr float swingHit = .40f; // When the head of the weapon passes in front.
