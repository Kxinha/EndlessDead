#include "vision.h"
#include "motion.h"
#include "rlgl.h"
#include "route.h"
#include <string>
namespace {
constexpr int density = 32;
// The compiler embeds these files. Keep the R"GLSL( wrapper: it makes them valid C++ strings.
constexpr auto common =
#include "shaders/common.glsl"
    ;
constexpr auto columnShader =
#include "shaders/object.glsl"
    ;
constexpr auto mask =
#include "shaders/floor.glsl"
    ;
} // namespace
void Vision::init(Box region) {
    area = region;
    source = nullptr;
    float sx = area.right - area.x, sz = area.front - area.z;
    shadow = LoadRenderTexture(int(sx * density), int(sz * density));
    SetTextureFilter(shadow.texture, TEXTURE_FILTER_BILINEAR);
    memory = LoadRenderTexture(int(sx * density), int(sz * density));
    SetTextureFilter(memory.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(shadow.texture, TEXTURE_WRAP_CLAMP);
    SetTextureWrap(memory.texture, TEXTURE_WRAP_CLAMP);
    BeginTextureMode(memory);
    ClearBackground(BLACK);
    EndTextureMode();
    if (!shader.id)
        loadShaders();
    else
        prepare();
}
// Reads src/shaders from folder, or uses the embedded text. A broken file keeps the last shaders.
bool Vision::loadShaders(const std::string &folder) {
    std::string text[] = {common, mask, columnShader};
    if (!folder.empty()) {
        const char *names[] = {"common", "floor", "object"};
        const std::string head = "R\"GLSL(", tail = ")GLSL\"";
        for (int i = 0; i < 3; i++) {
            if (!readText(folder + "/" + names[i] + ".glsl", text[i]))
                return false;
            size_t from = text[i].find(head), to = text[i].rfind(tail);
            if (from == std::string::npos || to == std::string::npos)
                return false;
            text[i] = text[i].substr(from + head.size(), to - from - head.size());
        }
    }
    // Compile the small obstacle pass separately to keep its branches off the full screen.
    Shader first = LoadShaderFromMemory(nullptr, (text[0] + text[1]).c_str());
    Shader second = LoadShaderFromMemory(nullptr, (text[0] + text[2]).c_str());
    // Raylib returns zero when a shader does not compile and its default one when it does not link.
    auto failed = [](const Shader &s) { return !s.id || s.id == rlGetShaderIdDefault(); };
    if (shader.id && (failed(first) || failed(second))) {
        UnloadShader(first);
        UnloadShader(second);
        return false;
    }
    if (shader.id) {
        UnloadShader(shader);
        UnloadShader(obstacle);
    }
    shader = first;
    obstacle = second;
    bubbleLoc = GetShaderLocation(obstacle, "bubble");
    bubbleSizeLoc = GetShaderLocation(obstacle, "bubbleSize");
    obstacleEye = GetShaderLocation(obstacle, "eye");
    objectShadow = GetShaderLocation(obstacle, "shadowMap");
    cutawayLoc = GetShaderLocation(obstacle, "cutaway");
    eyeLoc = GetShaderLocation(shader, "eye");
    passLoc = GetShaderLocation(shader, "passId");
    projectionLoc = GetShaderLocation(obstacle, "projection");
    dimLoc = GetShaderLocation(obstacle, "dim");
    shadowLoc = GetShaderLocation(shader, "shadowMap");
    turnedLoc = GetShaderLocation(obstacle, "turned");
    depthLoc = GetShaderLocation(obstacle, "footprint");
    prepare();
    return true;
}
// Sends every value that stays the same between frames.
void Vision::prepare() {
    float bounds[] = {area.x, area.z, area.right - area.x, area.front - area.z};
    float limit = cosf(look.sight / 2 * DEG2RAD);
    for (auto program : {shader, obstacle}) {
        SetShaderValue(program, GetShaderLocation(program, "edgeCos"), &limit, SHADER_UNIFORM_FLOAT);
        SetShaderValue(program, GetShaderLocation(program, "softness"), &look.softness, SHADER_UNIFORM_FLOAT);
        SetShaderValue(program, GetShaderLocation(program, "bounds"), bounds, SHADER_UNIFORM_VEC4);
    }
    setLook(bubbleScale, explored);
    float resolution = density;
    SetShaderValue(shader, GetShaderLocation(shader, "density"), &resolution, SHADER_UNIFORM_FLOAT);
    source = nullptr; // Redraw the mask and send the eye again.
}
// Each silhouette casts a black shape plus a ramp on its lit side, blended with MIN. The
// ramp is smooth geometry, so a coarse mask needs no blur pass and shows no stair steps.
static void castShadows(const World &world, RenderTexture2D target, Box area, float x, float z,
                        float softness) {
    const float reach = area.right - area.x + area.front - area.z;
    auto vertex = [&](Vector2 p, bool lit) {
        unsigned char c = lit ? 255 : 0;
        rlColor4ub(c, c, c, 255);
        rlVertex2f((p.x - area.x) * density, (area.front - p.y) * density);
    };
    auto triangle = [&](Vector2 a, Vector2 b, Vector2 c, bool la, bool lb, bool lc) {
        if ((b.x - a.x) * (c.y - a.y) < (b.y - a.y) * (c.x - a.x)) {
            std::swap(b, c);
            std::swap(lb, lc);
        }
        rlBegin(RL_TRIANGLES);
        vertex(a, la);
        vertex(b, lb);
        vertex(c, lc);
        rlEnd();
    };
    auto quad = [&](Vector2 a, Vector2 b, Vector2 c, Vector2 d, bool lit) {
        triangle(a, b, c, false, false, lit);
        triangle(a, c, d, false, lit, lit);
    };
    BeginTextureMode(target);
    ClearBackground(WHITE);
    rlSetBlendFactors(RL_ONE, RL_ONE, RL_MIN);
    BeginBlendMode(BLEND_CUSTOM);
    world.visit(area, [&](ObjectId, const Fixture &o) {
        if (!(o.flags & Opaque))
            return;
        auto b = o.box;
        auto near = o.nearest(x, z);
        if (near.x == x && near.z == z) {
            quad({area.x, area.z}, {area.right, area.z}, {area.right, area.front}, {area.x, area.front},
                 false);
            return;
        }
        Ground ring[4];
        o.corners(ring);
        Vector2 v4[4];
        for (int i = 0; i < 4; i++)
            v4[i] = {ring[i].x, ring[i].z};
        // Keep the mask one texel inside the base, or its steps would show around the object.
        constexpr float hide = 1.f / density;
        auto m = o.center();
        float thin = o.turned() ? std::min(o.halfW, o.halfD) : std::min(b.right - b.x, b.front - b.z) / 2;
        float keep = std::max(0.f, 1 - hide / thin);
        auto core = [&](Vector2 p) { return Vector2{m.x + (p.x - m.x) * keep, m.z + (p.y - m.z) * keep}; };
        quad(core(v4[0]), core(v4[1]), core(v4[2]), core(v4[3]), false);
        // The outermost corners seen from the eye bound the shadow.
        float mx = (b.x + b.right) / 2 - x, mz = (b.z + b.front) / 2 - z;
        float low = INFINITY, high = -INFINITY;
        Vector2 ends[2];
        for (Vector2 c : v4) {
            float u = c.x - x, v = c.y - z;
            float turn = atan2f(mx * v - mz * u, mx * u + mz * v);
            if (turn < low) {
                low = turn;
                ends[0] = c;
            }
            if (turn > high) {
                high = turn;
                ends[1] = c;
            }
        }
        float ux = ends[0].x - x, uz = ends[0].y - z, vx = ends[1].x - x, vz = ends[1].y - z;
        float chord = hypotf(vx - ux, vz - uz);
        float k = 1 + reach * chord / std::max(.001f, fabsf(ux * vz - uz * vx));
        auto away = [&](float u, float v) {
            float t = 1 + hide / std::max(.001f, hypotf(u, v));
            return Vector2{x + u * t, z + v * t};
        };
        quad(away(ux, uz), away(vx, vz), {x + k * vx, z + k * vz}, {x + k * ux, z + k * uz}, false);
        for (int i : {0, 1}) {
            auto c = ends[i];
            float u = c.x - x, v = c.y - z, len = std::max(.001f, hypotf(u, v)), side = i ? 1 : -1;
            u /= len;
            v /= len;
            // Narrow at the corner (just enough to hide mask texels), full softness behind it.
            auto at = [&](float along, float out) {
                return Vector2{c.x + u * along - v * side * out, c.y + v * along + u * side * out};
            };
            constexpr float inset = -.01f, ramp = 1.5f, narrow = .045f;
            auto nearDark = at(ramp, inset), nearLit = at(ramp, softness);
            quad(at(0, inset), nearDark, nearLit, at(0, narrow), true);
            quad(nearDark, at(reach, inset), at(reach, softness), nearLit, true);
        }
    });
    EndBlendMode();
    EndTextureMode();
}
void Vision::update(const World &world, float x, float z, float angle) {
    if (source != &world || x != oldX || z != oldZ || lastRevision != world.version()) {
        source = &world;
        castShadows(world, shadow, area, x, z, look.softness);
        lastRevision = world.version();
    } else if (angle == oldAngle)
        return;
    oldX = x;
    oldZ = z;
    oldAngle = angle;
    float eye[] = {x, z, sinf(angle), cosf(angle)};
    SetShaderValue(shader, eyeLoc, eye, SHADER_UNIFORM_VEC4);
    SetShaderValue(obstacle, obstacleEye, eye, SHADER_UNIFORM_VEC4);
    int passId = 1;
    SetShaderValue(shader, passLoc, &passId, SHADER_UNIFORM_INT);
    BeginTextureMode(memory);
    rlSetBlendFactors(RL_ONE, RL_ONE, RL_MAX);
    BeginBlendMode(BLEND_CUSTOM);
    BeginShaderMode(shader);
    SetShaderValueTexture(shader, shadowLoc, shadow.texture);
    DrawRectangle(0, 0, memory.texture.width, memory.texture.height, WHITE);
    EndShaderMode();
    EndBlendMode();
    EndTextureMode();
    passId = 0;
    SetShaderValue(shader, passLoc, &passId, SHADER_UNIFORM_INT);
}
void Vision::draw(float tilt, Box cover) const {
    Rectangle part = {(cover.x - area.x) * density, (cover.z - area.z) * density,
                      (cover.right - cover.x) * density, (cover.front - cover.z) * density};
    BeginShaderMode(shader);
    SetShaderValueTexture(shader, shadowLoc, shadow.texture);
    DrawTexturePro(memory.texture, part,
                   {cover.x, cover.z * tilt, cover.right - cover.x, (cover.front - cover.z) * tilt}, {},
                   0, WHITE);
    EndShaderMode();
}
void Vision::setLook(float bubble, float light) {
    bubbleScale = bubble;
    explored = light;
    SetShaderValue(shader, GetShaderLocation(shader, "remembered"), &explored, SHADER_UNIFORM_FLOAT);
}
void Vision::setBubble(float tilt, Bubble bubble) {
    float place[] = {bubble.x, bubble.z, tilt};
    SetShaderValue(obstacle, bubbleLoc, place, SHADER_UNIFORM_VEC3);
    float size[] = {bubble.reach, bubble.outer};
    SetShaderValue(obstacle, bubbleSizeLoc, size, SHADER_UNIFORM_VEC2);
}
void Vision::drawObject(float tilt, const Fixture &item, bool inView, Texture2D sprite) const {
    // A single quad limits the extra fragment work to the projected obstacle.
    auto b = item.box;
    float box[] = {b.x, b.z - item.rise, b.right - b.x, b.front - b.z + item.rise};
    float foot[] = {b.front - b.z, item.open, sprite.id ? 1.f : 0.f};
    SetShaderValue(obstacle, depthLoc, foot, SHADER_UNIFORM_VEC3);
    float shape[] = {item.c, item.s, item.halfW, item.halfD};
    SetShaderValue(obstacle, turnedLoc, shape, SHADER_UNIFORM_VEC4);
    float dim = inView ? 1.f : explored;
    SetShaderValue(obstacle, projectionLoc, box, SHADER_UNIFORM_VEC4);
    SetShaderValue(obstacle, dimLoc, &dim, SHADER_UNIFORM_FLOAT);
    // Glass is already transparent. Keep the thin frame legible, without weakening the player bubble.
    float cutaway = item.flags & Glass ? .52f : item.flags & Cutaway ? 1.f : 0.f;
    SetShaderValue(obstacle, cutawayLoc, &cutaway, SHADER_UNIFORM_FLOAT);
    BeginShaderMode(obstacle);
    SetShaderValueTexture(obstacle, objectShadow, shadow.texture);
    auto texture = sprite.id ? sprite : memory.texture;
    DrawTexturePro(texture, {0, 0, float(texture.width), float(texture.height)},
                   {box[0], box[1] * tilt, box[2], box[3] * tilt}, {}, 0, WHITE);
    EndShaderMode();
}
void Vision::changeFloor(Box region) {
    std::swap(memory, otherMemory);
    UnloadRenderTexture(shadow);
    if (!memory.id) {
        init(region);
        return;
    }
    area = region;
    shadow = LoadRenderTexture(memory.texture.width, memory.texture.height);
    SetTextureFilter(shadow.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(shadow.texture, TEXTURE_WRAP_CLAMP);
    prepare();
}
void Vision::resize(Box region) {
    if (otherMemory.id)
        UnloadRenderTexture(otherMemory);
    otherMemory = {};
    UnloadRenderTexture(shadow);
    UnloadRenderTexture(memory);
    init(region);
}
void Vision::close() {
    if (otherMemory.id)
        UnloadRenderTexture(otherMemory);
    UnloadShader(shader);
    UnloadShader(obstacle);
    UnloadRenderTexture(shadow);
    UnloadRenderTexture(memory);
}
