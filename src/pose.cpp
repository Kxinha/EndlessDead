#include "bare.h"
#include "pose.h"
#include <array>
namespace {
using V = Vector3;
constexpr V up{0, 1, 0};
V forward(float a) { return {sinf(a), 0, cosf(a)}; }
Frame basis(V axis, V lateral) {
    V y = Vector3Normalize(axis), z = Vector3Normalize(Vector3CrossProduct(lateral, y));
    return Frame{Vector3CrossProduct(y, z), y, z, {}};
}
// Lateral axis of a rest segment. Arms raised sideways in the rest pose turn it with them.
V restLateral(V axis) {
    axis = Vector3Normalize(axis);
    if (fabsf(axis.x) < .7f)
        return {1, 0, 0};
    return Vector3Normalize({-axis.y, axis.x, 0});
}
// Rotation that takes one basis to another.
Frame between(const Frame &a, const Frame &b) {
    return {b.rotate({a.x.x, a.y.x, a.z.x}), b.rotate({a.x.y, a.y.y, a.z.y}), b.rotate({a.x.z, a.y.z, a.z.z}), {}};
}
} // namespace
// Map a rest segment onto a posed segment with a stable lateral axis.
Frame placed(V start, V end, V origin, V target, V right) {
    Frame out = between(basis(end - start, restLateral(end - start)), basis(target - origin, right));
    out.offset = origin - out.rotate(start);
    return out;
}
// Bends the arm so that the wrist gets to a point, or as near as it can, with the elbow towards the pole.
void reachFor(const Rig &rig, V shoulder, V hand, V pole, V &elbow, V &wrist) {
    V line = hand - shoulder;
    float reach = std::clamp(Vector3Length(line), .12f, rig.upper + rig.fore - .002f);
    line = Vector3Normalize(line);
    wrist = shoulder + line * reach;
    pole = Vector3Normalize(pole - line * Vector3DotProduct(pole, line));
    float along = (rig.upper * rig.upper - rig.fore * rig.fore + reach * reach) / (2 * reach);
    elbow = shoulder + line * along + pole * sqrtf(std::max(0.f, rig.upper * rig.upper - along * along));
}
namespace {
// Share of the look that the torso and the guard take part in.
float lead(const Player &p) { return std::clamp(p.lookTurn, -.47f, .47f); }
V mirror(V v, float sign) { return {sign * v.x, v.y, v.z}; }
// Periodic cubic interpolation keeps joint velocity continuous at the loop seam.
float curve(float phase, const std::array<float, 8> &keys) {
    float position = (phase + 2 * pi) * (4 / pi);
    int i = int(position);
    float t = position - i;
    float a = keys[(i + 7) % 8], b = keys[i % 8], c = keys[(i + 1) % 8], d = keys[(i + 2) % 8];
    return b + .5f * t * ((c - a) + t * ((2 * a - 5 * b + 4 * c - d) + t * (3 * b - 3 * c + d - a)));
}
// How far a leg may depart from its contact path. Fades out before landing.
float freedom(const StepFoot &foot) {
    return foot.planted ? 0.f : smooth(foot.progress * 6) * (1 - smooth((foot.progress - .72f) / .28f));
}
// Empty hands, crouched or in the combat stance: a relaxed boxing guard, orthodox, with the left hand
// ahead. The hands follow the chin, a little below it and apart, so any body sees over them. See README for the sources.
// Spare, with a weapon in the other hand: close to the chest and below the shoulders, and lower still at ease. Tucked, by
// the ribs, out of the way of a blow.
void guard(const Player &p, const Rig &rig, const Frame *bones, int j, float raised, float weight, V shoulder, V &elbow,
           V &wrist, float spare = 0, float lowered = 0, float tucked = 0) {
    float sign = j ? 1.f : -1.f, ease = smooth(raised), breath = sinf(p.breath) * (1 + p.effort);
    // Between the aim of the head and the turn of the chest.
    V front = Vector3Normalize(V{bones[Head].z.x + bones[Spine].z.x, 0, bones[Head].z.z + bones[Spine].z.z});
    V out = Vector3CrossProduct(up, front) * sign;
    V chin = bones[Head].point({0, rig.neck.y + .055f, rig.eyes.z});
    // The wrist stays under the fist: the lead fist at mouth level, the rear one below the chin.
    // In proportion to the arms, so every model keeps the same bend.
    const float size = (rig.upper + rig.fore) / (.311f + .277f);
    V hand = chin + (j ? front * .225f + out * .085f - up * .095f : front * .125f + out * .120f - up * .125f) * size;
    if (spare > 0) {
        const V middle = bones[Spine].point({0, rig.shoulder.y, rig.shoulder.z}), ahead = bones[Spine].z, aside = Vector3CrossProduct(up, ahead) * sign;
        hand = Vector3Lerp(hand, middle + (out * .09f - up * (.11f + .10f * lowered) + front * .24f) * size, spare);
        hand = Vector3Lerp(hand, middle + (aside * .20f - up * .29f + ahead * .20f) * size, tucked);
    }
    // Steps and breath only rock the guard.
    hand += front * (.012f * sign * weight) + up * (.005f * breath + .008f * fabsf(weight));
    // The hands rise in front of the body, not through it.
    hand = Vector3Lerp(wrist, hand, ease) + front * (.12f * ease * (1 - ease));
    // Elbows down, close to the ribs.
    V pole = Vector3Lerp(Vector3Normalize(elbow - shoulder), up * -.95f + out * .32f + front * .12f, ease);
    reachFor(rig, shoulder, hand, pole, elbow, wrist);
}
Grip mix(const Grip &a, const Grip &b, float t) {
    auto at = [t](float x, float y) { return x + (y - x) * t; };
    return {at(a.x, b.x), at(a.y, b.y), at(a.z, b.z), at(a.alongX, b.alongX), at(a.alongY, b.alongY), at(a.alongZ, b.alongZ),
            at(a.edgeX, b.edgeX), at(a.edgeY, b.edgeY), at(a.edgeZ, b.edgeZ)};
}
Grip mirror(Grip g) {
    g.x = -g.x, g.alongX = -g.alongX, g.edgeX = -g.edgeX;
    return g;
}
// A moment of a blow.
struct Strike {
    Grip grip{};
    float turn = 0, lean = 0, open = 0;
};
// The curve through the keys of a blow. Speeds and accelerations have no steps, so nothing jerks at a key, and it rests
// at both ends. The weapon turns as a whole, a quaternion: its edge never flips over in the hands.
struct Path {
    static constexpr int parts = 10, last = swingKeyCount - 1;
    float at[swingKeyCount], value[swingKeyCount][parts], bend[swingKeyCount][parts];
    explicit Path(const SwingKey *keys) {
        Quaternion before{};
        for (int i = 0; i <= last; i++) {
            const SwingKey &k = keys[i];
            const Grip &g = k.grip;
            const V along = Vector3Normalize({g.alongX, g.alongY, g.alongZ});
            V edge{g.edgeX, g.edgeY, g.edgeZ};
            edge = Vector3Normalize(edge - along * Vector3DotProduct(edge, along));
            Quaternion q = toQuaternion({Vector3CrossProduct(along, edge), along, edge, {}});
            if (q.x * before.x + q.y * before.y + q.z * before.z + q.w * before.w < 0)
                q = {-q.x, -q.y, -q.z, -q.w};
            before = q;
            const float all[parts] = {g.x, g.y, g.z, q.x, q.y, q.z, q.w, k.turn, k.lean, k.open};
            at[i] = k.at;
            std::copy(all, all + parts, value[i]);
        }
        // A natural spline, with no speed at the ends: one line of equations for each part.
        for (int p = 0; p < parts; p++) {
            auto slope = [&](int i) { return (value[i + 1][p] - value[i][p]) / (at[i + 1] - at[i]); };
            float share[swingKeyCount] = {.5f};
            bend[0][p] = 3 * slope(0) / (at[1] - at[0]);
            for (int i = 1; i <= last; i++) {
                const float h = at[i] - at[i - 1], next = i < last ? at[i + 1] - at[i] : 0;
                const float pivot = 2 * (h + next) - h * share[i - 1];
                share[i] = next / pivot;
                bend[i][p] = (6 * ((i < last ? slope(i) : 0) - slope(i - 1)) - h * bend[i - 1][p]) / pivot;
            }
            for (int i = last - 1; i >= 0; i--)
                bend[i][p] -= share[i] * bend[i + 1][p];
        }
    }
    Strike sample(float now) const {
        int i = 0;
        while (i + 1 < last && now >= at[i + 1])
            i++;
        const float h = at[i + 1] - at[i], b = std::clamp((now - at[i]) / h, 0.f, 1.f), a = 1 - b;
        float v[parts];
        for (int p = 0; p < parts; p++)
            v[p] = a * value[i][p] + b * value[i + 1][p] +
                   ((a * a * a - a) * bend[i][p] + (b * b * b - b) * bend[i + 1][p]) * (h * h / 6);
        const Frame f = toFrame(QuaternionNormalize({v[3], v[4], v[5], v[6]}));
        return {{v[0], v[1], v[2], f.y.x, f.y.y, f.y.z, f.z.x, f.z.y, f.z.z}, v[7], v[8], v[9]};
    }
};
// The one of a hand, at its own moment.
Strike blow(const Player &p, int j) {
    static const Path both[Swings] = {Path(swingKeys[FromRight]), Path(swingKeys[FromLeft])},
                      one[SideBlows] = {Path(sideKeys[ClubDown]), Path(sideKeys[ClubBack]), Path(sideKeys[KnifeSlash]),
                                        Path(sideKeys[KnifeBack]), Path(sideKeys[SpikeDown]), Path(sideKeys[SpikeUp]),
                                        Path(sideKeys[KnifeThrust])};
    if (p.hold == BothHands)
        return both[p.swing].sample(p.stroke[0]);
    // The left hand has the mirror of the blows of the right one.
    Strike s = one[p.path[j]].sample(p.stroke[j]);
    if (j)
        s.grip = mirror(s.grip), s.turn = -s.turn;
    return s;
}
// How much of a hand is in its blow, with quick ends.
float inBlow(float stroke, float in, float out) { return smooth(std::min(stroke / in, (1 - stroke) / out)); }
// What the arms carry (hold.h): the place of the main fist in front of the chest and the line of the handle.
struct Line {
    V fist{}, along{}, edge{};
};
// Two fists on one weapon stay on the same rigid line, so they never drift apart whatever the body is doing. Returns the
// direction of the hand, and turns its lateral axis so that the fingers close around the handle. Turn is how far the
// blows have turned the chest: the path of a blow does not turn with it.
void carry(const Player &p, const Rig &rig, const Frame *bones, int j, float raised, float weight, V shoulder, V &elbow,
           V &wrist, V &handDir, V &lateral, const Strike &strike, float turn, Line &line) {
    const HoldInfo &info = holdTable[p.hold];
    const bool second = j && info.span; // The other hand of the same weapon.
    const float side = j && !second ? -1.f : 1.f, stroke = p.stroke[second ? 0 : j];
    if (!info.span)
        turn *= inBlow(stroke, .16f, .12f); // A hand at rest goes with the chest.
    const float size = rig.upper + rig.fore, ease = smooth(p.grip);
    const V front = forward(atan2f(bones[Spine].z.x, bones[Spine].z.z) - turn), right = Vector3CrossProduct(front, up);
    auto place = [&](float x, float y, float z) { return right * x + up * y + front * z; };
    if (!second) {
        Grip g = mix(mix(info.carry, info.run, p.run), info.ready, smooth(raised));
        if (side < 0)
            g = mirror(g);
        float rock = info.swing;
        if (stroke < 1) {
            // The keys leave from the ready pose: what is left of the other one fades with it.
            g = mix(g, strike.grip, inBlow(stroke, .1f, .12f));
            rock *= 1 - inBlow(stroke, .18f, .25f);
        }
        line.fist = bones[Spine].point({0, rig.shoulder.y, rig.shoulder.z}) + place(g.x, g.y, g.z) * size;
        line.fist += front * (.055f * side * rock * weight) + up * (.012f * rock * fabsf(weight) + .003f * sinf(p.breath));
        line.along = Vector3Normalize(place(g.alongX, g.alongY, g.alongZ));
        const V edge = place(g.edgeX, g.edgeY, g.edgeZ);
        line.edge = Vector3Normalize(edge - line.along * Vector3DotProduct(edge, line.along));
    }
    const V free = wrist;
    V pole = Vector3Lerp(Vector3Normalize(elbow - shoulder), up * -.80f + right * (j ? -.30f : .30f) - front * .42f, ease);
    pole = Vector3Lerp(pole, right * (j ? -.95f : .95f) - up * .35f, strike.open);
    const V fist = line.fist + line.along * (second ? info.span * size : 0);
    // Taking hold, the hands come around the hips.
    const V around = front * (.12f * ease * (1 - ease));
    if (!info.handle) {
        reachFor(rig, shoulder, Vector3Lerp(free, fist, ease) + around, pole, elbow, wrist);
        line.fist = second ? line.fist : wrist;
        return;
    }
    // The middle of the closed fist, ahead of the wrist, is what must be on the handle. The hand crosses it, but
    // keeps a part of the direction of the forearm: a wrist does not bend at a right angle.
    const float palm = size * .122f;
    V hand = handDir;
    for (int pass = 0; pass < 3; pass++) {
        const V fore = pass ? Vector3Normalize(wrist - elbow) : Vector3Normalize(fist - shoulder);
        const float straight = Vector3DotProduct(fore, line.along);
        hand = fore - line.along * (.72f * straight);
        if (!info.span) {
            // The knuckles stay on the side of the edge, however the arm crosses the weapon. When one continues the
            // other the forearm says nothing about that, and the fist would flip.
            const V flank = Vector3CrossProduct(line.along, line.edge);
            const float ahead = Vector3DotProduct(fore, line.edge), sure = sqrtf(ahead * ahead + .09f);
            hand = line.along * (.28f * straight) +
                   (flank * Vector3DotProduct(fore, flank) + line.edge * sure) * (.5f + .5f * ahead / sure);
        }
        hand = Vector3Normalize(hand);
        reachFor(rig, shoulder, Vector3Lerp(free, fist - hand * palm, ease) + around, pole, elbow, wrist);
    }
    // Out of reach, the handle goes where the main fist really is, and the other one follows it. A weapon in one hand is
    // always in it, also while the hand is on its way.
    if (!second)
        line.fist = line.fist + (wrist + hand * palm - line.fist) * (ease == 1 || !info.span ? 1.f : ease);
    const V grip = Vector3Normalize(Vector3CrossProduct(line.along, hand));
    handDir = Vector3Normalize(Vector3Lerp(handDir, hand, ease));
    lateral = Vector3Normalize(Vector3Lerp(lateral, grip, ease));
}
// The feet of the guard stand apart, and turn with a blow.
void boxer(StepFoot &foot, int j, float planted, const BareKey &now) {
    foot.heading += planted * (j ? -.12f : -.55f);
    if (now.kick > 0 || now.hipX < -.045f)
        foot.heading += j ? .75f * now.pivot : 0;
    else if (!j) {
        foot.heading += .70f * now.pivot;
        foot.pitch += .55f * now.pivot;
    }
}
} // namespace
void pose(const Player &p, const Rig &rig, Frame *bones, Frame *held, Frame *other) {
    const HoldInfo &hold = holdTable[p.hold];
    Strike strikes[2], strike; // Of each hand, and what the trunk does with them.
    for (int j : {0, 1})
        if (p.stroke[j] < 1 && p.grip > 0) {
            Strike &s = strikes[j] = blow(p, j);
            for (auto part : {&Strike::turn, &Strike::lean, &Strike::open})
                s.*part *= smooth(p.grip);
            // A blow that comes back lets the body go to the next one.
            const float share = j == p.arm ? 1 : 1 - smooth(p.stroke[p.arm] / .3f);
            strike.turn += share * s.turn, strike.lean += share * s.lean;
        }
    const bool bare = isBare(p.action);
    const BareMove &move = bareMoves[bare ? p.action - Jab : 0];
    BareKey now = bareAt(move, bare ? p.actionTime / actionTable[p.action].seconds : 0);
    strike.turn += now.turn + p.daze.twist.at, strike.lean += now.lean;
    if (hold.turn) // Side on. The combat stance alone turns to the right (below).
        strike.turn += (hold.turn + .20f * smooth(p.ready) * (1 - p.low)) * smooth(p.grip) * (1 - p.run);
    // Heights were authored for the built-in legs.
    const float leg = (rig.thigh + rig.shin) / (.435f + .418f), sole = rig.ankle.y;
    const float ballZ = rig.ball.z - rig.ankle.z, heelZ = rig.heel;
    float m = p.move, r = p.run, s = p.dash, t = p.phase;
    float legs = p.angle + p.hipTurn;
    V f = forward(legs), side = forward(legs + pi / 2), dir = {p.travelX, 0, p.travelZ};
    float along = Vector3DotProduct(dir, f), across = Vector3DotProduct(dir, side);
    float driveIn = smooth(p.launch);
    float stride = cosf(t + .42f * r) * m;
    float weight = sinf(t + .62f * r) * m;
    float breath = sinf(p.breath) * (1 + 2 * p.effort);
    float shuffle = smooth((fabsf(across) - .72f) / .25f) * m;
    float straight = r * smooth((along - .72f) / .25f);
    float yaw = p.lowerYaw + (.06f + .075f * driveIn) * stride * along;
    yaw += shuffle * (.16f * across + .083f * weight);
    // The pelvis leads thoracic rotation. Phase zero is left foot contact.
    float running = straight * driveIn;
    float pelvicTurn = curve(t, {-.079f, -.105f, -.045f, .014f, .079f, .105f, .045f, -.014f});
    yaw += running * (pelvicTurn - .135f * stride);
    float above = wrap(p.angle - yaw); // The chest over the hips: free at first, then the waist holds it at .64.
    above /= sqrtf(sqrtf(sqrtf(1 + powf(above / .64f, 8))));
    yaw += .38f * strike.turn;
    V hips = forward(yaw + pi / 2);
    // Walking vaults over a planted leg. Running compresses it at mid-stance.
    // The running arc matches free fall during flight at three steps per second.
    float height = .930f - .010f * m - .016f * r - .022f * m * (1 - r) * cosf(2 * t - .62f) -
                   .033f * r * cosf(2 * t - 1.63f);
    height = .934f + (height - .934f) * (.42f + .58f * driveIn);
    height += .002f * (1 - m);
    // Crouched, the knees fold and the trunk leans over them to stay balanced.
    const float low = p.low;
    height -= .285f * low;
    // The combat stance softens the knees and turns the lead shoulder to the threat.
    float ready = smooth(p.ready) * (1 - low);
    height -= .035f * ready;
    height -= std::clamp(p.sink.at, -.01f, .09f) * (1 - .6f * shuffle);
    // Standing at ease, the weight rests on one leg for a few seconds and passes to the other.
    float rest = sinf(.47f * p.time + .8f * sinf(.19f * p.time));
    rest *= (1.5f - .5f * rest * rest) * smooth(p.ease) * (1 - low);
    // An injured leg takes little weight: the body tips over it and leaves it early.
    float hurtSide = copysignf(1.f, p.limp), slump = fabsf(p.limp);
    float hurt = slump * m * smooth(-hurtSide * sinf(t));
    height -= .010f * slump + .034f * hurt;
    V hip = up * (height * leg) - side * (weight * (.033f - .016f * r + .020f * low) + .034f * rest);
    hip += hips * (.012f * p.pivotWeight);
    // Standing, the line of gravity falls in front of the ankles and the knees are nearly straight.
    hip += f * (.030f * (1 - p.launch));
    // Tilt about the hip sockets. Both femurs use the same rotating frame as the mesh.
    float pitchHip = along * driveIn * (.033f * m + r * (.17f + .022f * sinf(2 * t)));
    // Load the stance hip and allow a small drop on the opposite side.
    float load = curve(t, {.26f, 1, .66f, .07f, -.26f, -1, -.66f, -.07f});
    float drop = (.061f + .046f * r - .032f * shuffle) * weight;
    drop += running * (.084f * load - drop);
    drop += .075f * rest;
    pitchHip -= running * (.047f + .013f * cosf(2 * t - .45f));
    pitchHip += .42f * low + .04f * slump;
    V pelvisUp = up + f * pitchHip + hips * drop;
    // The body falls into an acceleration: the pelvis moves ahead of the feet, then the chest.
    hip += V{p.leanX, 0, p.leanZ} * .09f;
    // A relaxed side step passes over a nearly extended support leg.
    float quick = smooth((p.speed / p.scale - .80f) / 1.25f);
    hip -= f * (.075f * low);
    float sideHeight = .915f - .008f * cosf(2 * t) - .028f * quick - .285f * low;
    hip.y += (sideHeight * leg - hip.y) * shuffle;
    hip += side * (shuffle * .009f * sinf(t));
    // The weight goes back with the weapon and is thrown behind the blow.
    const V aim = forward(p.angle);
    hip += aim * (.40f * strike.lean + now.hipZ) + Vector3CrossProduct(aim, up) * now.hipX;
    const Player::Daze &daze = p.daze;
    const float undead = daze.undead, stun = daze.stun * undead;
    hip.y -= (.05f + .03f * stun) * undead + .20f * std::max(0.f, daze.buckle.at);
    hip += Vector3CrossProduct(up, aim) * (.10f * daze.side * daze.buckle.at) + aim * (.16f * std::min(0.f, daze.back.at)); // Folded, the hips go back.
    const float planted = p.hold ? 0 : ready * (1 - m) * (1 - p.daze.undead); // Feet of a boxer: the left one ahead.
    V socket = placed({}, up, {}, pelvisUp, hips).x * rig.hip.x;
    V ankles[2];
    for (int j = 0; j < 2; j++) {
        auto foot = p.feet[j];
        boxer(foot, j, planted, now);
        V delta = {foot.x - p.x / p.scale, 0, foot.z - p.z / p.scale};
        delta += aim * ((j ? .15f : -.17f) * planted) + Vector3CrossProduct(aim, up) * ((j ? -.02f : .03f) * planted);
        // Roll about the heel or the ball of the foot, which stay fixed on the ground.
        float pitch = foot.pitch, sine = sinf(pitch), drop = 1 - cosf(pitch);
        float lever = pitch > 0 ? ballZ : heelZ; // Same pivots as ankleShift.
        float clearance = lever * sine - sole * drop;
        float gap = foot.lift - clearance;
        float rise = .5f * (foot.lift + clearance + sqrtf(gap * gap + .02f * foot.lift));
        ankles[j] = delta + up * (sole + std::max(rise, clearance)) +
                    forward(foot.heading) * (lever * drop + sole * sine);
        // Keep the legs on separate tracks when strafing or reversing direction.
        float sign = j ? 1.f : -1.f;
        V trackAxis = Vector3Lerp(hips, side, straight);
        float separation = sign * Vector3DotProduct(delta, trackAxis);
        float inward = .064f - .023f * straight - separation;
        // A planted foot stays where it landed. Corrections belong to the swing.
        float airborne = freedom(foot);
        if (inward > 0)
            ankles[j] += trackAxis * (sign * inward * airborne);
        // Limit the outward reach of a lateral shuffle.
        if (separation > .34f)
            ankles[j] -= trackAxis * (sign * (separation - .34f) * airborne);
        // Keep actual world contacts. Only the free leg arcs forward in recovery.
        ankles[j] += (delta + up * ankles[j].y - ankles[j]) * (shuffle * airborne);
        ankles[j] += f * (shuffle * foot.lift * (.64f + .2f * sign * across));
        V offset = ankles[j] - hip - socket * sign;
        offset.y = 0;
        float distance = Vector3Length(offset);
        // Release extreme reaches during abrupt pivots instead of stretching the shin.
        float limit = (.60f - (.10f - .12f * straight) * airborne) * leg;
        if (distance > limit)
            ankles[j] -= offset * ((distance - limit) / distance);
    }
    V struck = hip + (aim * now.kz + up * now.ky + Vector3CrossProduct(aim, up) * now.kx) * (rig.thigh + rig.shin);
    if (now.kick > 0)
        ankles[0] = Vector3Lerp(ankles[0], struck, now.kick);
    // Keep the pelvis within reach of both planted feet.
    float extension = (.852f - .002f * m) * leg;
    for (int j = 0; j < 2; j++) {
        V d = hip + socket * (j ? 1.f : -1.f) - ankles[j];
        // Ease into full extension so the knee and pelvis never snap.
        float maxHeight = ankles[j].y - socket.y * (j ? 1.f : -1.f) +
                          sqrtf(std::max(0.f, extension * extension - d.x * d.x - d.z * d.z));
        // Let the recovering leg absorb overreach instead of pulling the whole body down.
        float over = hip.y - maxHeight + .0015f * m;
        float excess = .5f * (over + sqrtf(over * over + .00001f + .00002f * m));
        float recovery = r * freedom(p.feet[j]);
        if (!j)
            excess *= 1 - smooth(now.kick * 2);
        hip.y -= excess * (1 - recovery);
        ankles[j].y += excess * recovery;
    }
    V lean = f * (.01f + along * (.019f * m + .068f * r) * (.42f + .58f * driveIn)) +
             side * (across * (.021f * m + .058f * r)) + V{p.leanX, 0, p.leanZ} * .06f;
    // Compression follows contact. Keep the waist mobile without bobbing the head.
    lean += f * (running * (.009f * sinf(2 * t - .35f) - .012f));
    lean += f * (.045f * ready) + aim * strike.lean;
    // The trunk nods over each new contact, more so when crouched.
    lean += f * (m * (1 - r) * (.011f + .010f * low) * cosf(2 * t - .35f));
    lean += f * (.055f * s);
    // The spine bends forward and back. Sideways it gives very little, and never past a natural angle.
    auto soft = [](float bend, float most) { return bend / sqrtf(1 + bend * bend / (most * most)); };
    if (undead > 0) { // Bent ahead, it never stops swaying. Struck, the trunk goes with the blow. Dazed, it circles.
        const V to = Vector3CrossProduct(up, aim); // Its left.
        lean += aim * ((.13f + .03f * stun + .10f * stun * sinf(3.7f * p.time)) * undead - .85f * soft(daze.back.at, .75f)) +
                to * ((.05f + .035f * sinf(.9f * p.time) + .13f * stun * cosf(3.7f * p.time)) * undead + .5f * soft(daze.roll.at, .6f));
    }
    lean += f * (.5f * soft(p.tiltX.at * f.x + p.tiltZ.at * f.z, .30f)) +
            side * (.03f * soft(p.tiltX.at * side.x + p.tiltZ.at * side.z, .20f));
    lean += side * (.018f * rest);
    lean += f * (.40f * low + .035f * slump) + side * (hurtSide * hurt * .085f);
    float chestShift = .016f * r * m * sinf(t + .46f * r);
    chestShift += running * (.021f * sinf(t + .16f) - chestShift);
    // Bank into a change of travel, with a small counterbalance on the supporting side.
    float cut = std::clamp(p.leanX * side.x + p.leanZ * side.z, -.5f, .5f);
    V spine = Vector3Normalize(up * .5f + lean + side * (cut * .061f * m - chestShift));
    V chest = hip + spine * ((rig.chest.y - rig.hip.y) + .004f * breath) + side * (.013f * weight * (1 - .68f * running));
    float chestYaw =
        yaw + above + p.twist * .32f - .12f * stride * along;
    chestYaw += running * (.12f * stride - .180f * cosf(t + .08f));
    chestYaw -= .20f * ready;
    chestYaw += .62f * strike.turn;
    chestYaw += .05f * rest;
    V right = forward(chestYaw + pi / 2);
    right.y = -.042f * weight - .038f * cut * m - .034f * rest;
    bones[Pelvis] = placed({0, rig.hip.y, rig.hip.z}, V{0, rig.hip.y, rig.hip.z} + up, hip, hip + pelvisUp, hips);
    // The upper back rounds a little, a lot when crouched, and opens as the chest fills.
    float hunch = .045f + .025f * m + .02f * r + .15f * low - .010f * breath;
    // The chest gives back what the rounding takes: the view starts at the eyes, and a few millimetres are
    // enough to raise or lower a wall.
    chest -= f * (.11f * hunch * (1 - .5f * low));
    bones[Spine] = placed(rig.chest, rig.chest + up, chest, chest + spine + f * hunch, right);
    V neck = bones[Spine].point(rig.neck);
    bones[Head] = placed(rig.neck, rig.neck + up, neck, neck + up + f * (.028f + .043f * r),
                       forward(p.angle + lead(p) + pi / 2));
    if (undead > 0) { // The head hangs to a side, and whips with the blows.
        const V to = Vector3CrossProduct(up, aim), trunk = Vector3Normalize(spine + f * hunch);
        const V tilt = Vector3Lerp(up, trunk, .45f) + aim * ((.10f + .16f * stun + .24f * stun * sinf(3.7f * p.time)) * undead - 1.5f * soft(daze.neck.at, .8f)) +
                       to * ((.26f + .06f * sinf(1.3f * p.time) + .30f * stun * cosf(3.7f * p.time)) * undead + 1.0f * soft(daze.neckRoll.at, .7f));
        bones[Head] = placed(rig.neck, rig.neck + up, neck, neck + Vector3Normalize(tilt), forward(p.angle + lead(p) + .5f * daze.twist.at + pi / 2));
    }
    Line lines[2]; // Of what the hands hold: the main one first, for the other one to follow.
    for (int j = 0; j < 2; j++) {
        float sign = j ? 1.f : -1.f;
        int i = 5 * j;
        auto foot = p.feet[j];
        boxer(foot, j, planted, now);
        V root = hip + socket * sign, ankle = ankles[j];
        const float away = j ? 0 : now.kick;
        if (away > 0) {
            const V line = ankle - root;
            const float most = (rig.thigh + rig.shin) * .985f, size = Vector3Length(line);
            if (size > most)
                ankle = root + line * (most / size);
            foot.pitch += (now.toe - foot.pitch) * away;
        }
        V axis = Vector3Normalize(ankle - root);
        float distance = Vector3Distance(root, ankle);
        // Pelvic rotation moves the sockets, but the knees track the line of travel.
        float outward = sign * (.095f - .075f * shuffle);
        float kneeYaw = yaw + outward + wrap(foot.heading - yaw) * (.22f + .21f * shuffle);
        kneeYaw += straight * wrap(legs - sign * .012f - kneeYaw);
        V pole = forward(kneeYaw);
        if (away > 0)
            pole = Vector3Normalize(Vector3Lerp(pole, aim * .8f + up * .35f + Vector3CrossProduct(aim, up) * (1.3f * now.knee), away));
        V bend = Vector3Normalize(pole - axis * Vector3DotProduct(pole, axis));
        const float thigh = rig.thigh, shin = rig.shin;
        float projection = (thigh * thigh - shin * shin + distance * distance) / (2 * distance);
        V knee = root + axis * projection +
                 bend * sqrtf(std::max(0.f, thigh * thigh - projection * projection));
        V a = mirror(rig.hip, sign), b = mirror(rig.knee, sign), c = mirror(rig.ankle, sign);
        bones[Thigh + i] = placed(a, b, root, knee, hips);
        bones[Shin + i] = placed(c, b, ankle, knee, hips);
        float toe = yaw + std::clamp(wrap(foot.heading - yaw), -.96f, .96f);
        bones[Foot + i] =
            placed(c, c + up, ankle, ankle + up * cosf(foot.pitch) + forward(toe) * sinf(foot.pitch),
                 forward(toe + pi / 2));
        // Toes stay flat while the heel peels off. They straighten as the ball rises.
        float ball = ankle.y - sole * cosf(foot.pitch) - ballZ * sinf(foot.pitch);
        float curl = foot.pitch - asinf(std::clamp(ball / .08f, 0.f, 1.f));
        curl = std::clamp(curl, 0.f, 1.05f);
        Frame &toes = bones[LeftToe + j], &sole = bones[Foot + i];
        V hinge = mirror(rig.ball, sign);
        toes = sole;
        toes.y = sole.y * cosf(curl) - sole.z * sinf(curl);
        toes.z = sole.z * cosf(curl) + sole.y * sinf(curl);
        toes.offset = sole.point(hinge) - toes.rotate(hinge);
        // Contact, compression, passing and recovery, sampled for each arm.
        // The elbow leads the wrist. Keep hands near the ribs during a run.
        float phase = t + (j ? 0.f : pi) + .105f * r;
        float drive = std::clamp(along + .38f * fabsf(across), -1.f, 1.f);
        float walk = curve(phase, {.225f, .12f, -.095f, -.365f, -.482f, -.39f, -.18f, .094f});
        float sprint = curve(phase, {.12f, -.13f, -.51f, -.84f, -.91f, -.71f, -.29f, .068f});
        float flexWalk = curve(phase, {.52f, .50f, .41f, .31f, .25f, .25f, .33f, .44f});
        float flexRun = curve(phase - .16f, {1.57f, 1.44f, 1.31f, 1.26f, 1.34f, 1.48f, 1.57f, 1.61f});
        float arm =
            -.095f + m * (drive * (walk + .115f) + r * (drive * ((sprint + .38f) * (1 + .22f * s) - walk - .115f) - .27f));
        // No two swings are the same.
        arm += m * (walk + .115f) * (1 - r) * (.10f * sinf(p.time * .83f + 2 * j) + .06f * sinf(p.time * 1.37f + j));
        // Loose arms stay behind when the body turns or speeds up, and swing past it when it stops.
        arm += (1 - .6f * r) * (sign * p.drag.at - .8f * (p.tiltX.at * f.x + p.tiltZ.at * f.z)) + .012f * rest * sign;
        float balance = m * (1 - r) * (.18f * fabsf(across) + .14f * std::max(0.f, -along));
        float fore = arm + .255f + m * (flexWalk - .255f + r * (flexRun - flexWalk)) + balance;
        V shoulderRest = mirror(rig.shoulder, sign), elbowRest = mirror(rig.elbow, sign),
          handRest = mirror(rig.wrist, sign);
        V shoulder = bones[Spine].point(shoulderRest);
        V plane = forward(chestYaw + sign * (.038f - .13f * r));
        V elbow =
            shoulder + Vector3Normalize(right * (sign * (.161f + .062f * r + .045f * fabsf(across) + .22f * fabsf(p.drag.at))) -
                                        up * cosf(arm) + plane * sinf(arm)) *
                           rig.upper;
        V wrist = elbow + Vector3Normalize(plane * sinf(fore) - up * cosf(fore) -
                                           right * (sign * (.063f + .152f * r))) *
                              rig.fore;
        // A hanging hand slides around the hip and the thigh, never through them, however the trunk leans.
        V across = hips * sign, below = wrist - hip;
        float gap = rig.hip.x + .125f - Vector3DotProduct(below, across), depth = Vector3DotProduct(below, f);
        float push = .5f * (gap + sqrtf(gap * gap + .0004f)) * (1 - smooth((fabsf(depth) - .10f) / .22f));
        elbow = shoulder + Vector3Normalize(elbow + across * (.5f * push) - shoulder) * rig.upper;
        wrist = elbow + Vector3Normalize(wrist + across * push - elbow) * rig.fore;
        const float raised = std::max(low, p.ready);
        // The hand without a weapon, while the other one has it, always protects the body. Only a run takes it away.
        const bool mine = hold.span || hold.hands >> j & 1;
        const float spare = p.hold && !mine ? smooth(p.grip) : 0, cover = std::max(raised, spare * (1 - p.run));
        if (cover > 0) {
            const float blow = inBlow(p.stroke[1 - j], .15f, .17f), crossed = p.swing == (j ? FromLeft : FromRight) ? 1.f : .75f;
            guard(p, rig, bones, j, cover, weight, shoulder, elbow, wrist, spare, 1 - smooth(raised), spare * blow * crossed);
        }
        if (undead > 0) { // They hang, and rise towards what is near, one higher. In a blow they lag behind the trunk.
            const V ahead = bones[Spine].z, out = right * sign;
            const float want = daze.reach * (1 - daze.stun), sway = sinf(1.1f * p.time + 2 * j), whip = daze.back.at + .5f * daze.neck.at;
            const float high = -.90f + want * (j ? .86f : .62f) + .05f * sway + .30f * fabsf(whip), far = .16f + want * .66f + .05f * m * stride * sign + .55f * whip;
            const V goal = shoulder + (ahead * far + up * high + out * (.10f + .05f * daze.stun + .28f * fabsf(whip) + .20f * sign * daze.roll.at - .06f * want)) * (rig.upper + rig.fore);
            reachFor(rig, shoulder, Vector3Lerp(wrist, goal, undead), Vector3Normalize(up * -.75f + out * .5f - ahead * .55f), elbow, wrist);
        }
        float rolled = 0; // The palm turns down as the arm stretches.
        if (now.fist > 0 && j == move.hand && p.grip == 0) { // What holds a weapon keeps it.
            const V middle = bones[Spine].point({0, rig.shoulder.y, rig.shoulder.z}), over = Vector3CrossProduct(aim, up);
            const V goal = middle + (over * now.fx + up * now.fy + aim * now.fz) * (rig.upper + rig.fore);
            const V pole = Vector3Normalize(Vector3Lerp(up * -.95f + over * (-sign * .30f), over * (-sign) + up * -.10f, now.open));
            reachFor(rig, shoulder, Vector3Lerp(wrist, goal, now.fist), pole, elbow, wrist);
            rolled = bare && p.action < FrontKick ? now.fist * smooth((Vector3Distance(shoulder, wrist) / (rig.upper + rig.fore) - .55f) / .4f) : 0;
        }
        // Let the hand follow the forearm with a small relaxed wrist bend: the palm trails the swing.
        float trail = m * drive * (1 - .7f * r) * (1 - std::max(low, ready)) *
                      (curve(phase - .7f, {.225f, .12f, -.095f, -.365f, -.482f, -.39f, -.18f, .094f}) - walk);
        auto relaxed = [&] {
            return Vector3Normalize(Vector3Normalize(wrist - elbow) + plane * (.32f * trail) - right * (sign * .035f * r) - up * (.024f * r));
        };
        V handDir = relaxed(), lateral = right;
        if (rolled > 0)
            lateral = Vector3RotateByAxisAngle(right, Vector3Normalize(wrist - elbow), sign * 1.35f * rolled);
        if (p.grip > 0) {
            if (mine)
                carry(p, rig, bones, j, raised, weight, shoulder, elbow, wrist, handDir, lateral, strikes[hold.span ? 0 : j],
                      strike.turn, lines[hold.span ? 0 : j]);
            if (!hold.handle || !mine)
                handDir = relaxed();
        }
        bones[Arm + i] = placed(shoulderRest, elbowRest, shoulder, elbow, right);
        // The forearm shares the turn of the hand, as its two bones do.
        bones[Forearm + i] = placed(elbowRest, handRest, elbow, wrist, Vector3Lerp(right, lateral, .5f));
        bones[j ? RightHand : LeftHand] = placed(handRest, handRest + mirror(rig.hand, sign), wrist, wrist + handDir, lateral);
    }
    Frame *weapons[2] = {held, other};
    for (int j : {0, 1})
        if (weapons[j] && p.grip > 0 && hold.hands >> j & 1)
            *weapons[j] = {Vector3CrossProduct(lines[j].along, lines[j].edge), lines[j].along, lines[j].edge, lines[j].fist};
}
void look(const Player &p, const Rig &rig, Frame *bones) {
    Frame &head = bones[Head];
    const V neck = head.point(rig.neck), side = bones[Spine].x;
    float now = atan2f(head.z.x, head.z.z), chest = atan2f(-side.z, side.x);
    // The neck turns less than 80 degrees from the chest, whatever the legs are doing.
    float yaw = chest + std::clamp(wrap(now + p.lookTurn - lead(p) - chest), -1.31f, 1.31f);
    Quaternion turn = QuaternionMultiply(QuaternionFromAxisAngle(forward(yaw + pi / 2), p.lookDrop),
                                         QuaternionFromAxisAngle(up, wrap(yaw - now)));
    for (V *axis : {&head.x, &head.y, &head.z})
        *axis = Vector3RotateByQuaternion(*axis, turn);
    head.offset = neck - head.rotate(rig.neck);
}
Quaternion toQuaternion(const Frame &f) {
    return QuaternionFromMatrix({f.x.x, f.y.x, f.z.x, 0, f.x.y, f.y.y, f.z.y, 0, f.x.z, f.y.z, f.z.z, 0, 0, 0, 0, 1});
}
Frame toFrame(Quaternion q) {
    return {Vector3RotateByQuaternion({1, 0, 0}, q), Vector3RotateByQuaternion({0, 1, 0}, q),
            Vector3RotateByQuaternion({0, 0, 1}, q), {}};
}
Frame turned(const Frame &a, const Frame &b) { return {a.rotate(b.x), a.rotate(b.y), a.rotate(b.z), {}}; }
Frame inverse(const Frame &f) { return {{f.x.x, f.y.x, f.z.x}, {f.x.y, f.y.y, f.z.y}, {f.x.z, f.y.z, f.z.z}, {}}; }
Frame restBasis(const Rig &rig, int bone) {
    V axis = up;
    float sign = -1;
    if (bone == RightHand || bone == LeftHand) {
        sign = bone == RightHand ? 1.f : -1.f;
        axis = mirror(rig.hand, sign);
    } else if (bone >= Thigh && bone < LeftHand) {
        int part = bone >= Thigh + 5 ? bone - 5 : bone;
        sign = part == bone ? -1.f : 1.f;
        if (part != Foot)
            axis = mirror(part == Thigh   ? rig.knee - rig.hip
                          : part == Shin  ? rig.knee - rig.ankle
                          : part == Arm   ? rig.elbow - rig.shoulder
                                          : rig.wrist - rig.elbow,
                          sign);
    }
    return basis(axis, restLateral(axis));
}
Pose mix(const Pose &a, const Pose &b, float t) {
    Pose out{Vector3Lerp(a.hip, b.hip, t), Vector3Lerp(a.chest, b.chest, t), {}};
    for (int i = 0; i < Bones; i++)
        out.turn[i] = QuaternionSlerp(a.turn[i], b.turn[i], t);
    return out;
}
Pose sample(const Clip &clip, float position) {
    float at = std::clamp(position, 0.f, 1.f) * (clip.poses.size() - 1);
    size_t i = std::min(size_t(at), clip.poses.size() - 1), j = std::min(i + 1, clip.poses.size() - 1);
    return mix(clip.poses[i], clip.poses[j], at - i);
}
void play(const Pose &clip, const Clip &from, bool whole, float weight, float angle, const Rig &rig, Frame *bones) {
    if (weight <= 0)
        return;
    const Frame facing{forward(angle + pi / 2), up, forward(angle), {}};
    const V hipRest{0, rig.hip.y, rig.hip.z};
    Frame goal[Bones], old[Bones];
    for (int i = 0; i < Bones; i++) {
        old[i] = bones[i];
        goal[i] = turned(toFrame(clip.turn[i]), inverse(restBasis(rig, i)));
    }
    V hip = bones[Pelvis].point(hipRest), chest = bones[Spine].point(rig.chest);
    const Frame torso = goal[Spine];
    auto blend = [&](int i, const Frame &target) {
        bones[i] = toFrame(QuaternionSlerp(toQuaternion(old[i]), toQuaternion(target), weight));
    };
    // Rotates about a joint that already has its final place.
    auto attach = [&](int i, V rest, V place) { bones[i].offset = place - bones[i].rotate(rest); };
    if (whole) {
        for (int i = 0; i < Bones; i++)
            blend(i, turned(facing, goal[i]));
        V spine = Vector3Lerp(chest - hip, facing.rotate(clip.chest) * (rig.chest.y - rig.hip.y), weight);
        // The simulation owns the place of the character. Its clip only moves around it.
        hip = Vector3Lerp(hip, facing.rotate(clip.hip) * rig.hip.y, weight);
        chest = hip + spine;
        attach(Pelvis, hipRest, hip);
    } else {
        // The clip bends the torso on top of what it is doing.
        Frame extra = turned(turned(facing, torso), inverse(facing));
        blend(Spine, turned(extra, old[Spine]));
    }
    attach(Spine, rig.chest, chest);
    attach(Head, rig.neck, bones[Spine].point(rig.neck));
    for (int j = 0; j < 2; j++) {
        float sign = j ? 1.f : -1.f;
        int arm = Arm + 5 * j, fore = Forearm + 5 * j, hand = LeftHand + j;
        if (!whole)
            for (int i : {arm, fore, hand}) {
                // Shoulders always follow the torso.
                Frame carried = turned(turned(bones[Spine], inverse(old[Spine])), old[i]);
                Frame local = turned(bones[Spine], turned(inverse(torso), goal[i]));
                bones[i] = from.arms[j] ? toFrame(QuaternionSlerp(toQuaternion(carried), toQuaternion(local), weight))
                                        : carried;
            }
        V shoulder = mirror(rig.shoulder, sign), elbow = mirror(rig.elbow, sign), wrist = mirror(rig.wrist, sign);
        attach(arm, shoulder, bones[Spine].point(shoulder));
        attach(fore, elbow, bones[arm].point(elbow));
        attach(hand, wrist, bones[fore].point(wrist));
        if (whole) {
            int thigh = Thigh + 5 * j, shin = Shin + 5 * j, foot = Foot + 5 * j, toe = LeftToe + j;
            V socket = mirror(rig.hip, sign), knee = mirror(rig.knee, sign), ankle = mirror(rig.ankle, sign),
              ball = mirror(rig.ball, sign);
            // Where the clip alone would put the ankle. Blending only angles would sink the feet.
            V root = facing.rotate(clip.hip) * rig.hip.y + turned(facing, goal[Pelvis]).rotate(socket - hipRest);
            V clipAnkle = root + turned(facing, goal[thigh]).rotate(knee - socket) +
                          turned(facing, goal[shin]).rotate(ankle - knee);
            root = bones[Pelvis].point(socket);
            V target = Vector3Lerp(old[foot].point(ankle), clipAnkle, weight), line = target - root;
            float reach = std::clamp(Vector3Length(line), .05f, rig.thigh + rig.shin - .0005f);
            line = Vector3Normalize(line);
            target = root + line * reach;
            // The blended thigh still says where the knee points.
            V bend = bones[thigh].rotate(knee - socket), side = bones[thigh].x;
            bend = Vector3Normalize(bend - line * Vector3DotProduct(bend, line));
            float along = (rig.thigh * rig.thigh - rig.shin * rig.shin + reach * reach) / (2 * reach);
            V joint = root + line * along + bend * sqrtf(std::max(0.f, rig.thigh * rig.thigh - along * along));
            bones[thigh] = placed(socket, knee, root, joint, side);
            bones[shin] = placed(ankle, knee, target, joint, side);
            attach(foot, ankle, target);
            attach(toe, ball, bones[foot].point(ball));
        }
    }
}
void blend(const Frame *goal, float weight, float angle, const Rig &rig, Frame *bones) {
    if (weight >= 1) {
        std::copy(goal, goal + Bones, bones);
        return;
    }
    const Frame back = inverse({forward(angle + pi / 2), up, forward(angle), {}});
    Pose p;
    for (int i = 0; i < Bones; i++)
        p.turn[i] = toQuaternion(turned(turned(back, goal[i]), restBasis(rig, i)));
    const V hip = goal[Pelvis].point({0, rig.hip.y, rig.hip.z});
    p.hip = back.rotate(hip) / rig.hip.y;
    p.chest = back.rotate(goal[Spine].point(rig.chest) - hip) / (rig.chest.y - rig.hip.y);
    play(p, {}, true, weight, angle, rig, bones);
}
