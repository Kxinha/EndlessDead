#include "props.h"
#include "paints.h"
#include "room.h"
#include <vector>

// Walls and furniture are 3D boxes now (src/props.cpp). Only the floors are baked, once per map.
void Room::closeDecor() {
    for (auto *tex : {&flooring[0], &flooring[1], &painting[0], &painting[1], &lighting[0], &lighting[1]}) {
        if (tex->id)
            UnloadTexture(*tex);
        *tex = {};
    }
    vision.paint = vision.light = {};
}
void Room::closeImage() {
    if (image.id)
        UnloadRenderTexture(image);
    image = {};
}
namespace {
// Floors write depth and skip their transparent texels: the opening of the stairs.
constexpr const char *cutoutShader = R"(#version 120
varying vec2 fragTexCoord;
varying vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
void main() {
    vec4 c = texture2D(texture0, fragTexCoord) * colDiffuse * fragColor;
    if (c.a < .5)
        discard;
    gl_FragColor = vec4(c.rgb, 1.);
}
)";
// Light of each spot of a floor, for the rich lighting option (shaders/common.glsl), as a colour up to 1.
// Indoors a dim ambient, the daylight that comes through each window and falls off with distance and angle,
// and the warm light of lamps (floor lamps and the lamps on nightstands); walls and tall furniture cast
// their shadows (World::clearSight). Outdoors full daylight. The basement has no windows: a few bulbs.
Image bakeLight(const World &world, int level) {
    constexpr float cell = .2f;
    const Box &r = world.levels[level];
    int w = std::max(1, int(lroundf((r.right - r.x) / cell))), h = std::max(1, int(lroundf((r.front - r.z) / cell)));
    Image map = GenImageColor(w, h, WHITE);
    auto indoor = [&](float x, float z) {
        int tone = world.tileAt(int(floorf(x / World::tile)), int(floorf(z / World::tile)));
        return tone && !outdoors(tone) && x > r.x && x < r.right && z > r.z && z < r.front;
    };
    struct Source {
        float x, z, nx, nz; // Where the light starts, and the way a window faces (zero for lamps).
        float power, reach, falloff;
        Vector3 colour;
    };
    const Vector3 day{1, .97, .9}, lamp{1, .74, .46}, bulb{1, .86, .66};
    std::vector<Source> sources;
    world.visit(r, [&](ObjectId, const Fixture &o) {
        Ground m = o.center();
        if (o.piece == Pane + 1) {
            float nx = o.turn ? 1.f : 0.f, nz = o.turn ? 0.f : 1.f;
            if (!indoor(m.x + nx * .5f, m.z + nz * .5f))
                nx = -nx, nz = -nz;
            if (!indoor(m.x + nx * .5f, m.z + nz * .5f) || indoor(m.x - nx * .5f, m.z - nz * .5f))
                return; // Only windows between outdoors and a room.
            float width = o.turn ? o.box.front - o.box.z : o.box.right - o.box.x;
            sources.push_back({m.x + nx * .15f, m.z + nz * .15f, nx, nz, .55f + .3f * width, 6.5f, 1.7f, day});
        } else if (o.piece == FloorLamp + 1 || o.piece == Nightstand + 1)
            sources.push_back({m.x, m.z, 0, 0, o.piece == FloorLamp + 1 ? .5f : .32f, 4, 1.1f, lamp});
    });
    if (level == 1) // Bulbs on a 3 m grid, where nothing solid stands.
        for (float z = r.z + 1.5f; z < r.front - .5f; z += 3)
            for (float x = r.x + 1.5f; x < r.right - .5f; x += 3) {
                bool free = true;
                world.visit({x - .3f, z - .3f, x + .3f, z + .3f}, [&](ObjectId, const Fixture &o) { free = free && !(o.flags & Solid); });
                if (free)
                    sources.push_back({x, z, 0, 0, .5f, 5, 1.8f, bulb});
            }
    const Vector3 ambient = level ? Vector3{.34f, .34f, .37f} : Vector3{.46f, .48f, .53f};
    auto *texels = static_cast<Color *>(map.data);
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            float x = r.x + (i + .5f) * cell, z = r.z + (j + .5f) * cell;
            if (!indoor(x, z)) {
                texels[j * w + i] = {255, 250, 236, 255};
                continue;
            }
            Vector3 sum = ambient;
            for (const Source &s : sources) {
                float dx = x - s.x, dz = z - s.z, d = hypotf(dx, dz);
                if (d > s.reach)
                    continue;
                float facing = 1;
                if (s.nx || s.nz) { // Brightest straight in front of the window.
                    facing = (dx * s.nx + dz * s.nz) / std::max(d, .01f);
                    if (facing <= 0)
                        continue;
                    facing = .3f + .7f * facing;
                }
                if (!world.clearSight(s.x, s.z, x, z))
                    continue;
                float k = s.power * facing / (1 + d * d / (s.falloff * s.falloff)) * (1 - d / s.reach);
                sum = {sum.x + s.colour.x * k, sum.y + s.colour.y * k, sum.z + s.colour.z * k};
            }
            auto byte = [](float v) { return (unsigned char)lroundf(std::clamp(v, 0.f, 1.f) * 255); };
            texels[j * w + i] = {byte(sum.x), byte(sum.y), byte(sum.z), 255};
        }
    return map;
}
} // namespace
void Room::loadLights() {
    if (!world.house || lighting[0].id)
        return;
    for (int n = 0; n <= int(world.stairs[1] != 0); ++n) {
        Image map = bakeLight(world, n);
        lighting[n] = LoadTextureFromImage(map);
        UnloadImage(map);
        SetTextureFilter(lighting[n], TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(lighting[n], TEXTURE_WRAP_CLAMP);
    }
}
// Marks which faces of the masonry look outdoors: lawn, paving or no floor in front of them.
void Room::loadDecor() {
    closeDecor();
    if (vision.rich)
        loadLights();
    if (!cutout.id)
        cutout = LoadShaderFromMemory(nullptr, cutoutShader);
    for (int n = 0; n <= int(world.stairs[1] != 0); ++n) {
        flooring[n] = makeFloor(world.levels[n]);
        // The paint areas of the scene, one texel per 10 cm. Alpha: the finish, zero where unpainted.
        const Box &r = world.levels[n];
        int w = std::max(1, int(lroundf((r.right - r.x) * 10))), h = std::max(1, int(lroundf((r.front - r.z) * 10)));
        Image map = GenImageColor(w, h, BLANK);
        for (const auto &a : world.paintAreas) {
            const Paint &p = paints[a.paint];
            Color c{(unsigned char)(p.color >> 16), (unsigned char)(p.color >> 8), (unsigned char)p.color, p.material};
            int i0 = std::max(0, int(lroundf((a.area.x - r.x) * 10))), i1 = std::min(w, int(lroundf((a.area.right - r.x) * 10)));
            int j0 = std::max(0, int(lroundf((a.area.z - r.z) * 10))), j1 = std::min(h, int(lroundf((a.area.front - r.z) * 10)));
            for (int j = j0; j < j1; j++)
                for (int i = i0; i < i1; i++)
                    static_cast<Color *>(map.data)[j * w + i] = c;
        }
        painting[n] = LoadTextureFromImage(map);
        UnloadImage(map);
        SetTextureFilter(painting[n], TEXTURE_FILTER_POINT);
        SetTextureWrap(painting[n], TEXTURE_WRAP_CLAMP);
        world.visit(world.levels[n], [&](ObjectId id, const Fixture &o) {
            if (!isWall(o.piece) && o.piece != Jamb + 1 && o.piece != Door + 1 && o.piece != Pane + 1)
                return;
            auto outdoor = [&](float x, float z) {
                int tone = world.tileAt(int(floorf(x / World::tile)), int(floorf(z / World::tile)));
                return !tone || outdoors(tone) || !(x > world.levels[n].x && x < world.levels[n].right &&
                                                                    z > world.levels[n].z && z < world.levels[n].front);
            };
            auto m = o.center();
            // Two steps away, so a doormat in front of the door does not count as indoors.
            bool x = outdoor(o.box.right + .2f, m.z) || outdoor(o.box.right + .8f, m.z);
            bool z = outdoor(m.x, o.box.front + .2f) || outdoor(m.x, o.box.front + .8f);
            world.setVisual(id, uint16_t((o.visual & 255) | (x ? OutdoorX : 0) | (z ? OutdoorZ : 0)));
        });
    }
}
