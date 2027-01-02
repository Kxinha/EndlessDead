#include "gore.h"
#include "grapple.h"
#include "rlgl.h"
namespace {
using V = Vector3;
constexpr float gravity = 9.81f;
// The pictures: four splashes, two streaks, a pool and a sole, in one texture of white shapes that the colour tints.
constexpr int cellSize = 128, across = 4, down = 2;
enum { Splash, Streak = 4, Puddle = 6, Sole = 7 };
Rectangle cellOf(int cell) { return {float(cell % across * cellSize) + 1, float(cell / across * cellSize) + 1, cellSize - 2, cellSize - 2}; }
V placeOf(const Avatar &a, const Player &p, int bone, V rest) { return a.bones[bone].point(rest) * p.scale + V{p.x, p.lift, p.z}; }
V waysOf(const Avatar &a, int bone, V way) { return a.bones[bone].rotate(way); }
Color blood(float age, float strength = 1) { // It dries.
    const float t = std::min(age / 40, 1.f);
    return {(unsigned char)(138 - 58 * t), (unsigned char)(7 + 4 * t), (unsigned char)(9 + 3 * t), (unsigned char)(238 * strength)};
}
// Light on something that turns, the same as on the bodies (src/avatar.cpp).
float lightOn(V n) { return std::clamp(.77f + .36f * Vector3DotProduct(n, {-.51f, .78f, .36f}) + .066f * n.y, 0.f, 1.2f); }
Color shaded(Color c, float light) {
    return {(unsigned char)std::min(255.f, c.r * light), (unsigned char)std::min(255.f, c.g * light), (unsigned char)std::min(255.f, c.b * light), 255};
}
V flip(V v, int j) { return {j ? v.x : -v.x, v.y, v.z}; }
// A wrist, or a point of the palm. The first one is the right hand.
V handOf(const Avatar &a, const Player &p, int j, float palm = 0) { return placeOf(a, p, LeftHand + j, flip(a.body->rig.wrist + a.body->rig.hand * palm, j)); }
constexpr V headMiddle{0, .13f, .015f}; // From the neck.
bool ofHead(const Point &v) {
    float share = (v.a == Head ? 1 - v.blend : 0) + (v.b == Head ? v.blend : 0);
    if (v.third > 0)
        share = share * (1 - v.third - v.fourth) + (v.c == Head ? v.third : 0) + (v.d == Head ? v.fourth : 0);
    return share >= .5f;
}
} // namespace
float Gore::roll() {
    seed = seed * 1664525u + 1013904223u;
    return float(seed >> 8) / 16777216.f;
}
int Gore::part(float expected) { return int(expected + roll()); }
void Gore::init() {
    // Round blobs that melt together where they are close.
    std::vector<unsigned char> pixels(size_t(cellSize) * cellSize * across * down * 4);
    const unsigned kept = seed;
    for (int cell = 0; cell < across * down; cell++) {
        struct Blob {
            float x, y, r, flat;
        };
        std::vector<Blob> blobs;
        auto around = [&](float x, float y, float r, float flat = 1) { blobs.push_back({x, y, r, flat}); };
        if (cell < Streak) {
            around(0, 0, .22f + .05f * roll());
            for (int i = 0; i < 11; i++) {
                const float a = 2 * pi * (i + .8f * roll()) / 11, far = .22f + .10f * roll();
                around(far * cosf(a), far * sinf(a), .05f + .06f * roll());
            }
            for (int i = 0; i < 16; i++) {
                const float a = 2 * pi * roll(), far = .36f + .54f * roll();
                around(far * cosf(a), far * sinf(a), .045f - .028f * far + .02f * roll());
            }
        } else if (cell < Puddle) {
            for (int i = 0; i < 9; i++)
                around(-.62f + .13f * float(i), .04f * (roll() - .5f), .05f + .017f * float(i), 1.3f);
            for (int i = 0; i < 7; i++)
                around(.55f + .35f * roll(), .34f * (roll() - .5f), .018f + .03f * roll());
        } else if (cell == Puddle) {
            for (int i = 0; i < 26; i++) {
                const float a = 2 * pi * (i + roll()) / 13, far = (i < 13 ? .30f : .52f) + .10f * roll();
                around(far * cosf(a), far * sinf(a), .16f + .08f * roll());
            }
            around(0, 0, .4f);
        } else {
            for (int i = 0; i < 5; i++)
                around(.24f + .10f * float(i), .02f * float(i % 2), i == 4 ? .12f : .15f), around(-.62f + .05f * float(i), 0, .13f);
        }
        for (int y = 0; y < cellSize; y++)
            for (int x = 0; x < cellSize; x++) {
                const float u = (x + .5f) / cellSize * 2 - 1, v = (y + .5f) / cellSize * 2 - 1;
                float field = 0;
                for (const Blob &b : blobs) {
                    const float dx = (u - b.x) / b.flat, dy = v - b.y, d = (dx * dx + dy * dy) / (b.r * b.r);
                    field += d < 4 ? (1 - d / 4) * (1 - d / 4) : 0;
                }
                if (cell == Sole && fabsf(fmodf(u * 11 + 20, 1) - .5f) < .17f) // The grooves.
                    field *= .35f;
                const float edge = std::min(1.f, (1 - std::max(fabsf(u), fabsf(v))) * 10);
                const float inner = smooth((field - .5f) / .14f) * edge, deep = smooth((field - .6f) / 1.3f);
                unsigned char *p = &pixels[size_t((y + cell / across * cellSize) * cellSize * across + x + cell % across * cellSize) * 4];
                // Darker where it is deeper, with a wet glint near the upper edge.
                const float glint = cell == Puddle || cell < Streak ? smooth(1 - fabsf(field - .95f) / .22f) * smooth((-u - v) * 1.4f) : 0;
                p[0] = (unsigned char)(255 * std::min(1.f, .92f - .26f * deep + .10f * glint)), p[1] = p[2] = (unsigned char)(255 * std::min(1.f, .80f - .3f * deep + .2f * glint));
                p[3] = (unsigned char)(255 * inner * (.80f + .20f * deep));
            }
    }
    seed = kept;
    Image image{pixels.data(), cellSize * across, cellSize * down, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    shapes = LoadTextureFromImage(image);
    GenTextureMipmaps(&shapes);
    SetTextureFilter(shapes, TEXTURE_FILTER_TRILINEAR);
    drops.reserve(dropsMost), stains.reserve(stainsMost), smears.reserve(smearsMost), heads.reserve(headsMost), guts.reserve(gutsMost);
}
void Gore::clear() {
    for (Head &h : heads)
        UnloadMesh(h.mesh);
    heads.clear(), guts.clear(), drops.clear(), stains.clear(), smears.clear();
    oldest = oldestSmear = 0;
    seed = 7;
}
void Gore::close() {
    clear();
    if (shapes.id)
        UnloadTexture(shapes);
    shapes = {};
}
// Where it will land is known when it leaves: nothing in the air stops it but the floor and the walls.
void Gore::drop(V at, V go, float size) {
    if (drops.size() >= dropsMost || !place)
        return;
    at.y = std::max(at.y, .02f);
    float left = (go.y + sqrtf(go.y * go.y + 2 * gravity * at.y)) / gravity;
    const float far = hypotf(go.x, go.z) * left;
    ObjectId wall = 0;
    if (far > .05f)
        if (const auto hit = place->trace(at.x, at.z, at.x + go.x * left, at.z + go.z * left, Solid); hit.id)
            wall = hit.id, left *= std::min(1.f, hit.distance / far);
    drops.push_back({at, go, size, left, wall});
}
void Gore::burst(V at, V along, int count, float speed, float spread, float size) {
    count += count / 2; // Many small ones and a few large.
    for (int i = 0; i < count; i++) {
        const float a = 2 * pi * roll(), y = 2 * roll() - 1, r = sqrtf(1 - y * y), hard = .25f + .95f * roll();
        const V away{r * cosf(a), y, r * sinf(a)};
        const float big = roll();
        drop(at + away * .03f, along * (speed * hard) + away * (spread * speed * roll()), size * (.0030f + .0100f * big * big * big * big));
    }
}
void Gore::stain(float x, float z, float size, int cell, float stretch, float turn, float strength) {
    const Stain s{x, z, cell == Puddle ? size * .3f : size, size, stretch, turn, 0, strength, cell};
    if (stains.size() < stainsMost)
        stains.push_back(s);
    else
        stains[oldest] = s, oldest = (oldest + 1) % stainsMost;
}
void Gore::pool(float x, float z, float grows, float most) {
    Stain *near = nullptr;
    float best = .16f;
    for (Stain &s : stains)
        if (s.cell == Puddle)
            if (const float far = hypotf(s.x - x, s.z - z); far < best)
                near = &s, best = far;
    if (near)
        near->goal = std::max(near->goal, std::min(most, near->goal + grows));
    else
        stain(x, z, std::min(most, .10f + grows), Puddle, .85f + .3f * roll(), 360 * roll());
}
void Gore::hit(Avatar &zombie, const Player &z, V at, V along, float force, bool dies) {
    burst(at, along + V{0, .35f, 0}, 12 + int(44 * force), 2.2f + 2.4f * force, .45f, .9f);
    zombie.soak(z, at, .20f + .10f * force, .55f + .4f * force);
    if (dies) {
        burst(at, along + V{0, .6f, 0}, 90, 3.2f, .7f, 1.1f);
        zombie.soak(z, at, .38f, 1);
        zombie.loses = {at.y > 1.25f ? int(::Head) : int(Spine), at.y > 1.25f ? zombie.body->rig.eyes : V{0, 1.2f, .10f}, 6, 45};
    }
}
// The head becomes a thing of its own, and the neck closes on both sides.
void Gore::behead(Avatar &zombie, const Player &z, const Avatar &player, const Player &p) {
    if (heads.size() >= headsMost) {
        UnloadMesh(heads.front().mesh);
        heads.erase(heads.begin());
    }
    heads.emplace_back();
    Head &h = heads.back();
    const Body &b = *zombie.body;
    std::vector<int> index(b.points.size(), -1);
    std::vector<unsigned short> faces;
    std::vector<Vector2> uvs;
    for (size_t i = 0; i + 2 < b.faces.size(); i += 3) {
        const int inside = ofHead(b.points[b.faces[i]]) + ofHead(b.points[b.faces[i + 1]]) + ofHead(b.points[b.faces[i + 2]]);
        if (!inside)
            continue;
        for (int k = 0; k < 3; k++) {
            const int v = b.faces[i + k];
            if (index[v] < 0) {
                const Point &point = b.points[v];
                const bool own = ofHead(point);
                index[v] = int(h.points.size());
                h.points.push_back((own ? point.rest : b.rig.neck + V{0, .02f, 0}) - b.rig.neck - headMiddle);
                h.normals.push_back(own ? point.normal : V{0, -1, 0});
                h.colors.push_back(own ? ColorLerp(zombie.palette[point.tint], zombie.colorOf(v), point.rest.y < b.rig.eyes.y - .08f ? 1.f : .45f) : Color{120, 8, 8, 255}); // The face is still a face.
                uvs.push_back(point.uv);
            }
            faces.push_back(index[v]);
        }
    }
    Mesh &m = h.mesh;
    m.vertexCount = int(h.points.size()), m.triangleCount = int(faces.size() / 3);
    m.vertices = (float *)MemAlloc(m.vertexCount * sizeof(V));
    m.colors = (unsigned char *)MemAlloc(m.vertexCount * sizeof(Color));
    m.texcoords = (float *)MemAlloc(m.vertexCount * sizeof(Vector2));
    m.indices = (unsigned short *)MemAlloc(faces.size() * sizeof(unsigned short));
    for (int i = 0; i < m.vertexCount; i++) {
        reinterpret_cast<V *>(m.vertices)[i] = h.points[i];
        reinterpret_cast<Vector2 *>(m.texcoords)[i] = uvs[i];
        reinterpret_cast<Color *>(m.colors)[i] = h.colors[i];
    }
    std::copy(faces.begin(), faces.end(), m.indices);
    UploadMesh(&m, true);
    h.material = b.material;
    h.scale = z.scale;
    h.at = placeOf(zombie, z, ::Head, b.rig.neck + headMiddle);
    h.turn = toQuaternion(zombie.bones[::Head]);
    const Frame &hand = player.bones[LeftHand];
    h.inHand = inverse(hand).rotate(h.at - handOf(player, p, 0));
    h.inHand = h.inHand * std::min(1.f, .15f / std::max(.01f, Vector3Length(h.inHand)));
    h.grip = QuaternionMultiply(QuaternionInvert(toQuaternion(hand)), h.turn);
    h.held = true, h.drips = 5;
    zombie.headless = true;
}
// Out of the belly: one length in each hand and others that hang.
void Gore::pull(const Avatar &zombie, const Player &z, V right, V left) {
    const V belly = placeOf(zombie, z, Spine, {0, zombie.body->rig.hip.y + .17f, .05f});
    for (int k = 0; k < 4; k++) {
        if (guts.size() >= gutsMost)
            guts.erase(guts.begin());
        guts.emplace_back();
        Gut &g = guts.back();
        g.body = &zombie, g.held = k < 2 ? k : -1;
        g.whole = k == 0 ? .078f : k == 1 ? .070f : k == 2 ? .052f : .036f, g.thick = k < 2 ? .029f : .033f;
        for (int i = 0; i < Gut::count; i++)
            g.at[i] = g.was[i] = belly + V{.02f * (roll() - .5f), -.004f * float(i), .02f * (roll() - .5f)};
        g.hand = k ? left : right, g.belly = belly;
    }
}
void Gore::finish(int move, float before, float t, Avatar &zombie, const Player &z, Avatar &player, const Player &p) {
    const Rig &r = zombie.body->rig;
    const float elapsed = std::max(t - before, .0001f), angle = z.grasp.angle;
    const V ahead{sinf(angle), 0, cosf(angle)}, right{-ahead.z, 0, ahead.x}, up{0, 1, 0};
    auto now = [&](float at) { return before < at && t >= at; };
    auto flow = [&](float from, float to, float rate) { return t > from && t < to ? part(rate * elapsed) : 0; };
    const V head = placeOf(zombie, z, ::Head, r.eyes), neck = placeOf(zombie, z, Spine, r.neck);
    const V belly = placeOf(zombie, z, Spine, {0, r.hip.y + .18f, .12f}), chest = placeOf(player, p, Spine, {0, 1.35f, .12f});
    const V face = placeOf(player, p, ::Head, player.body->rig.eyes);
    auto soiled = [&](float amount) { // What comes back to the player.
        player.soak(p, chest, .34f, amount), player.soak(p, face, .20f, .7f * amount);
        for (int j : {0, 1})
            player.soak(p, handOf(player, p, j), .30f, amount);
    };
    switch (move) {
    case Suplex:
        if (now(finishOf(Suplex).kill)) {
            burst({head.x, .06f, head.z}, up * .6f - ahead * .6f, 180, 3.8f, .9f);
            pool(head.x, head.z, .46f, .8f);
            zombie.soak(z, head, .42f, 1), zombie.soak(z, neck, .36f, .9f);
        }
        break;
    case BodySlam: {
        const float kill = finishOf(BodySlam).kill;
        if (now(.44f)) // The knee: it spits.
            burst(head, right * -.8f + up * -.1f, 70, 2.4f, .5f), pool(head.x, head.z, .10f, .5f);
        burst(head, up * -.2f, flow(.44f, kill, 60), 1, .6f);
        const V top{head.x, .05f, head.z};
        if (now(kill)) {
            burst(top, up * .75f, 320, 3.8f, 1.0f, 1.3f), burst(top, up * .25f, 260, 5.8f, 1.0f, .9f);
            pool(top.x, top.z, .62f, .8f);
            for (int i = 0; i < 9; i++) {
                const float a = 2 * pi * (float(i) + roll()) / 9, far = .30f + .50f * roll();
                stain(top.x + far * cosf(a), top.z + far * sinf(a), .22f + .22f * roll(), Splash + i % 4, 1, 360 * roll());
            }
            zombie.crushed = 1;
            zombie.soak(z, head, .42f, 1), zombie.soak(z, neck, .40f, .9f);
            soiled(1);
            for (int j : {0, 1})
                player.soak(p, placeOf(player, p, Shin + 5 * j, flip(player.body->rig.knee, j)), .32f, .8f);
            zombie.loses = {::Head, r.eyes, 7, 110};
        }
        burst(top, up * .5f - ahead * .2f, flow(kill, kill + .6f, 300), 2.6f, .9f);
        break;
    }
    case HeadJob:
        for (float at : {1.32f, 1.74f, 2.08f}) { // With each pull the neck opens more.
            const float side = at > 1.5f && at < 2 ? -1.f : 1.f, more = at;
            burst(neck + right * (-.05f * side), right * (-.9f * side) + up * .75f + ahead * .25f, flow(at, at + .26f, 230 * more), 2.6f + .5f * more, .28f);
            if (now(at + .05f))
                zombie.soak(z, neck, .22f + .05f * more, .8f), soiled(.22f), pool(neck.x + .1f * side, neck.z, .10f, .5f);
        }
        burst(neck, right * .3f + up * -.1f, flow(1.35f, 2.5f, 90), 1.2f, .8f);
        if (now(2.52f)) {
            burst(neck, up, 260, 4.4f, .45f, 1.15f), burst(neck, up * .4f - ahead * .7f, 90, 3.2f, .8f), burst(neck, up * .3f + ahead * .7f, 110, 3.6f, .9f);
            zombie.soak(z, neck, .55f, 1);
            soiled(1), player.soak(p, chest, .5f, .8f);
            behead(zombie, z, player, p);
            zombie.loses = {Spine, r.neck + V{0, .02f, 0}, 7, 150};
            pool(neck.x, neck.z, .25f, .8f);
        }
        if (t > 2.52f && t < 3.7f) { // The heart still beats.
            const float beat = .45f + .55f * powf(.5f + .5f * sinf((t - 2.52f) * 2 * pi * 2.3f + .8f), 2), fades = 1 - .6f * (t - 2.52f) / 1.2f;
            burst(neck, waysOf(zombie, Spine, up), flow(2.52f, 3.7f, 620 * beat * fades), 4.0f * beat * fades + .6f, .16f, 1.05f);
        }
        if (now(3.28f) && !heads.empty() && heads.back().held) {
            Head &h = heads.back();
            h.held = false;
            h.go = right * 1.7f + ahead * 1.0f + up * .7f, h.axis = Vector3Normalize(ahead - right * .4f), h.spin = 7;
        }
        break;
    case HammerSpin: {
        const V fast = (head - swung) / elapsed;
        if (now(.76f)) { // Its head finds the floor.
            burst({head.x, .06f, head.z}, up * .5f, 80, 2.8f, 1), pool(head.x, head.z, .16f, .4f);
            zombie.soak(z, head, .28f, 1), zombie.crushed = .35f;
        }
        const float rate = 260 + 1000 * smooth((t - 1.0f) / 1.2f);
        if (before > .76f && t < 2.45f) {
            // All along the way of the head since the last picture, or a slow computer would draw clumps.
            const int parts = std::max(1, int(ceilf(elapsed / .012f)));
            const float turns = spun(move, t) - spun(move, before), a = turns / float(parts);
            for (int i = 0; i < parts; i++) {
                const float back = -a * float(i), c = cosf(back), s = sinf(back);
                auto turn = [&](V v) { return V{v.x * c + v.z * s, v.y, v.z * c - v.x * s}; };
                const V out = turn({head.x - p.x, 0, head.z - p.z});
                burst(V{p.x, head.y, p.z} + out, turn(fast) * .16f + out * .5f, part(rate * elapsed / float(parts)), 1.7f, .35f, 1.1f);
            }
            if (part(elapsed * 9))
                stain(head.x + .3f * (roll() - .5f), head.z + .3f * (roll() - .5f), .12f + .16f * roll(), Streak + (seed >> 9 & 1), 1.7f,
                      atan2f(fast.z, fast.x) * RAD2DEG);
        }
        if (now(1.3f) || now(1.8f) || now(2.2f))
            soiled(.35f), zombie.soak(z, neck, .5f, .6f);
        if (now(2.45f))
            burst(head, fast * .12f, 120, 2.2f, .8f), zombie.loses = {::Head, r.eyes, 7, 130};
        swung = head;
        break;
    }
    default: {
        const V out = ahead * -1.f;
        const float rip = finishOf(Disembowel).kill;
        auto thighs = [&](float amount) {
            for (int j : {0, 1})
                zombie.soak(z, placeOf(zombie, z, Thigh + 5 * j, flip(r.knee, j)), .42f, amount);
        };
        if (now(.40f)) {
            burst(belly, out + up * .35f, 130, 2.8f, .7f), burst(belly, ahead * .5f + up * .2f, 60, 2.4f, .6f);
            burst(head, out * .6f + up * .1f, 40, 2, .5f); // Out of the mouth.
            zombie.soak(z, belly, .24f, 1);
            player.soak(p, handOf(player, p, 0), .34f, 1);
            pool(belly.x - ahead.x * .1f, belly.z - ahead.z * .1f, .10f, .8f);
        }
        burst(belly, out * .5f + up * -.1f, flow(.40f, rip, 240), 1.5f, .6f);
        for (float at : {.60f, .76f, .92f, 1.08f})
            if (now(at)) // The fist looks for more, and the other one goes in.
                burst(belly, out + up * .5f + right * (at > .7f && at < 1 ? .8f : -.6f), 60, 2.6f, .5f), zombie.soak(z, belly, .30f, .7f);
        if (now(1.08f))
            player.soak(p, handOf(player, p, 1), .34f, 1);
        const V hands[2] = {handOf(player, p, 0, .07f), handOf(player, p, 1, .07f)};
        if (now(rip)) {
            burst(belly, out + up * .5f, 300, 3.8f, .7f, 1.3f), burst(belly, up * .2f + right, 130, 3, .8f), burst(belly, up * .2f - right, 130, 3, .8f);
            pull(zombie, z, hands[0], hands[1]);
            soiled(1), player.soak(p, placeOf(player, p, Pelvis, {0, .95f, .1f}), .4f, .7f);
            zombie.soak(z, belly, .44f, 1), thighs(.8f);
            zombie.loses = {Spine, {0, r.hip.y + .18f, .12f}, 8, 170};
        }
        if (t > rip - .06f)
            zombie.gutted = std::max(zombie.gutted, smooth((t - rip + .06f) / .12f));
        burst(belly, out * .5f, flow(rip, 2.27f, 460), 1.7f, .55f, 1.1f);
        if (now(1.88f)) // The last tug.
            burst(belly, out + up * .4f, 170, 3.2f, .6f, 1.2f), thighs(.6f);
        if (now(2.28f)) // The kick.
            burst(belly, ahead + up * .6f, 90, 3, .8f), burst(belly, out + up * .5f, 110, 3, .8f), soiled(.4f);
        for (Gut &g : guts)
            if (g.body == &zombie && g.held >= 0) {
                g.hand = hands[g.held];
                burst(g.hand, up * -.2f, flow(rip, 2.9f, 60), .8f, .7f);
                if (!g.torn && t > 2.42f) { // It gives, and what is left whips back.
                    g.torn = true;
                    burst(g.at[0], out + up * .3f, 60, 2.6f, .6f);
                }
                if (t > 2.96f) {
                    g.held = -1;
                    if (p.action == Disembowel)
                        for (int i = 0; i < Gut::count; i++)
                            g.was[i] -= (up * -1.2f + ahead * .5f) * dt;
                }
            }
        for (const Gut &g : guts)
            if (g.body == &zombie && g.torn && now(3.22f))
                burst(g.at[Gut::count / 2], up * .5f, 45, 1.8f, 1), pool(g.at[Gut::count / 2].x, g.at[Gut::count / 2].z, .12f, .5f);
        if (now(1.45f) || now(1.75f) || now(2.1f))
            pool(belly.x + ahead.x * -.12f, belly.z + ahead.z * -.12f, .20f, .85f);
    }
    }
    // The one in the hand goes with it.
    if (move == HeadJob && !heads.empty() && heads.back().held) {
        Head &h = heads.back();
        const Frame &hand = player.bones[LeftHand];
        h.at = handOf(player, p, 0) + hand.rotate(h.inHand);
        h.turn = QuaternionMultiply(toQuaternion(hand), h.grip);
    }
}
void Gore::bleed(Avatar &zombie, const Player &z, float elapsed) {
    for (Gut &g : guts)
        if (g.body == &zombie) {
            if (zombie.loses.left > 0) {
                const Rig &r = zombie.body->rig;
                g.belly = placeOf(zombie, z, Spine, {0, r.hip.y + .17f, .05f});
                g.flesh[0][0] = placeOf(zombie, z, Pelvis, {0, r.hip.y, r.hip.z}), g.flesh[0][1] = placeOf(zombie, z, Spine, {0, r.shoulder.y - .10f, r.shoulder.z});
                for (int j : {0, 1})
                    g.flesh[1 + j][0] = placeOf(zombie, z, Thigh + 5 * j, flip(r.hip, j)), g.flesh[1 + j][1] = placeOf(zombie, z, Thigh + 5 * j, flip(r.knee, j));
            } else // Another one may come in the same place of the list.
                g.body = nullptr;
        }
    Avatar::Loses &l = zombie.loses;
    if (l.left <= 0)
        return;
    l.left -= elapsed;
    const V at = placeOf(zombie, z, l.bone, l.point);
    const float weak = std::min(1.f, l.left / 4);
    burst(at, {0, .25f, 0}, part(l.rate * weak * elapsed * (at.y > .4f ? 1 : .35f)), 1.1f, .9f);
    if (at.y < .45f)
        pool(at.x, at.z, l.rate * .0011f * elapsed, .38f + l.rate * .0030f);
    if (zombie.corpse.steps >= 0 && zombie.corpse.knocks != l.knocks) { // Each time it hits something.
        if (zombie.corpse.knocks > l.knocks && l.splashes++ < 5) {
            const V where = zombie.corpse.knock * z.scale + V{z.x, z.lift, z.z};
            const float hard = std::min(1.f, zombie.corpse.knocked / 6);
            burst(where, {0, .5f, 0}, 20 + int(70 * hard), 1.6f + 2.4f * hard, 1);
            stain(where.x, where.z, .22f + .3f * hard * roll(), Splash + (seed >> 9 & 3), 1, 360 * roll());
        }
        l.knocks = zombie.corpse.knocks;
    }
}
// Who steps on blood leaves it on the floor for a few steps.
void Gore::walk(const Player &p, Feet &feet) {
    auto &[wet, stood] = feet;
    for (int j : {0, 1}) {
        const auto &foot = p.feet[j];
        const bool lands = foot.planted && !stood[j];
        stood[j] = foot.planted;
        if (!lands || p.lift != 0)
            continue;
        const float x = foot.x * p.scale + .04f * sinf(foot.heading), z = foot.z * p.scale + .04f * cosf(foot.heading);
        bool fresh = false;
        for (const Stain &s : stains)
            fresh = fresh || (s.cell != Sole && s.size > .20f && hypotf(s.x - x, s.z - z) < s.size * .36f);
        if (fresh)
            wet[j] = 1;
        else if (wet[j] > .08f)
            stain(x, z, .30f * p.scale, Sole, 1.05f, 90 - foot.heading * RAD2DEG, wet[j] * .8f);
        wet[j] *= .84f;
    }
}
void Gore::step(float elapsed, const World &world) {
    place = &world;
    for (Stain &s : stains)
        s.age += elapsed, s.size += (s.goal - s.size) * std::min(1.f, elapsed * (s.cell == Puddle ? .9f : 12));
    for (Smear &s : smears)
        s.age += elapsed, s.run += (s.size * 1.6f - s.run) * std::min(1.f, elapsed * .5f);
    for (size_t i = 0; i < drops.size();) {
        Drop &d = drops[i];
        const float t = std::min(elapsed, d.left);
        d.at += d.go * t - V{0, .5f * gravity * t * t, 0};
        d.go.y -= gravity * t;
        d.left -= elapsed;
        if (d.left > 0) {
            i++;
            continue;
        }
        const float speed = hypotf(d.go.x, d.go.z);
        if (d.wall) {
            const Fixture &o = world.get(d.wall);
            // Only the two faces that the camera sees.
            const bool alongX = !o.turn;
            const float face = alongX ? o.box.front : o.box.right, from = alongX ? d.at.z : d.at.x;
            if (isWall(o.piece) && !o.turned() && from > face - .06f && d.size > .0036f && d.at.y > .05f) {
                const Smear s{d.wall, alongX, alongX ? d.at.x : face + .006f, d.at.y, alongX ? face + .006f : d.at.z, .06f + d.size * 16 * (.6f + roll()), 0, 0, Splash + int(seed >> 9 & 3)};
                if (smears.size() < smearsMost)
                    smears.push_back(s);
                else
                    smears[oldestSmear] = s, oldestSmear = (oldestSmear + 1) % smearsMost;
            }
        } else { // Slanted, it leaves a streak that points where it was going.
            const bool slanted = speed > 1.8f && speed > -.75f * d.go.y;
            stain(d.at.x, d.at.z, .030f + d.size * (slanted ? 18.f : 19.f) * (.6f + .8f * roll()), slanted ? Streak + int(seed >> 9 & 1) : Splash + int(seed >> 9 & 3),
                  slanted ? 1.5f : 1, slanted ? atan2f(d.go.z, d.go.x) * RAD2DEG : 360 * roll());
        }
        d = drops.back();
        drops.pop_back();
    }
    // Heads and guts, in steps of the same size at any frame rate.
    clock = std::min(clock + elapsed, .1f);
    for (; clock >= dt; clock -= dt) {
        for (Head &h : heads) {
            if (h.drips > 0) {
                h.drips -= dt;
                if (h.at.y > .3f && part(160 * dt))
                    drop(h.at - V{0, .1f, 0}, V{roll() - .5f, 0, roll() - .5f} * .8f, .006f + .010f * roll());
                else if (h.at.y <= .3f && hypotf(h.go.x, h.go.z) < .3f)
                    pool(h.at.x, h.at.z, .05f * dt, .34f);
            }
            if (h.held)
                continue;
            const float around = .105f * h.scale;
            h.go.y -= gravity * dt;
            h.at += h.go * dt;
            float vx = 0, vz = 0;
            const float x = h.at.x, z = h.at.z;
            world.collide(h.at.x, h.at.z, vx, vz, around);
            if (x != h.at.x || z != h.at.z)
                h.go.x *= -.3f, h.go.z *= -.3f;
            if (h.at.y < around) {
                if (h.go.y < -1.2f)
                    burst(h.at, {0, .4f, 0}, 22, 1.8f, 1);
                h.at.y = around, h.go.y *= h.go.y < -.8f ? -.28f : 0;
                h.go.x *= .986f, h.go.z *= .986f;
                const float speed = hypotf(h.go.x, h.go.z); // It rolls, and stops on a side.
                h.spin = speed / around * .8f;
                if (speed > .05f)
                    h.axis = {h.go.z / speed, 0, -h.go.x / speed};
                if (speed > .4f && part(14 * dt))
                    stain(h.at.x, h.at.z, .07f + .06f * roll(), Splash + int(seed >> 9 & 3), 1, 360 * roll());
                if (speed < .10f)
                    h.go.x = h.go.z = h.spin = 0;
            }
            h.turn = QuaternionNormalize(QuaternionMultiply(QuaternionFromAxisAngle(h.axis, h.spin * dt), h.turn));
        }
        for (Gut &g : guts) {
            if (g.asleep)
                continue;
            g.link += (g.whole - g.link) * .035f;
            float fastest = 0;
            for (int i = 0; i < Gut::count; i++) {
                const V go = (g.at[i] - g.was[i]) * (g.at[i].y < g.thick + .004f ? .55f : .985f);
                g.was[i] = g.at[i];
                g.at[i] += go - V{0, gravity * dt * dt, 0};
                fastest = std::max(fastest, Vector3Length(go));
            }
            for (int pass = 0; pass < 10; pass++) {
                if (!g.torn)
                    g.at[0] = g.belly;
                if (g.held >= 0)
                    g.at[Gut::count - 1] = g.hand;
                for (int i = 0; i + 1 < Gut::count; i++) {
                    const V gap = g.at[i + 1] - g.at[i];
                    const float size = std::max(Vector3Length(gap), .0001f);
                    if (size > g.link)
                        g.at[i] += gap * (.5f * (size - g.link) / size), g.at[i + 1] -= gap * (.5f * (size - g.link) / size);
                    else if (i + 2 < Gut::count) { // They do not fold flat.
                        const V two = g.at[i + 2] - g.at[i];
                        if (const float far = std::max(Vector3Length(two), .0001f); far < 1.2f * g.link)
                            g.at[i] += two * (.2f * (far - 1.2f * g.link) / far), g.at[i + 2] -= two * (.2f * (far - 1.2f * g.link) / far);
                    }
                }
                for (V &v : g.at)
                    v.y = std::max(v.y, g.thick);
            }
            for (int i = 0; i < Gut::count; i++) { // The body, walls and furniture stop it.
                V &v = g.at[i];
                for (int k = 0; k < 3 && g.body && !g.torn && i > 1; k++) {
                    const V line = g.flesh[k][1] - g.flesh[k][0];
                    const float along = Vector3DotProduct(v - g.flesh[k][0], line) / std::max(Vector3LengthSqr(line), .0001f);
                    const V out = v - g.flesh[k][0] - line * std::clamp(along, 0.f, 1.f);
                    const float thick = (k ? .075f : .115f) + g.thick * .7f, far = std::max(Vector3Length(out), .0001f);
                    if (far < thick)
                        v += out * (std::min(thick - far, .02f) / far); // Little by little.
                }
                const float x = v.x, z = v.z;
                float vx = 0, vz = 0;
                world.collide(v.x, v.z, vx, vz, g.thick);
                if (v.x != x || v.z != z)
                    g.was[i].x = v.x, g.was[i].z = v.z;
            }
            g.still = fastest < .0004f ? g.still + 1 : 0;
            g.asleep = g.still > 60;
        }
    }
}
void Gore::drawFloor(const Box &shown) const {
    if (!shapes.id)
        return;
    for (const Stain &s : stains) {
        if (s.x < shown.x - 1 || s.x > shown.right + 1 || s.z < shown.z - 1 || s.z > shown.front + 1)
            continue;
        const float w = s.size * 1.4f * s.stretch, h = s.size * 1.4f / (s.cell == Sole ? 2.4f : s.stretch);
        DrawTexturePro(shapes, cellOf(s.cell), {s.x, s.z, w, h}, {w / 2, h / 2}, s.turn, blood(s.age, s.strength));
    }
}
void Gore::drawSmear(const Smear &s) const {
    const Rectangle c = cellOf(s.cell);
    const float w = float(shapes.width), h = float(shapes.height), half = s.size * .7f, low = half + s.run;
    const float u0 = c.x / w, u1 = (c.x + c.width) / w, v0 = c.y / h, v1 = (c.y + c.height) / h, middle = (v0 + v1) / 2;
    const Color tint = blood(s.age);
    rlCheckRenderBatchLimit(8);
    rlSetTexture(shapes.id);
    rlBegin(RL_QUADS);
    rlColor4ub(tint.r, tint.g, tint.b, tint.a);
    auto at = [&](float side, float y, float u, float v) {
        rlTexCoord2f(u, v);
        s.alongX ? rlVertex3f(s.x + side, y, s.z) : rlVertex3f(s.x, y, s.z + side);
    };
    // The splash, and below it a drip as long as it has run.
    at(-half, s.y + half, u0, v0), at(-half, s.y - half, u0, v1), at(half, s.y - half, u1, v1), at(half, s.y + half, u1, v0);
    const float thin = s.size * .07f, um = (u0 + u1) / 2;
    at(-thin, s.y, um - .004f, middle), at(-thin * .6f, std::max(.0f, s.y - low), um - .004f, middle), at(thin * .6f, std::max(.0f, s.y - low), um + .004f, middle), at(thin, s.y, um + .004f, middle);
    rlEnd();
    rlSetTexture(0);
}
void Gore::drawGut(const Gut &g) const {
    constexpr int sides = 8, fine = 3, all = (Gut::count - 1) * fine;
    // It winds a little around its own line, and a curve goes through all of it.
    V way[Gut::count];
    for (int i = 0; i < Gut::count; i++) {
        const V along = Vector3Normalize(g.at[std::min(i + 1, Gut::count - 1)] - g.at[std::max(i - 1, 0)] + V{0, .0001f, 0});
        const V a = Vector3Normalize(Vector3CrossProduct(along, fabsf(along.y) < .9f ? V{0, 1, 0} : V{1, 0, 0})), b = Vector3CrossProduct(along, a);
        way[i] = g.at[i] + (a * cosf(2.1f * i) + b * sinf(2.1f * i)) * (.6f * g.thick);
        way[i].y = std::max(way[i].y, g.thick * .8f);
    }
    auto on = [&](int k) {
        const int i = std::min(k / fine, Gut::count - 2);
        const float t = float(k) / fine - float(i);
        const V p = way[std::max(i - 1, 0)], q = way[i], r = way[i + 1], s = way[std::min(i + 2, Gut::count - 1)];
        return q + ((r - p) + ((p * 2 - q * 5 + r * 4 - s) + (q * 3 - r * 3 + s - p) * t) * t) * (.5f * t);
    };
    V ring[sides], before[sides];
    Color skin[sides], old[sides];
    V a{};
    float across[sides], beside[sides];
    for (int m = 0; m < sides; m++)
        across[m] = cosf(2 * pi * m / sides), beside[m] = sinf(2 * pi * m / sides);
    rlBegin(RL_TRIANGLES);
    for (int k = 0; k <= all; k++) {
        const V middle = on(k), along = Vector3Normalize(on(std::min(k + 1, all)) - on(std::max(k - 1, 0)) + V{0, .0001f, 0});
        // The ring turns as little as it can from the last one, so the tube is never wrung.
        a = a - along * Vector3DotProduct(a, along);
        if (Vector3Length(a) < .1f)
            a = Vector3CrossProduct(along, fabsf(along.y) < .9f ? V{0, 1, 0} : V{1, 0, 0});
        a = Vector3Normalize(a);
        const V b = Vector3CrossProduct(along, a);
        const float end = float(std::min(k + (g.torn ? 0 : 9), all - k)) / fine; // Closed at the ends.
        const float r = g.thick * (.86f + .20f * sinf(.97f * k + g.whole * 90)) * std::min(1.f, .3f + .9f * end);
        for (int m = 0; m < sides; m++) {
            const float t = 2 * pi * m / sides;
            const V n = a * across[m] + b * beside[m];
            ring[m] = middle + n * r;
            const float bloody = std::clamp(.55f + .5f * sinf(.61f * k + 2 * t) + .25f * sinf(1.7f * k + t), 0.f, 1.f);
            const Color c = shaded({(unsigned char)(188 - 78 * bloody), (unsigned char)(82 - 70 * bloody), (unsigned char)(74 - 60 * bloody), 255}, lightOn(n));
            float wet = std::max(0.f, Vector3DotProduct(n, {-.18f, .87f, .46f})); // It shines.
            wet *= wet, wet *= wet, wet = 95 * wet * wet * wet;
            skin[m] = {(unsigned char)std::min(255.f, c.r + wet), (unsigned char)std::min(255.f, c.g + wet * .8f), (unsigned char)std::min(255.f, c.b + wet * .8f), 255};
        }
        if (k) {
            rlCheckRenderBatchLimit(sides * 6);
            auto put = [](const V &v, const Color &c) { rlColor4ub(c.r, c.g, c.b, 255), rlVertex3f(v.x, v.y, v.z); };
            for (int m = 0; m < sides; m++) {
                const int o = (m + 1) % sides;
                put(before[m], old[m]), put(ring[m], skin[m]), put(ring[o], skin[o]);
                put(before[m], old[m]), put(ring[o], skin[o]), put(before[o], old[o]);
            }
        }
        std::copy(ring, ring + sides, before), std::copy(skin, skin + sides, old);
    }
    rlEnd();
}
void Gore::draw(const Camera3D &view) const {
    for (const Head &h : heads) {
        const Frame f = toFrame(h.turn);
        for (int i = 0; i < h.mesh.vertexCount; i++)
            reinterpret_cast<Color *>(h.mesh.colors)[i] = shaded(h.colors[i], lightOn(f.rotate(h.normals[i])));
        UpdateMeshBuffer(h.mesh, 3, h.mesh.colors, h.mesh.vertexCount * int(sizeof(Color)), 0);
        const float s = h.scale;
        DrawMesh(h.mesh, h.material, {f.x.x * s, f.y.x * s, f.z.x * s, h.at.x, f.x.y * s, f.y.y * s, f.z.y * s, h.at.y, f.x.z * s, f.y.z * s, f.z.z * s, h.at.z, 0, 0, 0, 1});
    }
    for (const Gut &g : guts)
        drawGut(g);
    if (drops.empty() || !shapes.id)
        return;
    rlDrawRenderBatchActive();
    rlDisableDepthMask(); // Their soft edges hide nothing.
    const V to = Vector3Normalize(view.target - view.position);
    const Rectangle c = cellOf(Puddle); // Round, and soft at the edge.
    const float w = float(shapes.width), h = float(shapes.height), u0 = c.x / w, u1 = (c.x + c.width) / w, v0 = c.y / h, v1 = (c.y + c.height) / h;
    rlSetTexture(shapes.id);
    rlBegin(RL_QUADS);
    for (const Drop &d : drops) { // Each one as long as its way in a sixtieth of a second.
        const V trail = d.go * .016f;
        const float size = Vector3Length(trail);
        const V along = size > .001f ? trail / size : V{0, 1, 0};
        const V side = Vector3Normalize(Vector3CrossProduct(along, to) + V{.0001f, 0, 0}) * (d.size * 1.25f);
        const V front = d.at + along * (d.size * 1.3f), back = d.at - along * (d.size * 1.3f + size);
        rlCheckRenderBatchLimit(4);
        const unsigned char tone = (unsigned char)(104 + int(d.size * 9000) % 50);
        rlColor4ub(tone, 6, 8, 255);
        rlTexCoord2f(u0, v0), rlVertex3f(front.x + side.x, front.y + side.y, front.z + side.z);
        rlTexCoord2f(u1, v0), rlVertex3f(back.x + side.x, back.y + side.y, back.z + side.z);
        rlTexCoord2f(u1, v1), rlVertex3f(back.x - side.x, back.y - side.y, back.z - side.z);
        rlTexCoord2f(u0, v1), rlVertex3f(front.x - side.x, front.y - side.y, front.z - side.z);
    }
    rlEnd();
    rlSetTexture(0);
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
}
