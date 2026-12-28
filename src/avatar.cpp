#include "avatar.h"
#include "pose.h"
#include "rlgl.h"
using V = Vector3;
void Avatar::wear(const Body &shape, const Body *shared) {
    close();
    body = &shape;
    library = shared;
    size_t count = shape.points.size();
    mesh.vertexCount = count;
    mesh.triangleCount = shape.faces.size() / 3;
    mesh.vertices = (float *)MemAlloc(count * sizeof(V));
    mesh.colors = (unsigned char *)MemAlloc(count * sizeof(Color));
    mesh.texcoords = (float *)MemAlloc(count * sizeof(Vector2));
    mesh.indices = (unsigned short *)MemAlloc(shape.faces.size() * sizeof(unsigned short));
    std::copy(shape.faces.begin(), shape.faces.end(), mesh.indices);
    for (size_t i = 0; i < count; i++) {
        mesh.texcoords[2 * i] = shape.points[i].uv.x;
        mesh.texcoords[2 * i + 1] = shape.points[i].uv.y;
    }
    palette.clear();
    for (auto &t : shape.tints)
        palette.push_back(t.color);
    UploadMesh(&mesh, true);
    dress();
}
// Finds the clips once. The body's own ones win over the shared file.
void Avatar::dress() {
    auto find = [&](const std::string &name) {
        const Clip *own = body->clip(name);
        return own || !library ? own : library->clip(name);
    };
    for (int i = 0; i < Stances; i++) {
        stances[i][0] = find(std::string(stanceTable[i].name) + "_idle");
        stances[i][1] = find(std::string(stanceTable[i].name) + "_walk");
    }
    for (int i = 1; i < Actions; i++)
        actions[i] = find(actionTable[i].name);
}
bool Avatar::paint(const std::string &part, Color color) {
    for (size_t i = 0; i < palette.size(); i++)
        if (body->tints[i].name == part) {
            palette[i] = color;
            return true;
        }
    return false;
}
Vector3 Avatar::update(const Player &p, const World *world) {
    Frame frames[Bones];
    pose(p, body->rig, frames, &held[0], &held[1]);
    const Frame hands[2] = {frames[LeftHand], frames[RightHand]};
    // A hand closes to run, to fight and around what it holds. The first of the pair is the main hand.
    const float closed = std::max({p.run, 1 - p.posture[Standing], p.ready});
    // The one that has nothing is in guard, half closed.
    const HoldInfo &hold = holdTable[p.hold];
    float fist[2];
    for (int j : {0, 1})
        fist[j] = std::max(closed, p.grip * (hold.span || hold.hands >> j & 1 ? 1.f : .75f));
    for (int i = Crouching; i < Stances; i++) {
        const Clip *still = stances[i][0], *moving = stances[i][1];
        if (p.posture[i] <= 0 || (!still && !moving))
            continue;
        still = still ? still : moving;
        moving = moving ? moving : still;
        Pose a = sample(*still, fmodf(p.time, still->seconds()) / still->seconds());
        Pose b = sample(*moving, p.phase / (2 * pi) - floorf(p.phase / (2 * pi)));
        play(mix(a, b, p.move), *moving, true, smooth(p.posture[i]), p.angle, body->rig, frames);
    }
    if (const Clip *clip = actions[p.action])
        play(sample(*clip, p.actionTime / actionTable[p.action].seconds), *clip, actionTable[p.action].whole,
             p.actionBlend(), p.angle, body->rig, frames);
    look(p, body->rig, frames);
    if (p.daze.dead >= 0)
        corpse.fall(p, body->rig, world, frames);
    else
        corpse.steps = -1;
    for (int j : {0, 1})
        if (p.grip > 0 && hold.hands >> j & 1) {
            Frame &w = held[j];
            const Frame moved = turned(frames[LeftHand + j], inverse(hands[j]));
            const V away = w.offset - hands[j].offset;
            w = {moved.rotate(w.x), moved.rotate(w.y), moved.rotate(w.z), moved.rotate(away) + frames[LeftHand + j].offset};
        }
    for (int i = 0; i < mesh.vertexCount; i++) {
        const auto &v = body->points[i];
        auto &a = frames[v.a];
        auto &b = frames[v.b];
        V q = Vector3Lerp(a.point(v.rest), b.point(v.rest), v.blend);
        V n = Vector3Lerp(a.rotate(v.normal), b.rotate(v.normal), v.blend);
        if (v.third > 0) {
            float rest = 1 - v.third - v.fourth;
            q = q * rest + frames[v.c].point(v.rest) * v.third + frames[v.d].point(v.rest) * v.fourth;
            n = n * rest + frames[v.c].rotate(v.normal) * v.third + frames[v.d].rotate(v.normal) * v.fourth;
        }
        if (v.b == LeftHand || v.b == RightHand) {
            // Shorten the finger silhouette as the hand closes.
            V rest = v.rest;
            if (v.b == LeftHand)
                rest.x = -rest.x;
            float reach = Vector3DotProduct(rest - body->rig.wrist, body->rig.hand);
            float curl = smooth((reach - .045f) / .132f) * fist[v.b - LeftHand];
            q += b.y * (.066f * curl) + b.x * ((v.b == LeftHand ? 1.f : -1.f) * .019f * curl);
        }
        n = Vector3Normalize(n);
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
        mesh.colors[4 * i + 3] = 255;
    }
    UpdateMeshBuffer(mesh, 0, mesh.vertices, mesh.vertexCount * sizeof(V), 0);
    UpdateMeshBuffer(mesh, 3, mesh.colors, mesh.vertexCount * sizeof(Color), 0);
    // Midpoint between eyes on the front of the head, in world space.
    return frames[Head].point(body->rig.eyes) * p.scale + V{p.x, p.lift, p.z};
}
void Avatar::draw(const Player &p, Matrix tumble) const {
    Matrix place = MatrixMultiply(MatrixScale(p.scale, p.scale, p.scale), tumble);
    DrawMesh(mesh, body->material, MatrixMultiply(place, MatrixTranslate(p.x, p.lift, p.z)));
}
// Draw the flat silhouette first, leaving scene depth intact. The normal pass replaces every
// unobstructed pixel, including overlapping limbs, without needing a depth texture or stencil.
void Avatar::drawVisible(const Player &p, Shader silhouette) const {
    Material flat = body->material;
    flat.shader = silhouette;
    Matrix place = MatrixScale(p.scale, p.scale, p.scale);
    rlDrawRenderBatchActive();
    rlDisableDepthTest();
    rlDisableDepthMask();
    DrawMesh(mesh, flat, MatrixMultiply(place, MatrixTranslate(p.x, p.lift, p.z)));
    rlEnableDepthMask();
    rlEnableDepthTest();
    draw(p);
}
void Avatar::close() {
    if (mesh.vertexCount)
        UnloadMesh(mesh);
    mesh = {};
    body = nullptr;
}
