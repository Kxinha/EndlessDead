#include "ragdoll.h"
#include "grapple.h"
namespace {
using V = Vector3;
V side(V v, int j) { return {j ? v.x : -v.x, v.y, v.z}; }
V middle(V a, V b) { return (a + b) * .5f; }
Frame axes(V y, V x) { // The long axis is kept.
    y = Vector3Normalize(y);
    const V z = Vector3Normalize(Vector3CrossProduct(x, y));
    return {Vector3CrossProduct(y, z), y, z, {}};
}
// The shortest turn that takes the axis of a frame, given at rest, to a direction.
Quaternion bent(const Frame &f, V rest, V to) {
    return QuaternionMultiply(QuaternionFromVector3ToVector3(Vector3Normalize(f.rotate(rest)), to), toQuaternion(f));
}
// How thick the body is around each joint.
constexpr float thick[Ragdoll::Joints] = {.115f, .10f, .085f, .085f, .05f, .05f, .04f, .04f, .105f, .105f, .06f, .06f, .08f, .08f, .025f, .025f};
V waistOf(const Rig &r) { return {0, r.hip.y + .20f, r.hip.z}; }
V topOf(const Rig &r) { return r.neck + V{0, .20f, .01f}; }
} // namespace
void Ragdoll::begin(const Player &p, const Rig &r, const Frame *f) {
    std::copy(f, f + Bones, last);
    rest[Waist] = waistOf(r), rest[Top] = topOf(r);
    at[Waist] = middle(f[Pelvis].point(rest[Waist]), f[Spine].point(rest[Waist]));
    at[Top] = f[Head].point(rest[Top]);
    for (int j : {0, 1}) {
        const int i = 5 * j;
        const struct {
            int joint, bone;
            V place;
        } all[] = {{Shoulder, Spine, r.shoulder}, {Elbow, Arm + i, r.elbow}, {Wrist, Forearm + i, r.wrist}, {Hip, Pelvis, r.hip},
                   {Knee, Thigh + i, r.knee}, {Ankle, Shin + i, r.ankle}, {Ball, Foot + i, r.ball}};
        for (auto &k : all)
            rest[k.joint + j] = side(k.place, j), at[k.joint + j] = f[k.bone].point(rest[k.joint + j]);
    }
    rods.clear();
    auto length = [&](int a, int b) { return Vector3Distance(rest[a], rest[b]); };
    auto rod = [&](int a, int b, float pull = 1) { rods.push_back({a, b, length(a, b), length(a, b), pull}); };
    auto between = [&](int a, int b, float low, float high) { rods.push_back({a, b, low, high, .6f}); };
    constexpr float any = 99;
    rod(Shoulder, Shoulder + 1), rod(Hip, Hip + 1), rod(Top, Shoulder, .12f), rod(Top, Shoulder + 1, .12f);
    between(Top, Waist, .80f * length(Top, Waist), any);
    for (int j : {0, 1}) {
        rod(Waist, Shoulder + j), rod(Waist, Hip + j);
        rod(Shoulder + j, Elbow + j), rod(Elbow + j, Wrist + j), rod(Hip + j, Knee + j), rod(Knee + j, Ankle + j), rod(Ankle + j, Ball + j);
        for (int k : {0, 1}) // The trunk bends and twists only so far.
            between(Shoulder + j, Hip + k, .80f * length(Shoulder + j, Hip + k), 1.03f * length(Shoulder + j, Hip + k));
        between(Knee + j, Ball + j, .88f * length(Knee + j, Ball + j), 1.05f * length(Knee + j, Ball + j));
        between(Hip + j, Ankle + j, .30f, any), between(Shoulder + j, Wrist + j, .20f, any);
        // A hip folds to about 110 degrees, and less with a straight knee. Nobody lies folded in two.
        const float trunk = length(Shoulder + j, Hip + j), thigh = length(Hip + j, Knee + j), shin = length(Knee + j, Ankle + j);
        between(Shoulder + j, Knee + j, sqrtf(trunk * trunk + thigh * thigh - .68f * trunk * thigh), any);
        between(Shoulder + j, Ankle + j, .50f * (trunk + thigh + shin), any);
        // Limbs do not go through the trunk nor through each other.
        between(Elbow + j, Waist, .21f, any), between(Wrist + j, Waist, .19f, any), between(Wrist + j, Hip + j, .13f, any);
        between(Wrist + j, Hip + 1 - j, .15f, any), between(Wrist + j, Top, .15f, any), between(Elbow + j, Top, .19f, any);
        between(Knee + j, Ankle + 1 - j, .12f, any);
    }
    between(Knee, Knee + 1, .13f, .72f), between(Ankle, Ankle + 1, .12f, 1.05f);
    steps = still = knocks = 0;
    asleep = false;
    knocked = wring = 0;
    if (p.grasp.by) {
        std::copy(at, at + Joints, was);
        return;
    }
    // The blow that killed it, stronger at the height where it landed.
    const Player::Daze &d = p.daze;
    const float speed = (d.zone == 0 ? 1.1f + 2.1f * d.kick : d.zone == 1 ? 1.4f + 1.8f * d.kick : .8f) / p.scale;
    for (int i = 0; i < Joints; i++) {
        const float high = std::clamp(at[i].y / 1.5f, 0.f, 1.2f);
        float share = d.zone == 0 ? powf(high, 1.4f) : d.zone == 1 ? 1.1f - fabsf(high - .65f) : i >= Knee ? 2.4f : -.35f;
        if (d.zone != 2 && i >= Ankle)
            share *= .25f;
        const V v = V{d.kickX, 0, d.kickZ} * (speed * share) + V{p.vx, 0, p.vz} * (.5f / p.scale) +
                    last[Spine].x * (d.twist.rate * .05f * (i == Shoulder ? 1.f : i == Shoulder + 1 ? -1.f : 0.f)) + V{0, i == Top ? .5f * d.kick : 0, 0};
        was[i] = at[i] - v * dt;
    }
}
void Ragdoll::step(const Player &p, const Rig &r, const World *world) {
    // Held, the time starts when it is let go. Until then it is negative.
    const int by = p.grasp.by;
    const float led = by ? finishOf(by).grab + steps * dt : 0, now = by ? led - finishOf(by).loose : steps * dt;
    const bool held = by && now < 0;
    const float fall = 9.81f / p.scale * dt * dt;
    Lead lead{};
    if (by) {
        lead = leadOf(p, r, rest, led);
        wring = held ? lead.wring : wring * .97f;
    }
    V go[Joints];
    for (int i = 0; i < Joints; i++)
        go[i] = (at[i] - was[i]) * .998f;
    for (const Rod &k : rods) // Flesh does not swing like a chain.
        if (k.high < 9) {
            const V gap = (go[k.b] - go[k.a]) * .030f;
            go[k.a] += gap, go[k.b] -= gap;
        }
    for (int i = 0; i < Joints; i++) {
        was[i] = at[i];
        at[i] += go[i] - V{0, fall, 0};
    }
    // The floor under each joint, against the feet of the body. On the stairs it is their slope: the body lies along them.
    float under[Joints] = {};
    if (world)
        for (int i = 0; i < Joints; i++) {
            const float x = p.x + at[i].x * p.scale, z = p.z + at[i].z * p.scale;
            const ObjectId up = p.lift < 0 ? 0 : world->up[world->level], down = world->down[world->level];
            float depth = up ? flightDepth(world->get(up), x, z) : -1, high = 0;
            if (depth >= 0)
                high = flightRise * (1 - depth);
            else if (down && (depth = flightDepth(world->get(down), x, z)) >= 0)
                high = -flightRise * depth;
            under[i] = (high - p.lift) / p.scale;
        }
    // Nobody dead stays sitting: a trunk that would balance goes over, back or to a side.
    if (const V hips = middle(at[Hip], at[Hip + 1]); now > .6f && hips.y - under[Hip] < .30f && at[Top].y - under[Top] > .45f) {
        const V wide = Vector3Normalize(at[Hip + 1] - at[Hip]), lean = at[Top] - hips;
        const V ahead = Vector3Normalize(Vector3CrossProduct(wide, {0, 1, 0}));
        V over = wide * (Vector3DotProduct(lean, wide) < 0 ? -.8f : .8f) - ahead * .6f;
        over.y = 0;
        for (int i : {int(Top), int(Shoulder), Shoulder + 1})
            at[i] += over * (5 * dt * dt);
    }
    // The legs give in one after the other, so it turns as it goes down.
    const bool first = p.daze.kickX * last[Pelvis].x.x + p.daze.kickZ * last[Pelvis].x.z > 0;
    for (int pass = 0; pass < 24; pass++) {
        for (const Rod &k : rods) {
            const V gap = at[k.b] - at[k.a];
            const float size = std::max(Vector3Length(gap), .0001f), want = std::clamp(size, k.low, k.high);
            const V move = gap * (.5f * k.pull * (size - want) / size);
            at[k.a] += move, at[k.b] -= move;
        }
        const V hips = at[Hip + 1] - at[Hip], up = at[Waist] - middle(at[Hip], at[Hip + 1]);
        const V wide = Vector3Normalize(hips), ahead = Vector3Normalize(Vector3CrossProduct(wide, up));
        const V chest = Vector3Normalize(at[Shoulder + 1] - at[Shoulder]);
        for (int j : {0, 1}) {
            V &hip = at[Hip + j], &knee = at[Knee + j], &ankle = at[Ankle + j], &shoulder = at[Shoulder + j], &elbow = at[Elbow + j], &wrist = at[Wrist + j];
            const float holds = p.daze.zone == 2 ? .16f : (j == int(first)) ? .24f : .46f;
            const float tone = by ? 0 : (r.thigh + r.shin) * (.97f - .62f * smooth(now / holds));
            const V leg = ankle - hip;
            if (const float size = Vector3Length(leg); size < tone && now < holds) {
                hip -= leg * (.25f * (tone - size) / size);
                ankle += leg * (.25f * (tone - size) / size);
            }
            // A knee bends only backwards, an elbow only forwards, and a thigh hardly goes behind. A limb caught on the
            // wrong side comes back little by little, not in a jump.
            constexpr float most = .004f;
            const V front = Vector3CrossProduct(wide, Vector3Normalize(hip - knee));
            if (Vector3Length(front) > .35f) {
                const V n = Vector3Normalize(front);
                if (const float over = std::min(Vector3DotProduct(ankle - knee, n) + .01f, most); over > 0)
                    ankle -= n * (.4f * over), knee += n * (.3f * over);
            }
            if (const float over = std::min(-.28f * r.thigh - Vector3DotProduct(knee - hip, ahead), most); over > 0)
                knee += ahead * (.4f * over), hip -= ahead * (.2f * over);
            const V inner = Vector3CrossProduct(chest, Vector3Normalize(shoulder - elbow));
            if (Vector3Length(inner) > .5f) {
                const V n = Vector3Normalize(inner);
                if (const float over = std::min(.01f - Vector3DotProduct(wrist - elbow, n), most); over > 0)
                    wrist += n * (.35f * over), elbow -= n * (.25f * over);
            }
        }
        for (int i = 0; i < Joints; i++) {
            if (held && lead.pull[i] > 0)
                at[i] += (lead.to[i] - at[i]) * lead.pull[i];
            at[i].y = std::max(at[i].y, under[i] + thick[i]);
        }
    }
    for (int i = 0; i < Joints; i++) {
        if (at[i].y <= under[i] + thick[i] + .002f) { // The floor holds it, and nothing bounces.
            if (const float hard = -go[i].y / dt; hard > 1.6f && i < Elbow)
                knock = at[i], knocked = hard, knocks++;
            was[i].x += (at[i].x - was[i].x) * .22f;
            was[i].z += (at[i].z - was[i].z) * .22f;
            was[i].y += (at[i].y - was[i].y) * .8f;
        }
        if (world) {
            float x = p.x + at[i].x * p.scale, z = p.z + at[i].z * p.scale, vx = 0, vz = 0;
            const float oldX = x, oldZ = z, around = thick[i] * p.scale;
            world->collide(x, z, vx, vz, around);
            const Box &room = world->limits;
            x = std::clamp(x, room.x + around, room.right - around), z = std::clamp(z, room.z + around, room.front - around);
            if (x != oldX || z != oldZ) {
                if (const float hard = Vector3Distance(at[i], was[i]) / dt; hard > 3 && i < Elbow)
                    knock = at[i], knocked = hard, knocks++;
                at[i].x += (x - oldX) / p.scale, at[i].z += (z - oldZ) / p.scale, was[i].x = at[i].x, was[i].z = at[i].z;
            }
        }
        // Nothing in a body moves faster than this.
        const V moved = at[i] - was[i];
        if (const float size = Vector3Length(moved), most = (held ? 24 : 9) * dt; size > most)
            was[i] = at[i] - moved * (most / size);
    }
    float fastest = 0;
    for (int i = 0; i < Joints; i++)
        fastest = std::max(fastest, Vector3Distance(at[i], was[i]));
    still = !held && fastest < .0012f && at[Top].y - under[Top] < .45f ? still + 1 : 0;
    asleep = still > 30 || now > 5;
    steps++;
}
void Ragdoll::write(const Rig &r, Frame *f) {
    auto fix = [](Frame turn, V rest, V place) {
        turn.offset = place - turn.rotate(rest);
        return turn;
    };
    // The rest of the trunk is upright, so its axes are the lines between the joints.
    const V hips = middle(at[Hip], at[Hip + 1]), shoulders = middle(at[Shoulder], at[Shoulder + 1]);
    f[Pelvis] = fix(axes(at[Waist] - hips, at[Hip + 1] - at[Hip]), {0, r.hip.y, r.hip.z}, hips);
    const V back = Vector3Normalize(V{0, r.shoulder.y, r.shoulder.z} - waistOf(r));
    const Frame leaning = axes(back, {1, 0, 0});
    f[Spine] = fix(turned(axes(shoulders - at[Waist], at[Shoulder + 1] - at[Shoulder]), inverse(leaning)), {0, r.shoulder.y, r.shoulder.z}, shoulders);
    auto limb = [&](int bone, const Frame &parent, V a, V b, V from, V to) {
        const V rest = Vector3Normalize(b - a), way = Vector3Normalize(to - from);
        // It turns with what it hangs from, but slowly: when both point opposite ways that says nothing.
        const float sure = .5f + .5f * Vector3DotProduct(Vector3Normalize(parent.rotate(rest)), way);
        last[bone] = toFrame(QuaternionNormalize(QuaternionSlerp(bent(last[bone], rest, way), bent(parent, rest, way), .10f * sure * sure)));
        f[bone] = fix(last[bone], a, from);
        return f[bone].point(b);
    };
    limb(Head, f[Spine], r.neck, topOf(r), f[Spine].point(r.neck), at[Top]);
    if (fabsf(wring) > .001f) { // Hands turn it on its neck.
        const Quaternion turn = QuaternionFromAxisAngle(f[Head].y, wring);
        f[Head] = fix(turned(toFrame(turn), f[Head]), r.neck, f[Spine].point(r.neck));
    }
    for (int j : {0, 1}) {
        const int i = 5 * j;
        const Frame grip = turned(inverse(last[Forearm + i]), last[LeftHand + j]);
        const V hip = side(r.hip, j), knee = side(r.knee, j), ankle = side(r.ankle, j), ball = side(r.ball, j);
        V from = limb(Thigh + i, f[Pelvis], hip, knee, f[Pelvis].point(hip), at[Knee + j]);
        from = limb(Shin + i, f[Thigh + i], knee, ankle, from, at[Ankle + j]);
        from = limb(Foot + i, f[Shin + i], ankle, ball, from, at[Ball + j]);
        f[LeftToe + j] = last[LeftToe + j] = f[Foot + i];
        const V shoulder = side(r.shoulder, j), elbow = side(r.elbow, j), wrist = side(r.wrist, j);
        from = limb(Arm + i, f[Spine], shoulder, elbow, f[Spine].point(shoulder), at[Elbow + j]);
        from = limb(Forearm + i, f[Arm + i], elbow, wrist, from, at[Wrist + j]);
        f[LeftHand + j] = last[LeftHand + j] = fix(turned(last[Forearm + i], grip), wrist, from);
    }
}
void Ragdoll::fall(const Player &p, const Rig &rig, const World *world, Frame *bones) {
    const Player::Grasp &g = p.grasp;
    const float age = g.by ? g.time - finishOf(g.by).grab : p.daze.dead;
    if (age < 0) {
        steps = -1;
        return;
    }
    if (steps < 0 || steps * dt > age + 1)
        begin(p, rig, bones);
    const int goal = std::min(int(age / dt + .01f), 120 * 9);
    if (asleep) {
        write(rig, bones);
        return;
    }
    Frame rough[Bones];
    while (steps < goal && !asleep) {
        step(p, rig, world);
        write(rig, rough); // The limbs turn a little in every step, however many fit in a picture.
    }
    write(rig, bones);
}
