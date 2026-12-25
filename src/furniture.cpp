#include "props.h"
#include "paints.h"
#include "room.h"
#include "rlgl.h"
#include <vector>
#if defined(_WIN32) && !defined(_WIN64)
#define APIENTRY_ED __stdcall
#else
#define APIENTRY_ED
#endif

// Walls and furniture are 3D boxes now (src/props.cpp). Only the floors are baked, once per map.
void Room::drop(Decor &d) {
    if (d.job) {
        Jobs::shared().finish(d.job);
        for (Image *im : {&d.baked->floor, &d.baked->paint, &d.baked->light})
            if (im->data)
                UnloadImage(*im);
    }
    for (Texture2D *t : {&d.floor, &d.paint, &d.light})
        if (t->id)
            UnloadTexture(*t);
    d = {};
}
void Room::closeDecor() {
    for (Decor &d : decor)
        drop(d);
    decor.clear();
    vision.paint = vision.basicLight = vision.light = {};
}
// Only the function pointer that raylib already loaded: its header has no setting for this one.
extern "C" void(APIENTRY_ED *glad_glTexParameteri)(unsigned, unsigned, int);
static void lastMipmap(const Texture2D &t, int last) {
    constexpr unsigned texture2D = 0x0DE1, maxLevel = 0x813D;
    rlEnableTexture(t.id);
    glad_glTexParameteri(texture2D, maxLevel, last);
    rlDisableTexture();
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
} // namespace
// Every card of the last twenty years reads the packed floors. Without them, the plain ones.
static bool packs() {
    static const bool yes = [] {
        unsigned internal = 0, format = 0, type = 0;
        rlGetGlTextureFormats(PIXELFORMAT_COMPRESSED_DXT1_RGBA, &internal, &format, &type);
        return internal != 0;
    }();
    return yes;
}
void Room::prepare(int level) {
    Decor &d = decor[level];
    if (d.job || d.floor.id || !world.has(level))
        return;
    // The job gets its own copy of the storey: doors and curtains keep moving in the game meanwhile.
    d.baked = std::make_shared<Baked>();
    auto own = std::make_shared<World>(world.copy(level));
    d.job = Jobs::shared().later([out = d.baked, own, level, tall = world.tower() && packs()] {
        *out = bakeStorey(*own, level, own->house, tall);
    });
}
void Room::show(int level) {
    Decor &d = decor[level];
    prepare(level);
    if (!d.job)
        return;
    Jobs::shared().finish(d.job);
    Baked &b = *d.baked;
    d.floor = LoadTextureFromImage(b.floor);
    if (b.floor.mipmaps == 1)
        GenTextureMipmaps(&d.floor);
    else
        lastMipmap(d.floor, b.floor.mipmaps - 1);
    SetTextureFilter(d.floor, TEXTURE_FILTER_TRILINEAR);
    d.paint = LoadTextureFromImage(b.paint);
    SetTextureFilter(d.paint, TEXTURE_FILTER_POINT);
    SetTextureWrap(d.paint, TEXTURE_WRAP_CLAMP);
    if (b.light.data) {
        auto *base = static_cast<Color *>(b.light.data);
        d.base.assign(base, base + b.light.width * b.light.height);
        d.pixels.resize(d.base.size());
        rooms[level].dirty = true;
        d.light = LoadTextureFromImage(b.light);
        SetTextureFilter(d.light, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(d.light, TEXTURE_WRAP_CLAMP);
        UnloadImage(b.light);
    }
    UnloadImage(b.floor);
    UnloadImage(b.paint);
    d.baked.reset();
    d.job.reset();
}
bool Room::settled() {
    prepare(world.level);
    return Jobs::done(decor[world.level].job);
}
void Room::stream() {
    if (!world.tower())
        return;
    // Where the player is, where the stairs lead and where the lift is going. The one on show cannot wait.
    ++streamed;
    const int around[] = {world.level, lifts.bound(world), world.above(world.level), world.below(world.level)};
    show(world.level);
    bool sent = false; // One storey per frame goes to the card, so none of them is felt.
    for (int n : around) {
        if (n < 0)
            continue;
        Decor &d = decor[n];
        prepare(n);
        d.used = streamed;
        if (d.job && !sent && Jobs::done(d.job))
            show(n), sent = true;
    }
    // Keep a few more: the player often goes back.
    int loaded = 0;
    Decor *oldest = nullptr;
    for (Decor &d : decor)
        if (d.floor.id) {
            ++loaded;
            if (d.used != streamed && (!oldest || d.used < oldest->used))
                oldest = &d;
        }
    if (loaded > 6 && oldest)
        drop(*oldest);
}
// Reuse the baked daylight and buffers. Only a switch or lighting setting change updates the texture.
void Room::updateLights(int level) {
    auto &floor = rooms[level];
    floor.dirty = false;
    auto &data = decor[level];
    auto map = data.light;
    if (!map.id)
        return;
    const Box &b = world.levels[level];
    Jobs::shared().each(map.height, 16, [&](int j) {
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
    });
    UpdateTexture(map, data.pixels.data());
}
void Room::loadDecor() {
    closeDecor();
    if (!cutout.id)
        cutout = LoadShaderFromMemory(nullptr, cutoutShader);
    decor.resize(world.storeys());
    if (!world.tower()) {
        for (int n = 0; n < world.storeys(); ++n)
            prepare(n);
        for (int n = 0; n < world.storeys(); ++n)
            show(n);
    }
    // Which faces of the masonry look outdoors: lawn, paving or no floor in front of them.
    for (int n = 0; n < world.storeys(); ++n) {
        const Box b = world.levels[n];
        if (!world.has(n))
            continue;
        auto outdoor = [&](float x, float z) {
            int tone = world.tileAt(int(floorf(x / World::tile)), int(floorf(z / World::tile)));
            return !tone || outdoors(tone) || !(x > b.x && x < b.right && z > b.z && z < b.front);
        };
        world.visit(b, [&](ObjectId id, const Fixture &o) {
            if (!isMasonry(o.piece))
                return;
            auto m = o.center();
            // Two steps away, so a doormat in front of the door does not count as indoors.
            bool x = outdoor(o.box.right + .2f, m.z) || outdoor(o.box.right + .8f, m.z);
            bool z = outdoor(m.x, o.box.front + .2f) || outdoor(m.x, o.box.front + .8f);
            world.setVisual(id, uint16_t((o.visual & 255) | (x ? OutdoorX : 0) | (z ? OutdoorZ : 0)));
        });
    }
}
