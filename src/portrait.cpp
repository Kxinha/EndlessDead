#include "portrait.h"

namespace {
constexpr int photoW = 384, photoH = 768; // Twice the size on screen, so the edges come out smooth.
uint64_t blend(uint64_t sum, uint64_t value) { return (sum ^ value) * 1099511628211ull; }
} // namespace

void Portrait::refresh(Avatar &avatar, const Simulation &game) {
    if (!avatar.body)
        return;
    if (seenItems != game.items.version()) {
        seenItems = game.items.version();
        seenWorn = 1;
        game.items.each([&](ItemId, const Item &item) {
            if (item.place.kind == Place::Worn && item.place.id == game.carrier.who)
                seenWorn = blend(seenWorn, uint64_t(item.type) << 8 | item.place.slot);
        });
    }
    const Stats &stats = game.player.stats;
    uint64_t now = blend(blend(seenWorn, uint64_t(int64_t(yaw * 500))), uint64_t(stats.height * 1000));
    for (Color c : avatar.palette)
        now = blend(now, uint64_t(ColorToInt(c)));
    if (photo.id && now == shown && body == avatar.body)
        return;
    shown = now, body = avatar.body;
    if (!photo.id) {
        photo = LoadRenderTexture(photoW, photoH);
        SetTextureFilter(photo.texture, TEXTURE_FILTER_BILINEAR);
    }
    const Player still = standing(stats, 0, 0, yaw * RAD2DEG);
    avatar.update(still);
    const float middle = stats.height * .5f;
    BeginTextureMode(photo);
    ClearBackground(BLANK);
    BeginMode3D({{0, middle + 1, 10}, {0, middle, 0}, {0, 1, 0}, stats.height * 1.08f, CAMERA_ORTHOGRAPHIC});
    avatar.draw(still);
    EndMode3D();
    EndTextureMode();
}
void Portrait::turn(float elapsed) {
    const float now = fabsf(spin) < .002f ? spin : spin * std::min(1.f, elapsed * 14);
    yaw += now, spin -= now;
}
void Portrait::draw(Rectangle a) const {
    if (!photo.id)
        return;
    float h = std::min(a.height, a.width * photoH / photoW), w = h * photoW / photoH;
    DrawTexturePro(photo.texture, {0, 0, photoW, -photoH}, {a.x + (a.width - w) / 2, a.y + (a.height - h) / 2, w, h}, {0, 0}, 0, WHITE);
}
void Portrait::close() {
    if (photo.id)
        UnloadRenderTexture(photo);
    photo = {};
}
