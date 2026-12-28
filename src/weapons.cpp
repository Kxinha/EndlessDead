#include "weapons.h"
#include "items.h"
#include "raymath.h"
#include <cmath>
#include <cstring>
#include <map>
#include <tuple>

using V = Vector3;
static const char *vertexCode =
#include "shaders/weaponvertex.glsl"
    ;
static const char *fragmentCode =
#include "shaders/weapon.glsl"
    ;
// To add one: an item with a hold (items.cpp), its icon (icons.cpp), a line here and a case in build().
const WeaponModel weaponModels[] = {
    {"bat", .225f, 0, 0},          {"aluminum_bat", .225f, 0, 0}, {"axe", .29f, 0, 0},
    {"fire_axe", .30f, 0, 0},      {"pickaxe", .30f, 0, 0},       {"crowbar", .29f, 0, 0},
    {"halligan", .30f, 0, 0},      {"golf_club", .20f, 90, 0},    {"pointed_shovel", .32f, 0, 90},
    {"square_shovel", .32f, 0, 90}, {"iron_bar", .22f, 0, 0},      {"timber", .22f, 0, 0},
    {"sledgehammer", .30f, 0, 0},  {"branch", .22f, 0, 0},
};
const int weaponModelCount = sizeof weaponModels / sizeof *weaponModels;
int weaponModel(int itemType) {
    static const std::vector<int> found = [] {
        std::vector<int> list(itemTypeCount, -1);
        for (int i = 0; i < weaponModelCount; i++)
            list[findItemType(weaponModels[i].item)] = i;
        return list;
    }();
    return itemType >= 0 && itemType < itemTypeCount ? found[itemType] : -1;
}
namespace {
// Strips of the texture, in the order of scripts/armas.py.
enum Skin {
    BatWood, AxeHandle, PickHandle, ShovelHandle, GreyHandle, SledgeHandle, Pine, EndGrain, Bark, Broken, Fibreglass, Tape,
    BatAluminum, Chrome, GolfHead, AxeSteel, AxeRed, RedBar, Steel, ShovelSteel, ShovelBlack, SledgeHead, PickHead,
    RustyBar, Forged
};
// Round and Box close around the path. Blade and Sheet are flat, with points along the wide side: Blade is wide across
// the path in the plane that hits, Sheet is wide to the sides.
enum Section { Round, Box, Blade, Sheet };
struct Ring {
    V at;
    float side, tall;  // Half sizes: to the sides, and across in the plane that hits.
    float u;           // Along the strip.
    float curve = 0;   // Moves the ends of the wide side along the path: a curved edge.
    float bow = 0;     // Moves them out of the plane: the dish of a shovel.
};
struct Look {
    Skin skin;
    Section section = Round;
    int sides = 10;     // Of a round one.
    float corner = .3f; // Of a box: how much the bevel takes.
    Skin cap = Skin(-1); // Of both ends. By default the same strip.
    V lateral{1, 0, 0};
    float rough = 0; // Metres that each point may leave its place.
};
struct Builder {
    struct Corner {
        V at;
        Vector2 uv;
    };
    std::vector<Corner> corners; // Three a face.

    static Vector2 spot(Skin skin, float u, float v) {
        // Four pixels at each side of a strip belong to the wrap (scripts/armas.py).
        u = std::clamp(u, .003f, .997f), v = std::clamp(v, 0.f, 1.f);
        return {(skin / 16 + u) / 2, (skin % 16 * 64 + 4 + v * 56) / 1024};
    }
    void face(Corner a, Corner b, Corner c) {
        if (Vector3Length(Vector3CrossProduct(b.at - a.at, c.at - a.at)) > 1e-9f)
            corners.insert(corners.end(), {a, b, c});
    }
    void loft(const Look &look, const std::vector<Ring> &rings) {
        // Around the path: to the side, across, and place on the strip. Closed, so the first one comes again.
        std::vector<V> around;
        const bool flat = look.section == Blade || look.section == Sheet;
        if (look.section == Round)
            for (int k = 0; k <= look.sides; k++) {
                const float t = float(k) / look.sides, a = (t - .25f) * 2 * PI;
                around.push_back({cosf(a), sinf(a), t});
            }
        else if (look.section == Box) {
            const float c = 1 - look.corner;
            const V at[] = {{1, -c, 0}, {1, c, 0}, {c, 1, 0}, {-c, 1, 0}, {-1, c, 0}, {-1, -c, 0}, {-c, -1, 0}, {c, -1, 0}, {1, -c, 0}};
            float length = 0;
            for (int k = 0; k < 9; k++) {
                length += k ? Vector3Distance(at[k], at[k - 1]) : 0;
                around.push_back({at[k].x, at[k].y, length});
            }
            for (V &p : around)
                p.z /= length;
        } else {
            constexpr int wide = 6;
            for (int k = 0; k <= wide; k++)
                around.push_back({1, 2.f * k / wide - 1, float(k) / wide});
            for (int k = wide; k >= 0; k--)
                around.push_back({-1, 2.f * k / wide - 1, float(k) / wide});
            around.push_back(around[0]);
        }
        std::vector<std::vector<Corner>> grid;
        for (size_t i = 0; i < rings.size(); i++) {
            const Ring &r = rings[i];
            const V along = Vector3Normalize(rings[std::min(i + 1, rings.size() - 1)].at - rings[i ? i - 1 : 0].at);
            const V side = Vector3Normalize(look.lateral - along * Vector3DotProduct(look.lateral, along));
            const V across = Vector3CrossProduct(side, along);
            grid.emplace_back();
            for (size_t k = 0; k < around.size(); k++) {
                const V p = around[k];
                const float wide = p.y;
                V at = look.section == Sheet
                           ? r.at + side * (p.y * r.side) + across * (-p.x * r.tall + r.bow * wide * wide) + along * (r.curve * wide * wide)
                           : r.at + side * (p.x * r.side + r.bow * wide * wide) + across * (p.y * r.tall) + along * (flat ? r.curve * wide * wide : 0);
                if (look.rough > 0) {
                    const size_t n = k % (around.size() - 1); // The seam moves as one.
                    auto dice = [&](float s) { const float a = sinf(float(i) * 12.99f + float(n) * 78.23f + s) * 43758.5f; return a - floorf(a) - .5f; };
                    at = at + side * (dice(1) * look.rough) + across * (dice(2) * look.rough) + along * (dice(3) * look.rough);
                }
                grid.back().push_back({at, spot(look.skin, r.u, p.z)});
            }
        }
        for (size_t i = 0; i + 1 < grid.size(); i++)
            for (size_t k = 0; k + 1 < around.size(); k++) {
                face(grid[i][k], grid[i + 1][k], grid[i + 1][k + 1]);
                face(grid[i][k], grid[i + 1][k + 1], grid[i][k + 1]);
            }
        const Skin cap = look.cap < 0 ? look.skin : look.cap;
        for (int end : {0, 1}) {
            const auto &edge = end ? grid.back() : grid.front();
            const float u = look.cap < 0 ? std::clamp(rings[end ? rings.size() - 1 : 0].u, .03f, .97f) : .5f;
            V middle{};
            for (size_t k = 0; k + 1 < edge.size(); k++)
                middle = middle + edge[k].at * (1.f / (edge.size() - 1));
            auto cover = [&](size_t k) {
                return Corner{edge[k].at, spot(cap, u + .06f * around[k].x * (look.cap < 0 ? .4f : 1), .5f + .42f * around[k].y)};
            };
            const Corner centre{middle, spot(cap, u, .5f)};
            for (size_t k = 0; k + 1 < edge.size(); k++)
                end ? face(centre, cover(k + 1), cover(k)) : face(centre, cover(k), cover(k + 1));
        }
    }
    // Along the handle: distance from the butt, half sizes and how far it leaves the axis towards the edge.
    struct Station {
        float y, side, tall, z = 0, x = 0;
    };
    void shaft(const Look &look, std::vector<Station> stations, float from, float to) {
        std::vector<Ring> rings;
        for (auto &s : stations)
            rings.push_back({{s.x, s.y, s.z}, s.side, s.tall, (s.y - from) / (to - from)});
        loft(look, rings);
    }
    // Smooth across gentle angles and sharp at the others. Equal corners are shared.
    WeaponShape finish() const {
        using Key = std::tuple<int, int, int>;
        auto key = [](V p) { return Key{int(lroundf(p.x * 20000)), int(lroundf(p.y * 20000)), int(lroundf(p.z * 20000))}; };
        std::map<Key, std::vector<V>> around;
        std::vector<V> flat;
        for (size_t i = 0; i < corners.size(); i += 3) {
            const V n = Vector3CrossProduct(corners[i + 1].at - corners[i].at, corners[i + 2].at - corners[i].at);
            flat.push_back(n);
            for (int k = 0; k < 3; k++)
                around[key(corners[i + k].at)].push_back(n);
        }
        WeaponShape out;
        std::map<std::tuple<Key, Key, int, int>, unsigned short> shared;
        for (size_t i = 0; i < corners.size(); i++) {
            const V own = Vector3Normalize(flat[i / 3]);
            V sum{};
            for (V n : around[key(corners[i].at)])
                if (Vector3DotProduct(own, Vector3Normalize(n)) > .76f)
                    sum = sum + n;
            const V n = Vector3Normalize(sum);
            const Corner &c = corners[i];
            const auto id = std::make_tuple(key(c.at), key(n * .02f), int(c.uv.x * 8192), int(c.uv.y * 8192));
            auto [at, fresh] = shared.try_emplace(id, (unsigned short)(out.points.size() / 3));
            if (fresh) {
                out.points.insert(out.points.end(), {c.at.x, c.at.y, c.at.z});
                out.normals.insert(out.normals.end(), {n.x, n.y, n.z});
                out.uvs.insert(out.uvs.end(), {c.uv.x, c.uv.y});
            }
            out.faces.push_back(at->second);
        }
        return out;
    }
};
// An axe head runs from the back to the edge: distance ahead, half height, half thickness and how far it hangs.
struct Slice {
    float z, tall, side, drop = 0, curve = 0;
};
std::vector<Ring> head(float y, const std::vector<Slice> &slices) {
    std::vector<Ring> rings;
    const float from = slices.front().z, to = slices.back().z;
    for (auto &s : slices)
        rings.push_back({{0, y - s.drop, s.z}, s.side, s.tall, (s.z - from) / (to - from), s.curve});
    return rings;
}
void bat(Builder &b, bool metal) {
    const float fat = metal ? 1.06f : 1;
    if (metal) {
        b.shaft({Tape, Round, 12}, {{0, .016f, .016f}, {.004f, .0245f, .0245f}, {.014f, .0255f, .0255f}, {.021f, .021f, .021f}, {.030f, .0150f, .0150f},
                                    {.29f, .0138f, .0138f}, {.294f, .0125f, .0125f}}, 0, .295f);
        b.shaft({BatAluminum, Round, 14}, {{.285f, .0122f, .0122f}, {.36f, .0145f, .0145f}, {.45f, .0205f, .0205f}, {.54f, .0290f, .0290f},
                                           {.61f, .0336f, .0336f}, {.70f, .0350f, .0350f}, {.812f, .0350f, .0350f}}, 0, .84f);
        b.shaft({Tape, Round, 14}, {{.808f, .0355f, .0355f}, {.826f, .0350f, .0350f}, {.838f, .0255f, .0255f}, {.84f, .012f, .012f}}, .80f, .85f);
        return;
    }
    b.shaft({BatWood, Round, 14}, {{0, .015f, .015f}, {.004f, .0240f, .0240f}, {.013f, .0255f, .0255f}, {.021f, .0210f, .0210f}, {.031f, .0135f, .0135f},
                                   {.08f, .0122f, .0122f}, {.22f, .0125f, .0125f}, {.34f, .0148f, .0148f}, {.45f, .0195f, .0195f},
                                   {.56f, .0265f * fat, .0265f}, {.66f, .0315f, .0315f}, {.74f, .0332f, .0332f}, {.805f, .0325f, .0325f},
                                   {.826f, .0275f, .0275f}, {.837f, .0170f, .0170f}, {.84f, .005f, .005f}}, 0, .84f);
}
WeaponShape build(const std::string &item) {
    Builder b;
    if (item == "bat" || item == "aluminum_bat")
        bat(b, item != "bat");
    else if (item == "axe") {
        b.shaft({AxeHandle, Round, 10, 0, EndGrain}, {{0, .0125f, .0215f, -.022f}, {.025f, .0135f, .0225f, -.017f}, {.07f, .0125f, .0175f, -.003f}, {.17f, .0120f, .0160f, .006f},
                                       {.32f, .0120f, .0160f, .003f}, {.50f, .0120f, .0165f, -.006f}, {.64f, .0120f, .0185f, -.003f}, {.72f, .0115f, .0205f, 0}, {.795f, .0110f, .0205f, 0}}, 0, .795f);
        b.loft({AxeSteel, Blade}, head(.752f, {{-.050f, .030f, .0125f}, {-.045f, .034f, .0160f}, {.020f, .032f, .0165f}, {.040f, .031f, .0120f},
                                              {.070f, .041f, .0075f, .003f, -.003f}, {.098f, .055f, .0042f, .007f, -.009f}, {.110f, .061f, .0030f, .009f, -.013f}, {.122f, .065f, .0004f, .010f, -.018f}}));
    } else if (item == "fire_axe") {
        b.shaft({Tape, Round, 10}, {{0, .0150f, .0215f, -.010f}, {.012f, .0165f, .0235f, -.009f}, {.05f, .0150f, .0200f, -.002f}, {.20f, .0140f, .0185f}, {.215f, .0132f, .0175f}}, 0, .215f);
        b.shaft({Fibreglass, Round, 10}, {{.21f, .0130f, .0172f}, {.45f, .0125f, .0168f}, {.70f, .0130f, .0175f}, {.76f, .0150f, .0200f}, {.80f, .0135f, .0205f}, {.905f, .0125f, .0205f}}, .20f, .905f);
        b.loft({AxeRed, Blade}, head(.860f, {{-.142f, .003f, .0022f, .036f}, {-.105f, .012f, .0070f, .020f}, {-.060f, .023f, .0125f, .005f}, {-.036f, .032f, .0170f}, {.026f, .032f, .0170f},
                                             {.046f, .031f, .0120f}, {.085f, .046f, .0070f, .005f, -.004f}, {.112f, .064f, .0038f, .010f, -.011f}, {.120f, .069f, .0028f, .012f, -.014f}, {.132f, .073f, .0004f, .013f, -.018f}}));
    } else if (item == "pickaxe") {
        b.shaft({PickHandle, Round, 10, 0, EndGrain}, {{0, .0150f, .0190f}, {.02f, .0165f, .0210f}, {.10f, .0145f, .0180f}, {.45f, .0145f, .0185f}, {.72f, .0155f, .0205f}, {.83f, .0175f, .0245f}, {.925f, .0195f, .0280f}}, 0, .925f);
        std::vector<Ring> rings;
        for (auto [z, side, tall] : {std::tuple{-.285f, .0260f, .0015f}, {-.265f, .0255f, .0045f}, {-.20f, .0175f, .0100f}, {-.11f, .0135f, .0155f}, {-.050f, .0190f, .0230f}, {-.030f, .0270f, .0290f},
                                     {.030f, .0270f, .0290f}, {.050f, .0190f, .0230f}, {.11f, .0135f, .0165f}, {.20f, .0105f, .0120f}, {.28f, .0065f, .0070f}, {.312f, .0012f, .0012f}})
            rings.push_back({{0, .880f - .62f * z * z, z}, side, tall, (z + .285f) / .597f});
        b.loft({PickHead, Box}, rings);
    } else if (item == "crowbar") {
        std::vector<Ring> rings = {{{0, 0, -.034f}, .0165f, .0010f, 0}, {{0, .035f, -.022f}, .0150f, .0050f, .05f}, {{0, .075f, -.006f}, .0115f, .0095f, .10f}, {{0, .11f, 0}, .0112f, .0112f, .15f},
                                   {{0, .36f, 0}, .0112f, .0112f, .45f}, {{0, .655f, 0}, .0112f, .0112f, .78f}};
        for (int k = 1; k <= 6; k++) {
            const float a = k * 24.f * DEG2RAD;
            rings.push_back({{0, .655f + .044f * sinf(a), .044f - .044f * cosf(a)}, .0112f + .0006f * k, .0112f - .0009f * k, .78f + .028f * k});
        }
        b.loft({RedBar, Round, 6}, rings);
        for (float s : {-1.f, 1.f}) // The claw.
            b.loft({RedBar, Box}, {{{s * .0072f, .685f, .078f}, .0070f, .0060f, .94f}, {{s * .0098f, .664f, .094f}, .0062f, .0042f, .96f}, {{s * .0125f, .640f, .106f}, .0045f, .0010f, 1}});
    } else if (item == "halligan") {
        b.shaft({Steel, Round, 10}, {{.115f, .0125f, .0125f}, {.14f, .0118f, .0118f}, {.40f, .0118f, .0118f}, {.69f, .0118f, .0118f}}, 0, .77f);
        b.shaft({Steel, Box}, {{.080f, .0215f, .0080f, .001f}, {.095f, .0230f, .0110f}, {.118f, .0190f, .0140f}, {.130f, .0130f, .0130f}}, 0, .77f);
        for (float s : {-1.f, 1.f}) // The fork.
            b.shaft({Steel, Box}, {{0, .0045f, .0010f, .022f, s * .0190f}, {.035f, .0070f, .0050f, .012f, s * .0170f}, {.088f, .0085f, .0080f, .001f, s * .0140f}}, 0, .77f);
        b.shaft({Steel, Box}, {{.685f, .0150f, .0150f}, {.697f, .0195f, .0195f}, {.742f, .0195f, .0195f}, {.752f, .0150f, .0150f}}, 0, .77f);
        b.loft({Steel, Box}, {{{0, .722f, .012f}, .0180f, .0150f, .5f}, {{0, .720f, .045f}, .0230f, .0090f, .6f}, {{0, .712f, .085f}, .0270f, .0050f, .8f}, {{0, .698f, .122f}, .0290f, .0006f, 1}}); // The adze.
        Look pike{Steel, Round, 8};
        pike.lateral = {0, 0, 1};
        b.loft(pike, {{{.012f, .722f, 0}, .0135f, .0135f, .5f}, {{.055f, .720f, 0}, .0110f, .0110f, .6f}, {{.100f, .713f, 0}, .0070f, .0070f, .8f}, {{.140f, .700f, 0}, .0010f, .0010f, 1}});
    } else if (item == "golf_club") {
        b.shaft({Tape, Round, 10}, {{0, .0100f, .0100f}, {.004f, .0135f, .0135f}, {.13f, .0120f, .0120f}, {.265f, .0098f, .0098f}, {.268f, .0070f, .0070f}}, 0, .27f);
        b.shaft({Chrome, Round, 8}, {{.262f, .0072f, .0072f}, {.60f, .0060f, .0060f}, {.885f, .0050f, .0050f}}, 0, .90f);
        b.shaft({Forged, Round, 8}, {{.862f, .0062f, .0062f}, {.870f, .0068f, .0068f}, {.880f, .0068f, .0068f}}, .85f, .90f);
        b.shaft({GolfHead, Round, 8}, {{.878f, .0068f, .0068f}, {.920f, .0072f, .0072f}, {.940f, .0070f, .0085f, .003f}, {.950f, .0040f, .0060f, .006f}}, .88f, 1.2f);
        b.loft({GolfHead, Blade}, {{{0, .930f, -.002f}, .0050f, .0110f, 0}, {{.002f, .936f, .012f}, .0062f, .0165f, .12f}, {{.003f, .934f, .035f}, .0058f, .0215f, .4f},
                                   {{.003f, .930f, .060f}, .0052f, .0275f, .72f}, {{.003f, .927f, .078f}, .0045f, .0285f, .92f}, {{.003f, .926f, .086f}, .0020f, .0200f, 1}});
    } else if (item == "pointed_shovel" || item == "square_shovel") {
        const bool square = item == "square_shovel";
        if (square) {
            b.shaft({GreyHandle, Round, 10}, {{.125f, .0150f, .0150f}, {.16f, .0165f, .0165f}, {.45f, .0165f, .0165f}, {.76f, .0165f, .0165f}}, .1f, .80f);
            b.shaft({Forged, Round, 10}, {{.118f, .0160f, .0160f}, {.122f, .0185f, .0185f}, {.178f, .0185f, .0185f}, {.182f, .0170f, .0170f}}, .1f, .3f);
            for (float s : {-1.f, 1.f})
                b.shaft({Forged, Box}, {{-.002f, .0060f, .0110f, 0, s * .0600f}, {.030f, .0055f, .0105f, 0, s * .0590f}, {.075f, .0060f, .0100f, 0, s * .0430f}, {.130f, .0080f, .0110f, 0, s * .0090f}}, 0, .2f);
            Look bar{GreyHandle, Round, 10};
            bar.lateral = {0, 0, 1};
            b.loft(bar, {{{-.0590f, .012f, 0}, .0135f, .0135f, .2f}, {{-.030f, .012f, 0}, .0155f, .0155f, .3f}, {{.030f, .012f, 0}, .0155f, .0155f, .6f}, {{.0590f, .012f, 0}, .0135f, .0135f, .7f}});
            b.shaft({ShovelBlack, Round, 10}, {{.655f, .0178f, .0178f}, {.660f, .0192f, .0192f}, {.72f, .0190f, .0190f}, {.775f, .0230f, .0120f, -.004f}, {.83f, .0240f, .0035f, -.0065f}}, .65f, 1.4f);
            b.loft({ShovelBlack, Sheet}, {{{0, .752f, -.004f}, .0700f, .0011f, 0, 0, .006f}, {{0, .760f, -.005f}, .1060f, .0013f, .03f, 0, .016f}, {{0, .83f, -.007f}, .1120f, .0013f, .28f, 0, .017f},
                                          {{0, .92f, -.005f}, .1150f, .0013f, .6f, 0, .013f}, {{0, 1.0f, .002f}, .1170f, .0012f, .9f, 0, .007f}, {{0, 1.028f, .006f}, .1170f, .0004f, 1, 0, .003f}});
        } else {
            b.shaft({ShovelHandle, Round, 10, 0, EndGrain}, {{0, .0120f, .0120f}, {.006f, .0165f, .0165f}, {.02f, .0178f, .0178f}, {.20f, .0168f, .0168f}, {.60f, .0168f, .0168f}, {.80f, .0172f, .0172f}}, 0, .80f);
            b.shaft({ShovelSteel, Round, 10}, {{.695f, .0182f, .0182f}, {.700f, .0198f, .0198f}, {.77f, .0195f, .0195f}, {.835f, .0240f, .0125f, -.005f}, {.93f, .0230f, .0030f, -.0095f}}, .69f, 1.4f);
            b.loft({ShovelSteel, Sheet}, {{{0, .806f, -.004f}, .0650f, .0011f, 0, 0, .006f}, {{0, .815f, -.006f}, .0960f, .0013f, .03f, 0, .020f}, {{0, .87f, -.010f}, .1060f, .0013f, .2f, 0, .027f},
                                          {{0, .95f, -.009f}, .1050f, .0013f, .45f, 0, .025f}, {{0, 1.02f, -.003f}, .0900f, .0013f, .68f, 0, .018f}, {{0, 1.075f, .005f}, .0600f, .0012f, .86f, 0, .010f},
                                          {{0, 1.105f, .011f}, .0300f, .0009f, .95f, 0, .004f}, {{0, 1.118f, .014f}, .0060f, .0004f, 1}});
        }
    } else if (item == "iron_bar") {
        std::vector<Builder::Station> stations = {{0, .0118f, .0118f}, {.003f, .0135f, .0135f}};
        for (int k = 1; k < 8; k++)
            stations.push_back({k * .1f, .0135f, .0135f, .0045f * sinf(k * .9f), .003f * sinf(k * 1.7f)});
        stations.push_back({.797f, .0135f, .0135f}), stations.push_back({.80f, .0118f, .0118f});
        b.shaft({RustyBar, Round, 9}, stations, 0, .8f);
    } else if (item == "timber")
        b.shaft({Pine, Box, 0, .07f, EndGrain}, {{0, .0205f, .0255f}, {.25f, .0205f, .0255f}, {.45f, .0205f, .0255f, .003f}, {.68f, .0205f, .0255f, .002f}, {.90f, .0205f, .0255f}}, 0, .9f);
    else if (item == "sledgehammer") {
        b.shaft({SledgeHandle, Round, 10, 0, EndGrain}, {{0, .0130f, .0175f}, {.012f, .0155f, .0205f}, {.06f, .0145f, .0190f}, {.30f, .0140f, .0180f}, {.62f, .0140f, .0185f}, {.78f, .0150f, .0200f}, {.905f, .0140f, .0190f}}, 0, .905f);
        std::vector<Ring> rings;
        for (auto [z, half] : {std::pair{-.082f, .0255f}, {-.073f, .0335f}, {-.040f, .0340f}, {-.030f, .0315f}, {.030f, .0315f}, {.040f, .0340f}, {.073f, .0335f}, {.082f, .0255f}})
            rings.push_back({{0, .862f, z}, half, half, (z + .082f) / .164f});
        b.loft({SledgeHead, Box, 0, .42f}, rings);
    } else { // A branch: nothing in it is straight.
        std::vector<Builder::Station> stations;
        for (int k = 0; k <= 10; k++) {
            const float t = k / 10.f;
            stations.push_back({.95f * t, .0225f - .0095f * t + .0018f * sinf(k * 2.4f), .0220f - .0090f * t + .0016f * sinf(k * 1.9f + 1), .026f * sinf(t * 4.4f) - .012f * t, .016f * sinf(t * 5.6f + .6f) - .009f});
        }
        Look bark{Bark, Round, 8, 0, Broken};
        bark.rough = .0050f;
        b.shaft(bark, stations, 0, .95f);
        auto twig = [&](float y, V way, float length, float thick) {
            const float t = y / .95f;
            const V from{.016f * sinf(t * 5.6f + .6f) - .009f, y, .026f * sinf(t * 4.4f) - .012f * t};
            Look own = bark;
            own.sides = 6, own.rough = .0025f;
            own.lateral = fabsf(way.x) > .6f ? V{0, 0, 1} : V{1, 0, 0};
            b.loft(own, {{from, thick * 1.25f, thick * 1.25f, t}, {from + way * (length * .5f) + V{0, length * .06f, 0}, thick, thick, t + .04f}, {from + way * length + V{0, length * .2f, 0}, thick * .7f, thick * .7f, t + .08f}});
        };
        twig(.47f, Vector3Normalize({-.35f, .75f, -.75f}), .075f, .0075f);
        twig(.66f, Vector3Normalize({.45f, .80f, .75f}), .190f, .0080f);
        twig(.80f, Vector3Normalize({-.60f, .85f, -.35f}), .120f, .0062f);
        twig(.735f, Vector3Normalize({.1f, .55f, -.95f}), .045f, .0060f);
    }
    return b.finish();
}
} // namespace
WeaponShape weaponShape(int model) { return build(weaponModels[model].item); }

void Weapons::open(const std::string &assets) {
    close();
    material = LoadMaterialDefault();
    material.shader = LoadShaderFromMemory(vertexCode, fragmentCode);
    Texture2D skin = LoadTexture((assets + "/weapons.png").c_str());
    if (skin.id) { // The handles are long and thin: seen along them, plain mipmaps would blur the grain.
        GenTextureMipmaps(&skin);
        SetTextureFilter(skin, TEXTURE_FILTER_TRILINEAR);
        SetTextureFilter(skin, TEXTURE_FILTER_ANISOTROPIC_4X);
        material.maps[MATERIAL_MAP_DIFFUSE].texture = skin;
    }
    shadow = LoadMaterialDefault();
    shadow.shader = material.shader;
    shadow.maps[MATERIAL_MAP_DIFFUSE].color = {0, 0, 0, 70};
    for (int i = 0; i < weaponModelCount; i++) {
        WeaponShape shape = weaponShape(i);
        Piece piece;
        Mesh &m = piece.mesh;
        m.vertexCount = int(shape.points.size() / 3);
        m.triangleCount = int(shape.faces.size() / 3);
        auto copy = [](const auto &from, auto *&to) {
            const size_t bytes = from.size() * sizeof from[0];
            to = (std::remove_reference_t<decltype(to)>)MemAlloc((unsigned)bytes);
            memcpy(to, from.data(), bytes);
        };
        copy(shape.points, m.vertices);
        copy(shape.normals, m.normals);
        copy(shape.uvs, m.texcoords);
        copy(shape.faces, m.indices);
        const float a = weaponModels[i].rest * DEG2RAD;
        for (int k = 0; k < m.vertexCount; k++) {
            piece.length = std::max(piece.length, m.vertices[3 * k + 1]);
            piece.low = std::min(piece.low, m.vertices[3 * k] * cosf(a) + m.vertices[3 * k + 2] * sinf(a));
        }
        UploadMesh(&m, false);
        meshes.push_back(piece);
    }
}
void Weapons::close() {
    if (meshes.empty())
        return;
    for (Piece &p : meshes)
        UnloadMesh(p.mesh);
    meshes.clear();
    MemFree(shadow.maps);
    UnloadMaterial(material); // With its shader and texture.
}
// Columns are where the axes of the model go.
static Matrix placed(V x, V y, V z, V at) { return {x.x, y.x, z.x, at.x, x.y, y.y, z.y, at.y, x.z, y.z, z.z, at.z, 0, 0, 0, 1}; }
void Weapons::drawHeld(int itemType, V fist, V along, V edge) const {
    const int i = weaponModel(itemType);
    if (i < 0 || meshes.empty())
        return;
    V side = Vector3Normalize(Vector3CrossProduct(along, edge));
    edge = Vector3CrossProduct(side, along);
    const float a = weaponModels[i].roll * DEG2RAD, c = cosf(a), s = sinf(a);
    DrawMesh(meshes[i].mesh, material, placed(side * c + edge * s, along, edge * c - side * s, fist - along * weaponModels[i].grip));
}
void Weapons::drawLying(int itemType, float x, float z, float turn) const {
    const int i = weaponModel(itemType);
    if (i < 0 || meshes.empty())
        return;
    const Piece &p = meshes[i];
    const V along{cosf(turn), 0, sinf(turn)}, up{0, 1, 0}, flat = Vector3CrossProduct(up, along);
    const float a = weaponModels[i].rest * DEG2RAD, c = cosf(a), s = sinf(a);
    const V at = V{x, .003f - p.low, z} - along * (p.length / 2);
    auto across = [&](V high) { return placed(high * c - flat * s, along, flat * c + high * s, at); };
    // The same mesh, pressed on the floor.
    Matrix dark = across(up * .01f);
    dark.m12 += .012f, dark.m13 = .002f, dark.m14 += .012f;
    DrawMesh(p.mesh, shadow, dark);
    DrawMesh(p.mesh, material, across(up));
}
