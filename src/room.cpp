#include "room.h"
#include "build.h"
#include "cutaway.h"

#include <cmath>
namespace {
// Draw between simulation samples, even when display refresh exceeds 120 Hz.
Player sample(const Player &a, const Player &b, float t) {
    Player v = b;
    auto mix = [t](float x, float y) { return x + (y - x) * t; };
    for (auto key : {&Player::x, &Player::z, &Player::time, &Player::move, &Player::run,
                     &Player::travelX, &Player::travelZ, &Player::twist})
        v.*key = mix(a.*key, b.*key);
    v.angle = a.angle + wrap(b.angle - a.angle) * t;
    v.lowerYaw = a.lowerYaw + wrap(b.lowerYaw - a.lowerYaw) * t;
    v.pivotWeight = mix(a.pivotWeight, b.pivotWeight);
    v.phase = a.phase + wrap(b.phase - a.phase) * t;
    v.launch = mix(a.launch, b.launch);
    v.leanX = mix(a.leanX, b.leanX);
    v.leanZ = mix(a.leanZ, b.leanZ);
    for (int i = 0; i < 2; i++) {
        auto &u = a.feet[i], &w = b.feet[i];
        for (auto key : {&StepFoot::x, &StepFoot::z, &StepFoot::lift, &StepFoot::pitch})
            v.feet[i].*key = mix(u.*key, w.*key);
        v.feet[i].heading = u.heading + wrap(w.heading - u.heading) * t;
    }
    return v;
}
} // namespace
Room::Room() {
    world.limits = {-10, -8, 10, 8};
    for (int j = 0; j < 32; j++)
        for (int i = 0; i < 40; i++)
            world.setTile(i - 20, j - 16, 84 + (i / 2 * 13 + j / 2 * 57 + i / 2 * j / 2 * 7) % 8);
    place(world, Column, -50, -50);
    start(-3.5f, 0, 90);
}
void Room::start(float x, float z, float aim) {
    player = {};
    player.x = x;
    player.z = z;
    player.angle = player.lowerYaw = player.lastAngle = wrap(aim * pi / 180);
    for (int i : {0, 1}) {
        auto &foot = player.feet[i];
        float side = i ? .098f : -.098f;
        foot.x = x / bodyScale + side * cosf(player.angle);
        foot.z = z / bodyScale - side * sinf(player.angle);
        foot.heading = player.angle;
    }
    previous = player;
    cameraX = previousX = x;
    cameraZ = previousZ = z;
    acc = 0;
}
void Room::apply(const Options &o) { vision.setLook(o.bubble * .01f, o.explored * .01f); }
void Room::frame(float elapsed, const Options &options) {
    float w = GetScreenWidth(), h = GetScreenHeight();
    if (w < 1 || h < 1)
        return;
    constexpr float tilt = .59f;
    float wheel = GetMouseWheelMove() * (options.zoomInvert ? -.0016f : .0016f) * options.zoomSpeed;
    target = std::clamp(target + wheel, .55f, 3.15f);
    int inputX = IsKeyDown(KEY_D) - IsKeyDown(KEY_A), inputZ = IsKeyDown(KEY_S) - IsKeyDown(KEY_W);
    bool sprint = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    if (IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_RIGHT_SHIFT))
        sprinting = !sprinting;
    // Stopping ends a toggled run.
    if (!options.sprintToggle || (!inputX && !inputZ))
        sprinting = false;
    sprint = options.sprintToggle ? sprinting : sprint;
    zoom += (target - zoom) * (1 - expf(-12 * elapsed));
    float scale = h / 7.6f * zoom;

    acc += elapsed;
    while (acc >= dt) {
        auto &p = player;
        previous = p;
        previousX = cameraX;
        previousZ = cameraZ;
        float dx = GetMouseX() - w / 2 - (p.x - cameraX) * scale;
        float dz = (GetMouseY() - h / 2) / tilt - (p.z - cameraZ) * scale;
        float aim = hypotf(dx, dz) > 10 ? atan2f(dx, dz) : p.angle;
        Command c{float(inputX), float(inputZ), aim * 180 / pi, sprint};
        if (replay && !replay->next(c))
            replay = nullptr;
        if (record)
            record->add(c);
        p.step(c.x, c.z, c.aim * pi / 180, c.run, &world);
        // Tighten camera damping at high magnification to keep the full body visible.
        float follow = .088f + .075f * std::max(0.f, zoom - 2);
        follow = std::min(1.f, follow * options.cameraSpeed * .01f);
        cameraX += (p.x - cameraX) * follow;
        cameraZ += (p.z - cameraZ) * follow;
        acc -= dt;
    }
    float alpha = acc / dt;
    float x = previousX + (cameraX - previousX) * alpha, z = previousZ + (cameraZ - previousZ) * alpha;
    Player p = sample(previous, player, alpha);
    // World units are metres. The floor uses the same projection as the 3D pass.
    Camera2D floor = {{w / 2, h / 2 + .69f * scale}, {x, z * tilt}, 0, scale};
    Vector3 eyes = updateAvatar(body, p, skin);
    float gaze = p.angle + p.twist;
    vision.update(world, eyes.x, eyes.z, gaze);
    BeginMode2D(floor);
    auto rect = [](float a, float b, float width, float depth, Color c) {
        DrawRectangleRec({a, b * tilt, width, depth * tilt}, c);
    };
    rect(-10.18f, -9.65f, 20.36f, 17.81f, {30, 36, 39, 255});
    rect(-10, -9.5f, 20, 1.5f, {56, 66, 70, 255});
    for (int i = -10; i < 10; i++) {
        rect(i, -9.5f, .021f, 1.5f, {40, 49, 51, 255});
        if (i % 4 == 0) {
            rect(i - .44f, -9.38f, .88f, .09f, {200, 227, 223, 255});
            rect(i - .48f, -9.29f, .96f, 1.28f, {166, 222, 220, 17});
        }
    }
    rect(-10, -8.28f, 20, .12f, {177, 118, 62, 255});
    rect(-10, -8, 20, 16, {42, 49, 52, 255});
    float extentX = w / (2 * scale), extentZ = h / (2 * scale * tilt);
    Box cameraBox{x - extentX, z - .69f / tilt - extentZ, x + extentX, z - .69f / tilt + extentZ};
    for (int tz = int(floorf(cameraBox.z / World::tile));
         tz <= int(floorf(cameraBox.front / World::tile)); tz++)
        for (int tx = int(floorf(cameraBox.x / World::tile));
             tx <= int(floorf(cameraBox.right / World::tile)); tx++) {
            int tone = world.tileAt(tx, tz);
            if (!tone)
                continue;
            int i = tx + 20, j = tz + 16;
            float a = tx * World::tile, b = tz * World::tile;
            Color tile = {(unsigned char)tone, (unsigned char)(tone + 10), (unsigned char)(tone + 12),
                          255};
            rect(a, b, .5f - (i % 2) * .012f, .5f - (j % 2) * .012f, tile);
            Color stripe = {193, 153, 83, 255};
            if (i == 1 || i == 38)
                rect(a + .215f, b, .07f, .5f, stripe);
            if (j == 1 || j == 30)
                rect(a, b + .215f, .5f, .07f, stripe);
            if (i % 4 == 0 && j % 4 == 0) {
                rect(a, b, .14f, .022f, LIGHTGRAY);
                rect(a, b, .022f, .14f, LIGHTGRAY);
            }
        }
    vision.draw(tilt, {-10.18f, -9.65f, 10.18f, 8.16f});
    GroundView view{eyes.x, eyes.z, sinf(gaze), cosf(gaze)};
    visible.ids.clear();
    Box query = cameraBox;
    query.front += world.maxRise();
    world.visit(query, [&](ObjectId id, const Fixture &o) {
        if (o.box.z - o.rise <= cameraBox.front)
            visible.ids.push_back(id);
    });
    visible.sort(world);
    Bubble bubble(p.x, p.z, tilt, vision.bubbleScale);
    vision.setBubble(tilt, bubble);
    float ease = 1 - expf(-Bubble::rate * elapsed);
    for (auto id : visible.ids) {
        auto &o = world.get(id);
        bool lit = view.sees(world, id);
        if (lit)
            world.remember(id);
        world.setOpen(id, o.open + (bubble.covers(o) - o.open) * ease);
        if (o.seen)
            vision.drawObject(tilt, o, lit,
                              o.visual && o.visual <= sprites.size() ? sprites[o.visual - 1]
                                                                     : Texture2D{});
    }
    EndMode2D();
    float back = sqrtf(1 - tilt * tilt);
    float center = z - .69f / tilt;
    Camera3D camera = {
        {x, tilt * 30, center + back * 30}, {x, 0, center}, {0, 1, 0}, h / scale, CAMERA_ORTHOGRAPHIC};
    BeginMode3D(camera);
    drawAvatar(body, p);
    EndMode3D();
}
