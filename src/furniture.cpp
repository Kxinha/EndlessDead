#include "props.h"
#include "paints.h"
#include "room.h"
#include <vector>

// Walls and furniture are 3D boxes now (src/props.cpp). Only the floors are baked, once per map.
void Room::closeDecor() {
    for (auto *set : {flooring, painting, lighting})
        for (int n = 0; n < storeys; ++n) {
            if (set[n].id)
                UnloadTexture(set[n]);
            set[n] = {};
        }
    vision.paint = vision.basicLight = vision.light = {};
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
// their shadows (World::clearSight). Outdoors full daylight. Switched ceiling lighting is added separately.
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
    const Vector3 day{1, .97, .9}, lamp{1, .74, .46};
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
    const Vector3 ambient = level == Cellar ? Vector3{.34f, .34f, .37f} : Vector3{.46f, .48f, .53f};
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
    for (int n = 0; n < storeys; ++n) {
        if (!world.has(n))
            continue;
        Image map = bakeLight(world, n);
        auto *base = static_cast<Color *>(map.data);
        lightPixels[n].base.assign(base, base + map.width * map.height);
        lightPixels[n].pixels.resize(map.width * map.height);
        rooms[n].dirty = true;
        lighting[n] = LoadTextureFromImage(map);
        UnloadImage(map);
        SetTextureFilter(lighting[n], TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(lighting[n], TEXTURE_WRAP_CLAMP);
    }
}
// Reuse the baked daylight and buffers. Only a switch or lighting setting change updates the texture.
void Room::updateLights(int level) {
    auto &floor = rooms[level];
    floor.dirty = false;
    auto map = lighting[level];
    if (!map.id)
        return;
    const Box &b = world.levels[level];
    auto &data = lightPixels[level];
    for (int j = 0; j < map.height; ++j)
        for (int i = 0; i < map.width; ++i) {
            int index = j * map.width + i;
            float x = b.x + (i + .5f) * .2f, z = b.z + (j + .5f) * .2f;
            int room = floor.at(x, z);
            Color base = vision.rich ? data.base[index] : WHITE;
            if (room && floor.lamps[room].jamb) {
                const auto &lamp = floor.lamps[room];
                float dx = x - lamp.center.x, dz = z - lamp.center.z;
                float intensity = lamp.on ? .52f + .48f / (1 + (dx * dx + dz * dz) * .18f) : 0;
                if (!vision.rich)
                    base = {175, 180, 190, 255};
                auto channel = [&](int value, int extra) {
                    return (unsigned char)std::min(255, value + int(extra * intensity));
                };
                base = {channel(base.r, 124), channel(base.g, 105), channel(base.b, 79), 255};
                if (world.showroom && lamp.on && !vision.rich)
                    base = WHITE;
            }
            data.pixels[index] = base;
        }
    UpdateTexture(map, data.pixels.data());
}
// Marks which faces of the masonry look outdoors: lawn, paving or no floor in front of them.
void Room::loadDecor() {
    closeDecor();
    loadLights();
    if (!cutout.id)
        cutout = LoadShaderFromMemory(nullptr, cutoutShader);
    for (int n = 0; n < storeys; ++n) {
        if (!world.has(n))
            continue;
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
            if (!isWall(o.piece) && o.piece != Jamb + 1 && o.piece != Door + 1 && o.piece != Pane + 1 &&
                o.piece != Arch + 1)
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
