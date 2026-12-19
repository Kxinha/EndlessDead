#include "avatar.h"
#include "raymath.h"
#include <array>
namespace {
using V = Vector3;
constexpr V up{0, 1, 0};
constexpr float ballZ = .115f, heelZ = -.065f;
V forward(float a) { return {sinf(a), 0, cosf(a)}; }
struct Frame {
    V x, y, z, offset;
    V rotate(V v) const { return x * v.x + y * v.y + z * v.z; }
    V point(V v) const { return rotate(v) + offset; }
};
// Map a rest segment onto a posed segment with a stable lateral axis.
Frame bone(V start, V end, V origin, V target, V right) {
    auto basis = [](V axis, V lateral) {
        V y = Vector3Normalize(axis), z = Vector3Normalize(Vector3CrossProduct(lateral, y));
        return Frame{Vector3CrossProduct(y, z), y, z, {}};
    };
    Frame a = basis(end - start, {1, 0, 0}), b = basis(target - origin, right);
    Frame out{b.rotate({a.x.x, a.y.x, a.z.x}),
              b.rotate({a.x.y, a.y.y, a.z.y}),
              b.rotate({a.x.z, a.y.z, a.z.z}),
              {}};
    out.offset = origin - out.rotate(start);
    return out;
}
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
void pose(const Player &p, Frame *bones) {
    float m = p.move, r = p.run, t = p.phase;
    float legs = p.angle + p.hipTurn;
    V f = forward(legs), side = forward(legs + pi / 2), dir = {p.travelX, 0, p.travelZ};
    float along = Vector3DotProduct(dir, f), across = Vector3DotProduct(dir, side);
    float driveIn = smooth(p.launch);
    float stride = cosf(t + .42f * r) * m;
    float weight = sinf(t + .62f * r) * m;
    float breath = sinf(p.time * 2.35f);
    float shuffle = smooth((fabsf(across) - .72f) / .25f) * m;
    float straight = r * smooth((along - .72f) / .25f);
    float yaw = p.lowerYaw + (.06f + .075f * driveIn) * stride * along;
    yaw += shuffle * (.16f * across + .083f * weight);
    // The pelvis leads thoracic rotation. Phase zero is left foot contact.
    float running = straight * driveIn;
    float pelvicTurn = curve(t, {-.079f, -.105f, -.045f, .014f, .079f, .105f, .045f, -.014f});
    yaw += running * (pelvicTurn - .135f * stride);
    V hips = forward(yaw + pi / 2);
    // Walking vaults over a planted leg. Running compresses it at mid-stance.
    // The running arc matches free fall during flight at three steps per second.
    float height = .930f - .010f * m - .016f * r - .017f * m * (1 - r) * cosf(2 * t - .62f) -
                   .033f * r * cosf(2 * t - 1.63f);
    height = .934f + (height - .934f) * (.42f + .58f * driveIn);
    height += .002f * (1 - m);
    V hip = up * height - side * (weight * (.033f - .016f * r) + .003f * breath);
    hip += hips * (.012f * p.pivotWeight);
    // Standing, the line of gravity falls in front of the ankles and the knees are nearly straight.
    hip += f * (.030f * (1 - p.launch));
    // Tilt about the hip sockets. Both femurs use the same rotating frame as the mesh.
    float pitchHip = along * driveIn * (.033f * m + r * (.17f + .022f * sinf(2 * t)));
    // Load the stance hip and allow a small drop on the opposite side.
    float load = curve(t, {.26f, 1, .66f, .07f, -.26f, -1, -.66f, -.07f});
    float drop = (.061f + .046f * r - .032f * shuffle) * weight;
    drop += running * (.084f * load - drop);
    pitchHip -= running * (.047f + .013f * cosf(2 * t - .45f));
    V pelvisUp = up + f * pitchHip + hips * drop;
    // The body falls into an acceleration: the pelvis moves ahead of the feet, then the chest.
    hip += V{p.leanX, 0, p.leanZ} * .09f;
    // A relaxed side step passes over a nearly extended support leg.
    float quick = smooth((p.speed / bodyScale - .80f) / 1.25f);
    float sideHeight = .915f - .008f * cosf(2 * t) - .028f * quick;
    hip.y += (sideHeight - hip.y) * shuffle;
    hip += side * (shuffle * .009f * sinf(t));
    V socket = bone({}, up, {}, pelvisUp, hips).x * .098f;
    V ankles[2];
    for (int j = 0; j < 2; j++) {
        const auto &foot = p.feet[j];
        V delta = {foot.x - p.x / bodyScale, 0, foot.z - p.z / bodyScale};
        // Roll about the heel or the ball of the foot, which stay fixed on the ground.
        float pitch = foot.pitch, sine = sinf(pitch), drop = 1 - cosf(pitch);
        float lever = pitch > 0 ? ballZ : heelZ; // Same pivots as ankleShift.
        float clearance = lever * sine - .084f * drop;
        float gap = foot.lift - clearance;
        float rise = .5f * (foot.lift + clearance + sqrtf(gap * gap + .02f * foot.lift));
        ankles[j] = delta + up * (.084f + std::max(rise, clearance)) +
                    forward(foot.heading) * (lever * drop + .084f * sine);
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
        float limit = .60f - (.10f - .12f * straight) * airborne;
        if (distance > limit)
            ankles[j] -= offset * ((distance - limit) / distance);
    }
    // Keep the pelvis within reach of both planted feet.
    float extension = .852f - .002f * m;
    for (int j = 0; j < 2; j++) {
        V d = hip + socket * (j ? 1.f : -1.f) - ankles[j];
        // Ease into full extension so the knee and pelvis never snap.
        float maxHeight = ankles[j].y - socket.y * (j ? 1.f : -1.f) +
                          sqrtf(std::max(0.f, extension * extension - d.x * d.x - d.z * d.z));
        // Let the recovering leg absorb overreach instead of pulling the whole body down.
        float over = hip.y - maxHeight + .0015f * m;
        float excess = .5f * (over + sqrtf(over * over + .00001f + .00002f * m));
        float recovery = r * freedom(p.feet[j]);
        hip.y -= excess * (1 - recovery);
        ankles[j].y += excess * recovery;
    }
    V lean = f * (.01f + along * (.019f * m + .068f * r) * (.42f + .58f * driveIn)) +
             side * (across * (.021f * m + .058f * r)) + V{p.leanX, 0, p.leanZ} * .06f;
    // Compression follows contact. Keep the waist mobile without bobbing the head.
    lean += f * (running * (.009f * sinf(2 * t - .35f) - .012f));
    float chestShift = .016f * r * m * sinf(t + .46f * r);
    chestShift += running * (.021f * sinf(t + .16f) - chestShift);
    // Bank into a change of travel, with a small counterbalance on the supporting side.
    float cut = std::clamp(p.leanX * side.x + p.leanZ * side.z, -.5f, .5f);
    V spine = Vector3Normalize(up * .5f + lean + side * (cut * .061f * m - chestShift));
    V chest = hip + spine * (.50f + .004f * breath) + side * (.013f * weight * (1 - .68f * running));
    float chestYaw =
        yaw + std::clamp(wrap(p.angle - yaw), -.64f, .64f) + p.twist * .32f - .12f * stride * along;
    chestYaw += running * (.12f * stride - .142f * cosf(t + .08f));
    V right = forward(chestYaw + pi / 2);
    right.y = -.042f * weight - .038f * cut * m;
    bones[Pelvis] = bone({0, .937f, 0}, {0, 1, 0}, hip, hip + pelvisUp, hips);
    bones[Spine] = bone({0, 1.437f, 0}, {0, 1.5f, 0}, chest, chest + spine, right);
    V neck = bones[Spine].point({0, 1.55f, 0});
    bones[Head] = bone({0, 1.55f, 0}, {0, 1.7f, 0}, neck, neck + up + f * (.028f + .043f * r),
                       forward(p.angle + p.twist + pi / 2));
    for (int j = 0; j < 2; j++) {
        float sign = j ? 1.f : -1.f;
        int i = 5 * j;
        const auto &foot = p.feet[j];
        V root = hip + socket * sign, ankle = ankles[j];
        V axis = Vector3Normalize(ankle - root);
        float distance = Vector3Distance(root, ankle);
        // Pelvic rotation moves the sockets, but the knees track the line of travel.
        float outward = sign * (.095f - .075f * shuffle);
        float kneeYaw = yaw + outward + wrap(foot.heading - yaw) * (.22f + .21f * shuffle);
        kneeYaw += straight * wrap(legs - sign * .012f - kneeYaw);
        V pole = forward(kneeYaw);
        V bend = Vector3Normalize(pole - axis * Vector3DotProduct(pole, axis));
        constexpr float thigh = .435f, shin = .418f;
        float projection = (thigh * thigh - shin * shin + distance * distance) / (2 * distance);
        V knee = root + axis * projection +
                 bend * sqrtf(std::max(0.f, thigh * thigh - projection * projection));
        V a = {sign * .098f, .937f, 0}, b = {sign * .098f, .502f, .014f}, c = {sign * .098f, .084f, 0};
        bones[Thigh + i] = bone(a, b, root, knee, hips);
        bones[Shin + i] = bone(c, b, ankle, knee, hips);
        float toe = yaw + std::clamp(wrap(foot.heading - yaw), -.96f, .96f);
        bones[Foot + i] =
            bone(c, c + up, ankle, ankle + up * cosf(foot.pitch) + forward(toe) * sinf(foot.pitch),
                 forward(toe + pi / 2));
        // Toes stay flat while the heel peels off. They straighten as the ball rises.
        float ball = ankle.y - .084f * cosf(foot.pitch) - ballZ * sinf(foot.pitch);
        float curl = foot.pitch - asinf(std::clamp(ball / .08f, 0.f, 1.f));
        curl = std::clamp(curl, 0.f, 1.05f);
        Frame &toes = bones[LeftToe + j], &sole = bones[Foot + i];
        V hinge = {sign * .098f, .010f, ballZ};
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
        float flexWalk = curve(phase, {.38f, .33f, .255f, .21f, .23f, .31f, .385f, .42f});
        float flexRun = curve(phase - .16f, {1.57f, 1.44f, 1.31f, 1.26f, 1.34f, 1.48f, 1.57f, 1.61f});
        float arm =
            -.095f + m * (drive * (walk + .115f) + r * (drive * (sprint + .38f - walk - .115f) - .27f));
        float balance = m * (1 - r) * (.18f * fabsf(across) + .14f * std::max(0.f, -along));
        float fore = arm + .255f + m * (flexWalk - .255f + r * (flexRun - flexWalk)) + balance;
        V shoulder = bones[Spine].point({sign * .185f, 1.434f, 0});
        V plane = forward(chestYaw + sign * (.038f - .13f * r));
        V elbow =
            shoulder + Vector3Normalize(right * (sign * (.161f + .062f * r + .045f * fabsf(across))) -
                                        up * cosf(arm) + plane * sinf(arm)) *
                           .311f;
        V wrist = elbow + Vector3Normalize(plane * sinf(fore) - up * cosf(fore) -
                                           right * (sign * (.063f + .152f * r))) *
                              .277f;
        V shoulderRest = {sign * .185f, 1.434f, 0}, elbowRest = {sign * .277f, 1.131f, 0},
          handRest = {sign * .336f, .852f, .039f};
        bones[Arm + i] = bone(shoulderRest, elbowRest, shoulder, elbow, right);
        bones[Forearm + i] = bone(elbowRest, handRest, elbow, wrist, right);
        // Let the hand follow the forearm with a small relaxed wrist bend.
        V handDir = Vector3Normalize(wrist - elbow - right * (sign * .035f * r) - up * (.024f * r));
        bones[j ? RightHand : LeftHand] = bone(handRest, handRest - up, wrist, wrist + handDir, right);
    }
}
} // namespace
Vector3 updateAvatar(Body &body, const Player &p, const Skin &s) {
    Frame frames[Bones];
    pose(p, frames);
    Color palette[] = {s.skin, s.shirt, s.pants, s.boots};
    auto &mesh = body.mesh;
    for (int i = 0; i < mesh.vertexCount; i++) {
        const auto &v = body.points[i];
        auto &a = frames[v.a];
        auto &b = frames[v.b];
        V q = Vector3Lerp(a.point(v.rest), b.point(v.rest), v.blend);
        if (v.b == LeftHand || v.b == RightHand) {
            // Shorten the finger silhouette as the hand closes.
            float curl = smooth((.807f - v.rest.y) / .132f) * p.run;
            q += b.y * (.066f * curl) + b.x * ((v.b == LeftHand ? 1.f : -1.f) * .019f * curl);
        }
        V n = Vector3Normalize(Vector3Lerp(a.rotate(v.normal), b.rotate(v.normal), v.blend));
        // Preserve the volume of the knee and elbow at the deepest flexion.
        if (v.blend > 0 && v.blend < 1 &&
            (v.a == Shin || v.a == Shin + 5 || v.a == Forearm || v.a == Forearm + 5)) {
            float compression = 1 - Vector3DotProduct(a.y, b.y);
            float radius = (v.a == Shin || v.a == Shin + 5) ? .067f : .044f;
            q += n * (radius * compression * v.blend * (1 - v.blend) * .93f);
        }
        float diffuse = Vector3DotProduct(n, {-.51f, .78f, .36f});
        float light = std::clamp(.77f + .36f * diffuse + .066f * n.y, 0.f, 1.2f);
        Color c = palette[v.tint];
        mesh.vertices[3 * i] = q.x;
        mesh.vertices[3 * i + 1] = q.y;
        mesh.vertices[3 * i + 2] = q.z;
        mesh.colors[4 * i] = std::min(255.f, c.r * light);
        mesh.colors[4 * i + 1] = std::min(255.f, c.g * light);
        mesh.colors[4 * i + 2] = std::min(255.f, c.b * light);
    }
    UpdateMeshBuffer(mesh, 0, mesh.vertices, mesh.vertexCount * sizeof(V), 0);
    UpdateMeshBuffer(mesh, 3, mesh.colors, mesh.vertexCount * sizeof(Color), 0);
    // Midpoint between eyes on the front of the head, in world space.
    return frames[Head].point({0, 1.69f, .128f}) * bodyScale + V{p.x, 0, p.z};
}
void drawAvatar(Body &body, const Player &p) {
    Matrix place = MatrixScale(bodyScale, bodyScale, bodyScale);
    DrawMesh(body.mesh, body.material, MatrixMultiply(place, MatrixTranslate(p.x, 0, p.z)));
}
