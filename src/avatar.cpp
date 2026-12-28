#include "avatar.h"
#include "grapple.h"
#include "rlgl.h"
using V = Vector3;
// How much of a vertex belongs to the head.
static float headShare(const Point &v) {
    float share = (v.a == Head ? 1 - v.blend : 0) + (v.b == Head ? v.blend : 0);
    if (v.third > 0)
        share = share * (1 - v.third - v.fourth) + (v.c == Head ? v.third : 0) + (v.d == Head ? v.fourth : 0);
    return share;
}
Color Avatar::colorOf(int i) const {
    const Color c = palette[body->points[i].tint];
    const float t = stained[i] * (1 / 255.f);
    return {(unsigned char)(c.r + (150 - c.r) * t), (unsigned char)(c.g + (9 - c.g) * t), (unsigned char)(c.b + (10 - c.b) * t), 255};
}
void Avatar::soak(const Player &p, V at, float radius, float amount) {
    at = (at - V{p.x, p.lift, p.z}) / p.scale, radius /= p.scale;
    for (int i = 0; i < mesh.vertexCount; i++) {
        const float far = Vector3Distance(reinterpret_cast<const V *>(mesh.vertices)[i], at);
        if (far >= radius)
            continue;
        const float uneven = float(unsigned(i) * 2654435761u >> 24) / 255; // Splashes, not a stain with an edge.
        const float more = amount * std::min(1.f, 1.8f * (1 - far / radius)) * (.25f + .95f * uneven);
        stained[i] = (unsigned char)std::min(255.f, stained[i] + 255 * more);
    }
}
void Avatar::wear(const Body &shape, const Body *shared) {
    close();
    body = &shape;
    library = shared;
    size_t count = shape.points.size();
    stained.assign(count, 0);
    headless = false, crushed = gutted = 0, loses = {}, corpse = {};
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
void Avatar::arrange(const Player &p, const World *world, const Player *zombie, const Avatar *caught) {
    Frame (&frames)[Bones] = bones;
    pose(p, body->rig, frames, &held[0], &held[1]);
    const Frame hands[2] = {frames[LeftHand], frames[RightHand]};
    // A hand closes to run, to fight and around what it holds. The first of the pair is the main hand.
    const float grappling = isFinish(p.action) && !p.daze.undead ? p.actionBlend() : 0;
    const float clutching = p.daze.dead < 0 ? smooth(p.clutch.hold) : 0;
    const float closed = std::max({p.run, 1 - p.posture[Standing], p.ready, .85f * grappling, .7f * clutching});
    // The one that has nothing is in guard, half closed.
    const HoldInfo &hold = holdTable[p.hold];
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
    if (grappling > 0) {
        Frame goal[Bones];
        act(p.action, p.actionTime, p.angle, body->rig, goal);
        blend(goal, grappling, p.angle, body->rig, frames);
        Player ahead = p;
        ahead.lookTurn *= 1 - grappling, ahead.lookDrop *= 1 - grappling;
        look(ahead, body->rig, frames);
        if (zombie && caught)
            takeHold(p, body->rig, frames, *zombie, caught->body->rig, caught->bones);
    } else if (clutching > 0) {
        Frame goal[Bones];
        clutch(p, body->rig, goal);
        blend(goal, clutching, p.angle, body->rig, frames);
        Player ahead = p;
        ahead.lookTurn *= 1 - clutching, ahead.lookDrop *= 1 - clutching;
        look(ahead, body->rig, frames);
        if (zombie && caught)
            clutchHands(p, body->rig, frames, *zombie, caught->body->rig, caught->bones);
    } else
        look(p, body->rig, frames);
    if (const float feed = p.daze.dead < 0 ? smooth(p.daze.feed) : 0; feed > 0) {
        Frame goal[Bones];
        feast(p, body->rig, goal);
        blend(goal, feed, p.angle, body->rig, frames);
    }
    if (p.daze.dead >= 0 || p.grasp.by)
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
}
Vector3 Avatar::update(const Player &p, const World *world, const Player *zombie, const Avatar *caught) {
    arrange(p, world, zombie, caught);
    const Frame (&frames)[Bones] = bones;
    const V stump = frames[Spine].point(body->rig.neck + V{0, .025f, 0});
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
        bool torn = false;
        if (headless || crushed > 0) {
            const float share = headShare(v);
            torn = headless && share >= .5f;
            if (torn)
                q = stump, n = frames[Spine].y;
            else if (!headless && share > 0) { // Flatter, wider and uneven, more so near the top.
                V r = v.rest - body->rig.neck;
                const float high = std::clamp(r.y / .22f, 0.f, 1.f) * crushed, uneven = .5f + .5f * sinf(41 * r.x + 3) * cosf(37 * r.z + r.y * 29);
                r = {r.x * (1 + .16f * high), r.y * (1 - high * (.24f + .26f * uneven)), r.z * (1 + .12f * high) - .03f * high * uneven};
                q += (frames[Head].point(body->rig.neck + r) - frames[Head].point(v.rest)) * share;
            }
        }
        float hollow = 0;
        if (gutted > 0 && v.rest.z > body->rig.hip.z) { // A hole with a torn edge.
            const float x = v.rest.x / .115f, y = (v.rest.y - body->rig.hip.y - .17f) / .095f, uneven = .16f * sinf(5 * atan2f(y, x) + 1);
            hollow = gutted * smooth((1.05f + uneven - sqrtf(x * x + y * y)) / .55f);
            q -= frames[Spine].z * (.085f * hollow);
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
        Color c = torn ? Color{120, 8, 8, 255} : stained[i] ? colorOf(i) : palette[v.tint];
        if (hollow > 0)
            c = {(unsigned char)(c.r + (74 - c.r) * hollow), (unsigned char)(c.g + (3 - c.g) * hollow), (unsigned char)(c.b + (5 - c.b) * hollow), 255};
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
