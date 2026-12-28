#include "goods.h"
#include "lofts.h"
#include <cstring>
#include <functional>

namespace {
// Strips of the texture, in the order of scripts/objetos.py.
enum Skin {
    TshirtTop, JacketTop, JeansTop, VestFront, BalaclavaTop, ScarfTop, ShemaghTop, TinLid, BarTop, RiceTop,
    GauzePacket, WhiteRoll, TanRoll, PainBox, NauseaBox, AntibioticBox, CapsuleBlister, PillBlister, TowelTop, SawSteel,
    TapeRoll, CapCloth, Magazine, GreenPack, RedPack, WaterWrap, BeansWrap, AntisepticWrap, BetaWrap, SleepWrap,
    SedativeWrap, MoodWrap, ShellWrap, BatteryWrap, CanWrap,
    Cotton, Leather, Denim, RedCloth, Olive, DarkOlive, Knit, Webbing, Rubber, HelmetShell, PadShell, BeltLeather, Gauze,
    TanGauze, Silver, Gold, OrangeCloth, Terry, Rope, DuctTape, KnurledGrip, BlackPlastic, WhitePlastic, BluePlastic,
    RedPlastic, YellowPlastic, ClearPlastic, Cardboard, Steel, Brass, GunMetal, Walnut, HammerWood, PineBoard, EndGrain,
    KitchenBlade, TanShell, GreyShell
};
using Outline = std::vector<Vector2>; // Seen from above: x to the right and z down.

float noise(int a, int b) {
    const float s = sinf(float(a) * 12.99f + float(b) * 78.23f) * 43758.5f;
    return s - floorf(s) - .5f;
}
// A rectangle with round corners.
Outline rounded(float halfX, float halfZ, float r, int steps = 3) {
    Outline out;
    for (int corner = 0; corner < 4; corner++)
        for (int k = 0; k <= steps; k++) {
            const float a = (corner + float(k) / steps) * PI / 2;
            const float sx = corner == 0 || corner == 3 ? 1.f : -1.f, sz = corner < 2 ? 1.f : -1.f;
            out.push_back({sx * (halfX - r) + r * cosf(a), sz * (halfZ - r) + r * sinf(a)});
        }
    return out;
}
Outline oval(float halfX, float halfZ, int sides = 14) {
    Outline out;
    for (int k = 0; k < sides; k++)
        out.push_back({halfX * cosf(k * 2 * PI / sides), halfZ * sinf(k * 2 * PI / sides)});
    return out;
}
Outline moved(Outline out, float x, float z) {
    for (Vector2 &p : out)
        p.x += x, p.y += z;
    return out;
}
struct Slab {
    float low, high;    // Heights.
    float bevel = .004f;
    float dome = 0;     // The middle is this much higher.
    float rough = 0;    // How far each point may leave its place: cloth.
    int side = -1;      // Strip of the rim. By default the edge of the drawing goes down it.
};
struct Drum {
    struct Station {
        float y, r;
    };
    int sides = 12;
    int top = -1, bottom = -1; // Strips of the ends, seen from above. By default the same one.
    float wideX = 1, wideZ = 1;
    float square = 2; // 2 is round. More than 4, a box with round corners.
    float rough = 0;
};
struct Maker : Builder {
    Maker() { columns = 4, rows = 20; }
    size_t mark() const { return corners.size(); }
    // Turns, moves or scales everything made after a mark.
    void place(size_t from, Matrix m) {
        for (size_t i = from; i < corners.size(); i++)
            corners[i].at = Vector3Transform(corners[i].at, m);
    }
    void put(size_t from, float x, float y, float z, float yaw = 0) {
        place(from, MatrixMultiply(MatrixRotateY(yaw * DEG2RAD), MatrixTranslate(x, y, z)));
    }
    // Flat on the floor with a drawing seen from above. The outline can be hollow, but every point must see its middle.
    void slab(int skin, Outline out, const Slab &s) {
        float area = 0;
        Vector2 lo{9, 9}, hi{-9, -9};
        for (size_t i = 0; i < out.size(); i++) {
            const Vector2 a = out[i], b = out[(i + 1) % out.size()];
            area += a.x * b.y - b.x * a.y;
            lo = {std::min(lo.x, a.x), std::min(lo.y, a.y)}, hi = {std::max(hi.x, a.x), std::max(hi.y, a.y)};
        }
        if (area < 0)
            std::reverse(out.begin(), out.end());
        const Vector2 mid{(lo.x + hi.x) / 2, (lo.y + hi.y) / 2};
        const float bevel = std::min(s.bevel, (s.high - s.low) * .49f);
        struct Level {
            float in, share, y; // Metres inwards, or the share of the way that is left to the middle.
        };
        std::vector<Level> levels = {{bevel, 1, s.low}, {0, 1, s.low + bevel}, {0, 1, s.high - bevel}, {bevel, 1, s.high}};
        if (s.dome != 0 || s.rough > 0)
            levels.push_back({bevel, .78f, s.high + s.dome * .5f}), levels.push_back({bevel, .45f, s.high + s.dome * .85f});
        auto corner = [&](V p, int strip) { return Corner{p, spot(strip, (p.x - lo.x) / (hi.x - lo.x), (p.z - lo.y) / (hi.y - lo.y))}; };
        const int n = int(out.size());
        std::vector<std::vector<V>> rings;
        for (size_t l = 0; l < levels.size(); l++) {
            rings.emplace_back();
            for (int i = 0; i < n; i++) {
                const float dx = out[i].x - mid.x, dz = out[i].y - mid.y, far = std::max(hypotf(dx, dz), 1e-5f);
                const float keep = std::max(0.f, 1 - levels[l].in / far) * levels[l].share;
                V p{mid.x + dx * keep, levels[l].y, mid.y + dz * keep};
                if (s.rough > 0 && l) {
                    if (l > 2)
                        p.y += s.rough * noise(i, int(l) + 3);
                    else
                        p.x += s.rough * noise(i, 1), p.z += s.rough * noise(i, 2);
                }
                rings.back().push_back(p);
            }
        }
        for (size_t l = 0; l + 1 < rings.size(); l++)
            for (int i = 0; i < n; i++) {
                const int j = (i + 1) % n;
                const bool rim = s.side >= 0 && l < 3;
                auto on = [&](size_t ring, int k) {
                    const V p = rings[ring][k];
                    if (!rim)
                        return corner(p, skin);
                    const float u = float(k == 0 && j == 0 ? n : k) / n;
                    return Corner{p, spot(s.side, u, float(ring) / 3)};
                };
                face(on(l, i), on(l + 1, i), on(l + 1, j));
                face(on(l, i), on(l + 1, j), on(l, j));
            }
        const V peak{mid.x, s.high + s.dome, mid.y}, base{mid.x, s.low, mid.y};
        const int under = s.side >= 0 ? s.side : skin;
        for (int i = 0; i < n; i++) {
            const int j = (i + 1) % n;
            face(corner(rings.back()[i], skin), corner(peak, skin), corner(rings.back()[j], skin));
            face(corner(rings[0][i], under), corner(rings[0][j], under), corner(base, under));
        }
    }
    void box(int skin, float x, float y, float z, float halfX, float halfY, float halfZ, float r = .004f) {
        slab(skin, moved(rounded(halfX, halfZ, r, 1), x, z), {y - halfY, y + halfY, r * .7f});
    }
    // Standing, with a drawing unrolled around it: its middle is the front. From the bottom up.
    void drum(int skin, const std::vector<Drum::Station> &at, const Drum &d = {}) {
        const float low = at.front().y, high = at.back().y;
        auto point = [&](size_t s, int k) {
            const float a = (float(k) / d.sides - .5f) * 2 * PI, c = cosf(a), q = sinf(a);
            const float grow = d.square == 2 ? 1 : powf(powf(fabsf(c), d.square) + powf(fabsf(q), d.square), -1 / d.square);
            const float r = at[s].r * grow + d.rough * noise(k % d.sides, int(s) + 5);
            return V{r * q * d.wideX, at[s].y, r * c * d.wideZ};
        };
        auto on = [&](size_t s, int k) { return Corner{point(s, k), spot(skin, float(k) / d.sides, 1 - (at[s].y - low) / (high - low))}; };
        for (size_t s = 0; s + 1 < at.size(); s++)
            for (int k = 0; k < d.sides; k++) {
                face(on(s, k), on(s + 1, k + 1), on(s + 1, k));
                face(on(s, k), on(s, k + 1), on(s + 1, k + 1));
            }
        for (int end : {0, 1}) {
            const size_t s = end ? at.size() - 1 : 0;
            const int strip = end ? d.top : d.bottom;
            const float r = std::max(at[s].r, 1e-5f);
            auto flat = [&](V p) {
                return strip < 0 ? Corner{p, spot(skin, .5f + .05f * p.x / r, end ? .03f : .97f)}
                                 : Corner{p, spot(strip, .5f + .5f * p.x / (r * d.wideX), .5f + .5f * p.z / (r * d.wideZ))};
            };
            const Corner centre = flat({0, at[s].y, 0});
            for (int k = 0; k < d.sides; k++)
                end ? face(flat(point(s, k)), flat(point(s, k + 1)), centre) : face(flat(point(s, k)), centre, flat(point(s, k + 1)));
        }
    }
    // Along a path. Side is the half size towards lateral, and tall across.
    void tube(int skin, const std::vector<V> &path, float side, float tall = 0, V lateral = {0, 1, 0}, int sides = 6, bool boxed = false) {
        Look look{skin, boxed ? Box : Round, sides};
        look.lateral = lateral;
        float length = 0, total = 0;
        for (size_t i = 1; i < path.size(); i++)
            total += Vector3Distance(path[i], path[i - 1]);
        std::vector<Ring> rings;
        for (size_t i = 0; i < path.size(); i++) {
            length += i ? Vector3Distance(path[i], path[i - 1]) : 0;
            rings.push_back({path[i], side, tall > 0 ? tall : side, length / total});
        }
        loft(look, rings);
    }
    // A band standing on its edge, as a belt around something.
    void strap(int skin, const std::vector<V> &path, float halfTall, float halfThick = .0012f, V lateral = {0, 1, 0}) {
        tube(skin, path, halfTall, halfThick, lateral, 4, true);
    }
    // On its side along X, from a drum made around the origin.
    void lay(size_t from, float x, float r, float z, float yaw = 0) {
        place(from, MatrixMultiply(MatrixMultiply(MatrixRotateX(PI / 2), MatrixRotateY((yaw + 90) * DEG2RAD)), MatrixTranslate(x, r, z)));
    }
};
std::vector<V> arc(float rx, float rz, float from, float to, int steps, float y) {
    std::vector<V> path;
    for (int k = 0; k <= steps; k++) {
        const float a = (from + (to - from) * k / steps) * DEG2RAD;
        path.push_back({rx * sinf(a), y, rz * cosf(a)});
    }
    return path;
}
// Clothes, folded.
void tshirt(Maker &m) {
    m.slab(Cotton, rounded(.146f, .116f, .018f), {0, .014f, .006f, 0, .004f});
    m.slab(Cotton, rounded(.143f, .113f, .018f), {.0125f, .026f, .006f, 0, .004f});
    m.slab(TshirtTop, rounded(.148f, .118f, .020f), {.024f, .036f, .006f, .004f, .004f});
    std::vector<V> collar = arc(.052f, .036f, -90, 90, 10, .040f);
    for (V &p : collar)
        p.z -= .108f;
    m.tube(Cotton, collar, .0030f, .0050f);
}
void jacket(Maker &m) {
    m.slab(Leather, rounded(.235f, .168f, .035f), {0, .026f, .011f, 0, .010f});
    m.slab(JacketTop, rounded(.246f, .176f, .040f), {.022f, .050f, .012f, .012f, .008f});
    for (float s : {-1.f, 1.f}) { // The sleeves, folded over the front, and the collar.
        size_t at = m.mark();
        m.slab(Leather, rounded(.036f, .125f, .025f), {0, .024f, .010f, .008f, .008f});
        m.slab(Leather, moved(rounded(.038f, .017f, .008f), 0, .118f), {.001f, .030f, .008f, .002f});
        m.put(at, s * .185f, .046f, .030f, s * -7);
        at = m.mark();
        m.slab(Leather, {{-.062f, -.030f}, {.050f, -.034f}, {.062f, .010f}, {.010f, .040f}, {-.050f, .022f}}, {0, .012f, .005f, .003f});
        m.place(at, MatrixMultiply(MatrixScale(-s, 1, 1), MatrixIdentity()));
        if (s > 0) // Mirrored: the faces must still look outwards.
            for (size_t i = at; i < m.corners.size(); i += 3)
                std::swap(m.corners[i + 1], m.corners[i + 2]);
        m.put(at, s * .058f, .058f, -.128f, s * -14);
    }
    m.box(Brass, 0, .066f, .005f, .0035f, .003f, .125f, .002f); // The zipper.
    m.box(Brass, 0, .070f, -.105f, .006f, .003f, .012f, .002f);
}
void jeans(Maker &m) {
    m.slab(Denim, rounded(.190f, .122f, .022f), {0, .018f, .008f, 0, .006f});
    m.slab(Denim, rounded(.186f, .118f, .022f), {.016f, .034f, .008f, 0, .006f});
    m.slab(JeansTop, rounded(.198f, .126f, .022f), {.032f, .052f, .009f, .005f, .005f});
    for (float x : {-.165f, -.075f, .075f, .165f}) // Belt loops.
        m.box(Denim, x, .056f, -.106f, .006f, .0035f, .021f, .003f);
    const size_t at = m.mark();
    m.drum(Brass, {{.053f, .009f}, {.058f, .008f}}, {8});
    m.put(at, 0, 0, -.110f);
}
void boots(Maker &m) {
    for (float s : {-1.f, 1.f}) {
        const size_t at = m.mark();
        const Outline sole = {{-.034f, -.13f}, {-.042f, -.10f}, {-.036f, -.03f}, {-.049f, .06f}, {-.046f, .11f}, {-.026f, .143f}, {.004f, .150f},
                              {.034f, .136f}, {.047f, .10f}, {.048f, .05f}, {.036f, -.03f}, {.040f, -.10f}, {.030f, -.13f}, {0, -.142f}};
        m.slab(Rubber, sole, {0, .022f, .003f});
        m.slab(Rubber, moved(rounded(.036f, .034f, .012f), 0, -.098f), {0, .034f, .003f}); // The heel.
        Look upper{Leather, Round, 12};
        upper.lateral = {1, 0, 0};
        m.loft(upper, {{{0, .030f, -.128f}, .022f, .018f, 0}, {{0, .058f, -.120f}, .036f, .044f, .1f}, {{0, .066f, -.07f}, .038f, .052f, .3f}, {{0, .062f, -.01f}, .038f, .050f, .5f},
                       {{0, .050f, .05f}, .043f, .038f, .7f}, {{0, .043f, .10f}, .042f, .029f, .85f}, {{0, .038f, .132f}, .028f, .022f, .95f}, {{0, .034f, .144f}, .008f, .010f, 1}});
        m.tube(Leather, {{0, .06f, -.066f}, {0, .12f, -.070f}, {0, .17f, -.074f}, {0, .205f, -.076f}}, .043f, .052f, {1, 0, 0}, 12);
        m.tube(Webbing, {{0, .200f, -.076f}, {0, .212f, -.077f}}, .046f, .055f, {1, 0, 0}, 12); // The padded collar, and its dark hole.
        m.tube(BlackPlastic, {{0, .2115f, -.077f}, {0, .2135f, -.077f}}, .036f, .045f, {1, 0, 0}, 12);
        for (int k = 0; k < 6; k++) { // Laces, up the front.
            const float t = k / 5.f, y = .098f + .095f * t, z = .024f - .050f * std::min(1.f, t * 1.7f);
            m.tube(TanGauze, {{-.021f, y, z - .004f}, {0, y + .003f, z + .0035f}, {.021f, y, z - .004f}}, .0028f, 0, {0, 1, 0}, 5);
        }
        m.put(at, s * .062f, 0, s * .008f, s * 5);
    }
}
void cap(Maker &m) {
    m.drum(CapCloth, {{.004f, .088f}, {.030f, .091f}, {.060f, .086f}, {.085f, .070f}, {.102f, .046f}, {.111f, .020f}, {.113f, .004f}}, {18, -1, -1, 1, 1.08f});
    m.drum(RedCloth, {{.111f, .008f}, {.117f, .0065f}, {.119f, .002f}}, {8});
    std::vector<Ring> brim;
    for (int k = 0; k <= 6; k++) { // Wide in the middle and bent down at the sides.
        const float t = k / 6.f;
        brim.push_back({{0, .013f - .006f * t, .066f + .099f * t}, .078f * sqrtf(1 - .80f * t * t * t), .0022f, .1f + .8f * t, 0, -.010f});
    }
    m.loft({RedCloth, Sheet}, brim);
}
void helmet(Maker &m) {
    m.drum(HelmetShell, {{.040f, .118f}, {.050f, .124f}, {.085f, .124f}, {.120f, .115f}, {.150f, .092f}, {.170f, .060f}, {.180f, .025f}, {.181f, .004f}}, {20, -1, -1, .94f, 1.08f});
    m.drum(Rubber, {{.034f, .114f}, {.044f, .1195f}}, {20, -1, -1, .945f, 1.085f}); // The rim.
    for (float s : {-1.f, 1.f}) {
        size_t at = m.mark();
        m.drum(HelmetShell, {{.004f, .040f}, {.012f, .046f}, {.060f, .050f}, {.078f, .040f}}, {10, -1, -1, .32f, 1.25f}); // Over the ears.
        m.put(at, s * .104f, 0, -.022f);
        m.box(BlackPlastic, s * .1165f, .076f, -.010f, .0055f, .008f, .060f, .003f); // Rails.
        for (int k = 0; k < 4; k++)
            m.box(BlackPlastic, s * .1200f, .076f, -.052f + k * .028f, .0045f, .010f, .006f, .002f);
        m.strap(Webbing, {{s * .096f, .020f, .020f}, {s * .070f, .006f, .052f}, {s * .020f, .003f, .070f}, {0, .003f, .072f}}, .008f, .0014f);
    }
    m.box(BlackPlastic, 0, .102f, .124f, .021f, .022f, .010f, .004f); // Where the night vision hangs.
    m.box(GunMetal, 0, .102f, .135f, .010f, .012f, .004f, .002f);
}
void balaclava(Maker &m) {
    m.slab(BalaclavaTop, {{-.072f, .118f}, {-.082f, .075f}, {-.088f, .010f}, {-.084f, -.050f}, {-.062f, -.092f}, {-.026f, -.110f}, {.026f, -.110f}, {.062f, -.092f},
                          {.084f, -.050f}, {.088f, .010f}, {.082f, .075f}, {.072f, .118f}, {0, .108f}}, {0, .016f, .007f, .010f, .004f});
    std::vector<V> eyes = arc(.063f, .019f, 0, 360, 16, .0245f);
    for (V &p : eyes)
        p.z -= .031f, p.y -= .9f * p.x * p.x;
    m.tube(Knit, eyes, .0030f, .0040f, {0, 1, 0}, 5);
}
void scarf(Maker &m) {
    m.slab(RedCloth, rounded(.112f, .072f, .020f), {0, .020f, .009f, 0, .006f});
    m.slab(ScarfTop, rounded(.118f, .078f, .022f), {.017f, .042f, .010f, .006f, .006f});
    const size_t at = m.mark();
    m.slab(ScarfTop, rounded(.036f, .080f, .008f), {0, .012f, .005f, .003f, .003f}); // The end that hangs, with its fringe.
    for (int k = 0; k < 8; k++)
        m.tube(k % 2 ? Cotton : RedCloth, {{-.031f + k * .0088f, .004f, .076f}, {-.031f + k * .0088f, .003f, .096f + .006f * noise(k, 3)}}, .0024f, 0, {0, 1, 0}, 4);
    m.put(at, .052f, .043f, .012f, 10);
}
void vest(Maker &m) {
    const Outline shape = {{-.195f, .215f}, {-.205f, .10f}, {-.200f, .02f}, {-.150f, -.03f}, {-.140f, -.10f}, {-.150f, -.225f}, {-.080f, -.232f}, {-.062f, -.165f}, {0, -.145f},
                           {.062f, -.165f}, {.080f, -.232f}, {.150f, -.225f}, {.140f, -.10f}, {.150f, -.03f}, {.200f, .02f}, {.205f, .10f}, {.195f, .215f}, {0, .228f}};
    m.slab(DarkOlive, shape, {0, .040f, .010f, 0, 0, Webbing});
    m.slab(VestFront, shape, {.036f, .062f, .012f, .012f, .003f});
    for (int k = 0; k < 3; k++) { // Magazine pouches with their flaps.
        const float x = -.105f + .105f * k;
        m.box(DarkOlive, x, .086f, .125f, .044f, .020f, .062f, .008f);
        m.box(Olive, x, .108f, .088f, .046f, .005f, .030f, .005f);
        m.box(BlackPlastic, x, .114f, .110f, .010f, .003f, .008f, .002f);
    }
    for (float s : {-1.f, 1.f}) { // Shoulder pads and side straps.
        m.box(Webbing, s * .113f, .066f, -.175f, .032f, .010f, .048f, .008f);
        m.box(Webbing, s * .205f, .032f, .075f, .012f, .008f, .040f, .004f);
    }
}
void glove(Maker &m) {
    m.slab(Leather, {{-.040f, .085f}, {-.036f, .030f}, {-.045f, -.010f}, {-.040f, -.034f}, {.040f, -.034f}, {.045f, -.005f}, {.038f, .035f}, {.043f, .085f}}, {0, .020f, .008f, .006f, .002f});
    m.slab(Walnut, moved(rounded(.044f, .014f, .005f), .001f, .080f), {.001f, .026f, .005f}); // The cuff.
    const float x[] = {-.031f, -.0105f, .0105f, .030f}, reach[] = {.072f, .086f, .081f, .062f};
    for (int k = 0; k < 4; k++) {
        const float open = (x[k]) * .25f;
        m.tube(Leather, {{x[k], .011f, -.018f}, {x[k] + open * .5f, .013f, -.034f - reach[k] * .5f}, {x[k] + open, .010f, -.030f - reach[k]}, {x[k] + open, .009f, -.037f - reach[k]}}, .0095f, .0100f, {0, 1, 0}, 7);
    }
    m.tube(Leather, {{.030f, .011f, .030f}, {.056f, .012f, .006f}, {.069f, .010f, -.020f}, {.071f, .009f, -.028f}}, .0095f, .0110f, {0, 1, 0}, 7);
}
void gloves(Maker &m) {
    size_t at = m.mark();
    glove(m);
    m.put(at, -.040f, 0, .018f, 10);
    at = m.mark();
    glove(m);
    m.put(at, .045f, .004f, .012f, -24);
}
void shemagh(Maker &m) {
    m.slab(TanGauze, rounded(.138f, .106f, .014f), {0, .014f, .006f, 0, .005f});
    m.slab(ShemaghTop, rounded(.142f, .110f, .014f), {.012f, .032f, .008f, .005f, .005f});
    for (float s : {-1.f, 1.f})
        for (int k = 0; k < 9; k++) // Tassels.
            m.tube(k % 3 ? Gauze : Knit, {{s * .138f, .010f, -.092f + k * .023f}, {s * (.150f + .004f * noise(k, 7)), .003f, -.092f + k * .023f + .008f * noise(k, 9)}}, .0022f, 0, {0, 1, 0}, 4);
}
void glasses(Maker &m) {
    for (float s : {-1.f, 1.f}) {
        const size_t at = m.mark();
        m.slab(ClearPlastic, {{-.031f, -.018f}, {.028f, -.020f}, {.034f, -.004f}, {.028f, .017f}, {.004f, .022f}, {-.022f, .015f}, {-.033f, 0}}, {-.0012f, .0012f, .001f});
        m.tube(BlackPlastic, {{-.033f, .001f, -.018f}, {0, .001f, -.0215f}, {.030f, .001f, -.021f}, {.036f, .001f, -.004f}}, .0032f, 0, {0, 1, 0}, 5); // The brow.
        m.place(at, MatrixMultiply(MatrixRotateX(PI / 2 - .12f), MatrixTranslate(0, 0, 0)));
        if (s < 0) { // The other eye is the mirror of this one.
            m.place(at, MatrixScale(-1, 1, 1));
            for (size_t i = at; i < m.corners.size(); i += 3)
                std::swap(m.corners[i + 1], m.corners[i + 2]);
        }
        m.put(at, s * .040f, .025f, .060f, s * 14);
        m.strap(BlackPlastic, {{s * .075f, .040f, .050f}, {s * .079f, .038f, .010f}, {s * .077f, .032f, -.050f}, {s * .072f, .012f, -.090f}}, .0045f, .0016f);
        m.box(OrangeCloth, s * .077f, .037f, -.020f, .0022f, .0036f, .022f, .001f);
    }
    m.tube(BlackPlastic, {{-.010f, .037f, .069f}, {0, .040f, .071f}, {.010f, .037f, .069f}}, .0035f, 0, {0, 1, 0}, 5);
}
void neckGuard(Maker &m) { // Open in front.
    m.strap(DarkOlive, arc(.118f, .100f, 28, 332, 18, .042f), .040f, .011f);
    m.strap(Olive, arc(.136f, .116f, 50, 310, 16, .022f), .021f, .008f);
    m.strap(Webbing, arc(.119f, .101f, 26, 334, 18, .083f), .0040f, .0125f);
    m.strap(Webbing, arc(.1455f, .1255f, 60, 300, 14, .022f), .0050f, .0014f);
    m.box(BlackPlastic, -.046f, .046f, .098f, .012f, .012f, .006f, .003f);
}
// A stiff shell over padding, face up, with two straps that come around.
void pad(Maker &m, int shell, Outline shape, float tall, int straps, float from, float to, float wide) {
    m.slab(Webbing, shape, {0, tall * .42f, .006f});
    for (Vector2 &p : shape)
        p.x *= .90f, p.y *= .93f;
    m.slab(shell, shape, {tall * .36f, tall * .62f, .005f, tall * .38f});
    for (int k = 0; k < straps; k++) {
        const float z = from + (to - from) * (straps > 1 ? float(k) / (straps - 1) : .5f);
        m.strap(Webbing, {{-wide * .80f, tall * .34f, z}, {-wide * 1.10f, tall * .20f, z + .004f}, {-wide * 1.16f, .010f, z + .002f}, {-wide * .60f, .0035f, z + .010f}}, .0095f, .0013f, {0, 0, 1});
        m.strap(Webbing, {{wide * .80f, tall * .34f, z}, {wide * 1.10f, tall * .20f, z - .004f}, {wide * 1.16f, .010f, z}, {wide * .60f, .0035f, z + .006f}}, .0095f, .0013f, {0, 0, 1});
        m.box(BlackPlastic, wide * 1.02f, tall * .26f, z - .002f, .006f, .004f, .012f, .002f);
    }
}
void shoulderPads(Maker &m) {
    for (float s : {-1.f, 1.f}) {
        const size_t at = m.mark();
        pad(m, GreyShell, oval(.056f, .088f, 14), .050f, 1, .02f, .02f, .056f);
        for (int k = 0; k < 2; k++) { // Plates that slide over each other, down the arm.
            m.slab(GreyShell, moved(oval(.050f - .004f * k, .036f, 12), 0, .070f + .022f * k), {.016f - .006f * k, .026f - .006f * k, .004f, .011f});
        }
        m.put(at, s * .072f, 0, -.012f, s * -8);
    }
}
void elbowPads(Maker &m) {
    for (float s : {-1.f, 1.f}) {
        const size_t at = m.mark();
        pad(m, TanShell, oval(.043f, .072f, 14), .046f, 2, -.038f, .038f, .043f);
        m.slab(Rubber, oval(.022f, .027f, 10), {.038f, .046f, .003f, .004f});
        m.put(at, s * .056f, 0, s * .012f, s * 9);
    }
}
void kneePads(Maker &m) {
    for (float s : {-1.f, 1.f}) {
        const size_t at = m.mark();
        pad(m, TanShell, rounded(.050f, .090f, .032f), .046f, 2, -.050f, .050f, .050f);
        m.slab(DarkOlive, moved(rounded(.030f, .030f, .014f), 0, -.006f), {.038f, .050f, .004f, .005f});
        for (float z : {-.018f, -.006f, .006f})
            m.box(Rubber, 0, .0555f, z, .022f, .0025f, .0032f, .0015f);
        m.put(at, s * .063f, 0, s * .010f, s * -6);
    }
}
void shinGuards(Maker &m) {
    for (float s : {-1.f, 1.f}) {
        const size_t at = m.mark();
        pad(m, GreyShell, {{-.036f, .178f}, {-.043f, .06f}, {-.053f, -.09f}, {-.045f, -.155f}, {-.018f, -.182f}, {.018f, -.182f}, {.045f, -.155f}, {.053f, -.09f}, {.043f, .06f}, {.036f, .178f}, {0, .184f}},
            .046f, 2, -.06f, .10f, .048f);
        m.slab(PadShell, moved(oval(.044f, .044f, 12), 0, -.128f), {.030f, .040f, .004f, .014f}); // Over the knee.
        for (float x : {-.014f, .014f})
            m.box(Rubber, x, .047f, .040f, .0028f, .003f, .085f, .002f);
        m.put(at, s * .066f, 0, s * .004f, s * 4);
    }
}
void magazineGuard(Maker &m) { // Two magazines, rolled and taped.
    for (float s : {-1.f, 1.f}) {
        size_t at = m.mark();
        m.drum(Magazine, {{-.122f, .036f}, {.122f, .040f}}, {14, WhiteRoll, WhiteRoll, 1, .82f});
        for (float y : {-.082f, .0f, .082f})
            m.drum(DuctTape, {{y - .015f, .0385f}, {y - .014f, .0400f}, {y + .014f, .0405f}, {y + .015f, .0390f}}, {14, -1, -1, 1, .82f});
        m.lay(at, 0, .034f, s * .043f, s * 3);
    }
}
// A bag that lies on its back: body, flap and buckle.
void pouch(Maker &m, int cloth, int flap, float x, float z, float halfX, float halfZ, float tall) {
    m.slab(cloth, moved(rounded(halfX, halfZ, .010f), x, z), {0, tall, .009f, tall * .12f, .002f});
    m.slab(flap, moved(rounded(halfX * 1.04f, halfZ * .46f, .008f), x, z - halfZ * .58f), {tall * .84f, tall * 1.10f, .004f, .003f});
    m.strap(Webbing, {{x, tall * 1.08f, z - halfZ}, {x, tall * 1.18f, z - halfZ * .5f}, {x, tall * 1.18f, z}, {x, tall * 1.10f, z + halfZ * .42f}}, .0085f, .0014f, {1, 0, 0});
    m.box(BlackPlastic, x, tall * 1.20f, z - halfZ * .06f, .012f, .0035f, .010f, .002f);
}
void magazinePouch(Maker &m) {
    for (int k = 0; k < 3; k++) {
        const float x = -.066f + .066f * k;
        m.box(GunMetal, x, .020f, -.068f, .023f, .010f, .030f, .003f); // A magazine that shows.
        pouch(m, Olive, DarkOlive, x, .010f, .029f, .070f, .034f);
    }
    m.box(Webbing, 0, .004f, .030f, .099f, .004f, .012f, .002f);
}
void legPouch(Maker &m) {
    pouch(m, Olive, DarkOlive, 0, .030f, .088f, .115f, .062f);
    m.slab(DarkOlive, moved(rounded(.066f, .046f, .010f), 0, .085f), {.058f, .078f, .006f, .004f});
    m.box(Brass, 0, .083f, .048f, .056f, .002f, .002f, .001f);
    for (float s : {-1.f, 1.f}) // To the belt, and around the leg.
        m.strap(Webbing, {{s * .050f, .030f, -.080f}, {s * .058f, .020f, -.110f}, {s * .062f, .006f, -.140f}, {s * .044f, .004f, -.146f}}, .011f, .0014f, {1, 0, 0});
    for (float z : {-.010f, .085f})
        m.strap(Webbing, {{-.080f, .012f, z}, {-.106f, .010f, z + .004f}, {-.112f, .004f, z + .016f}, {0, .003f, z + .022f}, {.112f, .004f, z + .016f}, {.106f, .010f, z + .004f}, {.080f, .012f, z}}, .010f, .0014f, {0, 0, 1});
}
void belt(Maker &m) { // Closed on itself, standing on its edge.
    std::vector<V> ring = arc(.142f, .104f, -172, 172, 26, .024f);
    m.strap(BeltLeather, ring, .021f, .0022f);
    m.strap(BeltLeather, {{.030f, .024f, -.104f}, {.0f, .024f, -.108f}, {-.050f, .025f, -.103f}, {-.078f, .026f, -.094f}}, .020f, .0020f);
    for (V side : {V{0, .046f, 0}, V{0, .002f, 0}})
        m.strap(Brass, {{-.022f, side.y, -.111f}, {.014f, side.y, -.112f}}, .0028f, .0028f);
    for (float x : {-.020f, .012f})
        m.box(Brass, x, .024f, -.1115f, .0028f, .023f, .003f, .001f);
    m.box(Brass, -.004f, .024f, -.114f, .016f, .0022f, .002f, .001f);
    for (float s : {-1.f, 1.f}) { // Pouches for tools, open at the top.
        const size_t at = m.mark();
        m.drum(Leather, {{0, .036f}, {.006f, .041f}, {.060f, .043f}, {.074f, .044f}}, {16, BlackPlastic, -1, 1, .52f, 5});
        m.box(Leather, 0, .036f, .024f, .024f, .020f, .003f, .004f);
        for (float x : {-.018f, .018f})
            m.box(Brass, x, .066f, .0235f, .0026f, .0026f, .002f, .001f);
        m.put(at, s * .086f, 0, .098f, s * 32);
    }
}
void waistPack(Maker &m) {
    m.drum(Denim, {{0, .102f}, {.010f, .116f}, {.050f, .122f}, {.095f, .116f}, {.116f, .100f}, {.122f, .084f}}, {20, -1, -1, 1, .44f, 3.2f, .002f});
    const size_t at = m.mark(); // The small pocket in front.
    m.drum(Denim, {{.014f, .070f}, {.022f, .078f}, {.062f, .078f}, {.074f, .066f}}, {16, -1, -1, 1, .34f, 4});
    m.put(at, 0, 0, .040f);
    m.tube(BlackPlastic, {{-.098f, .098f, .030f}, {-.050f, .100f, .049f}, {0, .101f, .052f}, {.050f, .100f, .049f}, {.098f, .098f, .030f}}, .0032f, 0, {0, 1, 0}, 5); // Zippers.
    m.tube(BlackPlastic, {{-.056f, .064f, .064f}, {0, .065f, .068f}, {.056f, .064f, .064f}}, .0028f, 0, {0, 1, 0}, 5);
    m.box(Steel, .092f, .090f, .036f, .003f, .009f, .002f, .001f);
    m.strap(Webbing, {{-.110f, .060f, -.020f}, {-.138f, .030f, -.040f}, {-.120f, .013f, -.078f}, {0, .012f, -.096f}, {.118f, .013f, -.078f}, {.138f, .030f, -.040f}, {.110f, .060f, -.020f}}, .012f, .0016f);
    m.box(BlackPlastic, .010f, .013f, -.096f, .020f, .014f, .005f, .003f);
}
void backpack(Maker &m, bool school) {
    const float s = school ? .75f : 1;
    const int cloth = school ? RedPack : GreenPack, plain = school ? RedCloth : Olive;
    // Body, hood and front pocket, bulging.
    m.drum(cloth, {{0, .120f * s}, {.016f * s, .148f * s}, {.12f * s, .160f * s}, {.30f * s, .158f * s}, {.42f * s, .146f * s}, {.47f * s, .118f * s}}, {24, -1, -1, 1, .66f, 3.6f, .004f});
    size_t at = 0;
    if (school)
        m.tube(BlackPlastic, {{-.112f, .285f, .040f}, {-.092f, .330f, .060f}, {0, .343f, .073f}, {.092f, .330f, .060f}, {.112f, .285f, .040f}}, .0035f, 0, {0, 0, 1}, 5);
    else {
        m.drum(DarkOlive, {{.445f, .140f}, {.455f, .158f}, {.490f, .156f}, {.520f, .118f}, {.527f, .060f}}, {20, -1, -1, 1, .72f, 3.4f, .003f});
        at = m.mark();
        m.drum(OrangeCloth, {{-.150f, .040f}, {-.148f, .042f}, {.148f, .042f}, {.150f, .040f}}, {12, TanRoll, TanRoll}); // The mat, rolled on top.
        m.lay(at, 0, .560f, -.010f);
        for (float x : {-.085f, .085f})
            m.strap(Webbing, {{x, .475f, .117f}, {x, .535f, .062f}, {x, .600f, .020f}, {x, .607f, -.020f}, {x, .565f, -.062f}, {x, .470f, -.100f}}, .010f, .0016f, {1, 0, 0});
    }
    at = m.mark();
    m.drum(plain, {{.020f * s, .090f * s}, {.034f * s, .106f * s}, {.17f * s, .108f * s}, {.215f * s, .088f * s}}, {16, -1, -1, 1, .36f, 4, .002f});
    m.put(at, 0, 0, .104f * s);
    m.tube(BlackPlastic, {{-.088f * s, .190f * s, .126f * s}, {0, .194f * s, .147f * s}, {.088f * s, .190f * s, .126f * s}}, .0032f, 0, {0, 1, 0}, 5);
    for (float side : {-1.f, 1.f}) {
        at = m.mark(); // Side pockets, one with a bottle.
        m.drum(school ? RedCloth : DarkOlive, {{.018f * s, .034f * s}, {.030f * s, .046f * s}, {.16f * s, .048f * s}, {.175f * s, .044f * s}}, {10, -1, -1, .72f, 1.2f, 3});
        m.put(at, side * .163f * s, 0, .004f);
        if (side > 0) {
            at = m.mark();
            m.drum(school ? BluePlastic : ClearPlastic, {{.05f * s, .026f}, {.20f * s, .028f}, {.225f * s, .016f}, {.232f * s, .015f}, {.250f * s, .015f}}, {10, WhitePlastic});
            m.put(at, side * .166f * s, 0, .004f);
        }
        // The straps of the shoulders, behind.
        m.strap(Webbing, {{side * .060f * s, .440f * s, -.092f * s}, {side * .072f * s, .400f * s, -.130f * s}, {side * .085f * s, .24f * s, -.142f * s}, {side * .092f * s, .10f * s, -.120f * s}, {side * .096f * s, .040f * s, -.092f * s}},
                .024f * s, .004f, {1, 0, 0});
    }
    const float high = school ? .352f : .527f, back = school ? -.055f : -.075f; // The handle.
    m.tube(Webbing, {{-.035f, high - .015f, back}, {-.028f, high + .018f, back}, {0, high + (school ? .024f : .026f), back}, {.028f, high + .018f, back}, {.035f, high - .015f, back}}, .0055f, 0, {0, 0, 1}, 6);
}
// Food.
void water(Maker &m) {
    m.drum(WaterWrap, {{0, .034f}, {.005f, .0405f}, {.020f, .042f}, {.050f, .0410f}, {.055f, .0420f}, {.195f, .0420f}, {.205f, .0410f}, {.222f, .036f}, {.240f, .024f}, {.250f, .0165f}, {.256f, .0150f}}, {16});
    m.drum(BluePlastic, {{.252f, .0185f}, {.254f, .0192f}, {.278f, .0185f}, {.280f, .0165f}}, {14});
}
void beans(Maker &m) {
    m.drum(BeansWrap, {{.003f, .0368f}, {.107f, .0368f}}, {16, TinLid, TinLid});
    for (float y : {0.f, .1055f})
        m.drum(Steel, {{y, .0372f}, {y + .001f, .0386f}, {y + .0035f, .0386f}, {y + .0045f, .0372f}}, {16, TinLid, TinLid});
    m.tube(Steel, {{0, .1115f, -.008f}, {0, .1130f, .004f}, {0, .1125f, .016f}}, .006f, .0010f, {1, 0, 0}, 6); // The ring to pull.
}
void bar(Maker &m) {
    Outline shape = {{-.060f, -.0185f}, {-.049f, -.0190f}, {-.044f, -.0165f}, {.044f, -.0165f}, {.049f, -.0190f}, {.060f, -.0185f}, {.060f, .0185f}, {.049f, .0190f}, {.044f, .0165f}, {-.044f, .0165f}, {-.049f, .0190f}, {-.060f, .0185f}};
    m.slab(BarTop, shape, {.004f, .007f, .001f, .010f, .0008f});
    m.slab(Silver, rounded(.046f, .014f, .004f), {0, .012f, .004f});
}
void rice(Maker &m) {
    m.slab(RiceTop, rounded(.186f, .124f, .030f, 4), {0, .062f, .028f, .020f, .007f});
    for (float s : {-1.f, 1.f}) // Sewn at both ends.
        m.slab(Cotton, moved(rounded(.008f, .108f, .004f, 1), s * .183f, 0), {.024f, .036f, .004f, 0, .003f});
}
// Medicine.
void roll(Maker &m, int cloth, int end, float r, float half, bool clip) {
    size_t at = m.mark();
    m.drum(cloth, {{-half, r * .97f}, {-half + .002f, r}, {half - .002f, r}, {half, r * .97f}}, {16, end, end});
    m.lay(at, 0, r, 0, 90);
    // The loose end.
    m.strap(cloth, {{0, .0016f, 0}, {r * .9f, .0018f, 0}, {r * 1.35f, .0026f, 0}, {r * 1.9f, .0016f, 0}}, half * .97f, .0014f, {0, 0, 1});
    if (clip)
        for (float s : {-1.f, 1.f})
            m.box(Steel, r * .55f, r * 1.85f, s * half * .4f, .006f, .0012f, .003f, .001f);
}
void bandage(Maker &m) { roll(m, Gauze, WhiteRoll, .026f, .025f, false); }
void wrap(Maker &m) { roll(m, TanGauze, TanRoll, .036f, .040f, true); }
void gauze(Maker &m) {
    m.slab(GauzePacket, rounded(.048f, .044f, .003f), {0, .006f, .002f, .004f});
    const size_t at = m.mark();
    m.slab(GauzePacket, rounded(.048f, .044f, .003f), {0, .006f, .002f, .004f});
    m.put(at, .003f, .0085f, .002f, 11);
}
void tourniquet(Maker &m) {
    m.strap(Webbing, arc(.066f, .046f, 0, 360, 22, .019f), .019f, .0018f);
    m.strap(OrangeCloth, {{.040f, .019f, .040f}, {.062f, .019f, .046f}, {.084f, .019f, .050f}}, .019f, .0020f); // The end to pull.
    m.box(BlackPlastic, -.010f, .019f, .050f, .026f, .021f, .0045f, .003f);
    m.tube(BlackPlastic, {{-.075f, .026f, .061f}, {-.070f, .026f, .061f}, {.044f, .022f, .061f}, {.050f, .022f, .061f}}, .0048f, 0, {0, 1, 0}, 8); // The rod that twists it.
    for (float x : {-.034f, .012f})
        m.box(WhitePlastic, x, .019f, .058f, .005f, .015f, .0035f, .002f);
}
void splint(Maker &m) { // A soft metal sheet between two foams, folded in three.
    for (int k = 0; k < 3; k++) {
        const float y = .0085f * k, x = .004f * (k % 2);
        m.slab(k % 2 ? BluePlastic : OrangeCloth, moved(rounded(.108f, .054f, .012f), x, .003f * k), {y, y + .0070f, .002f});
    }
    for (float x : {-.062f, .062f}) // Held with bandage.
        m.slab(Gauze, moved(rounded(.013f, .060f, .002f, 1), x, .003f), {-.0f, .0275f, .003f});
}
void medicine(Maker &m, int label, float r, float tall, bool pump = false) {
    m.drum(label, {{0, r * .94f}, {.003f, r}, {tall * .74f, r}, {tall * .80f, r * .92f}, {tall * .84f, r * .66f}}, {16});
    m.drum(WhitePlastic, {{tall * .82f, r * .74f}, {tall * .83f, r * .80f}, {tall * .985f, r * .78f}, {tall, r * .70f}}, {16});
    if (pump)
        m.drum(WhitePlastic, {{tall * .99f, r * .34f}, {tall * 1.02f, r * .30f}}, {8});
}
void carton(Maker &m, int print, int pills) {
    m.slab(print, rounded(.053f, .030f, .0015f, 1), {.0045f, .0255f, .0012f});
    if (pills < 0)
        return;
    const size_t at = m.mark(); // A blister, half under the box.
    m.slab(pills, rounded(.047f, .024f, .004f), {0, .0022f, .0006f});
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 2; j++)
            if (i != 4 || !j) {
                const size_t bubble = m.mark();
                m.drum(pills, {{.0020f, .0058f}, {.0048f, .0040f}}, {8, -1, -1, 1, 1.45f});
                m.put(bubble, -.0360f + .0180f * i, 0, -.0110f + .0220f * j);
            }
    // The bubbles lie over their own drawing.
    for (size_t i = at; i < m.corners.size(); i++) {
        const V p = m.corners[i].at;
        m.corners[i].uv = m.spot(pills, .5f + p.x / .096f, .5f + p.z / .050f);
    }
    m.put(at, .010f, 0, .030f, -7);
}
void blanket(Maker &m) {
    m.slab(Gold, rounded(.056f, .043f, .006f), {0, .010f, .004f, 0, .003f});
    m.slab(Silver, rounded(.058f, .045f, .006f), {.009f, .022f, .005f, .004f, .004f});
    m.slab(Gold, moved(rounded(.057f, .013f, .004f), 0, .031f), {.018f, .027f, .003f, .002f, .002f}); // A corner turned over.
}
void towel(Maker &m) {
    for (int k = 0; k < 3; k++) {
        m.slab(k == 2 ? TowelTop : Terry, rounded(.146f - .003f * k, .098f - .002f * k, .016f), {.022f * k, .022f * k + .023f, .010f, k == 2 ? .004f : 0, .003f});
    }
}
// Tools and supplies.
void saw(Maker &m) {
    // The handle to the left, the teeth down (towards +Z).
    Outline blade = {{-.115f, -.046f}, {.246f, -.018f}, {.250f, .012f}};
    for (int k = 30; k >= 0; k--) {
        const float x = -.115f + .359f * k / 30;
        blade.push_back({x + .006f, .0150f + .034f * (1 - k / 30.f)}), blade.push_back({x, .0205f + .034f * (1 - k / 30.f)});
    }
    m.slab(SawSteel, blade, {.0095f, .0118f, .0004f});
    // A frame of wood around the hole for the hand.
    const std::vector<V> frame = {{-.120f, .011f, -.052f}, {-.150f, .011f, -.062f}, {-.186f, .011f, -.052f}, {-.206f, .011f, -.018f}, {-.212f, .011f, .022f}, {-.226f, .011f, .056f},
                                  {-.196f, .011f, .064f}, {-.160f, .011f, .058f}, {-.122f, .011f, .056f}, {-.112f, .011f, .020f}, {-.110f, .011f, -.020f}, {-.120f, .011f, -.052f}};
    m.tube(HammerWood, frame, .011f, .013f, {0, 1, 0}, 8);
    for (float z : {-.030f, .036f})
        for (float y : {.0225f})
            m.box(Brass, -.112f, y, z, .005f, .0015f, .005f, .0015f);
}
void flashlight(Maker &m) {
    const size_t at = m.mark();
    m.drum(BlackPlastic, {{-.090f, .0135f}, {-.088f, .0155f}, {-.074f, .0155f}, {-.072f, .0140f}}, {12});
    m.drum(KnurledGrip, {{-.073f, .0145f}, {.026f, .0145f}}, {12});
    m.drum(BlackPlastic, {{.024f, .0150f}, {.030f, .0165f}, {.048f, .0235f}, {.084f, .0245f}, {.090f, .0235f}}, {14, ClearPlastic});
    m.drum(Silver, {{.088f, .0195f}, {.0905f, .0190f}}, {14, ClearPlastic});
    m.lay(at, 0, .0245f, 0);
    m.box(RedPlastic, -.012f, .0398f, 0, .009f, .0022f, .0048f, .002f);
}
void pistol(Maker &m) { // On its flank, pointing to -X, the grip towards +Z.
    const float y = .015f;
    m.slab(GunMetal, moved(rounded(.093f, .0145f, .003f, 1), -.002f, -.034f), {.002f, .028f, .004f}); // The slide.
    for (int k = 0; k < 6; k++)
        m.box(BlackPlastic, .062f + k * .0045f, .0285f, -.034f, .0010f, .0010f, .0115f, .0008f);
    m.box(BlackPlastic, .012f, .0285f, -.037f, .017f, .0008f, .007f, .0006f); // Where the case comes out.
    m.slab(BlackPlastic, moved(rounded(.078f, .0085f, .003f, 1), .008f, -.0125f), {.004f, .026f, .003f}); // The frame.
    m.slab(KnurledGrip, {{.030f, -.010f}, {.074f, -.012f}, {.078f, .010f}, {.090f, .078f}, {.086f, .086f}, {.050f, .092f}, {.046f, .084f}, {.036f, .020f}}, {.002f, .028f, .005f, .002f}); // The grip.
    m.box(GunMetal, .069f, y, .088f, .023f, .0095f, .0045f, .002f);
    m.tube(BlackPlastic, {{-.012f, y, -.006f}, {-.014f, y, .012f}, {-.004f, y, .024f}, {.020f, y, .024f}, {.038f, y, .012f}}, .0045f, .0025f, {0, 1, 0}, 6); // The guard, and the trigger.
    m.tube(GunMetal, {{.012f, y, -.006f}, {.008f, y, .006f}, {.012f, y, .015f}}, .0035f, .0022f, {0, 1, 0}, 5);
    const size_t at = m.mark();
    m.drum(BlackPlastic, {{0, .0068f}, {.002f, .0068f}}, {10});
    m.place(at, MatrixMultiply(MatrixRotateZ(PI / 2), MatrixTranslate(-.0935f, y, -.036f))); // The muzzle.
    m.box(BlackPlastic, .078f, y, -.0495f, .004f, .006f, .003f, .001f);
    m.box(BlackPlastic, -.086f, y, -.0495f, .004f, .002f, .003f, .001f);
}
void shellCase(Maker &m) {
    const size_t at = m.mark();
    m.drum(ShellWrap, {{-.035f, .0112f}, {-.0335f, .0118f}, {-.0320f, .0118f}, {-.0315f, .0104f}, {.030f, .0104f}, {.034f, .0088f}, {.035f, .0060f}}, {12, RedPlastic, Brass});
    m.lay(at, 0, .0118f, 0);
}
void nail(Maker &m) {
    const size_t at = m.mark();
    m.drum(Steel, {{-.035f, .0010f}, {-.028f, .0024f}, {.032f, .0025f}, {.0325f, .0058f}, {.0345f, .0056f}}, {7});
    m.lay(at, 0, .0056f, 0);
}
void plank(Maker &m) {
    Look board{PineBoard, Box, 0, .06f, EndGrain};
    board.lateral = {0, 1, 0};
    m.loft(board, {{{-.60f, .0135f, 0}, .0125f, .070f, 0}, {{-.2f, .0140f, .001f}, .0125f, .0705f, .33f}, {{.2f, .0145f, 0}, .0125f, .070f, .67f}, {{.60f, .0135f, .001f}, .0125f, .070f, 1}});
    for (float x : {-.565f, .565f}) // Old nails.
        for (float z : {-.038f, .034f})
            m.box(Steel, x, .0275f, z, .0035f, .0014f, .0035f, .0014f);
}
void tape(Maker &m) { // A ring, with its hole.
    m.strap(DuctTape, arc(.0445f, .0445f, 0, 360, 20, .024f), .024f, .0105f);
    m.strap(Cardboard, arc(.0325f, .0325f, 0, 360, 20, .024f), .0242f, .0020f);
    m.strap(DuctTape, {{.0f, .024f, .0552f}, {.022f, .024f, .0545f}, {.046f, .024f, .0480f}}, .0235f, .0008f); // The loose end.
}
void battery(Maker &m) {
    const size_t at = m.mark();
    m.drum(BatteryWrap, {{-.0245f, .0066f}, {-.0240f, .0072f}, {.0225f, .0072f}, {.0230f, .0064f}}, {12, Steel, Steel});
    m.drum(Steel, {{.0225f, .0028f}, {.0250f, .0026f}}, {8});
    m.lay(at, 0, .0072f, 0);
}
void rope(Maker &m) {
    for (int k = 0; k < 7; k++) { // Turns on top of each other, none like the one below.
        const float r = .118f + .016f * noise(k, 1) - .010f * (k % 2);
        std::vector<V> turn = arc(r, r * .94f, 0, 360, 22, .0095f + .0125f * k);
        for (size_t i = 0; i < turn.size(); i++)
            turn[i].x += .010f * noise(k, 2), turn[i].z += .010f * noise(k, 4), turn[i].y += .0025f * sinf(float(i % 22) * .85f + float(k));
        turn.back() = turn.front();
        m.tube(Rope, turn, .0085f, 0, {0, 1, 0}, 6);
    }
    for (float a : {-50.f, 60.f, 180.f}) { // Tied in three places.
        const float x = sinf(a * DEG2RAD), z = cosf(a * DEG2RAD);
        std::vector<V> knot;
        for (int k = 0; k <= 10; k++) {
            const float t = k * 36 * DEG2RAD, out = .112f + .026f * cosf(t);
            knot.push_back({x * out, .047f + .052f * sinf(t), z * out});
        }
        m.tube(Rope, knot, .0075f, 0, {z, 0, -x}, 6);
    }
    m.tube(Rope, {{.105f, .012f, .060f}, {.128f, .010f, .070f}, {.146f, .009f, .050f}, {.150f, .0085f, .020f}}, .0082f, 0, {0, 1, 0}, 6); // The end.
}
void gasCan(Maker &m) {
    m.drum(CanWrap, {{0, .118f}, {.008f, .127f}, {.215f, .127f}, {.236f, .118f}, {.244f, .100f}}, {24, RedPlastic, RedPlastic, 1, .60f, 6});
    for (float x : {-.040f, .0f, .040f}) // Three handles, as on the old ones.
        m.tube(RedPlastic, {{-.062f, .236f, x}, {-.058f, .268f, x}, {-.044f, .277f, x}, {.026f, .277f, x}, {.040f, .268f, x}, {.044f, .236f, x}}, .0065f, 0, {0, 0, 1}, 6);
    size_t at = m.mark();
    m.drum(YellowPlastic, {{0, .023f}, {.004f, .025f}, {.022f, .024f}, {.024f, .017f}, {.040f, .015f}, {.090f, .010f}, {.092f, .008f}}, {12, BlackPlastic});
    m.place(at, MatrixMultiply(MatrixRotateZ(-.55f), MatrixTranslate(.078f, .232f, 0))); // The spout.
    m.box(RedPlastic, 0, .118f, .076f, .100f, .004f, .002f, .002f);
    m.box(RedPlastic, 0, .118f, -.076f, .100f, .004f, .002f, .002f);
}
struct Good {
    const char *item;
    void (*make)(Maker &);
};
const Good goods[] = {
    {"tshirt", tshirt}, {"jacket", jacket}, {"pants", jeans}, {"boots", boots}, {"cap", cap}, {"helmet", helmet}, {"balaclava", balaclava},
    {"scarf", scarf}, {"vest", vest}, {"gloves", gloves}, {"shemagh", shemagh}, {"safety_glasses", glasses}, {"neck_guard", neckGuard},
    {"shoulder_pads", shoulderPads}, {"elbow_pads", elbowPads}, {"magazine_guard", magazineGuard}, {"knee_pads", kneePads},
    {"shin_guards", shinGuards}, {"magazine_pouch", magazinePouch}, {"leg_pouch", legPouch}, {"belt", belt}, {"waist_pack", waistPack},
    {"backpack", [](Maker &m) { backpack(m, false); }}, {"school_backpack", [](Maker &m) { backpack(m, true), m.place(0, MatrixScale(1.17f, 1.17f, 1.17f)); }}, {"water", water},
    {"beans", beans}, {"bar", bar}, {"rice", rice}, {"bandage", bandage}, {"gauze", gauze}, {"wrap", wrap}, {"tourniquet", tourniquet},
    {"splint", splint}, {"antiseptic", [](Maker &m) { medicine(m, AntisepticWrap, .031f, .147f, true); }},
    {"painkiller", [](Maker &m) { carton(m, PainBox, PillBlister); }}, {"beta_blocker", [](Maker &m) { medicine(m, BetaWrap, .024f, .11f); }},
    {"sleeping_pill", [](Maker &m) { medicine(m, SleepWrap, .024f, .11f); }}, {"sedative", [](Maker &m) { medicine(m, SedativeWrap, .025f, .10f); }},
    {"antidepressant", [](Maker &m) { medicine(m, MoodWrap, .024f, .11f); }}, {"antibiotic", [](Maker &m) { carton(m, AntibioticBox, CapsuleBlister); }},
    {"antiemetic", [](Maker &m) { carton(m, NauseaBox, PillBlister); }}, {"blanket", blanket}, {"towel", towel}, {"saw", saw},
    {"flashlight", flashlight}, {"pistol", pistol}, {"shell", shellCase}, {"nail", nail}, {"plank", plank}, {"tape", tape},
    {"battery", battery}, {"rope", rope}, {"gas_can", gasCan},
};
} // namespace

bool goodsShape(const char *item, WeaponShape &shape) {
    for (const Good &g : goods)
        if (!strcmp(g.item, item)) {
            Maker m;
            g.make(m);
            float low = 1; // On the floor.
            for (auto &c : m.corners)
                low = std::min(low, c.at.y);
            m.place(0, MatrixTranslate(0, -low, 0));
            shape = m.finish();
            return true;
        }
    return false;
}
bool toolShape(const char *item, WeaponShape &shape) {
    Maker b;
    const std::string name = item;
    if (name == "hammer") { // The face that hits ahead and the claw behind.
        b.shaft({HammerWood, Round, 10, 0, EndGrain}, {{0, .0100f, .0140f}, {.006f, .0125f, .0175f}, {.05f, .0120f, .0165f}, {.14f, .0112f, .0150f}, {.24f, .0092f, .0125f}, {.325f, .0090f, .0130f}, {.330f, .0080f, .0115f}}, 0, .33f);
        b.loft({GunMetal, Box, 0, .4f}, {{{0, .308f, -.020f}, .0085f, .0100f, .3f}, {{0, .306f, -.012f}, .0135f, .0155f, .4f}, {{0, .306f, .014f}, .0135f, .0155f, .5f}, {{0, .306f, .022f}, .0095f, .0110f, .6f}});
        Look face{Steel, Round, 12};
        b.loft(face, {{{0, .306f, .020f}, .0092f, .0092f, 0}, {{0, .306f, .036f}, .0098f, .0098f, .4f}, {{0, .306f, .041f}, .0142f, .0142f, .6f}, {{0, .306f, .056f}, .0142f, .0142f, .9f}, {{0, .306f, .059f}, .0126f, .0126f, 1}});
        for (float s : {-1.f, 1.f})
            b.loft({Steel, Box}, {{{s * .0050f, .308f, -.016f}, .0050f, .0092f, 0}, {{s * .0062f, .307f, -.036f}, .0056f, .0070f, .4f}, {{s * .0082f, .299f, -.055f}, .0052f, .0044f, .7f}, {{s * .0098f, .284f, -.070f}, .0040f, .0008f, 1}});
    } else if (name == "knife") { // Of the kitchen: a tall blade that comes to a point, and a black handle with three rivets.
        auto cut = [](float y, float back, float edge, float half) { return Builder::Station{y, half, (edge - back) / 2, (edge + back) / 2}; };
        b.shaft({BlackPlastic, Box, 0, .45f}, {{0, .0070f, .0110f, .003f}, {.004f, .0090f, .0150f, .003f}, {.020f, .0092f, .0150f, .002f}, {.050f, .0088f, .0122f}, {.090f, .0088f, .0130f}, {.108f, .0076f, .0120f}}, 0, .11f);
        for (float y : {.026f, .056f, .088f})
            b.loft({Steel, Round, 8}, {{{-.0100f, y, 0}, .0022f, .0022f, .2f}, {{-.0094f, y, 0}, .0032f, .0032f, .3f}, {{.0094f, y, 0}, .0032f, .0032f, .7f}, {{.0100f, y, 0}, .0022f, .0022f, .8f}});
        b.shaft({Steel, Box}, {{.105f, .0060f, .0125f}, {.116f, .0050f, .0130f, .001f}}, .1f, .12f);
        b.shaft({KitchenBlade, OneEdge}, {cut(.114f, -.0125f, .0140f, .0014f), cut(.119f, -.0125f, .0275f, .0014f), cut(.170f, -.0122f, .0265f, .0013f), cut(.215f, -.0110f, .0220f, .0012f),
                                          cut(.250f, -.0088f, .0130f, .0010f), cut(.270f, -.0066f, .0045f, .0007f), cut(.280f, -.0048f, -.0040f, .0002f)}, .114f, .28f);
    } else if (name == "screwdriver") {
        b.shaft({RedPlastic, Box, 0, .5f}, {{0, .0075f, .0075f}, {.004f, .0125f, .0125f}, {.030f, .0145f, .0145f}, {.070f, .0135f, .0135f}, {.086f, .0095f, .0095f}, {.094f, .0110f, .0110f}, {.100f, .0085f, .0085f}}, 0, .10f);
        b.shaft({BlackPlastic, Round, 10}, {{.034f, .0140f, .0140f}, {.036f, .0152f, .0152f}, {.062f, .0148f, .0148f}, {.064f, .0136f, .0136f}}, 0, .1f);
        b.shaft({Steel, Round, 8}, {{.098f, .0036f, .0036f}, {.198f, .0034f, .0034f}, {.208f, .0042f, .0030f}, {.216f, .0044f, .0012f}, {.220f, .0040f, .0006f}}, .1f, .22f);
    } else if (name == "shotgun") { // From the butt to the muzzle, with the trigger towards +Z.
        b.shaft({Rubber, Box, 0, .35f}, {{0, .0175f, .0600f, .062f}, {.018f, .0190f, .0620f, .060f}}, 0, .1f);
        b.shaft({Walnut, Box, 0, .45f}, {{.016f, .0190f, .0620f, .060f}, {.10f, .0200f, .0530f, .050f}, {.22f, .0195f, .0370f, .034f}, {.30f, .0180f, .0260f, .024f}, {.355f, .0175f, .0230f, .012f}, {.40f, .0170f, .0250f, .004f}}, .016f, .40f);
        b.shaft({GunMetal, Box, 0, .30f}, {{.385f, .0165f, .0260f, .001f}, {.395f, .0180f, .0310f, .001f}, {.590f, .0180f, .0310f, .001f}, {.605f, .0165f, .0280f, .001f}}, .3f, .7f);
        b.loft({BlackPlastic, Box}, {{{.0170f, .490f, -.006f}, .0020f, .0080f, 0}, {{.0186f, .490f, -.004f}, .0400f, .0080f, 1}});
        b.shaft({GunMetal, Round, 12}, {{.595f, .0125f, .0125f, -.012f}, {1.140f, .0112f, .0112f, -.012f}, {1.150f, .0104f, .0104f, -.012f}}, .5f, 1.15f); // Barrel.
        b.shaft({BlackPlastic, Round, 10}, {{1.1495f, .0085f, .0085f, -.012f}, {1.1510f, .0085f, .0085f, -.012f}}, 1.1f, 1.2f);
        b.shaft({GunMetal, Round, 10}, {{.595f, .0115f, .0115f, .017f}, {1.000f, .0115f, .0115f, .017f}, {1.010f, .0130f, .0130f, .017f}, {1.045f, .0130f, .0130f, .017f}, {1.050f, .0100f, .0100f, .017f}}, .5f, 1.1f); // Magazine.
        b.shaft({Walnut, Round, 12}, {{.700f, .0170f, .0175f, .017f}, {.706f, .0200f, .0215f, .018f}, {.890f, .0200f, .0215f, .018f}, {.900f, .0165f, .0170f, .017f}}, .65f, .95f); // The pump.
        for (int k = 0; k < 5; k++)
            b.shaft({Rubber, Round, 8}, {{.725f + .034f * k, .0208f, .0223f, .018f}, {.731f + .034f * k, .0208f, .0223f, .018f}}, .6f, 1);
        b.shaft({GunMetal, Box}, {{1.020f, .0060f, .0160f, .003f}, {1.036f, .0060f, .0160f, .003f}}, .9f, 1.1f);
        b.shaft({Brass, Round, 8}, {{1.128f, .0026f, .0026f, -.0255f}, {1.134f, .0026f, .0026f, -.0255f}}, 1.1f, 1.2f); // The bead.
        b.tube(GunMetal, {{0, .500f, .030f}, {0, .496f, .052f}, {0, .470f, .062f}, {0, .425f, .058f}, {0, .405f, .030f}}, .0040f, .0022f, {1, 0, 0}, 6);
        b.tube(Steel, {{0, .458f, .030f}, {0, .452f, .042f}, {0, .456f, .052f}}, .0032f, .0024f, {1, 0, 0}, 5);
    } else
        return false;
    shape = b.finish();
    return true;
}
