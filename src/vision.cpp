#include "vision.h"
#include "build.h"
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
constexpr auto solidShader =
#include "shaders/solid.glsl"
    ;
constexpr auto mask =
#include "shaders/floor.glsl"
    ;
constexpr auto solidVertex =
#include "shaders/vertex.glsl"
    ;
constexpr auto postShader =
#include "shaders/post.glsl"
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
    std::string text[] = {common, mask, solidShader, solidVertex, postShader};
    if (!folder.empty()) {
        const char *names[] = {"common", "floor", "solid", "vertex", "post"};
        const std::string head = "R\"GLSL(", tail = ")GLSL\"";
        for (int i = 0; i < 5; i++) {
            if (!readText(folder + "/" + names[i] + ".glsl", text[i]))
                return false;
            size_t from = text[i].find(head), to = text[i].rfind(tail);
            if (from == std::string::npos || to == std::string::npos)
                return false;
            text[i] = text[i].substr(from + head.size(), to - from - head.size());
        }
    }
    Shader first = LoadShaderFromMemory(nullptr, (text[0] + text[1]).c_str());
    Shader second = LoadShaderFromMemory(text[3].c_str(), (text[0] + text[2]).c_str());
    Shader third = LoadShaderFromMemory(nullptr, text[4].c_str());
    // Raylib returns zero when a shader does not compile and its default one when it does not link.
    auto failed = [](const Shader &s) { return !s.id || s.id == rlGetShaderIdDefault(); };
    if (shader.id && (failed(first) || failed(second) || failed(third))) {
        UnloadShader(first);
        UnloadShader(second);
        UnloadShader(third);
        return false;
    }
    if (shader.id) {
        UnloadShader(shader);
        UnloadShader(solid);
        if (post.id)
            UnloadShader(post);
    }
    shader = first;
    solid = second;
    post = failed(third) ? Shader{} : third; // Without it the rich lighting keeps only its light map.
    texelLoc = post.id ? GetShaderLocation(post, "texel") : -1;
    lightLoc[0] = GetShaderLocation(shader, "lightMap");
    lightLoc[1] = GetShaderLocation(solid, "lightMap");
    richLoc[0] = GetShaderLocation(shader, "rich");
    richLoc[1] = GetShaderLocation(solid, "rich");
    solidEye = GetShaderLocation(solid, "eye");
    solidShadow = GetShaderLocation(solid, "shadowMap");
    opacityLoc = GetShaderLocation(solid, "opacity");
    detailLoc[0] = GetShaderLocation(solid, "detailA");
    detailLoc[1] = GetShaderLocation(solid, "detailB");
    paintLoc = GetShaderLocation(solid, "paintMap");
    if (!unpainted.id) {
        Image none = GenImageColor(1, 1, BLANK);
        unpainted = LoadTextureFromImage(none);
        UnloadImage(none);
        none = GenImageColor(1, 1, WHITE);
        white = LoadTextureFromImage(none);
        UnloadImage(none);
    }
    if (!detail[0].id) // Grey detail of the materials (src/props.h). Missing files: plain colours.
        for (int i = 0; i < 2; i++) {
            Image image = LoadImage(i ? "assets/detail_b.png" : "assets/detail_a.png");
            if (!image.data)
                image = GenImageColor(4, 4, {128, 128, 128, 128});
            detail[i] = LoadTextureFromImage(image);
            UnloadImage(image);
            GenTextureMipmaps(&detail[i]);
            SetTextureFilter(detail[i], TEXTURE_FILTER_TRILINEAR);
            SetTextureWrap(detail[i], TEXTURE_WRAP_REPEAT);
        }
    eyeLoc = GetShaderLocation(shader, "eye");
    passLoc = GetShaderLocation(shader, "passId");
    shadowLoc = GetShaderLocation(shader, "shadowMap");
    prepare();
    return true;
}
// Sends every value that stays the same between frames.
void Vision::prepare() {
    float bounds[] = {area.x, area.z, area.right - area.x, area.front - area.z};
    float limit = cosf(look.sight / 2 * DEG2RAD);
    for (auto program : {shader, solid}) {
        SetShaderValue(program, GetShaderLocation(program, "edgeCos"), &limit, SHADER_UNIFORM_FLOAT);
        SetShaderValue(program, GetShaderLocation(program, "softness"), &look.softness, SHADER_UNIFORM_FLOAT);
        SetShaderValue(program, GetShaderLocation(program, "bounds"), bounds, SHADER_UNIFORM_VEC4);
    }
    setLook(bubbleScale, explored);
    setRich(rich > 0);
    float resolution = density;
    SetShaderValue(shader, GetShaderLocation(shader, "density"), &resolution, SHADER_UNIFORM_FLOAT);
    source = nullptr; // Redraw the mask and send the eye again.
}
// Each silhouette casts a black shape plus a ramp on its lit side, blended with MIN. The
// ramp is smooth geometry, so a coarse mask needs no blur pass and shows no stair steps.
static void castShadows(const World &world, RenderTexture2D target, Box area, float x, float z,
                        float softness) {
    const float reach = area.right - area.x + area.front - area.z;
    bool wall = false; // Green keeps only the shadows of walls: furniture does not shade them.
    auto vertex = [&](Vector2 p, bool lit) {
        unsigned char c = lit ? 255 : 0;
        rlColor4ub(c, wall ? c : 255, c, 255);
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
        wall = shadesWalls(o.piece); // Columns, walls, jambs, doors and closed curtains.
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
    // A zero gaze marks the inspection room. Compare surfaces without shadows or exploration fog.
    if (world.showroom) {
        float eye[] = {x, z, 0, 0};
        SetShaderValue(shader, eyeLoc, eye, SHADER_UNIFORM_VEC4);
        SetShaderValue(solid, solidEye, eye, SHADER_UNIFORM_VEC4);
        return;
    }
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
    SetShaderValue(solid, solidEye, eye, SHADER_UNIFORM_VEC4);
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
void Vision::remember(Box place) {
    BeginTextureMode(memory);
    rlSetBlendFactors(RL_ONE, RL_ONE, RL_MAX);
    BeginBlendMode(BLEND_CUSTOM);
    DrawRectangleRec({(place.x - area.x) * density, (area.front - place.front) * density,
                      (place.right - place.x) * density, (place.front - place.z) * density}, WHITE);
    EndBlendMode();
    EndTextureMode();
}
void Vision::draw(Box cover) const {
    Rectangle part = {(cover.x - area.x) * density, (cover.z - area.z) * density,
                      (cover.right - cover.x) * density, (cover.front - cover.z) * density};
    BeginBlendMode(BLEND_MULTIPLIED); // Light times the floor under it (shaders/floor.glsl).
    BeginShaderMode(shader);
    SetShaderValueTexture(shader, shadowLoc, shadow.texture);
    SetShaderValueTexture(shader, lightLoc[0], activeLight());
    DrawTexturePro(memory.texture, part, {cover.x, cover.z, cover.right - cover.x, cover.front - cover.z}, {}, 0,
                   WHITE);
    EndShaderMode();
    EndBlendMode();
}
void Vision::setRich(bool on) {
    rich = on;
    for (int i : {0, 1})
        SetShaderValue(i ? solid : shader, richLoc[i], &rich, SHADER_UNIFORM_FLOAT);
}
void Vision::setLook(float bubble, float light) {
    bubbleScale = bubble;
    explored = light;
    for (auto program : {shader, solid})
        SetShaderValue(program, GetShaderLocation(program, "remembered"), &explored, SHADER_UNIFORM_FLOAT);
}
void Vision::bindSolids(float opacity) const {
    SetShaderValue(solid, opacityLoc, &opacity, SHADER_UNIFORM_FLOAT);
    const struct {
        int place;
        unsigned texture;
    } units[] = {{solid.locs[SHADER_LOC_MAP_DIFFUSE], memory.texture.id}, {solidShadow, shadow.texture.id},
                 {detailLoc[0], detail[0].id}, {detailLoc[1], detail[1].id},
                 {paintLoc, paint.id ? paint.id : unpainted.id}, {lightLoc[1], activeLight().id}};
    for (int unit = 5; unit >= 0; --unit) { // Leaves the first unit active, as Raylib expects.
        SetShaderValue(solid, units[unit].place, &unit, SHADER_UNIFORM_INT);
        rlActiveTextureSlot(unit);
        rlEnableTexture(units[unit].texture);
    }
    rlEnableShader(solid.id);
}
void Vision::releaseSolids() const {
    for (int unit = 5; unit >= 0; --unit) {
        rlActiveTextureSlot(unit);
        rlDisableTexture();
    }
    rlDisableShader();
}
void Vision::changeFloor(int to, Box region) {
    if (to == floor)
        return;
    if (int(kept.size()) <= std::max(to, floor))
        kept.resize(std::max(to, floor) + 1);
    kept[floor].memory = memory;
    kept[floor].shadow = shadow;
    kept[floor].left = ++changes;
    memory = kept[to].memory;
    shadow = kept[to].shadow;
    const auto packed = std::move(kept[to].packed);
    kept[to] = {};
    floor = to;
    if (!memory.id) {
        tidy();
        init(region);
        if (packed.size() > 2) {
            std::vector<Color> pixels;
            pixels.reserve(memory.texture.width * memory.texture.height);
            for (size_t i = 0; i + 2 < packed.size(); i += 3)
                pixels.insert(pixels.end(), packed[i + 2] + 1, Color{packed[i], packed[i + 1], 0, 255});
            if (int(pixels.size()) == memory.texture.width * memory.texture.height)
                UpdateTexture(memory.texture, pixels.data());
        }
        return;
    }
    area = region;
    // Reuse both targets on the way back. prepare() forces a fresh silhouette mask.
    prepare();
}
// Packs the floors left longest ago while the ones out of view take too much of the card.
void Vision::tidy() {
    for (;;) {
        int total = 0;
        Kept *oldest = nullptr;
        for (Kept &k : kept)
            if (k.memory.id) {
                total += 2 * k.memory.texture.width * k.memory.texture.height;
                if (!oldest || k.left < oldest->left)
                    oldest = &k;
            }
        if (total <= room || !oldest)
            return;
        Image im = LoadImageFromTexture(oldest->memory.texture);
        const auto *texels = static_cast<const Color *>(im.data);
        for (int i = 0, n = im.width * im.height; i < n;) {
            int run = 1;
            while (run < 256 && i + run < n && texels[i + run].r == texels[i].r && texels[i + run].g == texels[i].g)
                ++run;
            oldest->packed.push_back(texels[i].r);
            oldest->packed.push_back(texels[i].g);
            oldest->packed.push_back((unsigned char)(run - 1));
            i += run;
        }
        UnloadImage(im);
        UnloadRenderTexture(oldest->memory);
        UnloadRenderTexture(oldest->shadow);
        oldest->memory = oldest->shadow = {};
    }
}
void Vision::forget() {
    for (auto &k : kept)
        if (k.memory.id) {
            UnloadRenderTexture(k.memory);
            UnloadRenderTexture(k.shadow);
        }
    kept.clear();
}
void Vision::resize(Box region) {
    forget();
    floor = Street;
    UnloadRenderTexture(shadow);
    UnloadRenderTexture(memory);
    init(region);
}
void Vision::close() {
    for (auto *t : {&detail[0], &detail[1], &unpainted, &white})
        if (t->id)
            UnloadTexture(*t), *t = {};
    forget();
    UnloadShader(shader);
    UnloadShader(solid);
    if (post.id)
        UnloadShader(post);
    UnloadRenderTexture(shadow);
    UnloadRenderTexture(memory);
}
