#pragma once
// Blows without a weapon: three punches and two kicks. Places are seen from the aim: x to the right, y up, z ahead. A fist is in arm lengths
// from the middle of the shoulders, a foot in leg lengths from the middle of the hips.
#include <algorithm>
struct BareKey {
    float at;
    float fx, fy, fz, fist;       // Place of the hand, and how much of it is there and not in guard.
    float open;                   // Elbow away from the ribs.
    float turn, lean;             // Trunk: positive to the left, and ahead.
    float kx, ky, kz, kick;       // Place of the foot, and how much of it is there and not on the floor.
    float toe, knee;              // Pitch of the foot (toes down is positive), and the knee outwards.
    float hipX, hipZ, pivot;      // Metres, and how much the foot on the ground turns.
};
struct BareMove {
    int hand;      // 0 right, 1 left.
    float hit;     // Moment of the contact.
    float force, push;
    bool low, fromRight;
    int count;
    BareKey keys[9];
};
constexpr BareMove bareMoves[5] = {
    {1, .36f, .16f, .10f, false, false, 6, { // Jab.
        {0, -.30f, -.10f, .40f, 0, 0, 0, 0},
        {.14f, -.34f, -.14f, .36f, .7f, .1f, .10f, -.02f},
        {.36f, -.02f, .13f, 1.12f, 1, .35f, -.42f, .10f, 0,0,0,0, 0,0, 0, .05f, 0},
        {.46f, -.02f, .13f, 1.12f, 1, .35f, -.42f, .10f, 0,0,0,0, 0,0, 0, .05f, 0},
        {.74f, -.26f, -.02f, .55f, .8f, .1f, -.10f, .04f},
        {1, -.30f, -.10f, .40f, 0, 0, 0, 0}}},
    {0, .40f, .30f, .22f, false, true, 6, { // Cross.
        {0, .22f, -.16f, .32f, 0, 0, 0, 0},
        {.17f, .36f, -.16f, .18f, .8f, .15f, -.24f, -.03f},
        {.40f, .02f, .12f, 1.16f, 1, .45f, .74f, .16f, 0,0,0,0, 0,0, -.03f, .07f, 1},
        {.49f, -.02f, .11f, 1.16f, 1, .45f, .78f, .17f, 0,0,0,0, 0,0, -.03f, .07f, 1},
        {.76f, .22f, -.06f, .52f, .8f, .1f, .22f, .07f, 0,0,0,0, 0,0, -.01f, .02f, .3f},
        {1, .22f, -.16f, .32f, 0, 0, 0, 0}}},
    {1, .44f, .34f, .20f, false, false, 7, { // Hook.
        {0, -.30f, -.10f, .40f, 0, 0, 0, 0},
        {.20f, -.62f, -.16f, .26f, .9f, .6f, .46f, .02f, 0,0,0,0, 0,0, -.03f, 0, 0},
        {.33f, -.60f, .04f, .62f, 1, 1, .02f, .08f, 0,0,0,0, 0,0, 0, .02f, .3f},
        {.44f, .02f, .13f, .86f, 1, 1, -.56f, .13f, 0,0,0,0, 0,0, .03f, .05f, .6f},
        {.55f, .30f, .10f, .62f, 1, .95f, -.78f, .11f, 0,0,0,0, 0,0, .03f, .05f, .6f},
        {.78f, -.08f, -.10f, .48f, .8f, .4f, -.26f, .04f, 0,0,0,0, 0,0, .01f, .02f, .2f},
        {1, -.30f, -.10f, .40f, 0, 0, 0, 0}}},
    {0, .42f, .42f, .75f, false, true, 7, { // Front kick, with the sole.
        {0, .24f, -.20f, .30f, 0, 0, 0, 0, .12f, -1, -.10f, 0, 0, 0, 0, 0, 0},
        {.13f, .26f, -.26f, .28f, .4f, .1f, -.06f, .05f, .12f, -.86f, -.12f, .55f, .5f, 0, -.07f, .03f, 0},
        {.29f, .34f, -.40f, .16f, .7f, .2f, .16f, -.05f, .10f, -.40f, .34f, 1, .1f, .05f, -.09f, .05f, .2f},
        {.42f, .50f, -.42f, .26f, .9f, .2f, .36f, -.19f, .04f, .03f, 1, 1, -1.15f, 0, -.08f, .13f, .5f},
        {.50f, .50f, -.42f, .26f, .9f, .2f, .36f, -.18f, .04f, .02f, 1, 1, -1.15f, 0, -.08f, .13f, .5f},
        {.67f, .34f, -.36f, .20f, .6f, .1f, .14f, .02f, .10f, -.46f, .38f, 1, -.1f, .05f, -.07f, .08f, .2f},
        {1, .24f, -.20f, .30f, 0, 0, 0, 0, .12f, -1, -.10f, 0, 0, 0, 0, 0, 0}}},
    {0, .43f, .38f, .28f, true, true, 8, { // Low kick, with the shin, at the thigh.
        {0, .24f, -.20f, .30f, 0, 0, 0, 0, .12f, -1, -.10f, 0, 0, 0, 0, 0, 0},
        {.15f, .30f, -.10f, .42f, .6f, .2f, -.22f, .05f, .26f, -.88f, -.24f, .7f, .7f, .3f, -.06f, .02f, .1f},
        {.30f, .50f, -.30f, .20f, .8f, .4f, .26f, .04f, .52f, -.58f, .18f, 1, .7f, .9f, -.09f, .05f, .6f},
        {.43f, .62f, -.62f, -.12f, 1, .5f, .88f, -.03f, .02f, -.36f, .86f, 1, .75f, .8f, -.09f, .10f, 1},
        {.54f, .62f, -.62f, -.14f, 1, .5f, 1.06f, -.02f, -.30f, -.42f, .74f, 1, .7f, .7f, -.08f, .09f, 1},
        {.70f, .46f, -.40f, .10f, .7f, .3f, .62f, .05f, .04f, -.62f, .46f, 1, .4f, .4f, -.06f, .06f, .7f},
        {.86f, .30f, -.24f, .26f, .3f, .1f, .18f, .04f, .14f, -.90f, .06f, .5f, .2f, .1f, -.03f, .02f, .2f},
        {1, .24f, -.20f, .30f, 0, 0, 0, 0, .12f, -1, -.10f, 0, 0, 0, 0, 0, 0}}},
};
// A smooth curve through the keys, at rest at both ends.
inline BareKey bareAt(const BareMove &m, float t) {
    constexpr int parts = sizeof(BareKey) / sizeof(float);
    int i = 0;
    while (i + 2 < m.count && t >= m.keys[i + 1].at)
        i++;
    auto v = [&](int k, int p) { return reinterpret_cast<const float *>(&m.keys[k])[p]; };
    const float h = m.keys[i + 1].at - m.keys[i].at, u = std::clamp((t - m.keys[i].at) / h, 0.f, 1.f);
    auto slope = [&](int k, int p) {
        if (k == 0 || k == m.count - 1)
            return 0.f;
        const float a = (v(k, p) - v(k - 1, p)) / (m.keys[k].at - m.keys[k - 1].at), b = (v(k + 1, p) - v(k, p)) / (m.keys[k + 1].at - m.keys[k].at);
        return a * b <= 0 ? 0.f : 2 * a * b / (a + b); // Never beyond a key.
    };
    BareKey out{};
    for (int p = 1; p < parts; p++) {
        const float a = v(i, p), b = v(i + 1, p), c = slope(i, p) * h, d = slope(i + 1, p) * h;
        reinterpret_cast<float *>(&out)[p] = a + u * (c + u * (3 * (b - a) - 2 * c - d + u * (2 * (a - b) + c + d)));
    }
    return out;
}
