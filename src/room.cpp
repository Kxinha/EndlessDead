#include "room.h"
#include "cutaway.h"
#include "icons.h"

#include <cmath>
namespace {
constexpr float tilt = groundTilt;
// Draw between simulation samples, even when display refresh exceeds 120 Hz.
Player sample(const Player &a, const Player &b, float t) {
    Player v = b;
    auto mix = [t](float x, float y) { return x + (y - x) * t; };
    for (auto key : {&Player::x, &Player::z, &Player::time, &Player::move, &Player::run,
                     &Player::travelX, &Player::travelZ, &Player::twist, &Player::lookTurn, &Player::lookDrop, &Player::ready})
        v.*key = mix(a.*key, b.*key);
    v.angle = a.angle + wrap(b.angle - a.angle) * t;
    v.lowerYaw = a.lowerYaw + wrap(b.lowerYaw - a.lowerYaw) * t;
    v.pivotWeight = mix(a.pivotWeight, b.pivotWeight);
    v.phase = a.phase + wrap(b.phase - a.phase) * t;
    v.scale = mix(a.scale, b.scale);
    v.launch = mix(a.launch, b.launch);
    v.limp = mix(a.limp, b.limp);
    for (int i = 0; i < Stances; i++)
        v.posture[i] = mix(a.posture[i], b.posture[i]);
    if (a.action == b.action)
        v.actionTime = mix(a.actionTime, b.actionTime);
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
std::string Room::open(const std::string &scene) {
    World fresh;
    Start entry;
    Items things;
    std::string error = readScene(scene, fresh, entry, &things);
    if (!error.empty())
        return error;
    world = std::move(fresh);
    items = std::move(things);
    carrier = {};
    pressing = usingFixture = usePressed = false;
    loadDecor();
    marked = 0;
    outlined[0] = outlined[1] = 0;
    aroundCount = 0;
    if (vision.shader.id)
        vision.resize(world.limits);
    start(entry.x, entry.z, entry.aim);
    return {};
}
void Room::start(float x, float z, float aim) {
    int level = world.level;
    Simulation::start(x, z, aim);
    if (level != world.level && vision.shader.id)
        vision.changeFloor(world.limits);
    previous = player;
    heldAim = aim;
    heldReach = 0;
    cameraX = previousX = x;
    cameraZ = previousZ = z;
    acc = 0;
}
std::string Room::become(const Character &character) {
    std::string error = cast.dress(avatar, character);
    if (avatar.body) {
        who = character.name;
        player.stats = resolve(character.stats, {});
    }
    return error;
}
void Room::apply(const Options &o) { vision.setLook(o.bubble * .01f, o.explored * .01f); }
// A simple shape per category until the items have their own pictures.
void Room::drawItems(const Box &view, float tilt, Color accent) const {
    static constexpr Color tones[Categories] = {{196, 92, 70, 255}, {214, 222, 222, 255}, {222, 160, 60, 255},
                                                {120, 132, 146, 255}, {170, 60, 56, 255}, {164, 122, 80, 255},
                                                {86, 112, 150, 255}, {92, 116, 78, 255}};
    items.each([&](ItemId id, const Item &item) {
        const Place &p = item.place;
        if (p.kind != Place::Floor || p.x < view.x - 1 || p.x > view.right + 1 || p.z < view.z - 1 || p.z > view.front + 1)
            return;
        const ItemType &t = itemTypes[item.type];
        // Length and a width that gives the right volume for something a few centimetres tall.
        float length = std::max(.12f, t.length * .01f), width = std::clamp(t.litres * .001f / length / .06f, .05f, .42f);
        // The ID picks an angle that never changes while the item lies there.
        float turn = t.wear == NoSlot || slotKind(t.wear) == Shoulder ? float(id % 1024 * 47 % 150) - 75 : 0;
        Vector2 at{p.x, p.z * tilt};
        if (world.house) {
            if (id == marked)
                DrawCircleV(at, length*.55f, Fade(accent,.48f));
            drawIcon(item.type,at.x-length/2,at.y-length/2,length);
            return;
        }
        auto box = [&](float grow, float down, Color c) {
            Rectangle r{at.x, at.y + down, length + grow, (width + grow) * .8f};
            DrawRectanglePro(r, {r.width / 2, r.height / 2}, turn, c);
        };
        box(.05f, .015f, id == marked ? accent : Color{12, 14, 15, 190});
        box(0, 0, tones[t.category]);
        box(-.03f, -.008f, Fade(WHITE, .12f));
    });
}
ObjectId Room::pick(Vector2 screen) const {
    if (!ground.zoom)
        return 0;
    Vector2 at = GetScreenToWorld2D(screen, ground);
    at.y /= tilt;
    ObjectId found = 0;
    float front = -INFINITY;
    world.visit({at.x, at.y, at.x, at.y + world.maxRise()}, [&](ObjectId id, const Fixture &o) {
        if (o.box.overlaps(world.limits) && o.seen && o.piece && at.y >= o.box.z - o.rise &&
            at.y <= o.box.front && o.box.front > front)
            found = id, front = o.box.front;
    });
    return found;
}
void Room::drawOutlines(Color accent) const {
    for (int i = -aroundCount; i < 2; i++) {
        const ObjectId id = i < 0 ? around[-1 - i] : outlined[1 - i];
        if (!id || (i < 0 && (id == outlined[0] || id == outlined[1])))
            continue;
        const Fixture &o = world.get(id);
        Rectangle r{o.box.x, (o.box.z - o.rise) * tilt, o.box.right - o.box.x, (o.box.front - o.box.z + o.rise) * tilt};
        Color color = i == 0 ? WHITE : accent;
        DrawRectangleRec(r, Fade(color, .12f));
        DrawRectangleLinesEx(r, 2.5f / ground.zoom, color);
    }
}
void Room::frame(float elapsed, const Options &options) {
    float w = GetScreenWidth(), h = GetScreenHeight();
    if (w < 1 || h < 1)
        return;
    float wheel = (covered ? 0 : GetMouseWheelMove()) * (options.zoomInvert ? -.0016f : .0016f) * options.zoomSpeed;
    target = std::clamp(target + wheel, .55f, 3.15f);
    auto held = [&](int key) { return !typing && IsKeyDown(key); };
    auto hit = [&](int key) { return !typing && IsKeyPressed(key); };
    int inputX = held(KEY_D) - held(KEY_A), inputZ = held(KEY_S) - held(KEY_W);
    bool sprint = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    if (IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_RIGHT_SHIFT))
        sprinting = !sprinting;
    // Stopping ends a toggled run.
    if (!options.sprintToggle || (!inputX && !inputZ))
        sprinting = false;
    bool ready = !covered && IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    aiming = ready;
    sprint = (options.sprintToggle ? sprinting : sprint) && !ready;
    if (hit(KEY_C))
        crouching = !crouching;
    if (sprint && (inputX || inputZ))
        crouching = false;
    if (hit(KEY_E))
        usePressed = true;
    int action = held(KEY_G) ? Waving : (held(KEY_E) || usePressed) ? PickUp : NoAction;
    // Test key: the next character of the list.
    if (hit(KEY_P))
        for (size_t i = 0; i < cast.characters.size(); i++)
            if (cast.characters[i].name == who) {
                std::string error = become(cast.characters[(i + 1) % cast.characters.size()]);
                if (!error.empty())
                    TraceLog(LOG_WARNING, "%s", error.c_str());
                break;
            }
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
        if (!covered) {
            heldAim = (hypotf(dx, dz) > 10 ? atan2f(dx, dz) : p.angle) * 180 / pi;
            heldReach = hypotf(dx, dz) / scale;
        }
        Command c{float(inputX), float(inputZ), heldAim, sprint, crouching ? Crouching : Standing, action, heldReach,
                  ready};
        if (replay && !replay->next(c))
            replay = nullptr;
        if (record)
            record->add(c);
        int level = world.level;
        usePressed = false;
        step(c);
        if (world.level != level) {
            vision.changeFloor(world.limits);
            previous = player;
            previousX = cameraX = p.x;
            previousZ = cameraZ = p.z;
            heldAim = 0;
            outlined[0] = outlined[1] = 0;
            aroundCount = 0;
        }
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
    Vector3 eyes = avatar.update(p);
    float gaze = p.angle + p.twist;
    vision.update(world, eyes.x, eyes.z, gaze);
    ground = floor;
    BeginMode2D(floor);
    auto rect = [](float a, float b, float width, float depth, Color c) {
        DrawRectangleRec({a, b * tilt, width, depth * tilt}, c);
    };
    // The floor and the walls around it follow the limits of the scene.
    const Box &room = world.limits;
    float wide = room.right - room.x, deep = room.front - room.z;
    Box outside{room.x - .18f, room.z - 1.65f, room.right + .18f, room.front + .16f};
    if (!world.house) {
        rect(outside.x, outside.z, wide + .36f, deep + 1.81f, {30, 36, 39, 255});
        rect(room.x, room.z - 1.5f, wide, 1.5f, {56, 66, 70, 255});
        for (int k = 0; k < wide; k++) {
            float i = room.x + k;
            rect(i, room.z - 1.5f, .021f, 1.5f, {40, 49, 51, 255});
            if (k % 4 == 2) {
                rect(i - .44f, room.z - 1.38f, .88f, .09f, {200, 227, 223, 255});
                rect(i - .48f, room.z - 1.29f, .96f, 1.28f, {166, 222, 220, 17});
            }
        }
        rect(room.x, room.z - .28f, wide, .12f, {177, 118, 62, 255});
        rect(room.x, room.z, wide, deep, {42, 49, 52, 255});
    } else {
        outside = room;
        auto tile = flooring[world.level];
        DrawTexturePro(tile, {0, 0, float(tile.width), float(tile.height)},
                       {room.x, room.z * tilt, wide, deep * tilt}, {}, 0, WHITE);
    }
    int firstX = int(lroundf(room.x / World::tile)), firstZ = int(lroundf(room.z / World::tile));
    int countX = int(lroundf(wide / World::tile)), countZ = int(lroundf(deep / World::tile));
    float extentX = w / (2 * scale), extentZ = h / (2 * scale * tilt);
    Box cameraBox{x - extentX, z - .69f / tilt - extentZ, x + extentX, z - .69f / tilt + extentZ};
    cameraBox.x = std::max(room.x, cameraBox.x);
    cameraBox.right = std::min(room.right - .001f, cameraBox.right);
    if (!world.house)
        for (int tz = int(floorf(cameraBox.z / World::tile));
             tz <= int(floorf(cameraBox.front / World::tile)); tz++)
            for (int tx = int(floorf(cameraBox.x / World::tile));
                 tx <= int(floorf(cameraBox.right / World::tile)); tx++) {
                int tone = world.tileAt(tx, tz);
                if (!tone)
                    continue;
                int i = tx - firstX, j = tz - firstZ;
                float a = tx * World::tile, b = tz * World::tile;
                Color tile = {(unsigned char)tone, (unsigned char)(tone + 10), (unsigned char)(tone + 12),
                              255};
                rect(a, b, .5f - (i % 2) * .012f, .5f - (j % 2) * .012f, tile);
                Color stripe = {193, 153, 83, 255};
                if (i == 1 || i == countX - 2)
                    rect(a + .215f, b, .07f, .5f, stripe);
                if (j == 1 || j == countZ - 2)
                    rect(a, b + .215f, .5f, .07f, stripe);
                if (i % 4 == 0 && j % 4 == 0) {
                    rect(a, b, .14f, .022f, LIGHTGRAY);
                    rect(a, b, .022f, .14f, LIGHTGRAY);
                }
            }
    if (world.house)
        for (int i = 0; i < 5; ++i) {
            float r = .4f - .046f * i;
            DrawCircleV({p.x + .045f, p.z * tilt}, r * .67f, {15, 10, 10, 22});
        }
    drawItems(cameraBox, tilt, accentOf(options)); // Under the darkness, like the floor.
    vision.draw(tilt, outside);
    GroundView view{eyes.x, eyes.z, sinf(gaze), cosf(gaze), cosf(vision.look.sight / 2 * DEG2RAD)};
    visible.ids.clear();
    Box query = cameraBox;
    query.front += world.maxRise();
    world.visit(query, [&](ObjectId id, const Fixture &o) {
        if (o.box.z - (o.piece == Door + 1 ? riseCm(ceilingCm) : o.rise) <= cameraBox.front)
            visible.ids.push_back(id);
    });
    visible.sort(world);
    Bubble bubble(p.x, p.z, tilt, vision.bubbleScale, vision.look, p.scale / bodyScale);
    vision.setBubble(tilt, bubble);
    float ease = 1 - expf(-vision.look.bubbleRate * elapsed);
    for (auto id : visible.ids) {
        auto &o = world.get(id);
        bool lit = view.sees(world, id);
        if (lit)
            world.remember(id);
        world.setOpen(id, o.open + (bubble.covers(o) - o.open) * ease);
        if (o.seen) {
            unsigned visual = o.visual;
            if (o.piece == Door + 1 && !(o.flags & Solid))
                ++visual;
            Fixture surface = o;
            if (o.piece == Door + 1)
                surface.rise = riseCm(ceilingCm); // Include the lintel above the moving leaf.
            vision.drawObject(tilt, surface, lit,
                              visual && visual <= sprites.size() ? sprites[visual - 1] : Texture2D{});
        }
    }
    drawOutlines(accentOf(options));
    EndMode2D();
    float back = cameraBack;
    float center = z - .69f / tilt;
    Camera3D camera = {
        {x, tilt * 30, center + back * 30}, {x, 0, center}, {0, 1, 0}, h / scale, CAMERA_ORTHOGRAPHIC};
    BeginMode3D(camera);
    avatar.draw(p);
    EndMode3D();
}
