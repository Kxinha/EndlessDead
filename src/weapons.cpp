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
    {"halligan", .30f, 0, 0},      {"golf_club", .20f, 90, 0},    {"pointed_shovel", .34f, 0, 90},
    {"square_shovel", .34f, 0, 90}, {"iron_bar", .22f, 0, 0},      {"timber", .22f, 0, 0},
    {"sledgehammer", .30f, 0, 0},  {"branch", .22f, 0, 0},      {"katana", .215f, 0, 0},
    {"longsword", .235f, 0, 0},    {"hockey_stick", .30f, 90, 0}, {"canoe_paddle", .33f, 0, 90},
    {"kayak_paddle", .475f, 0, 90}, {"crutch", .30f, 0, 0},       {"cane", .22f, 0, 0},
    {"broom", .34f, 0, 90},        {"mop", .34f, 0, 90},         {"long_wrench", .29f, 0, 0},
    {"rake", .36f, 0, 90},         {"hoe", .35f, 0, 90},       {"hunting_knife", .066f, 0, 0},
    {"machete", .072f, 0, 0},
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
    RustyBar, Forged,
    KatanaBlade, KatanaWrap, SwordBlade, SwordGrip, Brass, Hockey, PaddleWood, PaddleBlade, Carbon, CrutchTube, Foam,
    CaneWood, Straw, Yarn, MopHandle, WrenchRed, WrenchJaw, HuntingBlade, LeatherRings, MacheteBlade, MacheteGrip
};
// Round and Box close around the path. Blade and Sheet are flat, with points along the wide side: Blade is wide across
// the path in the plane that hits, Sheet is wide to the sides. The swords have an edge: one or two.
enum Section { Round, Box, Blade, Sheet, OneEdge, TwoEdges };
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
    int turns = 1;   // Times that the strip goes around a round one. The sides must divide by it.
    bool words = false; // A flat one with letters: the other face reads the strip backwards, and the rims take its border.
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
        return {(skin / 16 + u) / 3, (skin % 16 * 64 + 4 + v * 56) / 1024};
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
                const float a = (float(k) / look.sides - .25f) * 2 * PI;
                const int part = look.sides / look.turns, at = k % part;
                if (!at && k) // Where the strip ends, and where it starts again.
                    around.push_back({cosf(a), sinf(a), 1});
                if (at || k < look.sides)
                    around.push_back({cosf(a), sinf(a), float(at) / part});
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
        } else if (look.section == OneEdge || look.section == TwoEdges) {
            const float ridge = look.section == OneEdge ? -.25f : 0, back = look.section == OneEdge ? .75f : 0;
            for (V p : {V{back, -1}, V{1, ridge}, V{0, 1}, V{-1, ridge}, V{-back, -1}, V{back, -1}})
                around.push_back({p.x, p.y, (p.y + 1) / 2});
        } else {
            constexpr int wide = 6;
            for (int k = 0; k <= wide; k++)
                around.push_back({1, 2.f * k / wide - 1, float(k) / wide});
            if (look.words)
                around.push_back({1, 1, .02f}), around.push_back({-1, 1, .14f});
            for (int k = wide; k >= 0; k--)
                around.push_back({-1, 2.f * k / wide - 1, float(look.words ? wide - k : k) / wide});
            if (look.words)
                around.push_back({-1, -1, .02f}), around.push_back({1, -1, .14f});
            else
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
                    const int n = int(lroundf((atan2f(p.y, p.x) / (2 * PI) + 1.25f) * look.sides)) % look.sides; // A seam moves as one.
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
Look lettered(Skin skin, Section section) {
    Look look{skin, section};
    look.words = true;
    return look;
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
            b.shaft({GreyHandle, Round, 10}, {{.125f, .0150f, .0150f}, {.16f, .0165f, .0165f}, {.525f, .0165f, .0165f}, {.91f, .0165f, .0165f}}, .1f, .95f);
            b.shaft({Forged, Round, 10}, {{.118f, .0160f, .0160f}, {.122f, .0185f, .0185f}, {.178f, .0185f, .0185f}, {.182f, .0170f, .0170f}}, .1f, .3f);
            for (float s : {-1.f, 1.f})
                b.shaft({Forged, Box}, {{-.002f, .0060f, .0110f, 0, s * .0600f}, {.030f, .0055f, .0105f, 0, s * .0590f}, {.075f, .0060f, .0100f, 0, s * .0430f}, {.130f, .0080f, .0110f, 0, s * .0090f}}, 0, .2f);
            Look bar{GreyHandle, Round, 10};
            bar.lateral = {0, 0, 1};
            b.loft(bar, {{{-.0590f, .012f, 0}, .0135f, .0135f, .2f}, {{-.030f, .012f, 0}, .0155f, .0155f, .3f}, {{.030f, .012f, 0}, .0155f, .0155f, .6f}, {{.0590f, .012f, 0}, .0135f, .0135f, .7f}});
            b.shaft({ShovelBlack, Round, 10}, {{.805f, .0178f, .0178f}, {.81f, .0192f, .0192f}, {.87f, .0190f, .0190f}, {.925f, .0230f, .0120f, -.004f}, {.98f, .0240f, .0035f, -.0065f}}, .8f, 1.55f);
            b.loft({ShovelBlack, Sheet}, {{{0, .902f, -.004f}, .0700f, .0011f, 0, 0, .006f}, {{0, .91f, -.005f}, .1060f, .0013f, .03f, 0, .016f}, {{0, .98f, -.007f}, .1120f, .0013f, .28f, 0, .017f},
                                          {{0, 1.07f, -.005f}, .1150f, .0013f, .6f, 0, .013f}, {{0, 1.15f, .002f}, .1170f, .0012f, .9f, 0, .007f}, {{0, 1.178f, .006f}, .1170f, .0004f, 1, 0, .003f}});
        } else {
            b.shaft({ShovelHandle, Round, 10, 0, EndGrain}, {{0, .0120f, .0120f}, {.006f, .0165f, .0165f}, {.02f, .0178f, .0178f}, {.232f, .0168f, .0168f}, {.76f, .0168f, .0168f}, {.96f, .0172f, .0172f}}, 0, .96f);
            b.shaft({ShovelSteel, Round, 10}, {{.855f, .0182f, .0182f}, {.86f, .0198f, .0198f}, {.93f, .0195f, .0195f}, {.995f, .0240f, .0125f, -.005f}, {1.09f, .0230f, .0030f, -.0095f}}, .85f, 1.56f);
            b.loft({ShovelSteel, Sheet}, {{{0, .966f, -.004f}, .0650f, .0011f, 0, 0, .006f}, {{0, .975f, -.006f}, .0960f, .0013f, .03f, 0, .020f}, {{0, 1.03f, -.010f}, .1060f, .0013f, .2f, 0, .027f},
                                          {{0, 1.11f, -.009f}, .1050f, .0013f, .45f, 0, .025f}, {{0, 1.18f, -.003f}, .0900f, .0013f, .68f, 0, .018f}, {{0, 1.235f, .005f}, .0600f, .0012f, .86f, 0, .010f},
                                          {{0, 1.265f, .011f}, .0300f, .0009f, .95f, 0, .004f}, {{0, 1.278f, .014f}, .0060f, .0004f, 1}});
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
    } else if (item == "katana") { // One long arc, with the edge on the outside.
        auto arc = [](float y) { return -.058f * powf((y - .14f) / .88f, 2); };
        b.shaft({Brass, Round, 10}, {{0, .0090f, .0130f}, {.003f, .0125f, .0172f}, {.012f, .0125f, .0172f}}, 0, .1f);
        b.shaft({KatanaWrap, Round, 10}, {{.010f, .0118f, .0164f}, {.08f, .0112f, .0155f}, {.16f, .0112f, .0152f}, {.265f, .0122f, .0168f}}, .005f, .27f);
        b.shaft({Brass, Round, 10}, {{.262f, .0128f, .0176f, arc(.27f)}, {.279f, .0128f, .0176f, arc(.27f)}}, 0, .5f);
        b.shaft({Forged, Round, 14}, {{.278f, .0350f, .0375f, arc(.28f)}, {.2795f, .0365f, .0390f, arc(.28f)}, {.2835f, .0365f, .0390f, arc(.28f)}, {.285f, .0350f, .0375f, arc(.28f)}}, .1f, .4f);
        b.shaft({Brass, Box}, {{.284f, .0050f, .0170f, arc(.29f)}, {.310f, .0044f, .0166f, arc(.30f)}}, .1f, .4f);
        std::vector<Builder::Station> blade;
        for (int k = 0; k <= 8; k++) {
            const float t = k / 8.f, y = .305f + .672f * t;
            blade.push_back({y, .0037f - .0011f * t, .0160f - .0042f * t, arc(y)});
        }
        // The point: the edge comes up to the back.
        for (auto [y, tall] : {std::pair{.992f, .0098f}, {1.006f, .0066f}, {1.015f, .0032f}, {1.020f, .0005f}})
            blade.push_back({y, .0026f * tall / .0118f, tall, arc(y) - (.0118f - tall)});
        b.shaft({KatanaBlade, OneEdge}, blade, .305f, 1.020f);
    } else if (item == "hunting_knife") { // Clip point: near its end the back dips to meet the edge.
        b.shaft({Forged, Round, 12}, {{0, .0070f, .0100f, -.001f}, {.003f, .0100f, .0140f, -.001f}, {.012f, .0108f, .0152f}, {.018f, .0104f, .0144f}}, 0, .15f);
        b.shaft({LeatherRings, Round, 12}, {{.0165f, .0098f, .0138f}, {.030f, .0100f, .0142f}, {.050f, .0110f, .0158f, .001f}, {.075f, .0112f, .0160f, .001f}, {.095f, .0100f, .0140f}, {.110f, .0098f, .0136f}, {.1185f, .0104f, .0146f}}, .0165f, .1185f);
        b.loft({Brass, Box, 0, .4f}, {{{0, .1205f, -.0215f}, .0052f, .0026f, .1f}, {{0, .1205f, -.0160f}, .0080f, .0034f, .2f}, {{0, .1205f, .0170f}, .0080f, .0034f, .7f}, {{0, .1190f, .0275f}, .0066f, .0034f, .85f}, {{0, .1170f, .0320f}, .0040f, .0026f, .95f}});
        auto cut = [](float y, float back, float edge, float half) { return Builder::Station{y, half, (edge - back) / 2, (edge + back) / 2}; };
        b.shaft({HuntingBlade, OneEdge}, {cut(.122f, -.0130f, .0125f, .0024f), cut(.1285f, -.0132f, .0125f, .0024f), cut(.132f, -.0132f, .0158f, .0024f), cut(.180f, -.0134f, .0160f, .0023f), cut(.225f, -.0134f, .0166f, .0022f),
                                          cut(.240f, -.0118f, .0162f, .0021f), cut(.255f, -.0088f, .0148f, .0019f), cut(.270f, -.0066f, .0122f, .0016f), cut(.285f, -.0052f, .0078f, .0012f), cut(.294f, -.0044f, .0034f, .0008f), cut(.300f, -.0032f, -.0022f, .0003f)}, .122f, .300f);
    } else if (item == "machete") { // Straight back and a belly that carries the weight to the end.
        auto cut = [](float y, float back, float edge, float half) { return Builder::Station{y, half, (edge - back) / 2, (edge + back) / 2}; };
        b.shaft({MacheteBlade, OneEdge}, {cut(.120f, -.0150f, .0140f, .0017f), cut(.143f, -.0160f, .0150f, .0017f), cut(.152f, -.0164f, .0205f, .0017f), cut(.250f, -.0172f, .0232f, .0016f), cut(.360f, -.0180f, .0280f, .0015f), cut(.450f, -.0186f, .0338f, .0015f),
                                          cut(.510f, -.0186f, .0364f, .0014f), cut(.545f, -.0180f, .0350f, .0013f), cut(.570f, -.0168f, .0300f, .0012f), cut(.587f, -.0150f, .0215f, .0010f), cut(.597f, -.0122f, .0105f, .0008f), cut(.600f, -.0080f, .0010f, .0005f)}, .120f, .600f);
        b.shaft({MacheteGrip, Box, 0, .42f}, {{0, .0100f, .0150f, .004f}, {.004f, .0125f, .0190f, .004f}, {.016f, .0130f, .0205f, .0045f}, {.032f, .0120f, .0172f, .001f}, {.060f, .0122f, .0165f, -.001f}, {.090f, .0118f, .0160f, -.0015f}, {.118f, .0122f, .0172f, 0}, {.134f, .0120f, .0188f, 0}, {.140f, .0098f, .0165f, 0}}, 0, .140f);
        for (float y : {.030f, .072f, .112f}) // Rivets, through the wood.
            b.loft({Brass, Round, 8}, {{{-.0138f, y, 0}, .0026f, .0026f, .2f}, {{-.0130f, y, 0}, .0036f, .0036f, .3f}, {{.0130f, y, 0}, .0036f, .0036f, .7f}, {{.0138f, y, 0}, .0026f, .0026f, .8f}});
    } else if (item == "longsword") {
        b.shaft({Steel, Round, 10}, {{0, .0060f, .0070f}, {.004f, .0120f, .0150f}, {.018f, .0165f, .0225f}, {.034f, .0150f, .0195f}, {.048f, .0095f, .0115f}, {.053f, .0085f, .0105f}}, -.10f, .06f);
        b.shaft({SwordGrip, Round, 10}, {{.05f, .0098f, .0122f}, {.1f, .0112f, .0145f}, {.156f, .0122f, .0162f}, {.1627f, .0136f, .0176f}, {.1694f, .0122f, .0162f}, {.2343f, .0118f, .0152f}, {.2813f, .0108f, .0140f}}, .05f, .2813f);
        Look guard{Steel, Box, 0, .35f};
        std::vector<Ring> cross;
        for (auto [z, half] : {std::pair{-.112f, .0055f}, {-.108f, .0088f}, {-.094f, .0078f}, {-.030f, .0068f}, {-.014f, .0095f}, {.014f, .0095f}, {.030f, .0068f}, {.094f, .0078f}, {.108f, .0088f}, {.112f, .0055f}})
            cross.push_back({{0, .288f, z}, half, half, .75f + z});
        b.loft(guard, cross);
        b.shaft({SwordBlade, TwoEdges}, {{.288f, .0040f, .0255f}, {.4583f, .0037f, .0238f}, {.6823f, .0033f, .0212f}, {.9287f, .0029f, .0180f}, {1.108f, .0025f, .0145f}, {1.1696f, .0022f, .0110f}, {1.2032f, .0017f, .0060f}, {1.22f, .0004f, .0004f}}, .288f, 1.22f);
    } else if (item == "hockey_stick") { // The blade leaves the shaft at 45 degrees and curves to one side.
        b.shaft({Tape, Box}, {{0, .0125f, .0165f}, {.003f, .0145f, .0185f}, {.022f, .0145f, .0185f}, {.028f, .0118f, .0160f}, {.185f, .0118f, .0160f}, {.188f, .0106f, .0148f}}, 0, .19f);
        b.loft({Hockey, Box}, {{{0, .17f, 0}, .0104f, .0148f, .12f}, {{0, .60f, 0}, .0104f, .0148f, .40f}, {{0, 1.05f, 0}, .0102f, .0146f, .70f}, {{0, 1.25f, 0}, .0092f, .0150f, .84f},
                               {{0, 1.335f, .002f}, .0070f, .0185f, .90f}, {{0, 1.380f, .020f}, .0056f, .0260f, .94f}, {{.001f, 1.414f, .054f}, .0046f, .0325f, .98f}});
        b.loft({Tape, Box}, {{{.001f, 1.396f, .036f}, .0064f, .0310f, .1f}, {{.001f, 1.420f, .060f}, .0056f, .0345f, .3f}, {{.005f, 1.480f, .120f}, .0050f, .0355f, .5f}, {{.013f, 1.530f, .170f}, .0046f, .0350f, .7f},
                             {{.021f, 1.560f, .200f}, .0042f, .0310f, .85f}, {{.026f, 1.577f, .217f}, .0038f, .0210f, .95f}, {{.028f, 1.584f, .224f}, .0030f, .0100f, 1}});
    } else if (item == "canoe_paddle") {
        b.shaft({PaddleWood, Round, 12}, {{0, .0180f, .0070f}, {.004f, .0280f, .0105f}, {.014f, .0345f, .0128f}, {.030f, .0350f, .0135f}, {.052f, .0270f, .0138f}, {.085f, .0175f, .0142f}, {.13f, .0148f, .0148f},
                                          {.50f, .0148f, .0148f}, {.86f, .0148f, .0148f}, {.95f, .0150f, .0140f}, {1.06f, .0120f, .0105f}, {1.20f, .0060f, .0060f}, {1.30f, .0015f, .0030f}}, 0, 1.4f);
        b.loft({PaddleWood, Sheet}, {{{0, .925f, 0}, .0155f, .0100f, 0}, {{0, .965f, 0}, .0360f, .0070f, .08f}, {{0, 1.02f, 0}, .0660f, .0052f, .19f}, {{0, 1.10f, 0}, .0890f, .0045f, .35f}, {{0, 1.20f, 0}, .0980f, .0042f, .55f},
                                     {{0, 1.32f, 0}, .0990f, .0038f, .78f}, {{0, 1.405f, 0}, .0930f, .0034f, .92f, -.012f}, {{0, 1.436f, 0}, .0740f, .0028f, .97f, -.018f}, {{0, 1.450f, 0}, .0420f, .0016f, 1, -.010f}});
    } else if (item == "kayak_paddle") { // The same at both ends, but turned over: each hollow face pulls the water.
        b.shaft({Carbon, Round, 10}, {{.28f, .0070f, .0070f}, {.40f, .0145f, .0145f}, {1.05f, .0150f, .0150f}, {1.70f, .0145f, .0145f}, {1.82f, .0070f, .0070f}}, .28f, 1.82f);
        b.shaft({Steel, Round, 10}, {{1.02f, .0162f, .0162f}, {1.08f, .0162f, .0162f}}, .4f, 1.6f);
        for (float s : {-1.f, 1.f}) {
            auto y = [&](float away) { return 1.05f + s * (1.05f - away); };
            b.shaft({Tape, Round, 10}, s < 0 ? std::vector<Builder::Station>{{.580f, .0150f, .0150f}, {.582f, .0270f, .0270f}, {.588f, .0270f, .0270f}, {.594f, .0150f, .0150f}}
                                             : std::vector<Builder::Station>{{1.506f, .0150f, .0150f}, {1.512f, .0270f, .0270f}, {1.518f, .0270f, .0270f}, {1.520f, .0150f, .0150f}}, .3f, 1.8f);
            std::vector<Ring> blade;
            for (auto [away, wide, thick, u, curve, bow] : {std::tuple{.400f, .0080f, .0040f, 0.f, 0.f, 0.f}, {.310f, .0180f, .0100f, .18f, 0.f, .001f}, {.245f, .0530f, .0064f, .36f, 0.f, .009f}, {.175f, .0820f, .0040f, .55f, 0.f, .015f},
                                                            {.10f, .0870f, .0036f, .75f, -.004f, .014f}, {.035f, .0750f, .0030f, .92f, -.012f, .009f}, {0.f, .0340f, .0014f, 1.f, -.008f, .002f}})
                blade.push_back({{0, y(away), -.004f * (1 - u)}, wide, thick, u, curve, bow});
            b.loft(lettered(PaddleBlade, Sheet), blade);
        }
    } else if (item == "crutch") { // Held by its foot: what goes under the arm is the head.
        b.shaft({Tape, Round, 10}, {{0, .0200f, .0200f}, {.004f, .0225f, .0225f}, {.016f, .0225f, .0225f}, {.024f, .0175f, .0175f}, {.055f, .0155f, .0155f}}, 0, .2f);
        b.shaft({CrutchTube, Round, 10}, {{.045f, .0125f, .0125f}, {.30f, .0125f, .0125f}, {.565f, .0125f, .0125f}}, 0, 1.15f);
        b.shaft({Foam, Box, 0, .5f}, {{.505f, .0140f, .0300f}, {.512f, .0155f, .0330f}, {.555f, .0155f, .0350f}, {.562f, .0140f, .0320f}}, .3f, .8f);
        for (float s : {-1.f, 1.f})
            b.shaft({CrutchTube, Round, 8}, {{.50f, .0095f, .0095f, s * .0215f}, {.60f, .0095f, .0095f, s * .0260f}, {.70f, .0095f, .0095f, s * .0480f}, {.78f, .0095f, .0095f, s * .0620f}, {1.10f, .0095f, .0095f, s * .0740f}, {1.215f, .0095f, .0095f, s * .0780f}}, -.25f, 1.25f);
        b.loft({Foam, Round, 10}, {{{0, .845f, -.0630f}, .0130f, .0130f, .1f}, {{0, .845f, -.0560f}, .0165f, .0165f, .15f}, {{0, .845f, 0}, .0180f, .0180f, .5f}, {{0, .845f, .0560f}, .0165f, .0165f, .85f}, {{0, .845f, .0630f}, .0130f, .0130f, .9f}});
        b.loft({Foam, Round, 10}, {{{0, 1.226f, -.1120f}, .0120f, .0100f, 0}, {{0, 1.224f, -.1040f}, .0190f, .0200f, .05f}, {{0, 1.216f, -.0600f}, .0215f, .0235f, .3f}, {{0, 1.211f, 0}, .0220f, .0235f, .5f},
                                   {{0, 1.216f, .0600f}, .0215f, .0235f, .7f}, {{0, 1.224f, .1040f}, .0190f, .0200f, .95f}, {{0, 1.226f, .1120f}, .0120f, .0100f, 1}});
    } else if (item == "cane") {
        b.shaft({Tape, Round, 10}, {{0, .0125f, .0125f}, {.003f, .0145f, .0145f}, {.010f, .0145f, .0145f}, {.032f, .0118f, .0118f}}, 0, .2f);
        std::vector<Ring> rings;
        for (int k = 0; k <= 6; k++)
            rings.push_back({{0, .028f + .820f * k / 6, .0022f * sinf(k * 1.7f)}, .0098f + .0004f * k, .0098f + .0004f * k, .78f * k / 6});
        for (int k = 1; k <= 9; k++) {
            const float a = k * 22.f * DEG2RAD;
            rings.push_back({{0, .848f + .058f * sinf(a), .058f - .058f * cosf(a)}, .0124f, .0124f, .78f + .024f * k});
        }
        b.loft({CaneWood, Round, 10}, rings);
        b.shaft({Brass, Round, 10}, {{.700f, .0126f, .0126f}, {.702f, .0136f, .0136f}, {.738f, .0136f, .0136f}, {.740f, .0126f, .0126f}}, .5f, 1);
    } else if (item == "broom") { // Straw: a flat fan, sewn.
        b.shaft({AxeHandle, Round, 10, 0, EndGrain}, {{0, .0095f, .0095f}, {.005f, .0128f, .0128f}, {.30f, .0126f, .0126f}, {.70f, .0128f, .0128f}, {1.05f, .0130f, .0130f}}, 0, 1.05f);
        b.shaft({Steel, Round, 10}, {{.985f, .0140f, .0140f}, {.990f, .0165f, .0165f}, {1.005f, .0150f, .0150f}, {1.020f, .0185f, .0180f}, {1.035f, .0170f, .0165f}, {1.050f, .0220f, .0205f}}, .5f, 1.4f);
        Look fan{Straw, Round, 15};
        fan.rough = .0035f, fan.turns = 3;
        b.shaft(fan, {{1.035f, .0200f, .0185f}, {1.065f, .0330f, .0255f}, {1.110f, .0660f, .0310f}, {1.160f, .0920f, .0300f}, {1.225f, .1110f, .0265f}, {1.300f, .1280f, .0260f}, {1.375f, .1420f, .0250f}}, 1.0f, 1.395f);
        fan.rough = .022f; // The ends, uneven.
        b.shaft(fan, {{1.30f, .1180f, .0200f}, {1.392f, .1360f, .0190f}}, 1.0f, 1.40f);
    } else if (item == "mop") {
        b.shaft({MopHandle, Round, 10}, {{0, .0090f, .0090f}, {.005f, .0122f, .0122f}, {.60f, .0120f, .0120f}, {1.13f, .0120f, .0120f}}, 0, 1.13f);
        b.shaft({Steel, Box}, {{1.080f, .0170f, .0150f}, {1.090f, .0190f, .0170f}, {1.115f, .0560f, .0180f}, {1.135f, .0600f, .0170f}}, .6f, 1.4f);
        Look strings{Yarn, Round, 12};
        strings.rough = .010f, strings.turns = 3;
        b.shaft(strings, {{1.115f, .0520f, .0130f}, {1.150f, .0640f, .0260f}, {1.200f, .0740f, .0340f}, {1.260f, .0820f, .0330f}, {1.320f, .0850f, .0270f}, {1.350f, .0700f, .0160f}}, 1.10f, 1.40f);
        for (int k = 0; k < 11; k++) { // Loose ones around it.
            const float a = k * 2.4f, x = cosf(a), z = sinf(a), out = 1 + .22f * sinf(k * 5.1f), end = 1.388f - .035f * (1 + sinf(k * 3.7f)) / 2;
            Look own{Yarn, Round, 4};
            b.shaft(own, {{1.125f, .0060f, .0060f, z * .012f, x * .046f}, {1.180f, .0085f, .0085f, z * .034f, x * .072f * out}, {1.265f, .0080f, .0080f, z * .046f, x * .088f * out + .012f * sinf(k * 2.9f)}, {end, .0065f, .0065f, z * .020f, x * .090f * out - .022f * sinf(k * 2.9f)}}, 1.10f, 1.42f);
        }
    } else if (item == "long_wrench") { // Two jaws across the handle. The upper one slides on its shank, moved by the nut.
        b.loft(lettered(WrenchRed, Blade), {{{0, 0, 0}, .0060f, .0112f, 0}, {{0, .0051f, 0}, .0083f, .0161f, .01f}, {{0, .0320f, 0}, .0094f, .0188f, .05f}, {{0, .4608f, -.0008f}, .0112f, .0218f, .72f},
                                    {{0, .5504f, -.0023f}, .0131f, .0263f, .86f}, {{0, .5872f, -.0030f}, .0150f, .0315f, .97f}});
        for (float s : {-1.f, 1.f}) // The housing, open at both flanks to reach the nut.
            b.shaft({WrenchRed, Box}, {{.5760f, .0034f, .0315f, -.0045f, s * .0131f}, {.6022f, .0037f, .0360f, -.0075f, s * .0142f}, {.6510f, .0037f, .0375f, -.0075f, s * .0142f}, {.6735f, .0034f, .0330f, -.0045f, s * .0135f}}, .128f, .951f);
        b.shaft({WrenchRed, Box}, {{.5760f, .0128f, .0120f, .0150f}, {.6210f, .0128f, .0142f, .0165f}, {.6660f, .0128f, .0173f, .0180f}}, .128f, .951f);
        b.loft({WrenchJaw, Box, 0, .15f}, {{{0, .6810f, -.0030f}, .0116f, .0105f, .05f}, {{0, .6810f, .0225f}, .0124f, .0120f, .5f}, {{0, .6780f, .0495f}, .0120f, .0090f, .95f}}); // The heel jaw.
        b.shaft({SledgeHead, Box, 0, .2f}, {{.5120f, .0071f, .0090f, -.0330f}, {.5184f, .0083f, .0105f, -.0323f}, {.6510f, .0083f, .0112f, -.0255f}, {.7710f, .0094f, .0135f, -.0255f}, {.8010f, .0101f, .0128f, -.0225f}}, .461f, .876f);
        b.shaft({Steel, Round, 12}, {{.6097f, .0150f, .0150f, -.0255f}, {.6135f, .0184f, .0184f, -.0255f}, {.6375f, .0184f, .0184f, -.0255f}, {.6412f, .0150f, .0150f, -.0255f}}, .461f, .951f); // The nut.
        b.loft({SledgeHead, Box, 0, .3f}, {{{0, .7830f, -.0405f}, .0090f, .0195f, .2f}, {{0, .7935f, -.0225f}, .0116f, .0218f, .35f}, {{0, .7957f, .0150f}, .0124f, .0195f, .6f}, {{0, .7913f, .0450f}, .0124f, .0158f, .75f}, {{0, .7845f, .0660f}, .0112f, .0097f, .8f}});
        b.loft({WrenchJaw, Box, 0, .15f}, {{{0, .7732f, -.0075f}, .0109f, .0060f, .05f}, {{0, .7717f, .0263f}, .0116f, .0071f, .5f}, {{0, .7687f, .0600f}, .0109f, .0060f, .95f}});
    } else if (item == "rake") { // A bow rake: fourteen teeth on a bar that two arms hold.
        b.shaft({ShovelHandle, Round, 10, 0, EndGrain}, {{0, .0095f, .0095f}, {.006f, .0135f, .0135f}, {.60f, .0140f, .0140f}, {1.37f, .0138f, .0138f}}, 0, 1.37f);
        b.shaft({ShovelBlack, Round, 10}, {{1.285f, .0148f, .0148f}, {1.289f, .0160f, .0160f}, {1.36f, .0155f, .0155f}, {1.395f, .0105f, .0105f}, {1.410f, .0070f, .0070f}}, 1.28f, 1.9f);
        for (float s : {-1.f, 1.f}) {
            Look arm{ShovelBlack, Round, 6};
            arm.lateral = {0, 0, 1};
            b.loft(arm, {{{s * .002f, 1.385f, 0}, .0052f, .0052f, .1f}, {{s * .045f, 1.420f, .003f}, .0050f, .0050f, .2f}, {{s * .140f, 1.460f, .003f}, .0046f, .0046f, .4f},
                         {{s * .168f, 1.495f, .002f}, .0046f, .0046f, .5f}, {{s * .174f, 1.535f, 0}, .0048f, .0048f, .6f}});
        }
        Look bar{ShovelBlack, Box};
        bar.lateral = {0, 0, 1};
        b.loft(bar, {{{-.183f, 1.540f, 0}, .0045f, .0090f, .15f}, {{0, 1.540f, 0}, .0045f, .0090f, .35f}, {{.183f, 1.540f, 0}, .0045f, .0090f, .5f}});
        for (int k = 0; k < 14; k++) {
            const float x = -.1755f + .027f * k;
            b.loft({ShovelBlack, Round, 4}, {{{x, 1.541f, .002f}, .0048f, .0055f, .55f}, {{x, 1.538f, .035f}, .0042f, .0048f, .75f}, {{x, 1.529f, .066f}, .0012f, .0012f, 1}});
        }
    } else if (item == "hoe") { // A swan neck and a blade that looks back at the hands.
        b.shaft({GreyHandle, Round, 10, 0, EndGrain}, {{0, .0095f, .0095f}, {.006f, .0138f, .0138f}, {.30f, .0142f, .0142f}, {.90f, .0145f, .0145f}, {1.31f, .0140f, .0140f}}, 0, 1.31f);
        b.shaft({ShovelSteel, Round, 10}, {{1.215f, .0150f, .0150f}, {1.219f, .0164f, .0164f}, {1.29f, .0158f, .0158f}, {1.325f, .0100f, .0100f}}, 1.21f, 1.7f);
        b.loft({ShovelSteel, Round, 8}, {{{0, 1.305f, 0}, .0085f, .0085f, .1f}, {{0, 1.360f, -.006f}, .0072f, .0072f, .2f}, {{0, 1.405f, -.006f}, .0068f, .0068f, .3f}, {{0, 1.432f, .008f}, .0068f, .0068f, .4f}, {{0, 1.438f, .030f}, .0075f, .0055f, .5f},
                                         {{0, 1.434f, .048f}, .0090f, .0035f, .6f}});
        b.loft({ShovelSteel, Sheet}, {{{0, 1.443f, .022f}, .0520f, .0016f, .02f, .004f}, {{0, 1.440f, .034f}, .0730f, .0018f, .15f}, {{0, 1.430f, .070f}, .0790f, .0017f, .5f}, {{0, 1.416f, .112f}, .0810f, .0014f, .88f}, {{0, 1.411f, .126f}, .0810f, .0004f, 1}});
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
        for (int k = 0; k < m.vertexCount; k++)
            piece.length = std::max(piece.length, m.vertices[3 * k + 1]);
        // A floor under every point, as high as it goes in the middle.
        auto floorUnder = [&](float slope) {
            float low = 1;
            for (int k = 0; k < m.vertexCount; k++)
                low = std::min(low, m.vertices[3 * k] * cosf(a) + m.vertices[3 * k + 2] * sinf(a) - slope * (m.vertices[3 * k + 1] - piece.length / 2));
            return low;
        };
        float from = -.2f, to = .2f;
        for (int step = 0; step < 24; step++) {
            const float third = (to - from) / 3;
            floorUnder(from + third) < floorUnder(to - third) ? from += third : to -= third;
        }
        piece.slope = (from + to) / 2, piece.low = floorUnder(piece.slope);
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
    auto across = [&](V high) {
        const V way = along - high * p.slope;
        return placed(high * c - flat * s, way, flat * c + high * s, V{x, .003f - p.low, z} - way * (p.length / 2));
    };
    // The same mesh, pressed on the floor.
    Matrix dark = across(up * .01f);
    dark.m12 += .012f, dark.m13 = .002f, dark.m14 += .012f;
    DrawMesh(p.mesh, shadow, dark);
    DrawMesh(p.mesh, material, across(up));
}
