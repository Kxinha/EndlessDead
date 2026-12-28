#include "grapple.h"
namespace {
using V = Vector3;
constexpr V up{0, 1, 0};
V forward(float a) { return {sinf(a), 0, cosf(a)}; }
V mirror(V v, float sign) { return {sign * v.x, v.y, v.z}; }
// A smooth curve through rows of numbers, the moment first. Never beyond a key, and at rest at both ends.
template<int N, int M> void between(const float (&keys)[M][N], int count, float t, float *out) {
    int i = 0;
    while (i + 2 < count && t >= keys[i + 1][0])
        i++;
    const float h = keys[i + 1][0] - keys[i][0], u = std::clamp((t - keys[i][0]) / h, 0.f, 1.f);
    auto slope = [&](int k, int p) {
        if (k == 0 || k == count - 1)
            return 0.f;
        const float a = (keys[k][p] - keys[k - 1][p]) / (keys[k][0] - keys[k - 1][0]), b = (keys[k + 1][p] - keys[k][p]) / (keys[k + 1][0] - keys[k][0]);
        return a * b <= 0 ? 0.f : 2 * a * b / (a + b);
    };
    for (int p = 1; p < N; p++) {
        const float a = keys[i][p], b = keys[i + 1][p], c = slope(i, p) * h, d = slope(i + 1, p) * h;
        out[p] = a + u * (c + u * (3 * (b - a) - 2 * c - d + u * (2 * (a - b) + c + d)));
    }
}
// The one who does it. Metres of a body of common size, radians, and arm lengths for the hands, which are seen from the
// middle of the shoulders. Right, up and ahead; turns to the left.
enum { At, HipX, Drop, HipZ, Yaw, Pitch, Bend, Twist, Side, Nod, Look, RX, RY, RZ, LX, LY, LZ, Open, RFX, RFZ, RFP, RFL, LFX, LFZ, LFP, LFL, Parts };
constexpr int most = 18;
struct Act {
    int count;
    float keys[most][Parts];
};
//   at    hips x, drop, z     yaw  pitch  bend  twist side  nod  look  right hand          left hand           open  right foot x z pitch lift  left foot
constexpr Act acts[finishCount] = {
    {17, { // Body slam. A knee in the belly, both arms around the waist, up, and down with a jump.
        {0, 0, .04f, 0, 0, .05f, .10f, 0, 0, .10f, 0, .30f, -.30f, .50f, -.30f, -.20f, .55f, .1f, .16f, -.16f, .25f, 0, -.14f, .16f, 0, 0},
        {.16f, 0, .07f, .06f, 0, .08f, .18f, 0, 0, 0, 0, .20f, .02f, .78f, -.20f, .02f, .78f, .3f, .17f, -.22f, .40f, 0, -.14f, .16f, 0, 0},
        {.30f, 0, .08f, .00f, 0, .04f, .10f, -.10f, 0, .05f, 0, .18f, -.02f, .60f, -.18f, -.02f, .60f, .5f, .16f, -.28f, .70f, .02f, -.14f, .12f, 0, 0},
        {.44f, 0, .02f, .12f, .10f, -.22f, -.04f, .10f, 0, .30f, 0, .16f, -.16f, .50f, -.16f, -.16f, .50f, .6f, .10f, .10f, .70f, .50f, -.12f, .08f, .20f, 0},
        {.56f, 0, .06f, .04f, .05f, -.05f, .20f, .05f, 0, .30f, 0, .17f, -.34f, .58f, -.17f, -.34f, .58f, .6f, .18f, .04f, .35f, .24f, -.16f, .08f, 0, 0},
        {.72f, 0, .20f, -.10f, 0, .30f, .78f, 0, 0, .10f, 0, .16f, -.66f, .52f, -.16f, -.66f, .52f, .7f, .27f, .02f, 0, 0, -.25f, .08f, 0, 0},
        {.90f, 0, .34f, -.14f, 0, .38f, .90f, 0, 0, .05f, 0, .16f, -.68f, .48f, -.16f, -.68f, .48f, .7f, .27f, .02f, 0, 0, -.25f, .08f, 0, 0},
        {1.10f, 0, .16f, -.08f, 0, .10f, .20f, 0, 0, -.10f, 0, .15f, -.30f, .60f, -.15f, -.30f, .60f, .7f, .27f, .02f, 0, 0, -.25f, .08f, 0, 0},
        {1.30f, 0, .02f, -.06f, 0, -.10f, -.26f, 0, 0, -.05f, 0, .14f, .02f, .60f, -.14f, .02f, .60f, .8f, .27f, .02f, .15f, 0, -.25f, .08f, 0, 0},
        {1.48f, 0, .20f, -.06f, 0, .02f, -.08f, 0, 0, .10f, 0, .14f, -.04f, .60f, -.14f, -.04f, .60f, .8f, .27f, .02f, .10f, 0, -.25f, .08f, 0, 0},
        {1.61f, 0, -.27f, -.02f, 0, -.10f, -.26f, 0, 0, .20f, 0, .14f, .06f, .60f, -.14f, .06f, .60f, .8f, .25f, -.06f, .85f, .24f, -.24f, .08f, .75f, .24f},
        {1.76f, 0, .40f, -.02f, 0, .16f, .30f, 0, 0, .35f, 0, .14f, -.30f, .66f, -.14f, -.30f, .66f, .7f, .24f, -.38f, 1.00f, 0, -.26f, .24f, 0, 0},
        {1.83f, 0, .47f, .00f, 0, .26f, .52f, 0, 0, .45f, 0, .14f, -.40f, .66f, -.14f, -.40f, .66f, .7f, .22f, -.42f, 1.15f, 0, -.26f, .25f, 0, 0},
        {1.96f, 0, .46f, -.02f, 0, .22f, .44f, 0, 0, .40f, 0, .14f, -.36f, .60f, -.14f, -.36f, .60f, .6f, .22f, -.42f, 1.15f, 0, -.26f, .25f, 0, 0},
        {2.12f, 0, .44f, .04f, 0, .20f, .40f, 0, 0, .15f, 0, .14f, -.14f, .94f, -.16f, -.14f, .94f, .3f, .22f, -.42f, 1.15f, 0, -.26f, .25f, 0, 0},
        {2.45f, 0, .46f, .02f, 0, .26f, .50f, .12f, 0, .15f, 0, .40f, -.88f, .30f, -.42f, -.68f, .24f, .2f, .22f, -.42f, 1.15f, 0, -.26f, .25f, 0, 0},
        {3.10f, 0, .04f, 0, 0, .05f, .10f, 0, 0, .10f, 0, .30f, -.30f, .50f, -.30f, -.20f, .55f, .1f, .16f, -.16f, .25f, 0, -.14f, .16f, 0, 0}}},
    {14, { // Head job.
        {0, 0, .04f, 0, 0, .05f, .10f, 0, 0, .10f, 0, .30f, -.30f, .50f, -.30f, -.20f, .55f, .1f, .16f, -.16f, .25f, 0, -.14f, .16f, 0, 0},
        {.16f, 0, .06f, .06f, 0, .08f, .16f, .25f, 0, 0, 0, .34f, .02f, .80f, -.34f, .02f, .60f, .2f, .20f, -.16f, .30f, 0, -.18f, .16f, 0, 0},
        {.46f, 0, .06f, .02f, 0, .05f, .12f, -.25f, 0, 0, 0, .26f, .02f, .56f, -.30f, .04f, .82f, .3f, .22f, -.10f, .10f, 0, -.20f, .12f, 0, 0},
        {.74f, 0, .05f, .00f, 0, .05f, .16f, .10f, 0, .20f, 0, .08f, .06f, .70f, .06f, -.12f, .60f, .8f, .26f, -.08f, 0, 0, -.25f, .10f, 0, 0},
        {1.05f, 0, .16f, -.02f, 0, .12f, .34f, 0, 0, .35f, 0, .08f, -.22f, .66f, .04f, -.40f, .58f, .8f, .27f, -.08f, 0, 0, -.27f, .12f, 0, 0},
        {1.34f, .03f, .12f, -.06f, 0, .02f, .12f, .38f, .10f, .25f, 0, .20f, -.16f, .60f, .04f, -.38f, .58f, .9f, .27f, -.08f, 0, 0, -.27f, .12f, 0, 0},
        {1.55f, 0, .17f, -.02f, 0, .10f, .30f, -.10f, 0, .35f, 0, .06f, -.22f, .64f, .02f, -.40f, .58f, .8f, .27f, -.08f, 0, 0, -.27f, .12f, 0, 0},
        {1.76f, -.03f, .12f, -.06f, 0, .02f, .10f, -.42f, -.10f, .25f, 0, -.10f, -.16f, .62f, -.06f, -.36f, .56f, .9f, .27f, -.08f, 0, 0, -.27f, .12f, 0, 0},
        {2.08f, .02f, .14f, -.05f, 0, .04f, .14f, .40f, .08f, .30f, 0, .18f, -.16f, .60f, .04f, -.38f, .58f, .9f, .27f, -.08f, 0, 0, -.27f, .12f, 0, 0},
        {2.38f, 0, .24f, .00f, 0, .16f, .42f, -.10f, 0, .30f, 0, .08f, -.20f, .62f, .04f, -.36f, .56f, .9f, .27f, -.08f, 0, 0, -.27f, .12f, 0, 0},
        {2.66f, 0, .02f, -.06f, 0, -.06f, -.20f, -.22f, .06f, -.20f, .10f, .34f, .62f, .46f, -.40f, -.36f, .30f, .5f, .27f, -.10f, .15f, 0, -.27f, .14f, 0, 0},
        {3.05f, 0, .03f, -.04f, 0, -.02f, -.10f, -.12f, .02f, -.25f, -.15f, .28f, .52f, .50f, -.42f, -.52f, .22f, .4f, .26f, -.12f, .10f, 0, -.24f, .15f, 0, 0},
        {3.32f, 0, .06f, 0, 0, .06f, .14f, .30f, 0, .05f, -.10f, .52f, -.30f, .60f, -.40f, -.46f, .30f, .4f, .22f, -.14f, .20f, 0, -.20f, .16f, 0, 0},
        {3.80f, 0, .04f, 0, 0, .05f, .10f, 0, 0, .10f, 0, .30f, -.30f, .50f, -.30f, -.20f, .55f, .1f, .16f, -.16f, .25f, 0, -.14f, .16f, 0, 0}}},
    {10, { // Hammer spin.
        {0, 0, .04f, 0, 0, .05f, .10f, 0, 0, .10f, 0, .30f, -.30f, .50f, -.30f, -.20f, .55f, .1f, .16f, -.16f, .25f, 0, -.14f, .16f, 0, 0},
        {.30f, 0, .46f, .02f, 0, .45f, 1.05f, 0, 0, -.45f, 0, .18f, -.92f, .34f, -.18f, -.92f, .34f, .2f, .22f, -.14f, .55f, 0, -.20f, .20f, 0, 0},
        {.42f, 0, .44f, .00f, 0, .40f, 1.00f, 0, 0, -.45f, 0, .18f, -.90f, .34f, -.18f, -.90f, .34f, .2f, .22f, -.14f, .50f, 0, -.20f, .20f, 0, 0},
        {.72f, 0, .20f, -.08f, 0, .10f, .20f, 0, 0, 0, 0, .16f, -.62f, .64f, -.16f, -.62f, .64f, .1f, .24f, -.12f, 0, 0, -.22f, .16f, 0, 0},
        {.95f, 0, .17f, -.12f, 0, -.02f, -.12f, 0, 0, .10f, 0, .15f, -.38f, .86f, -.15f, -.38f, .86f, 0, .24f, -.02f, 0, 0, -.24f, .04f, 0, 0},
        {1.60f, 0, .20f, -.16f, 0, -.10f, -.28f, 0, 0, .15f, 0, .15f, -.24f, .92f, -.15f, -.24f, .92f, 0, .24f, 0, 0, 0, -.24f, 0, 0, 0},
        {2.42f, 0, .20f, -.18f, 0, -.14f, -.34f, .05f, 0, .15f, .10f, .15f, -.14f, .94f, -.15f, -.14f, .94f, 0, .24f, 0, 0, 0, -.24f, 0, 0, 0},
        {2.56f, 0, .12f, -.04f, 0, .02f, .10f, .30f, 0, 0, .10f, .10f, .10f, .90f, -.50f, .02f, .72f, .1f, .24f, -.06f, .20f, 0, -.22f, .08f, 0, 0},
        {2.78f, 0, .08f, 0, 0, .05f, .16f, .10f, 0, .05f, 0, .42f, -.42f, .44f, -.44f, -.38f, .44f, .2f, .20f, -.12f, .25f, 0, -.18f, .14f, 0, 0},
        {3.10f, 0, .04f, 0, 0, .05f, .10f, 0, 0, .10f, 0, .30f, -.30f, .50f, -.30f, -.20f, .55f, .1f, .16f, -.16f, .25f, 0, -.14f, .16f, 0, 0}}},
    {18, { // Disembowel. A hand, then both, and everything comes out. A last tug, and a kick that breaks what still holds.
        {0, 0, .04f, 0, 0, .05f, .10f, 0, 0, .10f, 0, .30f, -.30f, .50f, -.30f, -.20f, .55f, .1f, .16f, -.16f, .25f, 0, -.14f, .16f, 0, 0},
        {.22f, 0, .14f, -.06f, 0, .06f, .12f, -.62f, 0, .05f, .35f, .46f, -.78f, -.22f, -.24f, .04f, .86f, .3f, .22f, -.26f, .35f, 0, -.16f, .20f, 0, 0},
        {.40f, .04f, .10f, .14f, 0, .06f, .12f, .50f, 0, .10f, -.25f, .02f, -.42f, .92f, -.36f, .06f, .58f, .4f, .22f, -.28f, .70f, 0, -.16f, .24f, 0, 0},
        {.56f, .04f, .06f, .16f, 0, .02f, .06f, .54f, 0, .05f, -.25f, .02f, -.30f, .92f, -.36f, .10f, .56f, .4f, .22f, -.28f, .80f, 0, -.16f, .24f, 0, 0},
        {.72f, .02f, .16f, .10f, 0, .10f, .22f, .28f, .06f, .20f, -.15f, .06f, -.54f, .82f, -.34f, .06f, .64f, .4f, .22f, -.28f, .60f, 0, -.16f, .24f, 0, 0},
        {.88f, .05f, .09f, .13f, 0, .08f, .16f, .52f, -.05f, .20f, -.20f, .00f, -.40f, .88f, -.36f, .06f, .58f, .5f, .22f, -.28f, .70f, 0, -.16f, .24f, 0, 0},
        {1.06f, 0, .16f, .08f, 0, .12f, .26f, .05f, 0, .25f, 0, .10f, -.56f, .80f, -.10f, -.56f, .80f, .5f, .23f, -.28f, .60f, 0, -.17f, .24f, 0, 0},
        {1.18f, 0, .20f, .12f, 0, .14f, .30f, 0, 0, .25f, 0, .08f, -.56f, .84f, -.08f, -.56f, .84f, .6f, .24f, -.28f, .65f, 0, -.18f, .24f, 0, 0},
        {1.34f, 0, .17f, -.12f, 0, -.10f, -.22f, 0, 0, .10f, 0, .20f, -.34f, .40f, -.20f, -.34f, .40f, .9f, .24f, -.32f, .25f, 0, -.18f, .22f, 0, 0},
        {1.54f, 0, .08f, -.10f, 0, -.12f, -.26f, 0, 0, -.08f, 0, .66f, .12f, .46f, -.66f, .12f, .46f, .8f, .24f, -.32f, .15f, 0, -.18f, .20f, 0, 0},
        {1.74f, 0, .13f, .02f, 0, .08f, .20f, .12f, 0, .15f, 0, .22f, -.24f, .74f, -.22f, -.24f, .74f, .6f, .24f, -.30f, .35f, 0, -.18f, .20f, 0, 0},
        {1.92f, 0, .15f, -.12f, 0, -.06f, -.18f, -.42f, 0, .10f, .30f, .44f, -.12f, .10f, -.06f, -.20f, .46f, .7f, .24f, -.30f, .10f, 0, -.18f, .20f, 0, 0},
        {2.12f, 0, .07f, -.06f, 0, -.10f, -.12f, -.20f, 0, .20f, .15f, .42f, -.24f, .24f, -.30f, -.22f, .44f, .5f, .12f, .14f, .40f, .50f, -.14f, .10f, 0, 0},
        {2.27f, 0, .04f, .10f, 0, -.34f, -.40f, -.12f, 0, .30f, .10f, .46f, -.34f, .20f, -.38f, -.24f, .36f, .4f, .06f, .78f, -.75f, .78f, -.14f, .08f, .15f, 0},
        {2.42f, 0, .06f, .08f, 0, -.22f, -.26f, -.05f, 0, .25f, .05f, .44f, -.40f, .30f, -.40f, -.36f, .36f, .4f, .08f, .60f, -.50f, .56f, -.14f, .08f, .10f, 0},
        {2.66f, 0, .12f, .10f, 0, .06f, .14f, .05f, 0, .20f, 0, .36f, -.44f, .48f, -.36f, -.44f, .48f, .5f, .15f, .28f, 0, 0, -.16f, -.06f, .15f, 0},
        {3.00f, 0, .16f, .06f, 0, .14f, .34f, 0, 0, .30f, 0, .44f, -.80f, .34f, -.44f, -.80f, .34f, .5f, .16f, .20f, 0, 0, -.16f, -.08f, .20f, 0},
        {3.70f, 0, .04f, 0, 0, .05f, .10f, 0, 0, .10f, 0, .30f, -.30f, .50f, -.30f, -.20f, .55f, .1f, .16f, -.16f, .25f, 0, -.14f, .16f, 0, 0}}},
    {15, { // German suplex. Turn it, squat, drive through the hips and bridge backwards.
        {0, 0, .04f, 0, 0, .05f, .1f, 0, 0, .1f, 0, .3f, -.3f, .5f, -.3f, -.3f, .5f, .6f, .21f, -.16f, 0, 0, -.2f, .16f, 0, 0},
        {.26f, 0, .07f, .05f, 0, .08f, .18f, .47f, 0, .12f, 0, .34f, 0, .69f, -.34f, 0, .69f, .6f, .21f, -.1f, 0, .06f, -.2f, .16f, 0, 0},
        {.48f, 0, .1f, .04f, 0, .08f, .18f, -.18f, 0, .1f, 0, .38f, -.22f, .57f, -.38f, -.22f, .57f, .6f, .21f, -.06f, 0, 0, -.2f, .16f, 0, 0},
        {.8f, 0, .32f, -.07f, 0, .16f, .26f, 0, 0, .1f, 0, .19f, -.39f, .59f, -.19f, -.39f, .59f, .6f, .21f, -.06f, 0, 0, -.2f, .16f, 0, 0},
        {.94f, 0, .19f, 0, 0, .05f, .03f, 0, 0, -.06f, 0, .2f, -.39f, .6f, -.2f, -.39f, .6f, .6f, .21f, -.06f, 0, 0, -.2f, .16f, 0, 0},
        {1.1f, 0, .025f, .04f, 0, -.22f, -.52f, 0, 0, -.39f, 0, .21f, -.19f, .65f, -.21f, -.19f, .65f, .6f, .21f, -.06f, 0, 0, -.2f, .16f, 0, 0},
        {1.32f, 0, .14f, -.04f, 0, -.66f, -1.14f, -.04f, -.09f, -.84f, 0, .26f, .28f, .49f, -.26f, .28f, .49f, .6f, .21f, -.06f, 0, 0, -.2f, .16f, 0, 0},
        {1.49f, 0, .39f, -.17f, 0, -1.08f, -1.72f, -.12f, -.15f, -1.24f, 0, .32f, .62f, .13f, -.32f, .62f, .13f, .6f, .21f, .17f, 0, 0, -.2f, .34f, 0, 0},
        {1.65f, 0, .695f, -.23f, 0, -1.33f, -1.73f, -.09f, -.09f, -1.24f, 0, .72f, .61f, -.17f, -.72f, .61f, -.17f, .6f, .21f, .4f, 0, 0, -.2f, .51f, 0, 0},
        {1.82f, 0, .75f, -.23f, 0, -1.45f, -1.45f, 0, 0, -1, 0, .88f, .36f, -.06f, -.88f, .36f, -.06f, .6f, .21f, .44f, 0, 0, -.2f, .52f, 0, 0},
        {2.06f, 0, .73f, -.23f, 0, -1.23f, -.97f, 0, 0, -.34f, 0, .79f, -.29f, .18f, -.79f, -.29f, .18f, .6f, .21f, .46f, 0, 0, -.2f, .52f, 0, 0},
        {2.32f, 0, .69f, -.19f, 0, -.53f, -.13f, .19f, 0, .26f, 0, .67f, -.8f, -.1f, -.67f, -.8f, -.1f, .6f, .21f, .39f, 0, 0, -.2f, .46f, 0, 0},
        {2.52f, 0, .56f, -.11f, 0, -.12f, .47f, .12f, 0, .51f, 0, .58f, -.74f, .21f, -.58f, -.74f, .21f, .6f, .21f, -.06f, 0, .03f, -.2f, .35f, 0, 0},
        {2.73f, 0, .31f, -.04f, 0, .15f, .57f, 0, 0, .34f, 0, .44f, -.73f, .36f, -.44f, -.73f, .36f, .6f, .21f, -.16f, 0, 0, -.2f, .16f, 0, 0},
        {3.1f, 0, .04f, 0, 0, .05f, .1f, 0, 0, .1f, 0, .3f, -.3f, .5f, -.3f, -.3f, .5f, .6f, .21f, -.16f, 0, 0, -.2f, .16f, 0, 0}}},
};
// The path of the zombie: the middle of its hips, seen from the player and in metres of a player of common size. The
// roll is towards the left of the player, the tilt towards its own front, the turn around itself.
enum { VAt, X, Y, Z, Roll, Tilt, Turn, HipPull, ChestPull, HeadPull, Wring, Tip, VParts };
struct Path {
    int count;
    float keys[14][VParts];
};
//   at     x     y     z     roll  tilt  turn  hips  chest head  wring, head to a side
constexpr Path paths[finishCount] = {
    {14, {
        {.26f, 0, .92f, .66f, 0, .05f, 0, 0, 0, 0, 0, 0},
        {.36f, -.01f, .92f, .64f, 0, .22f, -.15f, .6f, .6f, 0, 0, 0},
        {.44f, -.03f, .97f, .69f, 0, .60f, -.36f, .8f, .6f, 0, 0, 0},
        {.56f, -.06f, .91f, .84f, 0, 1.30f, -.46f, .8f, .6f, 0, 0, 0},
        {.72f, -.07f, .84f, .87f, 0, 1.75f, -.42f, .8f, .7f, .1f, 0, 0},
        {.90f, -.06f, .82f, .80f, 0, 1.90f, -.36f, .9f, .8f, .1f, 0, 0},
        {1.10f, -.02f, 1.18f, .52f, 0, 2.45f, -.14f, 1, .8f, .1f, 0, 0},
        {1.30f, 0, 1.48f, .36f, 0, 3.02f, 0, 1, .9f, .2f, 0, 0},
        {1.48f, 0, 1.36f, .34f, 0, 3.18f, 0, 1, .9f, .2f, 0, 0},
        {1.61f, 0, 1.75f, .35f, 0, 3.14f, 0, 1, .9f, .2f, 0, 0},
        {1.76f, 0, .80f, .44f, 0, 3.12f, 0, 1, .9f, .2f, 0, 0},
        {1.83f, 0, .67f, .47f, 0, 3.05f, 0, 1, .4f, 0, 0, 0},
        {1.96f, 0, .68f, .50f, 0, 2.98f, 0, .9f, .3f, 0, 0, 0},
        {2.06f, 0, .68f, .66f, 0, 2.80f, 0, .5f, 0, 0, 0, 0}}},
    {12, {
        {.50f, 0, .92f, .52f, 0, .10f, 0, 0, 0, 0, 0, 0},
        {.74f, 0, .84f, .42f, 0, -.12f, 0, .7f, .7f, .4f, 0, 0},
        {1.05f, 0, .47f, .46f, 0, -.16f, 0, .8f, .7f, .7f, 0, 0},
        {1.34f, .03f, .48f, .44f, 0, -.20f, .20f, .8f, .8f, .9f, .75f, .30f},
        {1.55f, 0, .47f, .46f, 0, -.12f, 0, .8f, .8f, .9f, -.05f, 0},
        {1.76f, -.03f, .48f, .44f, 0, -.20f, -.22f, .8f, .8f, .9f, -.85f, -.32f},
        {2.08f, .03f, .48f, .44f, 0, -.22f, .22f, .8f, .8f, .9f, 1.0f, .36f},
        {2.38f, 0, .46f, .47f, 0, -.06f, -.05f, .8f, .8f, .9f, .1f, 0},
        {2.52f, 0, .56f, .46f, 0, -.14f, 0, .8f, .8f, .9f, -1.3f, -.15f},
        {2.62f, 0, .48f, .47f, 0, -.05f, .05f, .7f, .5f, 0, 0, 0},
        {2.80f, 0, .46f, .48f, 0, .10f, .05f, .6f, .3f, 0, 0, 0},
        {2.95f, 0, .45f, .52f, 0, .30f, .05f, 0, 0, 0, 0, 0}}},
    {2, {{.32f, 0, .92f, .82f, 0, 0, 0, 0, 0, 0, 0, 0}, {.33f, 0, .92f, .82f, 0, 0, 0, 0, 0, 0, 0, 0}}}, // Only by the ankles, below.
    {14, {
        {.30f, 0, .91f, .78f, 0, .15f, 0, 0, 0, 0, 0, 0},
        {.40f, 0, .96f, .80f, 0, .36f, .06f, .8f, .6f, 0, 0, 0},
        {.56f, 0, 1.04f, .86f, 0, .62f, .08f, .9f, .6f, 0, 0, 0},
        {.72f, .03f, .92f, .80f, .06f, .28f, -.12f, .8f, .6f, 0, 0, 0},
        {.88f, -.03f, .99f, .84f, -.06f, .50f, .14f, .8f, .6f, 0, 0, 0},
        {1.06f, 0, .91f, .78f, 0, .25f, 0, .8f, .6f, 0, 0, 0},
        {1.18f, 0, .93f, .84f, 0, .10f, 0, .8f, .6f, 0, 0, 0},
        {1.34f, 0, .90f, .72f, 0, .64f, 0, .8f, .6f, 0, 0, 0},
        {1.56f, .02f, .87f, .86f, .05f, -.06f, .06f, .7f, .6f, 0, 0, 0},
        {1.76f, 0, .85f, .85f, .04f, .10f, 0, .7f, .6f, 0, 0, 0},
        {1.94f, 0, .80f, .70f, 0, .70f, -.15f, .8f, .6f, 0, 0, 0},
        {2.14f, 0, .83f, .78f, 0, .26f, 0, .8f, .6f, 0, 0, 0},
        {2.26f, 0, .86f, .84f, 0, .06f, 0, .8f, .7f, 0, 0, 0},
        {2.42f, 0, .92f, 1.46f, 0, -.75f, 0, .8f, .8f, 0, 0, 0}}},
    {11, { // Over one shoulder. The waist keeps moving past the head after impact.
        {.48f, 0, .92f, .45f, 0, .06f, 0, 0, 0, 0, 0, 0},
        {.62f, 0, .89f, .37f, 0, .11f, 0, .56f, .56f, .43f, 0, 0},
        {.8f, 0, .8f, .29f, 0, .18f, 0, .81f, .81f, .62f, 0, 0},
        {.94f, 0, .91f, .32f, 0, .05f, 0, .85f, .85f, .65f, 0, 0},
        {1.1f, .02f, 1.13f, .24f, 0, -.42f, 0, .85f, .85f, .65f, 0, 0},
        {1.32f, .09f, 1.18f, -.07f, 0, -.99f, 0, .86f, .86f, .65f, 0, 0},
        {1.49f, .2f, .96f, -.43f, 0, -1.59f, 0, .9f, .9f, .68f, 0, 0},
        {1.59f, .27f, .79f, -.65f, 0, -2.1f, 0, .91f, .91f, .69f, 0, 0},
        {1.65f, .32f, .67f, -.81f, 0, -2.46f, 0, .96f, .96f, .73f, 0, 0},
        {1.71f, .37f, .69f, -.96f, 0, -2.73f, 0, .74f, .74f, .56f, 0, 0},
        {1.78f, .44f, .72f, -1.12f, 0, -2.97f, 0, 0, 0, 0, 0, 0}}},
};
// The legs of the one that is slammed: they lag behind the trunk, fly up and over, and kick the air. Tilt and pull.
constexpr float slamLegs[][3] = {{.85f, .05f, 0}, {1.10f, .95f, .35f}, {1.30f, 2.70f, .40f}, {1.44f, 3.30f, .35f}, {1.61f, 2.95f, .35f}, {1.76f, 3.14f, .35f}, {1.88f, 3.0f, 0}};
float inside(float t, float from, float in, float out, float to) { return smooth(std::min((t - from) / in, (to - t) / out)); }
} // namespace
// A body from its numbers. Turned: how much of a spin of so much in all, with the feet stepping around.
static void shape(const float *k, float angle, float turned, float whole, const Rig &rig, Frame *bones) {
    const float leg = (rig.thigh + rig.shin) / (.435f + .418f), size = rig.upper + rig.fore, sole = rig.ankle.y;
    const V ahead = forward(angle), right = forward(angle - pi / 2);
    V hip = right * k[HipX] + ahead * k[HipZ] + up * ((.925f - k[Drop]) * leg);
    // The feet: on their places, and stepping around while the body spins.
    V ankles[2];
    float headings[2], pitches[2];
    for (int j : {0, 1}) {
        const int f = j ? LFX : RFX;
        float x = k[f], z = k[f + 1], pitch = k[f + 2], lift = k[f + 3], swing = 0;
        if (turned > 0 && turned < whole - .02f) { // One foot after the other, each one two sixths of a turn.
            constexpr float sixth = pi / 3;
            const float s = (turned / sixth - j) / 2, n = floorf(s), part = s - n;
            swing = (2 * (n + smooth(part * 2)) - 1 + j) * sixth - turned;
            swing *= std::min({1.f, turned / .8f, (whole - turned) / .8f});
            lift += part < .5f ? .07f * sinf(part * 2 * pi) : 0;
            pitch += part < .5f ? .5f * sinf(part * 2 * pi) : 0;
        }
        const V to = right * x + ahead * z;
        const V place{to.x * cosf(swing) + to.z * sinf(swing), 0, to.z * cosf(swing) - to.x * sinf(swing)};
        headings[j] = angle + swing + (j ? .12f : -.35f);
        pitches[j] = pitch;
        const float ball = rig.ball.z - rig.ankle.z;
        ankles[j] = place * leg + up * (sole + lift + ball * sinf(pitch) - sole * (1 - cosf(pitch))) +
                    forward(headings[j]) * (ball * (1 - cosf(pitch)) + sole * sinf(pitch));
    }
    const V left = forward(angle + k[Yaw] + pi / 2);
    const V pelvisUp = Vector3Normalize(up * cosf(k[Pitch]) + ahead * sinf(k[Pitch]));
    const V socket = placed({}, up, {}, pelvisUp, left).x * rig.hip.x;
    for (int j : {0, 1}) { // Never farther from a foot than the leg is long.
        const V d = hip + socket * (j ? 1.f : -1.f) - ankles[j];
        const float reach = .850f * leg;
        hip.y -= std::max(0.f, d.y - sqrtf(std::max(.01f, reach * reach - d.x * d.x - d.z * d.z)));
    }
    const V spine = Vector3Normalize(up * cosf(k[Bend]) + ahead * sinf(k[Bend]) + right * sinf(k[Side]));
    const V chest = hip + Vector3Normalize(pelvisUp * .4f + spine * .6f) * (rig.chest.y - rig.hip.y);
    const V hipRest{0, rig.hip.y, rig.hip.z};
    bones[Pelvis] = placed(hipRest, hipRest + up, hip, hip + pelvisUp, left);
    bones[Spine] = placed(rig.chest, rig.chest + up, chest, chest + spine, forward(angle + k[Yaw] + k[Twist] + pi / 2));
    const V neck = bones[Spine].point(rig.neck);
    const float face = angle + .5f * k[Twist] + k[Look];
    bones[Head] = placed(rig.neck, rig.neck + up, neck, neck + up * cosf(k[Nod]) + forward(face) * sinf(k[Nod]), forward(face + pi / 2));
    const V middle = bones[Spine].point({0, rig.shoulder.y, rig.shoulder.z});
    for (int j : {0, 1}) {
        const float sign = j ? 1.f : -1.f;
        const int i = 5 * j;
        const V root = hip + socket * sign;
        const V line = ankles[j] - root, axis = Vector3Normalize(line);
        const float distance = std::min(Vector3Length(line), rig.thigh + rig.shin - .001f);
        V bend = forward(headings[j] + sign * .10f) + up * smooth((-k[Pitch] - .5f) / .6f);
        bend = Vector3Normalize(bend - axis * Vector3DotProduct(bend, axis));
        const float along = (rig.thigh * rig.thigh - rig.shin * rig.shin + distance * distance) / (2 * distance);
        const V knee = root + axis * along + bend * sqrtf(std::max(0.f, rig.thigh * rig.thigh - along * along));
        const V a = mirror(rig.hip, sign), b = mirror(rig.knee, sign), c = mirror(rig.ankle, sign);
        bones[Thigh + i] = placed(a, b, root, knee, left);
        bones[Shin + i] = placed(c, b, ankles[j], knee, left);
        Frame &foot = bones[Foot + i], &toes = bones[LeftToe + j];
        foot = placed(c, c + up, ankles[j], ankles[j] + up * cosf(pitches[j]) + forward(headings[j]) * sinf(pitches[j]), forward(headings[j] + pi / 2));
        const V hinge = mirror(rig.ball, sign);
        toes = foot;
        const float curl = std::clamp(pitches[j], 0.f, 1.05f);
        toes.y = foot.y * cosf(curl) - foot.z * sinf(curl);
        toes.z = foot.z * cosf(curl) + foot.y * sinf(curl);
        toes.offset = foot.point(hinge) - toes.rotate(hinge);
        const int h = j ? LX : RX;
        const V shoulderRest = mirror(rig.shoulder, sign), elbowRest = mirror(rig.elbow, sign), handRest = mirror(rig.wrist, sign);
        const V shoulder = bones[Spine].point(shoulderRest);
        V elbow, wrist;
        reachFor(rig, shoulder, middle + (right * k[h] + up * k[h + 1] + ahead * k[h + 2]) * size,
                 Vector3Normalize(up * -.75f + right * (-sign * (.30f + .8f * k[Open])) - ahead * .3f), elbow, wrist);
        const V lateral = bones[Spine].x;
        bones[Arm + i] = placed(shoulderRest, elbowRest, shoulder, elbow, lateral);
        bones[Forearm + i] = placed(elbowRest, handRest, elbow, wrist, lateral);
        bones[LeftHand + j] = placed(handRest, handRest + mirror(rig.hand, sign), wrist, wrist + Vector3Normalize(wrist - elbow), lateral);
    }
}
void act(int move, float time, float angle, const Rig &rig, Frame *bones) {
    const Act &way = acts[move - BodySlam];
    float k[Parts];
    between(way.keys, way.count, time, k);
    shape(k, angle, spun(move, time), spun(move, 9), rig, bones);
}
void feast(const Player &p, const Rig &rig, Frame *bones) {
    // It tears with both hands and takes them to the mouth, each one at its own time.
    const float t = p.time * (.9f + .1f * cosf(p.scale * 90)), c = fmodf(t, 2.6f) / 2.6f;
    const float up = smooth(c / .22f) * smooth((.80f - c) / .25f), tug = sinf(9 * t) * (1 - up), chew = sinf(15 * t) * up;
    float k[Parts] = {};
    k[HipX] = .02f * tug, k[HipZ] = -.04f, k[Drop] = .50f, k[Pitch] = .30f - .10f * up;
    k[Bend] = 1.02f - .50f * up + .05f * tug, k[Twist] = .12f * tug, k[Side] = .05f * sinf(1.3f * t);
    k[Nod] = 1.10f - .38f * up + .06f * chew + .08f * tug, k[Look] = .12f * tug;
    k[RX] = .16f - .06f * up, k[RY] = -.72f + .70f * up + .06f * tug, k[RZ] = .42f - .02f * up;
    k[LX] = -.18f + .08f * up, k[LY] = -.74f + .66f * up - .06f * tug, k[LZ] = .40f, k[Open] = .5f;
    k[RFX] = .19f, k[RFZ] = -.40f, k[RFP] = 1.12f, k[LFX] = -.22f, k[LFZ] = .14f;
    shape(k, p.angle, 0, 0, rig, bones);
}
void clutch(const Player &p, const Rig &rig, Frame *bones) {
    const Player::Clutch &c = p.clutch;
    const float sway = sinf(5.3f * c.time), quick = sinf(8.7f * c.time + 1), push = smooth(c.push), teeth = smooth(c.teeth);
    const float tear = c.bite < .7f ? sinf(34 * c.bite) * (1 - c.bite / .7f) : 0; // The mouth pulls from side to side.
    const float off = c.shove < .6f ? smooth(c.shove / .10f) : 0;                 // Pushed away with both hands.
    float k[Parts] = {};
    auto feet = [&](float rx, float rz, float rp, float lx, float lz, float lp) {
        k[RFX] = rx, k[RFZ] = rz, k[RFP] = rp, k[LFX] = lx, k[LFZ] = lz, k[LFP] = lp;
    };
    if (c.mouth) { // All its weight on the other one, and the head goes for the neck.
        const float snap = .07f * sinf(11 * c.time) * (1 - .5f * teeth);
        k[HipX] = .045f * sway, k[HipZ] = .02f + .14f * teeth - .12f * push, k[Drop] = .07f + (1.1f * std::max(0.f, c.over) - .01f) * teeth;
        k[Yaw] = .11f * sway, k[Pitch] = .06f + .10f * teeth;
        k[Bend] = .20f + (.27f + 1.6f * c.over) * teeth - .30f * push, k[Twist] = .10f * quick + .10f * tear;
        // To the other side of its own: they are face to face.
        k[Side] = c.side * (.05f + .20f * teeth), k[Look] = c.side * -.45f * teeth + .18f * tear;
        k[Nod] = .22f + .66f * teeth + snap + .06f * tear - .36f * push;
        k[RX] = .24f, k[RY] = -.06f, k[RZ] = .62f, k[LX] = -.24f, k[LY] = -.06f, k[LZ] = .62f, k[Open] = .55f;
        feet(.13f, -.24f, .45f, -.13f, .10f, 0);
    } else { // The trunk away, a foot behind, and both hands on it.
        k[HipX] = .045f * sway, k[HipZ] = -.05f - .02f * teeth + .10f * push + .08f * off, k[Drop] = .11f + .03f * teeth;
        k[Yaw] = .11f * sway, k[Pitch] = -.03f + .06f * off;
        k[Bend] = -.06f - .10f * teeth + .24f * push + .30f * off, k[Twist] = .14f * sway + .06f * quick + .14f * tear;
        k[Side] = c.side * (.05f + .16f * teeth), k[Look] = -c.side * .30f * teeth;
        k[Nod] = -.02f - .20f * teeth - (c.bite < .5f ? .16f : 0) + .15f * off;
        const float out = .58f + .10f * push + .32f * off;
        k[RX] = .15f, k[RY] = .02f, k[RZ] = out, k[LX] = -.15f, k[LY] = -.06f, k[LZ] = out, k[Open] = .45f;
        feet(.17f, -.30f, .60f, -.15f, .14f, 0);
    }
    shape(k, p.angle, 0, 0, rig, bones);
}
Lead leadOf(const Player &zombie, const Rig &rig, const Vector3 *rest, float time) {
    using R = Ragdoll;
    const Player::Grasp &g = zombie.grasp;
    const Finisher &move = finishOf(g.by);
    Lead out{};
    if (time >= move.loose)
        return out;
    const Path &way = paths[g.by - BodySlam];
    float k[VParts];
    between(way.keys, way.count, time, k);
    out.wring = k[Wring];
    // Of the player: how much larger than common it is. Of the zombie: the length of its trunk with the head, and its legs.
    const float ratio = g.scale / bodyScale, own = zombie.scale;
    const float angle = g.angle + spun(g.by, time);
    const V ahead = forward(angle), right = forward(angle - pi / 2);
    auto toBody = [&](V v) { return (V{g.x, 0, g.z} + v - V{zombie.x, 0, zombie.z}) / own; };
    const float face = move.behind ? 1.f : -1.f, upside = smooth((g.by == Suplex ? -k[Tilt] : g.by == BodySlam ? k[Tilt] : k[Roll]) / pi);
    const float hips = rig.hip.y * own, head = (rest[R::Top].y + .05f - rig.hip.y) * own;
    // Standing, the feet of a tall one are still on the floor. Upside down, it is its head that touches it.
    float high = k[Y] * hips / (.937f * bodyScale);
    // The waist follows the lifter through the arch, even when the two are very different heights.
    if (g.by == Suplex)
        high += (k[Y] * ratio - high) * inside(time, .81f, .33f, .23f, 1.64f);
    high += upside * (k[Y] + head - .80f - high);
    const V centre = right * (k[X] * ratio) + ahead * (k[Z] * ratio) + up * high;
    const V front = forward(angle + (face > 0 ? 0 : pi) + k[Turn]);
    auto place = [&](int joint, float tilt) {
        const V r = (rest[joint] - V{0, rig.hip.y, rig.hip.z}) * own;
        V u = up * cosf(tilt) + front * sinf(tilt);
        const V n = front * cosf(tilt) - up * sinf(tilt), side = Vector3Normalize(Vector3CrossProduct(u, n)); // Its left.
        const V leftwards = side * (Vector3DotProduct(side, right) > 0 ? -1.f : 1.f);
        const V l = side * cosf(k[Roll]) + u * (Vector3DotProduct(side, right) > 0 ? sinf(k[Roll]) : -sinf(k[Roll]));
        u = u * cosf(k[Roll]) + leftwards * sinf(k[Roll]);
        return toBody(centre + l * r.x + u * r.y + n * r.z);
    };
    auto lead = [&](int joint, V to, float pull) { out.to[joint] = to, out.pull[joint] = pull; };
    if (g.by != HammerSpin) {
        for (int j : {0, 1}) {
            lead(R::Hip + j, place(R::Hip + j, .4f * k[Tilt]), k[HipPull]);
            lead(R::Shoulder + j, place(R::Shoulder + j, k[Tilt]), k[ChestPull]);
        }
        lead(R::Top, place(R::Top, k[Tilt]) + right * (k[Tip] * .22f), k[HeadPull]);
    }
    const V floor[2] = {right * (face > 0 ? .11f : -.11f), right * (face > 0 ? -.11f : .11f)};
    for (int j : {0, 1}) {
        auto foot = [&](float z, float pull) { lead(R::Ankle + j, toBody((floor[j] + ahead * z) * ratio + up * (rig.ankle.y * own)), pull); };
        if (g.by == Suplex) {
            if (time < .9f)
                foot(.42f, .5f * inside(time, move.grab, .08f, .1f, .9f));
            else {
                const float tilt = .82f * k[Tilt] + (j ? .16f : -.16f), pull = .38f * inside(time, .9f, .2f, .14f, move.loose);
                lead(R::Knee + j, place(R::Knee + j, tilt - .23f), pull);
                lead(R::Ankle + j, place(R::Ankle + j, tilt), .6f * pull);
            }
        } else if (g.by == BodySlam) {
            float legs[3];
            between(slamLegs, int(std::size(slamLegs)), time, legs);
            const float kick = (j ? .30f : -.30f) * sinf((time - 1.15f) * 13) * inside(time, 1.15f, .2f, .06f, move.kill), apart = j ? .14f : -.14f;
            lead(R::Knee + j, place(R::Knee + j, legs[1] + apart + kick), legs[2]);
            if (time > .95f)
                lead(R::Ankle + j, place(R::Ankle + j, legs[1] + apart + .6f * kick), .6f * legs[2]);
            else // It staggers back from the knee.
                foot(.66f + .20f * smooth((time - .44f) / .22f), .6f * inside(time, .26f, .05f, .12f, .92f));
        } else if (g.by == HeadJob) { // On its knees, with the feet between those of the player.
            foot(time < .80f ? .52f : .06f, time < .80f ? .5f * inside(time, .50f, .05f, .2f, .80f) : .10f * inside(time, .95f, .2f, .2f, 2.95f));
            lead(R::Knee + j, toBody((floor[j] * 1.5f + ahead * .52f) * ratio + up * (.07f * own)), .30f * inside(time, .95f, .15f, .2f, 2.95f));
            // The hands go for the arm around the neck.
            const V neck = place(R::Shoulder, k[Tilt]) * .5f + place(R::Shoulder + 1, k[Tilt]) * .5f;
            lead(R::Wrist + j, neck + (ahead * .22f + up * .06f + right * (j ? -.10f : .10f)) / own, .06f * inside(time, .85f, .2f, .15f, 2.50f));
        } else if (g.by == HammerSpin) {
            // By the ankles: off the floor, up to the chest of the player, and all around.
            const float rise = smooth((time - .40f) / .38f), out = smooth((time - .72f) / .5f);
            const float z = .72f - .28f * rise - .20f * out, y = .10f + .82f * rise + .10f * out + .06f * smooth((time - 1.8f) / .5f);
            const V feet = (ahead * z + up * y) * ratio;
            lead(R::Ankle + j, toBody(feet + right * ((j ? .095f : -.095f) * ratio)), inside(time, .32f, .10f, .01f, 9.f));
            // It falls on its back, and the spin lifts it, a little behind the hands.
            const float fall = std::clamp((time - .36f) / .42f, 0.f, 1.f), fast = smooth((time - 1.0f) / 1.1f);
            const float slope = pi / 2 - (pi / 2 + .55f) * fall * fall + .48f * fast;
            auto along = [&](int joint, float pull) {
                const float far = (rest[joint].y - rig.ankle.y) * own;
                const V out = forward(angle - .13f * far * smooth((time - spinFrom) / .5f));
                lead(joint, toBody(feet + (out * cosf(slope) + up * sinf(slope)) * far + right * (rest[joint].x * own)), pull * inside(time, .36f, .12f, .01f, 9.f));
            };
            along(R::Hip + j, .5f), along(R::Shoulder + j, .4f);
            if (j)
                along(R::Top, .15f);
        } else {
            // Off the floor when the arm goes in, and at the kick.
            const float up = inside(time, .42f, .08f, .10f, .70f);
            foot(.80f + .05f * float(j), .5f * inside(time, .30f, .08f, .06f, 2.27f) * (1 - .95f * up));
            // It holds what is left of its belly.
            const V belly = place(R::Waist, .7f * k[Tilt]) + (front * .14f + right * (j ? .07f : -.07f)) / own;
            lead(R::Wrist + j, belly, .06f * inside(time, 1.40f, .2f, .1f, 2.24f));
        }
    }
    return out;
}
// The hand j to a point of the space of the body, as far as the weight says.
static void lay(const Rig &rig, Frame *bones, int j, V to, float weight) {
    if (weight <= 0)
        return;
    const float sign = j ? 1.f : -1.f;
    const int i = 5 * j;
    const V shoulderRest = mirror(rig.shoulder, sign), elbowRest = mirror(rig.elbow, sign), handRest = mirror(rig.wrist, sign);
    const V shoulder = bones[Arm + i].point(shoulderRest), old = bones[Forearm + i].point(elbowRest), lateral = bones[Arm + i].x;
    V elbow, wrist = bones[Forearm + i].point(handRest);
    reachFor(rig, shoulder, Vector3Lerp(wrist, to, weight), Vector3Normalize(old - shoulder), elbow, wrist);
    bones[Arm + i] = placed(shoulderRest, elbowRest, shoulder, elbow, lateral);
    bones[Forearm + i] = placed(elbowRest, handRest, elbow, wrist, lateral);
    bones[LeftHand + j] = placed(handRest, handRest + mirror(rig.hand, sign), wrist, wrist + Vector3Normalize(wrist - elbow), lateral);
}
// A point of the space of one body, in the space of another.
static V across(V v, const Player &from, const Player &to) {
    return (v * from.scale + V{from.x - to.x, from.lift - to.lift, from.z - to.z}) / to.scale;
}
void clutchHands(const Player &p, const Rig &rig, Frame *bones, const Player &other, const Rig &otherRig, const Frame *body) {
    const Player::Clutch &c = p.clutch;
    const float w = smooth(c.hold);
    for (int j : {0, 1}) {
        const float x = j ? -1.f : 1.f; // Face to face, the right hand meets the left side.
        if (c.mouth) // The shoulders of the other one, from above.
            lay(rig, bones, j, across(body[Spine].point({.17f * x, otherRig.shoulder.y + .05f, .03f}), other, p), w);
        else if (j == (c.side > 0 ? 1 : 0)) // Under the jaw, on the side it comes from. With the teeth in, it slips.
            lay(rig, bones, j, across(Vector3Lerp(body[Head].point({.05f * x, otherRig.neck.y + .05f, otherRig.eyes.z - .01f}),
                                                  body[Spine].point({.13f * x, otherRig.shoulder.y + .02f, .10f}), smooth((c.teeth - .75f) / .25f)), other, p), w);
        else // And the chest.
            lay(rig, bones, j, across(body[Spine].point({.11f * x, otherRig.shoulder.y - .08f, .12f}), other, p), w);
    }
}
void takeHold(const Player &p, const Rig &rig, Frame *bones, const Player &zombie, const Rig &other, const Frame *body) {
    const float t = zombie.grasp.time;
    auto hand = [&](int j, V to, float weight) { lay(rig, bones, j, across(to, zombie, p), weight); };
    switch (zombie.grasp.by) {
    case Suplex:
        for (int j : {0, 1}) {
            const float x = j ? 1.f : -1.f;
            hand(j, body[Spine].point({.18f * x, other.shoulder.y + .05f, .02f}), inside(t, .08f, .10f, .15f, .60f));
            hand(j, body[Pelvis].point({.11f * x, other.hip.y + .15f, .09f}), inside(t, .45f, .21f, .16f, 1.61f));
        }
        break;
    case BodySlam: // Both shoulders, and then the arms around the waist, until it is pushed away.
        for (int j : {0, 1}) {
            const float x = j ? -1.f : 1.f;
            hand(j, body[Spine].point({.18f * x, other.shoulder.y + .06f, .04f}), inside(t, .10f, .10f, .12f, .60f));
            hand(j, body[Pelvis].point({.18f * x, other.hip.y + .15f, -.01f}), inside(t, .56f, .16f, .10f, 2.08f));
        }
        break;
    case HeadJob: // The palm over the face, and an arm around the neck.
        hand(0, body[Spine].point({-.18f, other.shoulder.y + .05f, .02f}), inside(t, .08f, .1f, .15f, .62f));
        hand(1, body[Spine].point({.18f, other.shoulder.y + .05f, .02f}), inside(t, .08f, .1f, .15f, .62f));
        hand(0, body[Head].point({-.10f, other.eyes.y - .03f, other.eyes.z - .02f}), inside(t, .62f, .16f, .03f, 2.55f));
        hand(1, body[Spine].point({-.05f, other.neck.y - .06f, other.neck.z + .13f}), inside(t, .62f, .2f, .08f, 2.54f));
        break;
    case HammerSpin:
        for (int j : {0, 1})
            hand(j, body[Shin + 5 * (1 - j)].point(mirror(other.ankle + V{0, .08f, .03f}, j ? -1.f : 1.f)), inside(t, .24f, .12f, .04f, 2.47f));
        break;
    default: // A shoulder with the left hand, and the right one in the belly. Then both.
        hand(1, body[Spine].point({-.17f, other.shoulder.y + .05f, .03f}), inside(t, .14f, .14f, .10f, 1.02f));
        for (int j : {0, 1}) {
            const float x = .01f + (j ? -.06f : .05f) * smooth((t - .98f) / .1f);
            hand(j, body[Spine].point({x, other.hip.y + .19f, .07f}), inside(t, j ? .98f : .32f, .08f, .05f, 1.27f));
        }
    }
}
