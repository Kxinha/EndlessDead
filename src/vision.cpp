#include "vision.h"
#include "motion.h"
#include "rlgl.h"
#include <string>
namespace {
constexpr int density = 32;
constexpr auto common = R"GLSL(#version 120
varying vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec4 eye;
uniform vec4 bounds;
uniform sampler2D shadowMap;
uniform float density;
uniform float edgeCos;
uniform float softness;
uniform float remembered;
uniform int passId;
// 0 is hidden and 1 is fully visible. Both ramps stay inside the visible side.
float visibility(vec2 point) {
    vec2 ray = point - eye.xy;
    float len = length(ray);
    float cone = dot(ray, eye.zw) - edgeCos * len;
    float lit = smoothstep(0., 1., texture2D(shadowMap, (point - bounds.xy) / bounds.zw).r);
    // Narrow the ramp near the eyes so no dark spot forms at the feet.
    return lit * smoothstep(0., clamp(.06 * len, .002, softness), cone);
}
)GLSL";
constexpr auto columnShader = R"GLSL(
uniform vec4 projection;
uniform vec3 bubble;     // Centre in projected ground metres and the vertical tilt.
uniform vec2 bubbleSize; // Clear radius and outer radius.
uniform float dim;
uniform vec3 footprint; // Depth, bubble opening and sprite switch.
uniform float cutaway;
uniform vec4 turned; // Cosine, sine and half sizes. Zero size means a straight box.
// Local sprite coordinates in projected ground metres. Open runs from solid 0 to clear 1.
vec4 column(vec2 local, float open) {
    float width = projection.z, height = projection.w, depth = footprint.x;
    float side = min(local.x, width - local.x);
    float bottom = height - local.y;
    float rim = min(side, min(local.y, bottom));
    vec3 color = vec3(107.,117.,119.);
    if (local.x < .086) color = vec3(133.,143.,143.);
    if (width-local.x < .093) color = vec3(75.,84.,86.);
    if (bottom < .29) color = vec3(204.,155.,78.);
    if (bottom < .22) color = vec3(61.,71.,75.);
    if (local.y < depth) {
        color = vec3(169.,179.,179.);
        if (side > .07 && local.y > .11 && local.y < depth-.11)
            color = vec3(143.,154.,155.);
    }
    if (rim < .026 || abs(local.y-depth) < .024) color = vec3(34.,41.,44.);
    float alpha = mix(1., .07 + .2 * (1. - smoothstep(.012,.035,rim)), open);
    vec4 surface = vec4(color/255.,1.);
    if (footprint.z > .5) surface = texture2D(texture0,fragTexCoord);
    return vec4(surface.rgb*dim,alpha*surface.a);
}
// Extruded box at any angle: q is the pixel on the ground, relative to the centre.
vec4 prism(vec2 local, float open) {
    float rise = projection.w - footprint.x;
    vec2 q = local - vec2(projection.z * .5, rise + footprint.x * .5);
    vec2 u = turned.xy, v = vec2(-u.y, u.x), size = turned.zw;
    vec2 p = vec2(dot(q,u), dot(q,v)), up = vec2(u.y, v.y); // Screen-down in object axes.
    vec2 low = size + max(vec2(0.), rise * up) + p, high = size + max(vec2(0.), -rise * up) - p;
    float rim = min(projection.z * .5 - abs(q.x), min(min(low.x,low.y), min(high.x,high.y)));
    float pixel = fwidth(local.x);
    float cover = smoothstep(0., 1.5 * pixel, rim);
    if (footprint.z > .5) {
        vec4 image = texture2D(texture0,fragTexCoord);
        return vec4(image.rgb * dim, image.a * mix(1.,.07,open));
    }
    vec2 lid = size - abs(p + rise * up);
    float top = min(lid.x, lid.y);
    // Height where the pixel meets each front face. The nearer one is drawn.
    vec2 way = vec2(up.x < 0. ? -1. : 1., up.y < 0. ? -1. : 1.);
    vec2 face = (size * way - p) / (way * max(abs(up), vec2(.0001))) ;
    bool first = face.x < face.y;
    float height = first ? face.x : face.y;
    float slope = first ? u.x * way.x : v.x * way.y;
    vec3 color = vec3(104.,113.,115.) * (1. - .28 * slope);
    if (height < .29) color = vec3(204.,155.,78.);
    if (height < .22) color = vec3(61.,71.,75.);
    if (top > 0.) color = top > .09 ? vec3(143.,154.,155.) : vec3(169.,179.,179.);
    float line = max(1. - smoothstep(.02, .02 + pixel, abs(top)), 1. - smoothstep(.026, .026 + pixel, rim));
    color = mix(color, vec3(34.,41.,44.), line);
    float alpha = cover * mix(1., .07 + .2 * (1. - smoothstep(.012,.035,rim)), open);
    return vec4(color / 255. * dim, alpha);
}
void main() {
    vec2 local = fragTexCoord * projection.zw;
    vec2 q = local - vec2(projection.z * .5, projection.w - footprint.x * .5);
    vec2 size = projection.zw * .5;
    size.y = footprint.x * .5;
    if (turned.z > 0.) {
        q = vec2(dot(q, turned.xy), dot(q, vec2(-turned.y, turned.x)));
        size = turned.zw;
    }
    vec2 inside = size - abs(q);
    float base = smoothstep(0., .015, min(inside.x, inside.y));
    vec2 spot = projection.xy + local;
    float away = length((spot - bubble.xy) * vec2(1., bubble.z));
    float open = footprint.y * (1. - smoothstep(bubbleSize.x, bubbleSize.y, away));
    // Away from the bubble, the part above the base also clears where it covers visible floor.
    float apart = 1. - footprint.y * (1. - smoothstep(bubbleSize.y, bubbleSize.y + .8, away));
    float cut = cutaway * apart * (1. - base) * visibility(spot);
    float clear = max(open, cut);
    vec4 color = turned.z > 0. ? prism(local, clear) : column(local, clear);
    // The floor under the base was never seen, so an opened base shows a plate, not black.
    float plate = open * base;
    float alpha = mix(color.a, 1., plate);
    gl_FragColor = vec4(mix(vec3(.2,.23,.24), color.rgb, color.a / max(alpha, .001)), alpha);
}
)GLSL";
constexpr auto mask = R"GLSL(
void main() {
    if (passId == 1) { // Accumulate the best view of each spot with MAX blending.
        vec2 spot = bounds.xy + gl_FragCoord.xy / density;
        // The floor under the body is always known. Walls still block it.
        float open = smoothstep(0., 1., texture2D(shadowMap, (spot - bounds.xy) / bounds.zw).r);
        float under = open * (1. - smoothstep(.36, .46, length(spot - eye.xy)));
        gl_FragColor = vec4(vec3(max(visibility(spot), under)), 1.);
        return;
    }
    // Walls around the region reuse the visibility of the nearest floor.
    vec2 inset = .02 / bounds.zw;
    vec2 uv = clamp(fragTexCoord, inset, 1. - inset);
    float seen = texture2D(texture0, uv).r;
    float light = max(visibility(bounds.xy + uv * bounds.zw), seen * remembered);
    gl_FragColor = vec4(0., 0., 0., 1. - light);
}
)GLSL";
} // namespace
void Vision::init(Box region) {
    area = region;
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
    // Compile the small obstacle pass separately to keep its branches off the full screen.
    shader = LoadShaderFromMemory(nullptr, (std::string(common) + mask).c_str());
    obstacle = LoadShaderFromMemory(nullptr, (std::string(common) + columnShader).c_str());
    bubbleLoc = GetShaderLocation(obstacle, "bubble");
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
    float bounds[] = {area.x, area.z, sx, sz};
    float limit = cosf(halfAngle);
    for (auto program : {shader, obstacle}) {
        SetShaderValue(program, GetShaderLocation(program, "edgeCos"), &limit, SHADER_UNIFORM_FLOAT);
        SetShaderValue(program, GetShaderLocation(program, "softness"), &softness, SHADER_UNIFORM_FLOAT);
        SetShaderValue(program, GetShaderLocation(program, "bounds"), bounds, SHADER_UNIFORM_VEC4);
    }
    setLook(bubbleScale, explored);
    float resolution = density;
    SetShaderValue(shader, GetShaderLocation(shader, "density"), &resolution, SHADER_UNIFORM_FLOAT);
}
// Each silhouette casts a black shape plus a ramp on its lit side, blended with MIN. The
// ramp is smooth geometry, so a coarse mask needs no blur pass and shows no stair steps.
static void castShadows(const World &world, RenderTexture2D target, Box area, float x, float z) {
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
            auto nearDark = at(ramp, inset), nearLit = at(ramp, Vision::softness);
            quad(at(0, inset), nearDark, nearLit, at(0, narrow), true);
            quad(nearDark, at(reach, inset), at(reach, Vision::softness), nearLit, true);
        }
    });
    EndBlendMode();
    EndTextureMode();
}
void Vision::update(const World &world, float x, float z, float angle) {
    if (source != &world || x != oldX || z != oldZ || lastRevision != world.version()) {
        source = &world;
        castShadows(world, shadow, area, x, z);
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
    float size[] = {Bubble::clear * bubble, Bubble::outer * bubble};
    SetShaderValue(obstacle, GetShaderLocation(obstacle, "bubbleSize"), size, SHADER_UNIFORM_VEC2);
    SetShaderValue(shader, GetShaderLocation(shader, "remembered"), &explored, SHADER_UNIFORM_FLOAT);
}
void Vision::setBubble(float tilt, Bubble bubble) {
    float place[] = {bubble.x, bubble.z, tilt};
    SetShaderValue(obstacle, bubbleLoc, place, SHADER_UNIFORM_VEC3);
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
    float cutaway = item.flags & Cutaway ? 1.f : 0.f;
    SetShaderValue(obstacle, cutawayLoc, &cutaway, SHADER_UNIFORM_FLOAT);
    BeginShaderMode(obstacle);
    SetShaderValueTexture(obstacle, objectShadow, shadow.texture);
    auto texture = sprite.id ? sprite : memory.texture;
    DrawTexturePro(texture, {0, 0, float(texture.width), float(texture.height)},
                   {box[0], box[1] * tilt, box[2], box[3] * tilt}, {}, 0, WHITE);
    EndShaderMode();
}
void Vision::close() {
    UnloadShader(shader);
    UnloadShader(obstacle);
    UnloadRenderTexture(shadow);
    UnloadRenderTexture(memory);
}
