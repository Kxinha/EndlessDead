#pragma once
// What the arms carry. It is a layer over any movement: the legs and the trunk walk, run, sprint, crouch or limp as
// always, and only the arms change. A new kind of weapon is a line here, with no new walk or run to animate.
enum Hold { FreeHands, OneHand, BothHands, LongGun, Holds };
// Place of the main hand, the right one, and where the weapon points. Seen from the chest, in arm lengths from the
// middle of the shoulders: to the right, up and ahead. So every body keeps the same bend of the elbows.
struct Grip {
    float x, y, z;
    float alongX, alongY, alongZ;
};
struct HoldInfo {
    const char *name; // Also the word in a route.
    float span;       // From the main hand to the other one, along the weapon, negative if it is behind. Zero leaves the other arm free.
    float swing;      // How much the hands still rock with the steps.
    Grip carry, run, ready; // Walking or still, running or sprinting, and in the combat stance or crouched.
};
constexpr HoldInfo holdTable[Holds] = {
    {"", 0, 1, {}, {}, {}},
    // Machete, axe, pistol: beside the thigh, pointing ahead and down.
    {"onehand", 0, 1, {.42f, -.88f, .22f, 0, -.35f, 1}, {.40f, -.62f, .34f, -.2f, .5f, 1}, {.30f, -.30f, .52f, -.2f, 1, .5f}},
    // Bat, sledgehammer: across the body, the head up to the right and the other hand lower, on the handle.
    // Ready, over the right shoulder.
    {"bothhands", -.26f, .5f, {.24f, -.66f, .38f, .85f, .50f, .10f}, {.24f, -.54f, .42f, .65f, .80f, .05f}, {.20f, -.30f, .46f, .35f, 1, -.25f}},
    // Rifle, shotgun: stock by the right ribs, barrel down to the left. Ready, at the shoulder.
    {"longgun", .48f, .35f, {.20f, -.62f, .28f, -1, -.45f, .55f}, {.20f, -.52f, .32f, -1, .30f, .50f}, {.15f, -.17f, .37f, -.36f, .04f, 1}},
};
