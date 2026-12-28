#undef NDEBUG
#include "grapple.h"
#include "weapons.h"
#include "goods.h"
#include "cast.h"
#include "pose.h"
#include "route.h"
#include "simulation.h"
#include <array>
#include <cstddef>
#include <cassert>
#include <map>
#include <set>
#include <utility>
#include <vector>
static std::string asset(const std::string &name) { return std::string(SOURCE_DIR) + "/" + name; }
static float far(Vector3 a, Vector3 b) { return Vector3Distance(a, b); }
static Vector3 left(Vector3 v, int j) { return {j ? v.x : -v.x, v.y, v.z}; }
// Every limb stays in one piece, with its own length, and nothing goes through the floor.
// The arms of the built-in body were always a few millimetres off their joints.
static void checkBody(const Rig &r, const Frame *f, float slack, bool lying = false) {
    assert(far(f[Spine].point(r.neck), f[Head].point(r.neck)) < .001f);
    for (int j : {0, 1}) {
        int i = 5 * j;
        assert(far(f[Pelvis].point(left(r.hip, j)), f[Thigh + i].point(left(r.hip, j))) < .002f + slack);
        assert(far(f[Thigh + i].point(left(r.knee, j)), f[Shin + i].point(left(r.knee, j))) < .002f + slack);
        assert(far(f[Shin + i].point(left(r.ankle, j)), f[Foot + i].point(left(r.ankle, j))) < .002f + slack);
        assert(far(f[Foot + i].point(left(r.ball, j)), f[LeftToe + j].point(left(r.ball, j))) < .001f);
        assert(far(f[Spine].point(left(r.shoulder, j)), f[Arm + i].point(left(r.shoulder, j))) < .001f);
        assert(far(f[Arm + i].point(left(r.elbow, j)), f[Forearm + i].point(left(r.elbow, j))) < .008f);
        assert(far(f[Forearm + i].point(left(r.wrist, j)), f[LeftHand + j].point(left(r.wrist, j))) < .012f);
        assert(f[Foot + i].point(left(r.ankle, j)).y > (lying ? -.02f : r.ankle.y - .03f)); // A foot on its side is lower, and may sink for one step.
    }
    for (int i = 0; i < Bones; i++)
        for (auto v : {f[i].x, f[i].y, f[i].z})
            assert(fabsf(Vector3Length(v) - 1) < .001f);
}
static void checkModels() {
    Body own, base, woman, shared;
    own.geometry();
    assert(base.load(asset("modelos/base.glb")).empty() && woman.load(asset("assets/mulher.glb")).empty());
    assert(shared.loadClips(asset("assets/animacoes.glb")).empty());
    // The file made in Blender is the built-in body.
    for (const auto &part : own.tints) {
        bool found = false;
        for (const auto &loaded : base.tints)
            found |= loaded.name == part.name;
        assert(found);
    }
    assert(base.faces.size() == own.geometry().size() && base.tints.size() == 4);
    for (auto key : {&Rig::hip, &Rig::knee, &Rig::ankle, &Rig::ball, &Rig::shoulder, &Rig::elbow, &Rig::wrist, &Rig::neck})
        assert(far(base.rig.*key, own.rig.*key) < .002f);
    assert(fabsf(base.rig.eyes.y - own.rig.eyes.y) < .01f && fabsf(base.rig.eyes.z - own.rig.eyes.z) < .02f);
    assert(woman.image.data && woman.rig.shoulder.x < own.rig.shoulder.x - .015f);
    const Clip *wave = shared.clip("wave"), *pick = shared.clip("pickup");
    assert(wave && pick && wave->arms[0] && !wave->arms[1] && !shared.clip("missing"));
    assert(!Body().load(asset("assets/debug.txt")).empty() && !Body().load(asset("missing.glb")).empty());
    assert(!Body().load(asset("assets/animacoes.glb")).empty()); // No mesh.
    // Any movement, stance, limp and clip on both bodies.
    for (unsigned seed = 1; seed <= 12; seed++) {
        Simulation game;
        game.world.limits = {-10, -8, 10, 8};
        game.start(0, 0, 0);
        game.player.stats.limp = seed % 3 - 1.f;
        Route route = Route::random(seed, 120 * 40);
        Command c;
        while (route.next(c)) {
            game.step(c);
            const Player &p = game.player;
            for (const Rig *rig : {&own.rig, &woman.rig}) {
                Frame frames[Bones], before[Bones];
                pose(p, *rig, frames);
                std::copy(frames, frames + Bones, before);
                checkBody(*rig, frames, 0);
                for (auto *clip : {wave, pick}) {
                    Frame played[Bones];
                    std::copy(before, before + Bones, played);
                    play(sample(*clip, .5f), *clip, clip == pick, .6f, p.angle, *rig, played);
                    checkBody(*rig, played, clip == pick ? 0 : .001f);
                    if (clip == wave) // The legs never notice.
                        for (int i : {int(Pelvis), int(Thigh), int(Shin), int(Foot), Thigh + 5, Shin + 5, Foot + 5})
                            assert(far(played[i].offset, before[i].offset) == 0);
                }
            }
        }
    }
    for (Body *b : {&base, &woman})
        UnloadImage(b->image);
}
// The same skeleton with longer or shorter limbs, inside what Body::load accepts.
static Rig stretched(Rig r, float legs, float arms) {
    float rise = (r.hip.y - r.ankle.y) * (legs - 1);
    r.knee.y = r.ankle.y + (r.knee.y - r.ankle.y) * legs;
    r.knee.z = r.ankle.z + (r.knee.z - r.ankle.z) * legs;
    r.hip.z = r.ankle.z + (r.hip.z - r.ankle.z) * legs;
    r.elbow = r.shoulder + (r.elbow - r.shoulder) * arms;
    r.wrist = r.shoulder + (r.wrist - r.shoulder) * arms;
    for (auto key : {&Rig::hip, &Rig::chest, &Rig::neck, &Rig::eyes, &Rig::shoulder, &Rig::elbow, &Rig::wrist})
        (r.*key).y += rise;
    // Measured from the joints, as in an imported model.
    r.thigh = far(r.hip, r.knee), r.shin = far(r.knee, r.ankle);
    r.upper = far(r.shoulder, r.elbow), r.fore = far(r.elbow, r.wrist);
    return r;
}
// The guard stays in front of any body, crouched or in the combat stance, and never jerks.
static void checkGuard() {
    Body own;
    own.geometry();
    std::vector<Rig> rigs{own.rig, stretched(own.rig, .8f, .85f), stretched(own.rig, 1.2f, 1.15f)};
    // Every model of the game plays the same movements. A new one enters this test by itself.
    std::string text;
    std::vector<Character> list;
    assert(readText(asset("assets/characters.txt"), text) && readCharacters(text, list).empty());
    for (auto &who : list)
        if (!who.file.empty()) {
            Body body;
            std::string error = body.load(asset("assets/" + who.file));
            if (!error.empty())
                fprintf(stderr, "%s: %s\n", who.file.c_str(), error.c_str());
            assert(error.empty());
            rigs.push_back(body.rig);
            UnloadImage(body.image);
        }
    for (const Rig &shape : rigs) {
        const Rig *rig = &shape;
        const float arms = std::max(1.f, (rig->upper + rig->fore) / .588f);
        for (unsigned seed = 1; seed <= 10; seed++) {
            Simulation game;
            game.world.limits = {-10, -8, 10, 8};
            game.start(0, 0, 0);
            Route route = Route::random(seed, 120 * 30);
            Command c;
            Vector3 last[2] = {};
            float twist = 0; // The hands follow the head, which turns at once when the aim reverses.
            for (int step = 0; route.next(c); step++) {
                c.pace = Walking;
                c.action = NoAction;
                c.hold = FreeHands;
                c.stance = step % 600 < 400 ? Crouching : Standing;
                c.ready = step % 900 < 450;
                game.step(c);
                const Player &p = game.player;
                Frame f[Bones];
                pose(p, *rig, f);
                checkBody(*rig, f, 0);
                Vector3 chin = f[Head].point({0, rig->neck.y + .055f, rig->eyes.z});
                Vector3 skull = f[Head].point({0, rig->eyes.y, 0});
                for (int j : {0, 1}) {
                    Vector3 wrist = f[LeftHand + j].point(left(rig->wrist, j));
                    Vector3 elbow = f[Forearm + 5 * j].point(left(rig->elbow, j));
                    Vector3 fist = wrist + f[LeftHand + j].rotate(left(rig->hand, j)) * .08f;
                    // Seen from the chest, so only the arms count.
                    Vector3 place = inverse(f[Spine]).rotate(wrist - f[Spine].offset);
                    if (step)
                        assert(far(place, last[j]) < .07f * arms + .25f * fabsf(p.twist - twist));
                    last[j] = place;
                    if (p.posture[Crouching] == 1 || p.ready == 1) {
                        assert(far(wrist, chin) < .33f * arms && wrist.y < chin.y - .05f && elbow.y < wrist.y - .08f);
                        assert(far(fist, skull) > .13f);
                    }
                }
                twist = p.twist;
            }
        }
    }
}
// The head follows the pointer in any movement, inside the reach of the neck, and nothing else moves.
static void checkLook() {
    Body own;
    own.geometry();
    const Rig &rig = own.rig;
    auto yaw = [](Vector3 v) { return atan2f(v.x, v.z); };
    for (unsigned seed = 1; seed <= 20; seed++) {
        Simulation game;
        game.world.limits = {-10, -8, 10, 8};
        game.start(0, 0, 0);
        Route route = Route::random(seed, 120 * 30);
        Command c;
        Vector3 last{};
        while (route.next(c)) {
            float before = game.player.lookTurn, angle = game.player.angle, drop = game.player.lookDrop;
            game.step(c);
            const Player &p = game.player;
            assert(fabsf(wrap(p.angle + p.lookTurn - angle - before)) < .12f && fabsf(p.lookDrop - drop) < .031f);
            Frame a[Bones], b[Bones];
            pose(p, rig, a);
            std::copy(a, a + Bones, b);
            look(p, rig, b);
            checkBody(rig, b, 0);
            for (int i = 0; i < Bones; i++)
                assert(i == Head || far(a[i].offset, b[i].offset) == 0);
            Vector3 side = b[Spine].x;
            assert(fabsf(wrap(yaw(b[Head].z) - atan2f(-side.z, side.x))) < 1.40f && b[Head].z.y > -.8f);
            if (last.x || last.z)
                assert(far(b[Head].z, last) < .16f);
            last = b[Head].z;
        }
    }
    // Running to the right: aside, the head reaches the pointer. Behind, it returns to the front.
    for (auto &[aim, head] : {std::pair{1.f, 1.f}, {2.4f, 2.4f}, {-pi / 2 + .05f, pi / 2}}) {
        Player p;
        for (int i = 0; i < 400; i++)
            p.step(1, 0, aim, true, nullptr, {});
        assert(p.speed > 4.5f && fabsf(wrap(p.angle - pi / 2)) < .01f);
        assert(fabsf(wrap(p.angle + p.lookTurn - head)) < .02f);
    }
    // Standing, the line of the eyes passes through the pointer.
    for (Stance stance : {Standing, Crouching}) {
        Player p;
        for (int i = 0; i < 400; i++)
            p.step(0, 0, .8f, false, nullptr, {stance, NoAction, 2.f});
        Frame f[Bones];
        pose(p, rig, f);
        look(p, rig, f);
        Vector3 eye = f[Head].point(rig.eyes) * p.scale, line = f[Head].z;
        float along = 2 - hypotf(eye.x, eye.z);
        assert(fabsf(wrap(yaw(line) - .8f)) < .02f);
        assert(fabsf(eye.y + line.y / hypotf(line.x, line.z) * along - Player::aimHeight) < .25f);
    }
}
// The trunk has weight: it leans into a start, back when braking, and never jumps, not even against a wall.
static void checkWeight() {
    Body own;
    own.geometry();
    const Rig &rig = own.rig;
    auto lean = [&](const Player &p) {
        Frame f[Bones];
        pose(p, rig, f);
        return f[Spine].point(rig.chest).z - f[Pelvis].point({0, rig.hip.y, 0}).z;
    };
    Player p;
    const float rest = lean(p);
    float front = 0, back = 1;
    for (int i = 0; i < 24; i++) {
        p.step(0, 1, 0, true);
        front = std::max(front, lean(p));
    }
    assert(front > rest + .08f);
    for (int i = 0; i < 240; i++)
        p.step(0, 1, 0, true);
    assert(p.effort > .05f);
    for (int i = 0; i < 600; i++) {
        p.step(0, 0, 0, false);
        back = std::min(back, lean(p));
        if (i > 240)
            assert(fabsf(p.tiltZ.at) < .001f && fabsf(p.sink.at) < .001f && fabsf(p.drag.at) < .001f);
    }
    assert(back < rest - .01f && p.ease == 1);
    for (unsigned seed = 1; seed <= 12; seed++) {
        Simulation game;
        game.world.limits = {-5, -4, 5, 4}; // Small, to run into the walls.
        game.start(0, 0, 0);
        Route route = Route::random(seed, 120 * 40);
        Command c;
        Vector3 last[2] = {}, speed[2] = {};
        for (int step = 0; route.next(c); step++) {
            game.step(c);
            Frame f[Bones];
            pose(game.player, rig, f);
            const Vector3 now[2] = {f[Pelvis].point({0, rig.hip.y, 0}), f[Spine].point(rig.chest)};
            for (int i : {0, 1}) {
                const Vector3 move = now[i] - last[i];
                if (step > 1)
                    assert(far(move, speed[i]) < .05f);
                speed[i] = move;
                last[i] = now[i];
            }
        }
    }
}
// Hanging hands go around the hips, and stepping quickly from side to side the trunk stays nearly upright.
static void checkSides() {
    Body own;
    own.geometry();
    const Rig thin = stretched(own.rig, .8f, .85f), tall = stretched(own.rig, 1.2f, 1.15f);
    for (const Rig *rig : {(const Rig *)&own.rig, &thin, &tall})
        for (int hold : {30, 60, 110}) {
            Player p;
            for (int i = 0; i < 960; i++) {
                p.step(i < 720 ? (i / hold % 2 ? -1 : 1) : 0, 0, 0, Walking);
                Frame f[Bones];
                pose(p, *rig, f);
                checkBody(*rig, f, 0);
                const Vector3 hip = f[Pelvis].point({0, rig->hip.y, 0}), chest = f[Spine].point(rig->chest);
                assert(fabsf(chest.x - hip.x) < .13f * (chest.y - hip.y));
                for (int j : {0, 1}) {
                    const Vector3 hand = f[LeftHand + j].point(left(rig->wrist, j)) - hip;
                    if (fabsf(hand.z) < .10f)
                        assert((j ? 1 : -1) * hand.x > rig->hip.x + .07f);
                }
            }
        }
}
// What the arms carry is a layer: the feet on the floor never notice, nor the trunk unless it stands side on, two hands stay on the same rigid weapon in any movement and
// on any body, and the arms let go before taking something else.
static void checkHolds() {
    Body own;
    own.geometry();
    for (const Rig &rig : {own.rig, stretched(own.rig, .8f, .85f), stretched(own.rig, 1.2f, 1.15f)})
        for (int hold = 1; hold < Holds; hold++)
            for (unsigned seed = 1; seed <= 6; seed++) {
                Simulation game;
                game.world.limits = {-10, -8, 10, 8};
                game.start(0, 0, 0);
                Route route = Route::random(seed, 120 * 30);
                Command c;
                Vector3 last[2] = {};
                float twist = 0;
                for (int step = 0; route.next(c); step++) {
                    c.action = NoAction;
                    c.hold = step % 900 < 600 ? hold : step % 900 < 750 ? hold % (Holds - 1) + 1 : FreeHands;
                    game.step(c);
                    const Player &p = game.player;
                    assert(p.hold == c.hold || p.grip < 1);
                    Frame f[Bones], empty[Bones];
                    pose(p, rig, f);
                    checkBody(rig, f, 0);
                    Player bare = p;
                    bare.grip = 0;
                    pose(bare, rig, empty);
                    const bool side = holdTable[p.hold].turn != 0;
                    for (int i = 0; i < Bones; i++)
                        assert(side || i == Arm || i == Forearm || i == Arm + 5 || i == Forearm + 5 || i == LeftHand ||
                               i == RightHand || far(f[i].offset, empty[i].offset) == 0);
                    for (int j : {0, 1})
                        assert(!p.feet[j].planted || far(f[Foot + 5 * j].point(left(rig.ankle, j)), empty[Foot + 5 * j].point(left(rig.ankle, j))) < .03f); // A leg at full stretch gives a little.
                    Vector3 wrist[2];
                    for (int j : {0, 1}) {
                        wrist[j] = f[LeftHand + j].point(left(rig.wrist, j));
                        Vector3 place = inverse(f[Spine]).rotate(wrist[j] - f[Spine].offset);
                        if (step)
                            assert(far(place, last[j]) < .09f + .25f * fabsf(p.twist - twist));
                        last[j] = place;
                    }
                    twist = p.twist;
                    if (p.grip == 1 && holdTable[p.hold].span && !holdTable[p.hold].handle)
                        assert(fabsf(far(wrist[0], wrist[1]) - fabsf(holdTable[p.hold].span) * (rig.upper + rig.fore)) < .03f);
                }
            }
}
// The models of the weapons: whole, light, inside their strip of the texture and as long as the item says.
static void checkShapes() {
    int modelled = 0;
    for (int i = 0; i < itemTypeCount; i++)
        if (itemTypes[i].hold) {
            const int model = weaponModel(i);
            assert(model >= 0 && !itemTypes[i].stacks());
            modelled++;
            const WeaponShape s = weaponShape(model);
            const size_t points = s.points.size() / 3;
            if (getenv("GOODS"))
                fprintf(stderr, "%-16s %5zu faces, %zu points\n", itemTypes[i].id, s.faces.size() / 3, points);
            assert(points < 2200 && s.faces.size() / 3 < (itemTypes[i].force ? 700 : 1000) && s.normals.size() == s.points.size() && s.uvs.size() == 2 * points);
            float low = 1, high = 0;
            Vector3 sum{}; // Every piece is closed: its faces cancel.
            auto at = [&](unsigned short k) { return Vector3{s.points[3 * k], s.points[3 * k + 1], s.points[3 * k + 2]}; };
            for (size_t f = 0; f < s.faces.size(); f += 3) {
                const Vector3 a = at(s.faces[f]), b = at(s.faces[f + 1]), c = at(s.faces[f + 2]);
                const Vector3 n = Vector3CrossProduct(b - a, c - a);
                sum = sum + n;
                const unsigned short k = s.faces[f];
                assert(Vector3DotProduct(n, {s.normals[3 * k], s.normals[3 * k + 1], s.normals[3 * k + 2]}) > 0);
            }
            assert(Vector3Length(sum) < 2e-4f);
            for (size_t k = 0; k < points; k++) {
                low = std::min(low, s.points[3 * k + 1]), high = std::max(high, s.points[3 * k + 1]);
                assert(fabsf(Vector3Length({s.normals[3 * k], s.normals[3 * k + 1], s.normals[3 * k + 2]}) - 1) < .01f);
                assert(s.uvs[2 * k] > 0 && s.uvs[2 * k] < 1 && s.uvs[2 * k + 1] > 0 && s.uvs[2 * k + 1] < 1);
            }
            assert(low > -.03f && fabsf(high - itemTypes[i].length * .01f) < .03f);
            assert(weaponModels[model].grip > (itemTypes[i].twoHanded ? .19f : .05f) && weaponModels[model].grip < high * .5f);
        }
    assert(modelled == weaponModelCount && weaponModelCount == 34);
}
// Every other item: a model of its own, closed, light, on the floor and as big as the item says.
static void checkGoods() {
    WeaponShape s;
    int most = 0;
    for (int i = 0; i < itemTypeCount; i++) {
        const bool made = goodsShape(itemTypes[i].id, s);
        if (made == (weaponModel(i) >= 0))
            fprintf(stderr, "%s needs one model\n", itemTypes[i].id);
        assert(made != (weaponModel(i) >= 0));
        if (!made)
            continue;
        const size_t points = s.points.size() / 3;
        Vector3 low{9, 9, 9}, high{-9, -9, -9}, sum{};
        auto at = [&](unsigned short k) { return Vector3{s.points[3 * k], s.points[3 * k + 1], s.points[3 * k + 2]}; };
        for (size_t k = 0; k < points; k++) {
            low = Vector3Min(low, at(k)), high = Vector3Max(high, at(k));
            assert(fabsf(Vector3Length({s.normals[3 * k], s.normals[3 * k + 1], s.normals[3 * k + 2]}) - 1) < .01f);
            assert(s.uvs[2 * k] > 0 && s.uvs[2 * k] < 1 && s.uvs[2 * k + 1] > 0 && s.uvs[2 * k + 1] < 1);
        }
        for (size_t f = 0; f < s.faces.size(); f += 3)
            sum = sum + Vector3CrossProduct(at(s.faces[f + 1]) - at(s.faces[f]), at(s.faces[f + 2]) - at(s.faces[f]));
        const Vector3 size = high - low;
        const float longest = std::max({size.x, size.y, size.z}), said = itemTypes[i].length * .01f;
        most = std::max(most, int(s.faces.size() / 3));
        const bool good = points < 8000 && s.faces.size() / 3 < 3000 && fabsf(low.y) < .001f && Vector3Length(sum) < 2e-4f &&
                          longest > said * .85f && longest < said * 1.15f + .01f;
        if (!good || getenv("GOODS"))
            fprintf(stderr, "%-16s %5zu faces, %.3f x %.3f x %.3f of %.2f, open by %.6f\n", itemTypes[i].id, s.faces.size() / 3, size.x, size.y, size.z, said, Vector3Length(sum));
        assert(good || getenv("GOODS"));
    }
}
// In any movement and while hitting, with a weapon in both hands, in one or in each: the fists on the handles, the weapons
// out of the head, the trunk, the other arm and each other, and no jumps.
struct Armed {
    int main, off; // Models, or -1.
};
static int typeOf(int model) { return model < 0 ? -1 : findItemType(weaponModels[model].item); }
static void arm(Simulation &game, Armed with) {
    game.world.limits = {-10, -8, 10, 8};
    game.start(0, 0, 0);
    if (with.main >= 0)
        game.items.add(typeOf(with.main), 1, Place::worn(MainHand));
    if (with.off >= 0)
        game.items.add(typeOf(with.off), 1, Place::worn(OffHand));
}
static float toSegment(Vector3 p, Vector3 a, Vector3 b) {
    const Vector3 d = b - a;
    return far(p, a + d * std::clamp(Vector3DotProduct(p - a, d) / Vector3DotProduct(d, d), 0.f, 1.f));
}
// How far a bone turns from one step to the next.
static float between(const Frame &a, const Frame &b) {
    const float same = Vector3DotProduct(a.x, b.x) + Vector3DotProduct(a.y, b.y) + Vector3DotProduct(a.z, b.z);
    return acosf(std::clamp((same - 1) / 2, -1.f, 1.f));
}
struct Worst {
    float slip = 0, head = 1, trunk = 1, arm = 1, pair = 1, turn = 0, tip = 0, jolt = 0, bend[3] = {}, elbow = 0;
    int blows = 0, sides[Swings + 1] = {}, hands[2] = {}, rushed = 0;
};
static void swingAround(const Rig &rig, Armed with, unsigned seed, Worst &w) {
    Simulation game;
    arm(game, with);
    const int types[2] = {typeOf(with.main), typeOf(with.off)}, models[2] = {with.main, with.off};
    const bool each = with.main >= 0 && with.off >= 0;
    Route route = Route::random(seed, 120 * 25);
    Command c;
    Frame last[2], joint[Bones];
    bool known = false, moving[2] = {};
    int row = 0, from = -1;
    Vector3 speed[2]{};
    float pace = 0;
    for (int step = 0; route.next(c); step++) {
        c.hold = FreeHands;
        if (c.ready)
            c.action = Swinging, c.pace = step % 1200 < 600 ? c.pace : int(Running);
        const float before = game.player.action == Swinging ? game.player.actionTime : 1;
        game.step(c);
        const Player &p = game.player;
        if (p.action == Swinging && p.actionTime < before) {
            w.blows++, w.sides[p.swing]++, w.hands[p.arm]++, w.rushed += p.speed > 3;
            row = p.swing == from ? row + 1 : 1, from = p.swing;
            assert(row <= 2 && types[p.arm] >= 0 && (p.swing != Thrust || itemTypes[types[p.arm]].blows != ClubBlows));
        }
        assert(p.action != Swinging || (p.held == types[0] + 1 && p.other == types[1] + 1));
        if (p.grip < 1 || p.action == Waving) {
            known = moving[0] = moving[1] = false;
            continue;
        }
        Frame f[Bones], held[2];
        pose(p, rig, f, &held[0], &held[1]);
        look(p, rig, f);
        checkBody(rig, f, 0);
        const HoldInfo &hold = holdTable[p.hold];
        for (int j : {0, 1}) {
            if (!hold.span && !(hold.hands >> j & 1))
                continue;
            const Frame &hand = f[LeftHand + j], &weapon = held[hold.span ? 0 : j];
            const Vector3 fist = hand.point(left(rig.wrist, j)) + hand.rotate(left(rig.hand, j)) * ((rig.upper + rig.fore) * .122f) - weapon.offset;
            w.slip = std::max(w.slip, hold.span ? Vector3Length(fist - weapon.y * Vector3DotProduct(fist, weapon.y)) : Vector3Length(fist));
        }
        const Vector3 middle = f[Head].point({0, rig.eyes.y, 0}), top = f[Spine].point({0, rig.shoulder.y, 0}),
                      waist = f[Pelvis].point({0, rig.hip.y + .05f, 0});
        const bool bumped = fabsf(p.speed - pace) > .5f; // Running into a wall does shake.
        for (int j : {0, 1}) {
            if (types[j] < 0)
                continue;
            const Frame &h = held[j];
            const float grip = weaponModels[models[j]].grip, length = itemTypes[types[j]].length * .01f;
            const Vector3 elbow = f[Forearm + 5 * (1 - j)].point(left(rig.elbow, 1 - j)), wrist = f[LeftHand + 1 - j].point(left(rig.wrist, 1 - j));
            for (float at = -grip; at <= length - grip; at += .04f) {
                const Vector3 spot = h.offset + h.y * at;
                w.head = std::min(w.head, far(spot, middle));
                w.trunk = std::min(w.trunk, toSegment(spot, waist, top));
                if (!hold.span)
                    w.arm = std::min(w.arm, toSegment(spot, elbow, wrist + (wrist - elbow) * .35f));
                if (each && !j) {
                    const float back = weaponModels[models[1]].grip, ahead = itemTypes[types[1]].length * .01f - back;
                    w.pair = std::min(w.pair, toSegment(spot, held[1].offset - held[1].y * back, held[1].offset + held[1].y * ahead));
                }
            }
            if (known) {
                // Of the whole weapon, also around its own handle.
                w.turn = std::max(w.turn, between(h, last[j]));
                const Vector3 move = h.offset - last[j].offset;
                w.tip = std::max(w.tip, Vector3Length(move));
                if (moving[j] && !bumped)
                    w.jolt = std::max(w.jolt, far(move, speed[j]));
                speed[j] = move, moving[j] = !bumped;
            }
            last[j] = h;
        }
        // The arms too: an elbow that changes sides, or a hand that flips around the wrist, moves neither fist nor weapon.
        for (int j = 0; known && !hold.span && j < 2; j++) {
            for (int part : {0, 1, 2}) {
                const int bone = part == 2 ? LeftHand + j : (part ? Forearm : Arm) + 5 * j;
                w.bend[part] = std::max(w.bend[part], between(f[bone], joint[bone]));
            }
            const Vector3 elbow = left(rig.elbow, j);
            w.elbow = std::max(w.elbow, far(f[Arm + 5 * j].point(elbow), joint[Arm + 5 * j].point(elbow)));
        }
        std::copy(f, f + Bones, joint);
        pace = p.speed, known = true;
    }
}
static void checkWeapons() {
    Body own;
    own.geometry();
    std::vector<Armed> ways;
    for (int model = 0; model < weaponModelCount; model++)
        if (itemTypes[typeOf(model)].force) // The shotgun is only carried.
            ways.push_back({model, -1});
    std::vector<int> small;
    for (int model = 0; model < weaponModelCount; model++)
        if (itemTypes[typeOf(model)].hold == OneHand)
            small.push_back(model);
    assert(small.size() >= 2);
    const size_t alone = ways.size();
    for (int model : small)
        ways.push_back({-1, model});
    for (int a : small)
        for (int b : small)
            ways.push_back({a, b});
    Worst both, one, two; // By how the weapons are held.
    for (const Rig &rig : {own.rig, stretched(own.rig, .8f, .85f), stretched(own.rig, 1.2f, 1.15f)})
        for (size_t k = 0; k < ways.size(); k++) {
            const bool pair = ways[k].main >= 0 && ways[k].off >= 0, side = k >= alone || itemTypes[typeOf(ways[k].main)].hold == OneHand;
            for (unsigned seed = unsigned(k + 1); seed <= (side ? 200u : k + 1); seed += 40)
                swingAround(rig, ways[k], seed, pair ? two : side ? one : both);
        }
    // As the head of the weapon passes in front, standing: thrown ahead, at the height of a head.
    float reach = 9, high = 9, low = 9;
    for (size_t k = 0; k < ways.size(); k++)
        for (int swing : {int(FromRight), int(FromLeft), int(Thrust)}) {
            auto point = [](int model) { return model >= 0 && itemTypes[typeOf(model)].blows != ClubBlows; };
            if (swing == Thrust && !point(ways[k].main) && !point(ways[k].off))
                continue;
            Simulation game;
            arm(game, ways[k]);
            Command c;
            c.ready = true, c.action = Swinging;
            const Player &p = game.player;
            while (p.action != Swinging || p.swing != swing || p.actionTime < swingHit)
                game.step(c);
            Frame f[Bones], held[2];
            pose(p, own.rig, f, &held[0], &held[1]);
            const int model = p.arm ? ways[k].off : ways[k].main;
            const Frame &h = held[p.arm];
            const Vector3 middle = f[Spine].point({0, own.rig.shoulder.y, own.rig.shoulder.z});
            // Of the longest ones, the part that meets a zombie two metres away: the tip passes over it.
            const Vector3 head = h.offset * p.scale + h.y * std::min(itemTypes[typeOf(model)].length * .01f - weaponModels[model].grip, 1.25f);
            const float eyes = f[Head].point(own.rig.eyes).y * p.scale;
            reach = std::min(reach, (h.offset - middle).z / (own.rig.upper + own.rig.fore));
            if (ways[k].main < 0 || ways[k].off < 0 || !p.arm) {
                const int blows = itemTypes[typeOf(model)].blows;
                assert(p.hold == BothHands || (p.path[p.arm] == KnifeThrust ? blows != ClubBlows : p.path[p.arm] / 2 * 2 == blows));
            }
            if (p.hold != BothHands && p.path[p.arm] == SpikeUp) { // This one goes to the belly.
                assert(head.y < middle.y * p.scale && head.y > f[Pelvis].point({0, own.rig.hip.y, 0}).y * p.scale);
                continue;
            }
            if (p.hold != BothHands && p.path[p.arm] == SpikeDown) { // Down into the neck and the top of the chest, with the elbow up.
                const float elbow = f[Forearm + 5 * p.arm].point(left(own.rig.elbow, p.arm)).y;
                assert(head.y < eyes && head.y > middle.y * p.scale - .12f && h.y.y < -.4f && elbow > middle.y - .12f);
                continue;
            }
            high = std::min(high, eyes + .15f - head.y), low = std::min(low, head.y - (middle.y * p.scale + .10f));
        }
    printf("swing: fists %.2f arms ahead, %.2f m below the top of the head, %.2f m over the shoulders\n", reach, high, low);
    for (auto [name, w] : {std::pair{"both hands", both}, {"one hand", one}, {"two weapons", two}})
        printf("%s: %d blows, %d from the left, %d thrusts, %d with the left hand, %d running, slip %.3f m, head %.3f m, trunk %.3f m, arm %.3f m, "
               "weapons %.3f m, turn %.3f rad, fist %.3f m a step, jolt %.3f m, "
               "elbow %.3f m a step, arm %.2f forearm %.2f hand %.2f rad\n",
               name, w.blows, w.sides[FromLeft], w.sides[Thrust], w.hands[1], w.rushed, w.slip, w.head, w.trunk, w.arm, w.pair, w.turn, w.tip, w.jolt, w.elbow,
               w.bend[0], w.bend[1], w.bend[2]);
    fflush(stdout);
    // Both fists on the handle, nothing through the head or the belly, and no jump from one step to the next.
    // The limits hold in 800 random routes, with the lightest and the heaviest weapon. A flip is .3 m and 1.3 rad. An arm
    // alone goes farther out, and a body that spins the same way adds to it.
    for (const Worst *each : {&both, &one, &two}) {
        const Worst &w = *each;
        assert(w.sides[FromRight] > w.blows / 4 && w.sides[FromLeft] > w.blows / 4 && bool(w.sides[Thrust]) == (&w != &both));
        assert(w.blows > 100 && w.rushed > 20 && w.slip < .01f && w.head > .10f && w.trunk > .07f && w.turn < .32f && w.tip < (&w == &both ? .18f : .24f) && w.jolt < .08f);
        assert(w.arm > .05f && w.pair > .10f);
        assert(w.elbow < .18f && std::max({w.bend[0], w.bend[1], w.bend[2]}) < .55f); // An elbow that flips is 3 rad.
    }
    assert(two.hands[0] > two.blows / 3 && two.hands[1] > two.blows / 3);
    assert(reach > .95f && high > 0 && low > 0);
}
// A person is one closed skin. A loose layer, like a shirt over a body, comes through the other when they bend.
static void checkSkin(const Body &body, const std::string &name) {
    std::map<std::array<float, 3>, int> places;
    std::vector<int> at, root;
    for (const Point &p : body.points) {
        at.push_back(places.insert({{p.rest.x, p.rest.y, p.rest.z}, int(places.size())}).first->second);
        root.push_back(int(root.size()));
    }
    auto top = [&](int i) {
        while (root[i] != i)
            i = root[i] = root[root[i]];
        return i;
    };
    std::map<std::pair<int, int>, int> edges;
    for (size_t i = 0; i < body.faces.size(); i++) {
        const int a = at[body.faces[i]], b = at[body.faces[i % 3 == 2 ? i - 2 : i + 1]];
        edges[{std::min(a, b), std::max(a, b)}]++;
        root[top(a)] = top(b);
    }
    int open = 0, pieces = 0;
    for (auto &edge : edges)
        open += edge.second % 2;
    for (int i = 0; i < int(places.size()); i++)
        pieces += top(i) == i;
    if (open || pieces != 1)
        fprintf(stderr, "%s: %d pieces, %d open edges. See modelos/LEIA.md\n", name.c_str(), pieces, open);
    assert(!open && pieces == 1);
}
static void checkCharacters() {
    std::string text;
    std::vector<Character> list;
    assert(readText(asset("assets/characters.txt"), text) && readCharacters(text, list).empty());
    assert(list.size() >= 2 && list[0].file.empty() && list[1].stats.height == 1.65f);
    int people[4] = {};
    for (auto &who : list) {
        people[who.group]++;
        // Looks never change how a person plays.
        assert(who.group == Character::Nobody || who.group == Character::Undead || (who.stats.walk == Stats{}.walk && who.stats.run == Stats{}.run && who.stats.sprint == Stats{}.sprint));
        if (who.group != Character::Nobody) {
            Body body;
            assert(body.load(asset("assets/" + who.file)).empty());
            checkSkin(body, who.name);
            UnloadImage(body.image);
        }
    }
    assert(people[Character::Undead] >= 1 && people[Character::Man] >= 3 && people[Character::Woman] >= 3);
    assert(readCharacters("character a b.glb\ncolor shirt 1 2 3\nheight 1.9 # note", list).empty());
    assert(list.size() == 1 && list[0].colors[0].color.b == 3 && list[0].stats.height == 1.9f);
    assert(list[0].group == Character::Nobody);
    assert(readCharacters("character a b.glb\nperson female Ana", list).empty() && list[0].group == Character::Woman && list[0].title == "Ana");
    for (auto bad : {"", "height 1.7", "character", "personagem a ../b.glb", "character a\ncharacter a",
                     "character a\nheight 9", "character a\nheight", "character a\nweight 3", "character a\ncolor skin 1 2",
                     "character a\ncolor skin 1 2 300", "character a\nperson", "character a\nperson robot X", "character a\nperson male", "character a b.glb c"})
        assert(!readCharacters(bad, list).empty() && list.size() == 1);
}
// The blows without a weapon and what they do to a zombie: limbs in one piece while it walks, is struck and stumbles, and
// a body that falls whole, stays over the floor, does not go through a wall and comes to rest.
static void checkFalls() {
    Body own;
    own.geometry();
    const Rig rigs[] = {own.rig, stretched(own.rig, .8f, .85f), stretched(own.rig, 1.2f, 1.15f)};
    for (const Rig &rig : rigs)
        for (int blow = Jab; blow <= LowKick; blow++)
            for (int turn = 0; turn < 8; turn++) {
                World world;
                world.limits = {-3, -3, 3, 3};
                assert(addWall(world, Wall, 100, -300, 100, 300, 0));
                Player prey = standing({}, -2, 0, 90), p = standing({}, .2f, 0, 270.f + 11 * turn);
                Zombie zombie;
                zombie.rise(p);
                Frame f[Bones], old[Bones];
                for (int i = 0; i < 700; i++) {
                    const BareMove &m = bareMoves[blow - Jab];
                    const Zombie::Zone zone = m.low ? Zombie::LegBlow : blow == FrontKick ? Zombie::BellyBlow : Zombie::HighBlow;
                    if (i == 200 || i == 320)
                        zombie.hit(p, cosf(.4f * turn), sinf(.4f * turn), m.force, m.push, zone, i == 320);
                    zombie.step(p, {prey.x, prey.z}, &world);
                    assert((p.daze.dead >= 0) == (i >= 320) && p.x < .95f);
                    if (p.daze.dead < 0) {
                        pose(p, rig, f);
                        checkBody(rig, f, 0);
                    }
                    if (i > 1 && i < 320)
                        assert(far(f[Head].point(rig.eyes), old[Head].point(rig.eyes)) < .09f);
                    std::copy(f, f + Bones, old);
                }
                Ragdoll body, slow;
                Frame dead[Bones];
                pose(p, rig, f);
                p.daze.dead = 0;
                std::copy(f, f + Bones, dead);
                slow.fall(p, rig, &world, dead);
                for (int i = 1; i <= 720; i++) {
                    p.daze.dead = i * dt;
                    std::copy(f, f + Bones, dead);
                    slow.fall(p, rig, &world, dead);
                    checkBody(rig, dead, .01f, true);
                    for (const Vector3 &at : slow.at)
                        assert(std::isfinite(at.x + at.y + at.z) && at.y > .02f && p.x + at.x * p.scale < .953f);
                }
                float wall = 0; // Only a wall keeps a dead trunk up.
                for (int i : {int(Ragdoll::Top), int(Ragdoll::Shoulder), Ragdoll::Shoulder + 1})
                    wall = std::max(wall, p.x + slow.at[i].x * p.scale);
                assert(slow.asleep && slow.at[Ragdoll::Hip].y < .3f && slow.at[Ragdoll::Top].y < (wall > .80f ? .75f : .45f));
                for (int j : {0, 1}) { // Nor folded in two.
                    const float leg = far(slow.at[Ragdoll::Hip + j], slow.at[Ragdoll::Knee + j]) + far(slow.at[Ragdoll::Knee + j], slow.at[Ragdoll::Ankle + j]);
                    const float all = leg + far(slow.at[Ragdoll::Shoulder + j], slow.at[Ragdoll::Hip + j]);
                    assert(far(slow.at[Ragdoll::Shoulder + j], slow.at[Ragdoll::Ankle + j]) > .46f * all);
                }
                body.fall(p, rig, &world, f); // The same at any frame rate.
                for (int i = 0; i < Ragdoll::Joints; i++)
                    assert(far(body.at[i], slow.at[i]) < .0001f);
            }
}
// The finishing moves, with people and zombies of any size: joints together, nobody under the floor, the hands on the
// zombie, no jumps, and the same at any frame rate.
static void checkFinishers() {
    Body own;
    own.geometry();
    const Rig rigs[] = {own.rig, stretched(own.rig, .85f, .88f), stretched(own.rig, 1.12f, 1.1f)};
    const float sizes[] = {1.75f, 1.60f, 1.90f};
    for (int move = BodySlam; move < Actions; move++)
        for (int mine = 0; mine < 3; mine++)
            for (int its = 0; its < 3; its++) {
                Simulation game;
                game.world.limits = {-8, -8, 8, 8};
                game.player.stats.height = sizes[mine];
                game.start(0, 0, 40);
                game.dummies.emplace_back();
                Dummy &d = game.dummies[0];
                Stats stats;
                stats.height = sizes[its];
                d.player = standing(stats, .62f, .74f, 215);
                d.undead = true, d.zombie.rise(d.player), d.zombie.stun = 3;
                for (int k = 0; d.health.life > 30; k++)
                    d.health.hurt(BoneLayer, bone::Rib + k % 24, .1f);
                Command c;
                c.aim = 40, c.action = move;
                game.world.posts.push_back({}); // Where it came from: nobody follows.
                d.zombie.followed = true;
                const Finisher &f = finishOf(move);
                Ragdoll body;
                Frame zombie[Bones], player[Bones], old[Bones], before[Bones];
                float away[2] = {};
                const int steps = int(actionTable[move].seconds * 120) + 240;
                for (int k = 0; k < steps; k++) {
                    game.step(c);
                    c.action = NoAction;
                    const Player &p = game.player, &z = d.player;
                    pose(z, rigs[its], zombie);
                    body.fall(z, rigs[its], &game.world, zombie);
                    checkBody(rigs[its], zombie, .012f, true);
                    for (const Vector3 &at : body.at)
                        assert(body.steps < 1 || (std::isfinite(at.x + at.y + at.z) && at.y > .02f));
                    if (p.action == move) {
                        pose(p, rigs[mine], player);
                        Frame goal[Bones];
                        act(move, p.actionTime, p.angle, rigs[mine], goal);
                        checkBody(rigs[mine], goal, .002f, true);
                        blend(goal, p.actionBlend(), p.angle, rigs[mine], player);
                        takeHold(p, rigs[mine], player, z, rigs[its], zombie);
                        checkBody(rigs[mine], player, .004f, true);
                        const float t = p.actionTime;
                        if (move == Suplex && t >= f.kill && t < f.kill + dt) {
                            const Vector3 head = zombie[Head].point(rigs[its].eyes) * z.scale + Vector3{z.x - p.x, 0, z.z - p.z};
                            assert(head.y < .30f && head.x * sinf(p.angle) + head.z * cosf(p.angle) < -1.f);
                        }
                        // Where each hand must be, while it holds.
                        for (int j : {0, 1}) {
                            const Vector3 hand = player[Forearm + 5 * j].point(left(rigs[mine].wrist, j)) * p.scale + Vector3{p.x, 0, p.z};
                            Vector3 on{};
                            bool holds = false;
                            if (move == HammerSpin && t > .5f && t < f.loose - .05f)
                                on = zombie[Shin + 5 * (1 - j)].point(left(rigs[its].ankle, 1 - j)), holds = true;
                            if (move == HeadJob && !j && t > .9f && t < f.kill - .05f)
                                on = zombie[Head].point(rigs[its].eyes), holds = true;
                            if ((move == BodySlam && t > .78f && t < f.kill) || (move == Suplex && t > .73f && t < 1.43f))
                                on = zombie[Pelvis].point({0, rigs[its].hip.y + .15f, 0}), holds = true;
                            if (move == Disembowel && !j && t > .46f && t < 1.05f)
                                on = zombie[Spine].point({0, rigs[its].hip.y + .2f, 0}), holds = true;
                            if (holds)
                                away[j] = std::max(away[j], far(hand, on * z.scale + Vector3{z.x, 0, z.z}));
                        }
                        if (k && p.actionTime > .05f)
                            for (int i : {int(Pelvis), int(Spine), int(Head)})
                                assert(far(player[i].point(rigs[mine].eyes), before[i].point(rigs[mine].eyes)) < .10f);
                        std::copy(player, player + Bones, before);
                    }
                    if (k) // The swing is the fastest thing here. Nothing else jumps.
                        assert(far(zombie[Pelvis].point(rigs[its].hip), old[Pelvis].point(rigs[its].hip)) < (move == HammerSpin ? .14f : .09f));
                    std::copy(zombie, zombie + Bones, old);
                }
                assert(d.health.life == 0 && body.at[Ragdoll::Hip].y < .35f && body.at[Ragdoll::Top].y < .5f);
                if (away[0] > .22f || away[1] > .22f)
                    fprintf(stderr, "%s: player %d, zombie %d: hands %.2f and %.2f m away\n", actionTable[move].name, mine, its, away[0], away[1]);
                assert(away[0] < .32f && away[1] < .32f);
                Ragdoll once; // The same at any frame rate.
                pose(d.player, rigs[its], zombie);
                once.fall(d.player, rigs[its], &game.world, zombie);
                for (int i = 0; i < Ragdoll::Joints; i++)
                    assert(far(once.at[i], body.at[i]) < .001f);
            }
}
int main(int count, char **words) {
    if (count > 1 && std::string(words[1]) == "finishers") { // Only these, while working on them.
        checkFinishers();
        return 0;
    }
    checkModels();
    checkGuard();
    checkLook();
    checkWeight();
    checkSides();
    checkHolds();
    checkShapes();
    checkGoods();
    checkWeapons();
    checkCharacters();
    checkFalls();
    checkFinishers();
    Body body;
    auto faces = body.geometry();
    assert(faces.size() <= 4500 && !faces.empty());
    for (const auto &v : body.points) {
        if ((v.a == Thigh || v.a == Thigh + 5) && v.blend > 0)
            assert(v.b == Pelvis);
        if ((v.a == Arm || v.a == Arm + 5) && v.blend > 0)
            assert(v.b == Spine);
    }
    std::map<std::pair<int, int>, int> edges;
    std::vector<std::set<int>> neighbours(body.points.size());
    for (std::size_t i = 0; i < faces.size(); ++i) {
        int a = faces[i], b = faces[i - i % 3 + (i + 1) % 3];
        assert(a != b && a < int(neighbours.size()) && b < int(neighbours.size()));
        neighbours[a].insert(b);
        edges[{a, b}]++;
    }
    for (auto e : edges)
        assert(e.second == 1 && edges.count({e.first.second, e.first.first}));
    std::set<int> visited{0};
    std::vector<int> queue{0};
    for (std::size_t i = 0; i < queue.size(); i++)
        for (int j : neighbours[queue[i]])
            if (visited.insert(j).second)
                queue.push_back(j);
    assert(visited.size() == body.points.size());
    assert(body.points.size() + faces.size() / 3 == edges.size() / 2 + 2);
}
