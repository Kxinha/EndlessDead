#pragma once
// What the arms carry. It is a layer over any movement: the legs and the trunk walk, run, sprint, crouch or limp as
// always, and only the arms change. A new kind of weapon is a line here, with no new walk or run to animate.
// OneHand is the main hand, the right one, and OtherHand the left one. TwoWeapons has one in each.
enum Hold { FreeHands, OneHand, BothHands, LongGun, OtherHand, TwoWeapons, Holds };
// Place of the main hand and where the weapon points. Seen from the chest, in arm lengths from the
// middle of the shoulders: to the right, up and ahead. So every body keeps the same bend of the elbows.
// The edge is the side of the weapon that hits: only its part across the weapon counts.
struct Grip {
    float x, y, z;
    float alongX, alongY, alongZ;
    float edgeX = 0, edgeY = 0, edgeZ = 1;
};
struct HoldInfo {
    const char *name; // Also the word in a route.
    int hands;        // With a weapon of their own: 1 the main one, 2 the other one, 3 each.
    float span;       // From the main hand to the other one, along the weapon, negative if it is behind. Zero leaves the other arm free, in guard.
    float swing;      // How much the hands still rock with the steps.
    bool handle;      // The fists close around a handle, turn with it and can hit. Otherwise only the wrists are placed.
    Grip carry, run, ready; // Walking or still, running or sprinting, and in the combat stance or crouched.
    float turn = 0; // Of the chest while not running, in radians: the shoulder of the weapon stays back. Positive to the left.
};
// A knife, a machete, a hammer: the elbow bent by the ribs and the weapon up, leaning ahead. Ready, the fist rises. The
// left hand does the same in a mirror.
constexpr Grip sideCarry{.46f, -.57f, .25f, -.12f, .86f, .50f, 0, -.5f, .9f}, sideRun{.42f, -.56f, .34f, -.10f, .85f, .60f, 0, -.6f, 1},
    sideReady{.48f, -.46f, .20f, -.06f, .88f, .47f, 0, -.5f, .9f};
constexpr float sideTurn = .34f;
constexpr HoldInfo holdTable[Holds] = {
    {"", 0, 0, 1, false, {}, {}, {}},
    {"onehand", 1, 0, .6f, true, sideCarry, sideRun, sideReady, -sideTurn},
    // Bats, axes, shovels: across the body, the head up to the right and the other hand lower, on the handle.
    // Ready, over the right shoulder.
    {"bothhands", 1, -.28f, .5f, true, {.26f, -.62f, .48f, .62f, .78f, .14f, .3f, -.2f, 1}, {.26f, -.52f, .50f, .50f, .88f, .10f, .3f, 0, 1},
     {.22f, -.32f, .46f, .38f, 1, -.30f, .25f, 0, 1}},
    // Rifle, shotgun: stock by the right ribs, barrel down to the left. Ready, at the shoulder.
    {"longgun", 1, .48f, .35f, false, {.20f, -.62f, .28f, -1, -.45f, .55f, 0, -1, 0}, {.20f, -.52f, .32f, -1, .30f, .50f, 0, -1, 0},
     {.15f, -.17f, .37f, -.36f, .04f, 1, 0, -1, 0}},
    {"otherhand", 2, 0, .6f, true, sideCarry, sideRun, sideReady, sideTurn},
    {"twoweapons", 3, 0, .6f, true, sideCarry, sideRun, sideReady},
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
    float open; // The elbows leave the ribs, from 0 to 1. Up to 2, they rise to the height of the shoulders.
};
enum Swing { FromRight, FromLeft, Swings, Thrust = Swings }; // Only a knife and a spike thrust.
constexpr int swingKeyCount = 11;
constexpr SwingKey swingKeys[Swings][swingKeyCount] = {
    {
        {0, holdTable[BothHands].ready, 0, 0, 0},
        {.16f, {.40f, .16f, .08f, .10f, .80f, -.60f, .8f, -.1f, .5f}, -.60f, -.06f, .8f},
        {.30f, {.60f, .06f, .52f, .93f, .42f, -.05f, 0, 0, 1}, -.38f, .05f, 1},
        {.37f, {.34f, .10f, .98f, .72f, .30f, .62f, -.6f, 0, .75f}, -.04f, .15f, 1},
        {.44f, {.06f, .12f, 1.12f, .10f, .24f, .97f, -1, 0, .1f}, .27f, .20f, 1},
        {.51f, {-.22f, .10f, 1.08f, -.70f, .22f, .68f, -.7f, 0, -.7f}, .50f, .22f, 1},
        {.59f, {-.42f, 0, .92f, -.93f, .36f, .12f, -.1f, .2f, -1}, .62f, .20f, .95f},
        {.70f, {-.34f, -.22f, .76f, -.75f, .55f, .35f, -.4f, 0, -.9f}, .50f, .13f, .7f},
        {.80f, {-.10f, -.36f, .66f, -.20f, .75f, .62f, -.95f, -.2f, 0}, .27f, .06f, .35f},
        {.91f, {.12f, -.36f, .54f, .22f, .97f, .10f, -.5f, .1f, .85f}, .08f, .01f, .1f},
        {1, holdTable[BothHands].ready, 0, 0, 0},
    },
    {
        {0, holdTable[BothHands].ready, 0, 0, 0},
        {.16f, {-.06f, 0, .66f, -.24f, .95f, .14f, -.1f, .1f, 1}, .30f, -.05f, .5f},
        {.29f, {-.40f, .08f, .56f, -.84f, .50f, -.12f, -.2f, 0, .95f}, .52f, .03f, .8f},
        {.37f, {-.28f, .10f, .90f, -.86f, .32f, .40f, .4f, 0, .9f}, .26f, .14f, 1},
        {.45f, {.04f, .12f, 1.10f, -.10f, .24f, .97f, 1, 0, .1f}, -.10f, .20f, 1},
        {.51f, {.36f, .10f, 1.06f, .65f, .24f, .70f, .7f, 0, -.7f}, -.38f, .22f, 1},
        {.60f, {.64f, .02f, .82f, .93f, .36f, .12f, .1f, .2f, -1}, -.56f, .19f, .95f},
        {.71f, {.56f, -.20f, .68f, .78f, .58f, .30f, .4f, 0, -.9f}, -.44f, .12f, .7f},
        {.81f, {.38f, -.34f, .60f, .45f, .80f, .45f, .9f, -.3f, -.2f}, -.22f, .05f, .35f},
        {.91f, {.27f, -.35f, .51f, .40f, .95f, 0, .8f, -.2f, .6f}, -.07f, .01f, .1f},
        {1, holdTable[BothHands].ready, 0, 0, 0},
    },
};
// With a weapon in one hand, the right one. The left hand has the mirror of them, and with one in each hand none crosses to
// the other side. As in Project Zomboid, a knife has its own blows. Measured there, not copied: see docs/personagens.md.
// From its own side, a club or a machete goes from behind the shoulder down to the other hip, and the way back is a
// rising backhand. A knife cuts shorter and flatter, and thrusts. A spike (screwdriver, ice pick) has no edge, so it only
// stabs: from over the shoulder down into the neck and the chest, from the hip up into the belly, or straight ahead.
enum SideBlow { ClubDown, ClubBack, KnifeSlash, KnifeBack, SpikeDown, SpikeUp, KnifeThrust, SideBlows };
constexpr bool stabs(int path) { return path >= SpikeDown; }
// The blows of a weapon in one hand: the first of its two SideBlows, and the ones with a point also have KnifeThrust.
enum Blows { ClubBlows = ClubDown, KnifeBlows = KnifeSlash, SpikeBlows = SpikeDown };
constexpr SwingKey sideKeys[SideBlows][swingKeyCount] = {
    {
        {0, sideReady, 0, 0, 0},
        {.1f, {.72f, -.16f, .08f, -.24f, .92f, -.22f, -.3f, .1f, 1}, -.4f, -.05f, .1f},
        {.19f, {.88f, .13f, -.2f, -.38f, .55f, -.74f, .3f, .75f, .55f}, -.76f, -.07f, .4f},
        {.28f, {1.1f, .08f, .02f, .2f, .4f, -.9f, .75f, .35f, .35f}, -.44f, 0, .8f},
        {.36f, {.92f, .12f, .72f, .82f, .52f, -.22f, .2f, 0, 1}, .02f, .11f, .9f},
        {.44f, {.34f, 0, 1.08f, .34f, .52f, .78f, -.9f, -.1f, .45f}, .36f, .19f, .8f},
        {.51f, {-.06f, -.24f, .98f, -.44f, .32f, .84f, -.8f, -.5f, -.25f}, .54f, .23f, .65f},
        {.59f, {-.22f, -.44f, .78f, -.82f, .2f, .55f, -.45f, -.6f, -.6f}, .62f, .21f, .5f},
        {.71f, {-.02f, -.52f, .62f, -.62f, .56f, .55f, -.6f, -.3f, -.4f}, .44f, .12f, .3f},
        {.86f, {.36f, -.49f, .36f, -.22f, .86f, .47f, -.4f, -.3f, .7f}, .12f, .03f, .1f},
        {1, sideReady, 0, 0, 0},
    },
    {
        {0, sideReady, 0, 0, 0},
        {.1f, {.24f, -.44f, .42f, -.3f, .93f, .2f, -.4f, 0, 1}, .3f, .02f, .2f},
        {.2f, {-.2f, -.42f, .5f, -.76f, .62f, -.2f, -.3f, -.1f, 1}, .64f, .09f, .45f},
        {.29f, {-.26f, -.3f, .74f, -.95f, .26f, .16f, .1f, -.2f, 1}, .56f, .14f, .7f},
        {.37f, {.02f, -.1f, 1.04f, -.72f, .24f, .65f, .7f, .1f, .7f}, .3f, .18f, .85f},
        {.44f, {.38f, .1f, 1.12f, 0, .34f, .94f, 1, .2f, -.1f}, -.03f, .19f, .9f},
        {.51f, {.78f, .28f, .82f, .62f, .44f, .65f, .65f, .35f, -.7f}, -.42f, .11f, .9f},
        {.6f, {.98f, .4f, .36f, .78f, .62f, .08f, .1f, .1f, -1}, -.62f, .03f, .8f},
        {.72f, {.9f, .1f, .04f, .52f, .85f, -.04f, .8f, -.3f, -.5f}, -.5f, -.01f, .5f},
        {.87f, {.62f, -.36f, .12f, .12f, .93f, .34f, .6f, -.2f, .7f}, -.17f, 0, .15f},
        {1, sideReady, 0, 0, 0},
    },
    {
        {0, sideReady, 0, 0, 0},
        {.11f, {.68f, -.18f, .06f, .04f, .92f, .36f, -.1f, -.2f, 1}, -.4f, -.04f, .45f},
        {.2f, {.88f, .02f, .06f, .26f, .9f, -.1f, .1f, 0, 1}, -.62f, -.04f, .7f},
        {.29f, {.96f, .1f, .46f, .62f, .56f, .52f, -.4f, 0, .9f}, -.32f, .06f, .85f},
        {.37f, {.62f, .18f, .92f, .4f, .34f, .85f, -.9f, 0, .4f}, .04f, .14f, .8f},
        {.44f, {.22f, .15f, 1.08f, -.14f, .24f, .96f, -1, 0, 0}, .32f, .19f, .7f},
        {.51f, {-.1f, -.02f, 1, -.64f, .14f, .76f, -.7f, -.2f, -.6f}, .52f, .2f, .6f},
        {.59f, {-.2f, -.22f, .84f, -.84f, .22f, .48f, -.5f, -.4f, -.7f}, .56f, .16f, .45f},
        {.71f, {.02f, -.38f, .68f, -.6f, .56f, .56f, -.6f, -.4f, -.3f}, .38f, .09f, .3f},
        {.86f, {.36f, -.46f, .38f, -.22f, .84f, .5f, -.4f, -.4f, .7f}, .1f, .02f, .1f},
        {1, sideReady, 0, 0, 0},
    },
    {
        {0, sideReady, 0, 0, 0},
        {.11f, {.2f, -.3f, .42f, -.32f, .88f, .35f, -.4f, 0, 1}, .3f, 0, .3f},
        {.2f, {-.18f, -.12f, .48f, -.84f, .5f, .14f, -.1f, 0, 1}, .56f, .04f, .55f},
        {.29f, {-.24f, .06f, .74f, -.9f, .28f, .34f, .3f, -.1f, .9f}, .44f, .1f, .75f},
        {.37f, {.06f, .14f, 1.02f, -.52f, .24f, .82f, .8f, 0, .5f}, .25f, .17f, .85f},
        {.44f, {.38f, .15f, 1.12f, .08f, .24f, .97f, 1, 0, -.1f}, -.03f, .21f, .9f},
        {.51f, {.74f, .08f, .92f, .6f, .26f, .75f, .7f, 0, -.7f}, -.36f, .17f, .85f},
        {.6f, {.88f, -.12f, .58f, .74f, .46f, .48f, .4f, 0, -.9f}, -.48f, .1f, .65f},
        {.72f, {.76f, -.3f, .32f, .44f, .78f, .44f, .8f, -.3f, -.3f}, -.34f, .04f, .4f},
        {.87f, {.56f, -.43f, .21f, .1f, .9f, .43f, .6f, -.3f, .7f}, -.1f, 0, .1f},
        {1, sideReady, 0, 0, 0},
    },
    {
        {0, sideReady, 0, 0, 0},
        {.1f, {.44f, -.1f, .24f, -.05f, .95f, .31f, 0, -.31f, .95f}, -.3f, -.03f, .15f},
        {.2f, {.5f, .44f, .06f, -.05f, .95f, .31f, 0, -.31f, .95f}, -.55f, -.07f, .85f},
        {.29f, {.49f, .62f, .24f, -.05f, .59f, .81f, 0, -.81f, .59f}, -.3f, .04f, 1.35f},
        {.37f, {.37f, .51f, .72f, -.05f, -.1f, .99f, 0, -.99f, -.1f}, .14f, .18f, 1.6f},
        {.44f, {.26f, .23f, 1.02f, -.05f, -.59f, .81f, 0, -.81f, -.59f}, .46f, .27f, 1.5f},
        {.51f, {.21f, -.08f, .98f, -.05f, -.74f, .67f, 0, -.67f, -.74f}, .5f, .28f, 1.3f},
        {.6f, {.25f, -.31f, .75f, -.05f, -.56f, .83f, 0, -.83f, -.56f}, .36f, .18f, .8f},
        {.72f, {.37f, -.42f, .45f, -.05f, .24f, .97f, 0, -.97f, .24f}, .12f, .06f, .3f},
        {.86f, {.46f, -.45f, .25f, -.05f, .79f, .62f, 0, -.62f, .79f}, .01f, .01f, .05f},
        {1, sideReady, 0, 0, 0},
    },
    {
        {0, sideReady, 0, 0, 0},
        {.11f, {.52f, -.62f, .1f, -.05f, .64f, .77f, 0, -.77f, .64f}, -.3f, -.02f, 0},
        {.22f, {.5f, -.7f, -.04f, -.05f, .24f, .97f, 0, -.97f, .24f}, -.52f, .03f, 0},
        {.31f, {.46f, -.64f, .32f, -.05f, .21f, .98f, 0, -.98f, .21f}, -.24f, .12f, 0},
        {.38f, {.36f, -.5f, .78f, -.05f, .31f, .95f, 0, -.95f, .31f}, .14f, .2f, 0},
        {.44f, {.26f, -.34f, 1.03f, -.05f, .5f, .87f, 0, -.87f, .5f}, .42f, .25f, 0},
        {.51f, {.25f, -.18f, .97f, -.05f, .64f, .77f, 0, -.77f, .64f}, .43f, .21f, 0},
        {.6f, {.32f, -.24f, .68f, -.05f, .72f, .69f, 0, -.69f, .72f}, .25f, .12f, 0},
        {.72f, {.42f, -.37f, .38f, -.05f, .81f, .59f, 0, -.59f, .81f}, .05f, .05f, 0},
        {.86f, {.47f, -.45f, .23f, -.05f, .87f, .5f, 0, -.5f, .87f}, 0, .01f, 0},
        {1, sideReady, 0, 0, 0},
    },
    {
        {0, sideReady, 0, 0, 0},
        {.11f, {.45f, -.44f, .06f, -.03f, .66f, .75f, 0, -.75f, .66f}, -.3f, -.03f, 0},
        {.23f, {.41f, -.4f, -.08f, -.04f, .34f, .94f, 0, -.94f, .34f}, -.56f, .01f, 0},
        {.31f, {.4f, -.28f, .28f, -.03f, .3f, .95f, 0, -.95f, .3f}, -.26f, .09f, 0},
        {.38f, {.32f, -.05f, .86f, -.02f, .3f, .95f, 0, -.95f, .3f}, .16f, .17f, 0},
        {.44f, {.24f, .08f, 1.12f, -.02f, .34f, .94f, 0, -.94f, .34f}, .44f, .23f, 0},
        {.51f, {.25f, .02f, .99f, -.03f, .34f, .94f, 0, -.94f, .34f}, .42f, .2f, 0},
        {.6f, {.34f, -.18f, .64f, -.05f, .4f, .92f, 0, -.92f, .4f}, .22f, .12f, 0},
        {.72f, {.42f, -.36f, .36f, -.06f, .6f, .8f, 0, -.8f, .6f}, .02f, .05f, 0},
        {.86f, {.47f, -.45f, .23f, -.06f, .82f, .57f, 0, -.6f, .8f}, 0, .01f, 0},
        {1, sideReady, 0, 0, 0},
    },
};
// With a weapon in each hand, the other one starts its blow here, while this one comes back.
constexpr float swingChain = .62f;
constexpr float swingHit = .44f; // When the head of the weapon passes in front.
