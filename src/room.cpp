#include "room.h"
#include "between.h"
#include "bubble.h"
#include "cutaway.h"
#include "healthpage.h"
#include "icons.h"
#include "props.h"
#include "rlgl.h"

#include <cmath>
namespace {
// Plain masonry that drops to a stub in the cutaway: walls, the posts beside a door, columns and the lintel
// of an archway.
bool solidWall(int piece) { return isWall(piece) || piece == Jamb + 1 || piece == Column + 1 || piece == Arch + 1; }
}
namespace {
// The camera looks down 30 degrees from the corner at +X +Z, like the classic dimetric view. W moves
// up the screen, towards -X -Z. Orthographic: size on screen does not change with distance.
constexpr float pitch = Vision::pitch, middle = .9f; // Looks at the middle of the body.
// Ground metres along -X and along -Z hidden behind each metre of height.
const float lean = cosf(pitch) / sinf(pitch) * .70710678f;
Camera3D diagonal(float x, float z, float height, float y = 0) {
    float back = 40, c = cosf(pitch) * back * .70710678f, up = sinf(pitch) * back;
    return {{x + c, y + middle + up, z + c}, {x, y + middle, z}, {0, 1, 0}, height, CAMERA_ORTHOGRAPHIC};
}
// Where the mouse points at the height of the middle of the body (camera.target).
Ground aimed(Vector2 mouse, const Camera3D &camera) {
    Ray ray = GetScreenToWorldRay(mouse, camera);
    float t = ray.direction.y < -1e-4f ? (ray.position.y - camera.target.y) / -ray.direction.y : 0;
    return {ray.position.x + ray.direction.x * t, ray.position.z + ray.direction.z * t};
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
    findRooms();
    cuts.prepare(world);
    joints.build(world);
    solids.forget();
    layers.reserve(cuts.states.size() + world.countObjects());
    visible.reserve(world.countObjects());
    items = std::move(things);
    const uint32_t mine = carrier.who; // With friends it stays the same one.
    carrier = {};
    carrier.who = mine, carrier.asks = follows;
    lifts = {};
    text = scene;
    gather();
    loadDecor();
    marked = 0;
    outlined[0] = outlined[1] = 0;
    aroundCount = 0;
    if (vision.shader.id)
        vision.resize(world.limits);
    this->entry = entry;
    const Ground at = beginning({entry.x, entry.z}, me());
    start(at.x, at.z, entry.aim);
    return {};
}
void Room::restart() {
    crouching = sprinting = false;
    if (guests.empty()) {
        health = {}, condition = {}, infection = {};
        gather();
        start(entry.x, entry.z, entry.aim);
        return;
    }
    const Ground at = beginning({entry.x, entry.z}, me());
    revive(at.x, at.z, entry.aim);
    avatar.wash();
    start(at.x, at.z, entry.aim); // The camera too.
}
void Room::gather() {
    raiseDummies();
    closeFigures();
    looks.clear();
    gore.clear();
    feet = {};
    avatar.wash();
    switching = lightPressed = finishPressed = pressing = usePressed = callPressed = false;
}
// Each zombie that comes has the next look of the ones on file, one after the other. The training dummies are all alike.
void Room::dressDead() {
    figures.resize(dummies.size());
    looks.resize(dummies.size());
    for (size_t i = 0; i < dummies.size(); i++) {
        const Dummy &d = dummies[i];
        if (figures[i].body && looks[i] == (d.undead ? d.look : 0))
            continue;
        if (d.undead && !d.look) // Another computer has not said yet who it is.
            continue;
        looks[i] = d.undead ? d.look : 0;
        std::string error;
        if (d.undead) {
            std::vector<const Character *> dead;
            for (const Character &c : cast.characters)
                if (c.group == Character::Undead)
                    dead.push_back(&c);
            error = dead.empty() ? "no zombies in characters.txt" : cast.dress(figures[i], *dead[(looks[i] - 1) % dead.size()]);
            if (!error.empty())
                TraceLog(LOG_WARNING, "%s", error.c_str());
        }
        if (!d.undead || !error.empty()) {
            if (!mannequin.material.maps)
                mannequin.init();
            figures[i].wear(mannequin);
        }
        if (!d.undead)
            for (Color &c : figures[i].palette) // Sackcloth, a little darker where the clothes would be.
                c = ColorLerp(Color{176, 146, 98, 255}, c, .18f);
        figures[i].corpse = {};
    }
}
void Room::closeFigures() {
    for (Avatar &a : figures)
        a.close();
    figures.clear();
}
void Room::bring(Player &body, int storey, ObjectId on) const {
    if (!on || storey == world.level)
        return;
    const Flight f = flightFrom(world, storey, on == world.up[storey]);
    if (f.to != world.level || fabsf(fabsf(body.lift) - flightRise / 2) >= .8f)
        return;
    body.shift(f.moved.x, f.moved.z);
    body.lift += body.lift > 0 ? -flightRise : flightRise;
}
// The blood on a wall goes with it when it is lowered.
void Room::drawSmears() const {
    for (const Gore::Smear &s : gore.smears) {
        const Fixture &o = world.get(s.wall);
        if (!o.piece || !o.seen || !o.box.overlaps(world.limits) || s.wall >= cuts.spans.size())
            continue;
        const auto &span = cuts.spans[s.wall];
        const int i = std::clamp(int((s.alongX ? s.x - o.box.x : s.z - o.box.z) * 2), 0, span.count - 1);
        Fixture part = WallCuts::slice(o, i, i + 1);
        const auto &state = cuts.states[span.first + i];
        part.open = state.frame == cuts.frame ? state.open : 0;
        if (s.y + s.size * .4f < cutHeight(part))
            gore.drawSmear(s);
    }
}
void Room::drawLives(const Options &options) const {
    const float s = canvasScale(options);
    for (const Dummy &d : dummies) {
        const float alpha = std::clamp((3 - d.since) / .5f, 0.f, 1.f);
        if (alpha <= 0 || d.player.daze.dead > .25f)
            continue;
        const Vector2 at = GetWorldToScreen({d.player.x, d.player.lift + 1.95f * (1 - .8f * d.fallen), d.player.z}, view);
        lifeBar({at.x - 50 * s, at.y - 6 * s, 100 * s, 12 * s}, d.health.life, s, alpha);
    }
}
void Room::start(float x, float z, float aim) {
    int level = world.level;
    Simulation::start(x, z, aim);
    if (level != world.level && vision.shader.id)
        vision.changeFloor(world.level, world.limits);
    previous = player;
    heldAim = aim;
    heldReach = 0;
    cameraX = previousX = player.x;
    cameraZ = previousZ = player.z;
    eyeReach = .1f;
    freshView = true;
    peekUntil = 0;
    cameraY = previousY = player.lift;
    acc = 0;
}
std::string Room::become(const Character &character) {
    std::string error = cast.dress(avatar, character);
    if (error.empty()) {
        who = character.name;
        player.stats = resolve(character.stats, {});
    }
    return error;
}
void Room::apply(const Options &o) {
    vision.setLook(o.bubble * .01f, o.explored * .01f);
    if (vision.rich != o.lighting)
        for (auto &floor : rooms)
            floor.dirty = true;
    vision.setRich(o.lighting);
    if (!o.lighting)
        closeImage();
    slide = o.wallSlide;
    seeThrough = 1 - o.seeThrough * .01f;
}
// A simple shape per category until the items have their own pictures. Drawn on the ground plane.
void Room::drawItems(const Box &area, Color accent) const {
    static constexpr Color tones[Categories] = {{196, 92, 70, 255}, {214, 222, 222, 255}, {222, 160, 60, 255},
                                                {120, 132, 146, 255}, {170, 60, 56, 255}, {164, 122, 80, 255},
                                                {86, 112, 150, 255}, {92, 116, 78, 255}};
    items.eachIn(Place::Floor, 0, [&](ItemId id, const Item &item) {
        const Place &p = item.place;
        if (p.kind != Place::Floor || p.x < area.x || p.x > area.right || p.z < area.z || p.z > area.front)
            return;
        const ItemType &t = itemTypes[item.type];
        float length = std::max(.12f, t.length * .01f);
        if (id == marked)
            DrawCircleV({p.x, p.z}, length * .62f, Fade(accent, .55f));
        if (weapons.shows(item.type))
            return;
        if (world.house) {
            drawIcon(item.type, p.x - length / 2, p.z - length / 2, length);
            return;
        }
        // Length and a width that gives the right volume for something a few centimetres tall.
        float width = std::clamp(t.litres * .001f / length / .06f, .05f, .42f);
        // The ID picks an angle that never changes while the item lies there.
        float turn = t.wear == NoSlot || slotKind(t.wear) == Shoulder ? float(id % 1024 * 47 % 150) - 75 : 0;
        auto box = [&](float grow, Color c) {
            Rectangle r{p.x, p.z, length + grow, width + grow};
            DrawRectanglePro(r, {r.width / 2, r.height / 2}, turn, c);
        };
        box(.04f, {12, 14, 15, 190});
        box(0, tones[t.category]);
    });
}
void Room::drawWeapons(const Box &area) const {
    items.eachIn(Place::Floor, 0, [&](ItemId id, const Item &item) {
        const Place &p = item.place;
        if (p.x < area.x - 1 || p.x > area.right + 1 || p.z < area.z - 1 || p.z > area.front + 1)
            return;
        // The ID picks an angle that never changes while the item lies there. On show they lie side by side.
        const float turn = world.showroom ? -90 : float(id % 1024 * 47 % 360);
        if (weaponModel(item.type) >= 0) {
            weapons.drawLying(item.type, p.x, p.z, turn * DEG2RAD);
            return;
        }
        // On show it faces the camera. Of many small things in a pile, a few lie around the first one.
        const float face = world.showroom ? PI / 4 : turn * DEG2RAD, size = itemTypes[item.type].length * .01f;
        weapons.drawStanding(item.type, p.x, p.z, face);
        for (int k = 1; size < .13f && k < std::min<int>(item.count, 6); k++) {
            const float a = face + float(k) * 2.4f, away = size * (.75f + .16f * float(k));
            weapons.drawStanding(item.type, p.x + away * cosf(a), p.z + away * sinf(a), a * 1.7f);
        }
    });
}
// Lowered height of a piece in the cutaway, or its full height.
float Room::cutHeight(const Fixture &o) const {
    if (o.piece == Well + 1 || (o.piece == Rail + 1 && (o.visual & 255) == Well + 1)) {
        // The way up hides the body that is going down beside it.
        const bool here = well >= 0 && o.box.overlaps(world.get(world.wells[world.level][well]).box);
        if (here && sinking)
            return o.piece == Well + 1 ? 0 : 1;
        const float full = flightRise / 2 + 1.1f;
        return here ? full : full + (vision.look.cutStub - full) * o.open;
    }
    if (o.piece == Cabin + 1)
        return 2.3f + (vision.look.cutStub - 2.3f) * o.open;
    if (o.piece == Steps + 1 || (o.piece == Rail + 1 && (o.visual & 255) == Steps + 1)) {
        // A flight going up and its railings rise above their own height. While the character climbs one
        // that goes up towards the camera, the treads ahead would hide the body: they stop a little above it.
        if (flight && flight == world.down[world.level] && stacked(world.get(flight)))
            return 0; // Going down a stacked basement flight, under this one: it would hide the body.
        bool on = flight && flight == world.up[world.level];
        if (on)
            return o.turn == 1 || o.turn == 2 ? std::max(.05f, player.lift + .3f) : flightRise + 1;
        // Under an upper floor it ends at the ceiling. Between the character and the camera it is lowered.
        float full = world.level == Cellar ? flightRise + 1 : ceilingCm * .01f;
        return full + (vision.look.cutStub - full) * o.open;
    }
    float full = o.piece == Door + 1 || o.piece == Pane + 1 || o.piece == Arch + 1 || o.piece == LiftDoor + 1 ? ceilingCm * .01f : o.rise;
    full = modelHeightOf(o, full);
    // Walls keep a low stub that outlines the room. A door leaf would read as a plank on the floor.
    float stub = o.piece == Door + 1 || o.piece == Arch + 1 ? 0 : std::min(full, vision.look.cutStub);
    // Exponential easing never quite reaches its target. Snap the last millimetre
    // so a lowered door leaves no strip and a raised top regains its material.
    float height = full + (stub - full) * o.open;
    return height < stub + .001f ? stub : height > full - .001f ? full : height;
}
ObjectId Room::pick(Vector2 screen) const {
    if (!view.fovy)
        return 0;
    Ray ray = GetScreenToWorldRay(screen, view);
    // The ray falls 1 / tan(pitch) metres along the ground per metre of height.
    float top = std::max(world.maxRise(), ceilingCm * .01f) + middle;
    float t0 = (ray.position.y - top) / -ray.direction.y, t1 = ray.position.y / -ray.direction.y;
    Vector3 a = {ray.position.x + ray.direction.x * t0, 0, ray.position.z + ray.direction.z * t0};
    Vector3 b = {ray.position.x + ray.direction.x * t1, 0, ray.position.z + ray.direction.z * t1};
    ObjectId found = 0;
    float best = INFINITY;
    world.visit({std::min(a.x, b.x), std::min(a.z, b.z), std::max(a.x, b.x), std::max(a.z, b.z)},
                [&](ObjectId id, const Fixture &o) {
                    if (!o.box.overlaps(world.limits) || !o.seen || !o.piece)
                        return;
                    if (isWall(o.piece)) {
                        auto span = cuts.spans[id];
                        for (int i = 0; i < span.count; ++i) {
                            auto part = WallCuts::slice(o, i, i + 1);
                            auto &state = cuts.states[span.first + i];
                            part.open = state.frame == cuts.frame ? state.open : 0;
                            auto b = part.box;
                            auto hit = GetRayCollisionBox(ray, {{b.x, 0, b.z}, {b.right, cutHeight(part), b.front}});
                            if (hit.hit && hit.distance < best)
                                found = id, best = hit.distance;
                        }
                        return;
                    }
                    float h = cutHeight(o);
                    if (o.piece == Door + 1 && (!(o.flags & Solid) || h == 0))
                        return;
                    Ray local = ray;
                    const float low = catalog[o.piece - 1].above * .01f;
                    BoundingBox bounds{{o.box.x, low, o.box.z}, {o.box.right, std::max(.05f, h), o.box.front}};
                    if (o.turned()) {
                        auto p = o.local(ray.position.x, ray.position.z);
                        local.position = {p.x, ray.position.y, p.z};
                        auto d = ray.direction;
                        local.direction = {d.x * o.c + d.z * o.s, d.y, d.z * o.c - d.x * o.s};
                        bounds = {{-o.halfW, 0, -o.halfD}, {o.halfW, h, o.halfD}};
                    }
                    auto hit = GetRayCollisionBox(local, bounds);
                    if (hit.hit && hit.distance < best)
                        found = id, best = hit.distance;
                });
    return found;
}
void Room::drawOutlines(Color accent) const {
    for (int i = -aroundCount; i < 2; i++) {
        const ObjectId id = i < 0 ? around[-1 - i] : outlined[1 - i];
        if (!id || (i < 0 && (id == outlined[0] || id == outlined[1])))
            continue;
        const Fixture &o = world.get(id);
        const float low = o.piece ? catalog[o.piece - 1].above * .01f : 0;
        float h = std::max(.05f, cutHeight(o) - low), w = o.box.right - o.box.x, d = o.box.front - o.box.z;
        Vector3 centre = {(o.box.x + o.box.right) / 2, low + h / 2, (o.box.z + o.box.front) / 2};
        Color color = i == 0 ? WHITE : accent;
        if (o.turned()) {
            rlPushMatrix();
            rlTranslatef(centre.x, 0, centre.z);
            rlRotatef(-atan2f(o.s, o.c) * RAD2DEG, 0, 1, 0);
            centre.x = centre.z = 0;
            w = 2 * o.halfW;
            d = 2 * o.halfD;
        }
        DrawCubeV(centre, {w + .02f, h + .02f, d + .02f}, Fade(color, .14f));
        DrawCubeWiresV(centre, {w + .02f, h + .02f, d + .02f}, color);
        if (o.turned())
            rlPopMatrix();
    }
}
// The simulation goes on by the time that passed, in steps of the same length, and the camera goes after the player.
// Finish: which of the finishing moves the keys ask for.
void Room::advance(float elapsed, const Options &options, Command asked, int finish) {
    const float height = 7.6f / zoom; // Metres from the bottom to the top of the screen.
    acc += elapsed;
    while (acc >= dt) {
        auto &p = player;
        previous = p;
        previousX = cameraX;
        previousZ = cameraZ;
        previousY = cameraY;
        if (!covered) {
            Ground at = aimed(GetMousePosition(), diagonal(cameraX, cameraZ, height, cameraY));
            float dx = at.x - p.x, dz = at.z - p.z;
            heldAim = (hypotf(dx, dz) > .08f ? atan2f(dx, dz) : p.angle) * 180 / pi;
            heldReach = hypotf(dx, dz);
        }
        Command c = asked;
        c.aim = heldAim, c.reach = heldReach, c.light = lightPressed;
        c.lift = liftOrder;
        c.use = asked.use || usePressed;
        c.call = callPressed;
        liftOrder = Lifts::nowhere;
        if (finishPressed)
            c.action = finish;
        lightPressed = finishPressed = false;
        if (replay && !replay->next(c))
            replay = nullptr;
        if (record)
            record->add(c);
        int level = world.level;
        usePressed = callPressed = false;
        if (net)
            net->before(*this);
        step(c);
        if (net)
            net->after(*this);
        gore.walk(player, feet);
        for (size_t n = 0; n < mates.size() && n < guests.size(); n++)
            if (guests[n].here)
                gore.walk(guests[n].player, mates[n].feet);
        if (world.level != level) {
            // The stairs moved the body to the same point of the flight on the other floor: so does the camera.
            vision.changeFloor(world.level, world.limits);
            previous.shift(moved.x, moved.z);
            previous.lift += movedUp;
            previousX += moved.x;
            previousZ += moved.z;
            previousY += movedUp;
            cameraX += moved.x;
            cameraZ += moved.z;
            cameraY += movedUp;
            freshView = true;
            peekUntil = 0;
            outlined[0] = outlined[1] = 0;
            aroundCount = 0;
        }
        // Tighten camera damping at high magnification to keep the full body visible.
        float follow = .088f + .075f * std::max(0.f, zoom - 2);
        follow = std::min(1.f, follow * options.cameraSpeed * .01f);
        cameraX += (p.x - cameraX) * follow;
        cameraZ += (p.z - cameraZ) * follow;
        cameraY += (p.lift - cameraY) * follow;
        acc -= dt;
    }
}
// Nobody at the keys.
void Room::idle(float elapsed, const Options &options) {
    lightPressed = finishPressed = usePressed = callPressed = false;
    covered = true; // The mouse is in the menu.
    advance(elapsed, options, {0, 0, 0, Walking, crouching ? Crouching : Standing}, NoAction);
    spills.clear();
}
void Room::frame(float elapsed, const Options &options) {
    float w = GetScreenWidth(), h = GetScreenHeight();
    if (w < 1 || h < 1)
        return;
    float wheel = (covered ? 0 : GetMouseWheelMove()) * (options.zoomInvert ? -.0016f : .0016f) * options.zoomSpeed;
    target = std::clamp(target + wheel, std::min(target, .55f), 3.15f);
    auto held = [&](int key) { return !typing && IsKeyDown(key); };
    auto hit = [&](int key) { return !typing && IsKeyPressed(key); };
    int keysX = held(KEY_D) - held(KEY_A), keysZ = held(KEY_S) - held(KEY_W);
    // Keys follow the screen: up is -X -Z in the world, right is +X -Z.
    // Keep the same discrete axes as a saved route. Player::step normalizes diagonals.
    float inputX = std::clamp(keysX + keysZ, -1, 1), inputZ = std::clamp(keysZ - keysX, -1, 1);
    bool moving = keysX || keysZ;
    bool run = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    if (IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_RIGHT_SHIFT))
        sprinting = !sprinting;
    // Stopping ends a toggled run.
    if (!options.sprintToggle || !moving)
        sprinting = false;
    bool ready = !covered && IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    aiming = ready;
    run = options.sprintToggle ? sprinting : run;
    // Only the left Alt: the right one is AltGr on many keyboards.
    const int pace = IsKeyDown(KEY_LEFT_ALT) ? ready ? Walking : Sprinting
                     : run && (!ready || player.armed()) ? Running : Walking;
    if (hit(KEY_C))
        crouching = !crouching;
    if (pace && moving)
        crouching = false;
    if (hit(KEY_E))
        usePressed = true;
    if (hit(KEY_Z))
        callPressed = true;
    if (hit(KEY_F)) // One key: what is in reach decides, and the keys of the screen which of the four.
        (broken() >= 0 ? finishPressed : lightPressed) = true;
    int action = ready && IsMouseButtonDown(MOUSE_BUTTON_LEFT) ? Swinging : held(KEY_G) ? Waving : NoAction;
    if (!covered && held(KEY_SPACE)) // In any stance, also with a weapon in the hands.
        action = run ? LowKick : FrontKick;
    // Test key: the next character of the list.
    if (hit(KEY_P))
        for (size_t i = 0; i < cast.characters.size(); i++)
            if (cast.characters[i].name == who) {
                do
                    i = (i + 1) % cast.characters.size();
                while (cast.characters[i].group == Character::Undead && cast.characters[i].name != who);
                std::string error = become(cast.characters[i]);
                if (!error.empty())
                    TraceLog(LOG_WARNING, "%s", error.c_str());
                if (online())
                    net->wear(who);
                break;
            }
    zoom += (target - zoom) * (1 - expf(-12 * elapsed));
    Command asked{inputX, inputZ, 0, pace, crouching ? Crouching : Standing, action, 0, ready};
    asked.use = held(KEY_E);
    advance(elapsed, options, asked,
            keysX < 0 ? HeadJob : keysX > 0 ? HammerSpin : keysZ > 0 ? Disembowel : keysZ < 0 ? Suplex : BodySlam);
    const float height = 7.6f / zoom;
    float alpha = acc / dt;
    float x = previousX + (cameraX - previousX) * alpha, z = previousZ + (cameraZ - previousZ) * alpha;
    float y = previousY + (cameraY - previousY) * alpha;
    // Two bodies that hold each other are shown at the same moment.
    const int holder = holders[0];
    Player p = victim >= 0 || holder >= 0 ? player : between(previous, player, alpha);
    view = diagonal(x, z, height, y + liftSway());
    dressDead();
    if (victim >= 0)
        figures[victim].update(dummies[victim].player, &world);
    if (holder >= 0) // Its bones first: the hands of the player go to them, and then its own to the player.
        figures[holder].arrange(dummies[holder].player, &world, nullptr, nullptr);
    const int other = victim >= 0 ? victim : holder;
    Vector3 head = other >= 0 ? avatar.update(p, nullptr, &dummies[other].player, &figures[other]) : avatar.update(p, &world);
    float gaze = p.angle + p.twist;
    // The view starts at the eyes, but not at every sway of the head: shadows cast from a bobbing point
    // swim across the floor, more the farther they fall. Only how far ahead of the body the eyes are, along
    // the gaze, counts, and it eases over a third of a second.
    float fx = sinf(gaze), fz = cosf(gaze);
    float ahead = std::clamp((head.x - p.x) * fx + (head.z - p.z) * fz, 0.f, .45f);
    eyeReach += (ahead - eyeReach) * (1 - expf(-3 * elapsed));
    Ground eyes = sightOrigin(world, p.x, p.z, fx, fz, eyeReach);
    // Ground seen on screen, plus the tallest piece that can reach into it from below.
    const Box &room = world.limits;
    // Project the four viewport corners at floor and ceiling height. A tall wall can
    // still cover the bottom corner long after its footprint has left the viewport.
    float span = (w / h + 1 / sinf(pitch)) * height * .5f * .70710678f;
    float back = span + (middle + std::max(0.f, y)) * lean + flightRise * lean * (y < 0);
    float front = span + (std::max(world.maxRise(), ceilingCm * .01f) - middle - std::min(0.f, y)) * lean;
    Box sight{x - back, z - back, x + front, z + front};
    Box shown{std::max(room.x, sight.x), std::max(room.z, sight.z), std::min(room.right, sight.right),
              std::min(room.front, sight.front)};
    poseFriends(shown, eyes);
    int mouths[6], bitten = 0; // The zombies that bit somebody.
    for (const Spill &s : spills)
        if (const bool own = s.of < 0; s.who < 0 && (own || (s.of < int(mates.size()) && mates[s.of].near))) { // The teeth: blood on both.
            Avatar &body = own ? avatar : mates[s.of].avatar;
            const Player &q = own ? p : mates[s.of].body;
            const Vector3 at = body.bones[Spine].point({.10f * q.clutch.side, body.body->rig.shoulder.y + .03f, .05f}) * q.scale + Vector3{q.x, q.lift, q.z};
            gore.hit(body, q, at, {s.goX, 0, s.goZ}, s.force, false);
            gore.hit(body, q, at, {-s.goX, 0, -s.goZ}, .5f * s.force, false);
            if (bitten < 6)
                mouths[bitten++] = -1 - s.who;
        }
    gore.step(elapsed, world);
    auto finishes = [&](Avatar &by, const Player &q, int i, float &bledTo) {
        const float now = q.actionTime;
        gore.finish(q.action, now < bledTo ? 0 : bledTo, now, figures[i], dummies[i].player, by, q);
        bledTo = now;
    };
    if (victim >= 0)
        finishes(avatar, p, victim, bledTo);
    for (Mate &m : mates)
        if (m.near && m.victim >= 0)
            finishes(m.avatar, m.body, m.victim, m.bledTo);
    vision.update(world, eyes.x, eyes.z, gaze);
    // With the doors shut only the cabin is drawn, the same on every storey.
    const World::Stop *cabin = lifts.inside >= 0 ? &world.stops[world.level][lifts.inside] : nullptr;
    const bool shut = cabin && liftDark() >= 1;
    if (cabin && !(world.get(cabin->cabin).seen && world.get(cabin->door).seen && !freshView)) {
        world.remember(cabin->cabin);
        world.remember(cabin->door);
        vision.remember(world.get(cabin->cabin).box);
    }
    const bool targetVisible = dummy.avatar.body &&
        world.limits.overlaps({dummy.player.x, dummy.player.z, dummy.player.x, dummy.player.z}) &&
        seesActor(world, {eyes.x, head.y, eyes.z, gaze}, dummy.target, vision.look.sight);
    // Rich lighting: the view goes to a texture first, then through shaders/post.glsl to the screen.
    bool rich = options.lighting && vision.post.id;
    stream();
    if (rooms[world.level].dirty)
        updateLights(world.level);
    vision.basicLight = vision.light = decor[world.level].light;
    if (rich) {
        int iw = int(w), ih = int(h);
        if (image.texture.width != iw || image.texture.height != ih) {
            closeImage();
            image = LoadRenderTexture(iw, ih);
            if (image.id)
                SetTextureWrap(image.texture, TEXTURE_WRAP_CLAMP);
        }
        rich = image.id != 0;
    }
    if (rich) {
        BeginTextureMode(image);
        ClearBackground(BLACK);
    }
    BeginMode3D(view);
    rlDisableBackfaceCulling();
    // Floor, items and the darkness of the view lie on the ground, without depth.
    rlDisableDepthMask();
    rlPushMatrix();
    rlRotatef(90, 1, 0, 0); // Lays the 2D plane down: (x, y) becomes (x, 0, y).
    // rlgl gives 2D vertices a depth near -1 (rlVertex2f), which this rotation turns into a height
    // near +1 m: floor and fog would float above the walls' base. Shift it back to the ground.
    rlTranslatef(0, 0, 1);
    auto tile = decor[world.level].floor;
    if (tile.id && !shut) {
        // The floor alone writes depth: what lies below it (the stairwell, a body going down) only shows
        // through the hole of the stairs, where the texture is transparent.
        rlEnableDepthMask();
        BeginShaderMode(cutout);
        DrawTexturePro(tile, {0, 0, float(tile.width), float(tile.height)},
                       {room.x, room.z, room.right - room.x, room.front - room.z}, {}, 0, WHITE);
        EndShaderMode();
        rlDrawRenderBatchActive();
        rlDisableDepthMask();
    }
    rlDisableDepthTest();
    if (fabsf(p.lift) < .05f && p.daze.dead < .3f)
        for (int i = 0; i < 4; ++i)
            DrawCircleV({p.x + .03f, p.z + .03f}, (.36f - .05f * i) * p.scale / bodyScale, {10, 8, 8, 26});
    for (const Mate &m : mates)
        if (m.near && m.seen && fabsf(m.body.lift) < .05f && m.body.daze.dead < .3f)
            for (int i = 0; i < 4; ++i)
                DrawCircleV({m.body.x + .03f, m.body.z + .03f}, (.36f - .05f * i) * m.body.scale / bodyScale, {10, 8, 8, 26});
    for (size_t k = 0; k < figures.size(); ++k) {
        const Dummy &d = dummies[k];
        if (d.fallen >= .5f || fabsf(d.player.lift) > .05f || (d.player.daze.dead >= .3f && !d.player.grasp.by))
            continue;
        Ground at{d.player.x, d.player.z};
        float dark = 26;
        if (const Ragdoll &body = figures[k].corpse; d.player.grasp.by && body.steps >= 0) { // Under the one that is lifted, and lighter.
            const Vector3 waist = body.at[Ragdoll::Waist] * d.player.scale;
            at = {at.x + waist.x, at.z + waist.z}, dark *= smooth(waist.y / .5f) * (1 - .5f * smooth(waist.y - .9f));
        }
        if (shown.overlaps({at.x, at.z, at.x, at.z}))
            for (int i = 0; i < 4; ++i)
                DrawCircleV({at.x + .03f, at.z + .03f}, .36f - .05f * i, {10, 8, 8, (unsigned char)dark});
    }
    gore.drawFloor(shown);
    drawItems(shown, accentOf(options)); // Under the darkness, like the floor.
    if (weapons.ready()) {
        // The transform above is only for what is flat.
        rlDrawRenderBatchActive();
        rlPopMatrix();
        rlEnableDepthTest();
        rlEnableDepthMask();
        drawWeapons(shown);
        rlDisableDepthMask();
        rlDisableDepthTest();
        rlPushMatrix();
        rlRotatef(90, 1, 0, 0);
        rlTranslatef(0, 0, 1);
    }
    vision.draw(room);
    rlDrawRenderBatchActive();
    rlEnableDepthTest();
    rlPopMatrix();
    rlEnableDepthMask();
    // Walls and furniture. The depth buffer sorts them and the body.
    GroundView seen{eyes.x, eyes.z, sinf(gaze), cosf(gaze), cosf(vision.look.sight / 2 * DEG2RAD)};
    Bubble cut(p.x, p.z, vision.bubbleScale, vision.look);
    // What hides what the character looks at goes down; nothing else. Pieces near the body (the bubble)
    // and the camera side of the room underfoot close to it always open, as in Project Zomboid.
    const auto &floorRooms = rooms[world.level];
    int currentRoom = floorRooms.at(p.x, p.z);
    cuts.step(elapsed, vision.look.cutDelay);
    // A tall piece hides the ground behind it along the camera axis, about height / tan(pitch) metres.
    // It opens when the eyes see some of that ground inside the central part of the view: then the view would
    // show it, were the piece not there. A corridor ahead, a yard behind a house, a room through a window.
    const float tanPitch = tanf(Vision::pitch);
    const GroundView focus{eyes.x, eyes.z, fx, fz, cosf(vision.look.cutCone / 2 * DEG2RAD)};
    // The traces below are the dearest part of the cutaway. Thinking every third frame is enough:
    // a piece stays down for cutDelay after the last yes, so nothing flickers in between.
    // Slow frames all think, or the wait would run out between two answers.
    const bool thinking = freshView || cuts.frame % 3 == 0 || elapsed * 3 > vision.look.cutDelay * .8f;
    // Peeking from outside, as in Project Zomboid: a room the gaze reaches through a door or window close by
    // opens its whole camera face for a moment.
    if (!currentRoom && thinking)
        for (float d = .5f; d <= vision.look.cutPeek + .01f; d += .25f) {
            float x = eyes.x + fx * d, z = eyes.z + fz * d;
            if (world.trace(eyes.x, eyes.z, x, z, Opaque).id)
                break;
            if (int r = floorRooms.at(x, z)) {
                peek = r;
                peekUntil = cuts.now + vision.look.cutDelay * 2;
                break;
            }
        }
    const int peeked = !currentRoom && cuts.now < peekUntil ? peek : 0;
    // Floor of the room underfoot in line with the eyes, whichever way they look. Furniture does not count, or its
    // shadow would leave pieces of wall up.
    auto inLine = [&](float x, float z) {
        return floorRooms.at(x, z) == currentRoom &&
               !world.traceFiltered(eyes.x, eyes.z, x, z, Opaque, 0, [](const Fixture &wall, float, float) {
                         return solidWall(wall.piece) || wall.piece == Door + 1 || wall.piece == Pane + 1;
                     }).id;
    };
    auto hides = [&](const Fixture &o, bool yardOnly) {
        if (!thinking || !(o.flags & Cutaway) || o.rise < vision.look.cutLow)
            return false;
        auto c = o.center();
        bool masonry = solidWall(o.piece) || o.piece == Door + 1 || o.piece == LiftDoor + 1 || o.piece == Pane + 1 || o.piece == Arch + 1;
        // Indoors, furniture only between the character and the camera. A wall counts only for indoor ground:
        // the floor of a room seen through a side door, not the yard seen past a far window.
        if (currentRoom && !masonry && c.x + c.z < eyes.x + eyes.z)
            return false;
        bool roomsOnly = currentRoom && masonry;
        // Outside, the eyes look across a whole house: walls deep inside it may hide what they see.
        float reach = masonry ? vision.look.cutSee * (currentRoom ? 1 : 2.4f)
                              : vision.look.cutFurniture * (currentRoom ? 1 : 2.4f);
        // The room underfoot shows farther: a long corridor stays clear to its end.
        const float along = roomsOnly ? std::max(reach, vision.look.cutAlong) : reach;
        const float away = hypotf(c.x - eyes.x, c.z - eyes.z);
        if (away > along)
            return false;
        // A sliver of wall where two others meet must see more ground, or it opens alone and slits the corner.
        int needed = masonry && std::max(o.box.right - o.box.x, o.box.front - o.box.z) < .3f ? 2 : 1;
        float span = std::min(o.rise, ceilingCm * .01f) / tanPitch;
        // Half steps only for the room underfoot: the end of a corridor may be a narrow strip behind the wall.
        bool half = false;
        for (float d = .35f; d <= span; d += .3f, half = !half) {
            float x = c.x - .7071f * d, z = c.z - .7071f * d;
            int under = floorRooms.at(x, z);
            if (half && !(roomsOnly && under == currentRoom))
                continue;
            if ((yardOnly && under) || (roomsOnly && !under))
                continue;
            // The far end of a corridor is seen out of the corner of the eye too: no cone for the room underfoot.
            const bool here = roomsOnly && under == currentRoom;
            const bool shown = here ? inLine(x, z)
                                    : away <= reach && hypotf(x - eyes.x, z - eyes.z) < reach + 2 && focus.contains(x, z) &&
                                          !world.trace(eyes.x, eyes.z, x, z, Opaque).id;
            if (shown && --needed == 0)
                return true;
        }
        return false;
    };
    // A flight in another room, seen over the lowered walls around it: its high end hides the ground behind.
    auto flightHides = [&](const Fixture &o) {
        if (!thinking || !currentRoom || !(o.piece == Well + 1 || o.piece == Steps + 1))
            return false;
        const bool half = o.piece == Well + 1;
        const Box high = stairPart(o, 0, 0, 1, half ? wellLanding : .5f);
        auto c = o.center();
        if (hypotf(c.x - eyes.x, c.z - eyes.z) > vision.look.cutAlong || floorRooms.at(c.x, c.z) == currentRoom)
            return false;
        const float span = (half ? flightRise / 2 : ceilingCm * .01f) / tanPitch;
        for (Ground from : {Ground{high.x, high.z}, Ground{high.right, high.z}, Ground{high.x, high.front},
                            Ground{(high.x + high.right) / 2, (high.z + high.front) / 2}})
            for (float d = .35f; d <= span; d += .6f) {
                float x = from.x - .7071f * d, z = from.z - .7071f * d;
                if (floorRooms.at(x, z) == currentRoom && focus.contains(x, z) &&
                    !world.trace(eyes.x, eyes.z, x, z, Opaque).id)
                    return true;
            }
        return false;
    };
    // The camera face of the room underfoot goes down where some floor behind it is in line with the eyes,
    // whichever way they look: turning around moves nothing. A corridor that goes around a stairwell keeps the
    // walls that only hide its far side.
    // On a flight the eyes are inside the hole of the stairs and see little: there the whole face stays down.
    auto hidesHere = [&](const Fixture &o) {
        if (flight || well >= 0)
            return true;
        if (!thinking)
            return false;
        auto c = o.center();
        // What it hides from the camera lies along the diagonal. Seeing a sliver of floor just past its end is not enough.
        const float span = ceilingCm * .01f / tanPitch;
        bool inside = false;
        for (float d = .5f; d <= span; d += .6f) {
            const float x = c.x - .7071f * d, z = c.z - .7071f * d;
            if (inLine(x, z))
                return true;
            inside = inside || floorRooms.at(x, z) == currentRoom;
        }
        // Beside a corner the diagonal leaves the room at once: look right behind, and a little to each side, where
        // the other wall is not in the way. The post at the end of a wall looks farther, to go down with it.
        // Past the end of the wall the floor is in front of it, not behind: the other side is the same room.
        const bool post = std::max(o.box.right - o.box.x, o.box.front - o.box.z) < .3f;
        if (inside && !post)
            return false;
        for (float side : {0.f, .4f, -.4f, .8f, -.8f, 1.2f, -1.2f, 1.6f, -1.6f})
            if ((fabsf(side) < .5f || post) &&
                (!side || floorRooms.at(c.x + (o.turn ? .26f : side), c.z + (o.turn ? side : .26f)) != currentRoom) &&
                inLine(c.x - (o.turn ? .35f : side), c.z - (o.turn ? side : .35f)))
                return true;
        return false;
    };
    auto opens = [&](const Fixture &o) {
        bool flat = isWall(o.piece) || o.piece == Pane + 1 || o.piece == Door + 1 || o.piece == LiftDoor + 1 || o.piece == Jamb + 1;
        if (flat ? WallCuts::covers(cut, o) : cut.covers(o))
            return true;
        if (!(solidWall(o.piece) || o.piece == Door + 1 || o.piece == LiftDoor + 1 || o.piece == Pane + 1 || o.piece == Arch + 1))
            return false;
        int r = floorRooms.behind(o);
        auto c = o.center();
        if (r && r == peeked)
            return true;
        if (r && r == currentRoom && hidesHere(o))
            return true;
        // From outside, the face of a house towards the camera stays whole, doors and windows too, unless it
        // hides the yard the character looks at: a room seen through its windows does not count.
        return hides(o, !currentRoom && r && !floorRooms.ahead(o));
    };
    float ease = slide && !options.wallMode && !freshView ? 1 - expf(-vision.look.cutRate * elapsed) : 1; // Off: straight to the stub.
    bool reset = freshView;
    freshView = shut; // What was left out has its place from the first frame it comes back.
    visible.clear();
    layers.clear();
    world.visit(sight, [&](ObjectId id, const Fixture &o) {
        if (o.box.overlaps(room)) // Only the floor on show: the other one lies elsewhere on the grid.
            visible.push_back(id);
    });
    Pass pass{nullptr, eyes.x, eyes.z, houseTimber(world.style), curtainColor(world.style), sillStone(world.style)};
    pass.cladding = world.cladding;
    pass.tower = !world.wells[world.level].empty();
    pass.joints = joints.all.data(); // Each part picks its own (Solids::Part).
    pass.skirts = joints.skirts.data();
    vision.paint = decor[world.level].paint;
    Joints::Span near{};
    auto submit = [&](ObjectId id, Fixture part) {
        // Furniture, doors and windows never drop to a stub: like in Project Zomboid, they stay in place,
        // see-through, so the room still reads. Only walls follow the Wall cutaway option. Stairs, their
        // railings and the cabin of a lift lower by their own rules (cutHeight).
        bool masonry = solidWall(part.piece);
        bool structure = isWalkedOn(part.piece) || part.piece == Cabin + 1 ||
                         (part.piece == Rail + 1 && ((part.visual & 255) == Steps + 1 || (part.visual & 255) == Well + 1));
        bool fade = part.open > 0 && (options.wallMode || !masonry) && !structure;
        if (fade)
            part.open = 0;
        float height = cutHeight(part);
        auto c = part.center();
        float depth = c.x + c.z + height * .5f / lean;
        bool opening = part.piece == Door + 1 || part.piece == LiftDoor + 1 || part.piece == Pane + 1 || part.piece == Arch + 1;
        if (fade && opening && !options.wallMode) {
            // Only the leaf, frame and glass stay see-through. The wall around them drops like its neighbours.
            if (part.piece == Pane + 1) {
                Fixture wall = part;
                wall.piece = Wall + 1;
                wall.open = 1;
                solids.add({id, wall, std::min(part.rise, vision.look.cutStub), false, false, near});
            }
        }
        if (fade)
            layers.push_back({id, part, height, depth, false, near, opening && !options.wallMode});
        else
            solids.add({id, part, height, false, false, near});
        if (!fade && (part.piece == Pane + 1 || part.piece == Shower + 1 || (part.piece == Door + 1 && part.visual & glassDoor)))
            layers.push_back({id, part, height, depth, true, near, false});
    };
    auto covered = [&](const Fixture &o) {
        if (opens(o))
            return true;
        // Doors and windows follow the wall they are in: opens() already gave their whole answer.
        const bool shell = solidWall(o.piece) || o.piece == Door + 1 || o.piece == LiftDoor + 1 || o.piece == Pane + 1 || o.piece == Arch + 1;
        return !shell && (hides(o, false) || flightHides(o));
    };
    const int nearSwitch = nearbySwitch();
    // Rays from the eyes to what was never seen, shared by every core. Only the marks are written.
    noticed.assign(visible.size(), 0);
    Jobs::shared().each(int(visible.size()), 32, [&](int i) {
        const auto &o = world.get(visible[i]);
        if (o.seen)
            return;
        bool now = world.showroom || seen.sees(world, visible[i]);
        if (!now && (o.piece == UpperCorner + 1 || o.piece == CounterCorner + 1)) {
            Ground aisle = cornerAisle(o);
            now = seen.contains(aisle.x, aisle.z) && world.clearSight(eyes.x, eyes.z, aisle.x, aisle.z);
        }
        noticed[i] = now;
    });
    for (size_t i = 0; i < visible.size(); ++i)
        if (noticed[i])
            world.remember(visible[i]);
    solids.begin(pass);
    Faces plate;
    for (auto id : visible) {
        const auto &o = world.get(id);
        if (o.piece == Jamb + 1 && (o.seen || (nearSwitch && rooms[world.level].lamps[nearSwitch].jamb == id))) {
            Ground c = o.center();
            const auto &floor = rooms[world.level];
            for (int side : {-1, 1}) {
                int r = floor.at(c.x + (o.turn ? side * .26f : 0), c.z + (o.turn ? 0 : side * .26f));
                if (!r || floor.lamps[r].jamb != id || floor.lamps[r].side != side)
                    continue;
                // Separate from the cutaway geometry, so the plate stays at hand height.
                const auto &lamp = floor.lamps[r];
                if ((!o.seen && r != nearSwitch) || (currentRoom && currentRoom != r && side < 0))
                    continue;
                plate.clear();
                Pass own = pass;
                own.out = &plate;
                drawSwitch(lamp.plate, lamp.turned, lamp.on, own);
                solids.loose(plate);
            }
        }
        if (!o.seen || (shut && id != cabin->cabin && id != cabin->door))
            continue;
        near = joints.of(id);
        if (isWall(o.piece)) {
            cuts.draw(id, o, ease, reset, opens, [&](const Fixture &part) { submit(id, part); });
            continue;
        }
        if (o.piece == Rail + 1 && (o.visual & 255) == Steps + 1)
            world.setOpen(id, world.get(world.up[world.level]).open); // Lowered with its flight.
        else if (o.piece == Rail + 1 && (o.visual & 255) == Well + 1) {
            for (ObjectId turn : world.wells[world.level])
                if (world.get(turn).box.overlaps(o.box))
                    world.setOpen(id, world.get(turn).open);
        }
        else if (hangsOnWall(o.piece))
            world.setOpen(id, cuts.behind(world, o)); // Goes see-through with its wall.
        else
            world.setOpen(id, cuts.update(cuts.states[cuts.spans[id].first], covered(o), ease, reset));
        submit(id, o);
    }
    solids.draw(vision, 1);
    if (!gore.smears.empty()) {
        rlDisableDepthMask();
        drawSmears();
        rlDrawRenderBatchActive();
        rlEnableDepthMask();
    }
    auto blended = layers.begin();
    if (options.wallMode == 1) { // Dots only for walls: furniture, doors and windows stay see-through.
        blended = std::partition(layers.begin(), layers.end(),
                                 [](const Layer &l) { return !l.glass && solidWall(l.piece.piece); });
        if (blended != layers.begin()) {
            solids.begin(pass, false);
            for (auto it = layers.begin(); it != blended; ++it)
                solids.add({it->id, it->piece, it->height, false, false, it->joints});
            solids.draw(vision, -1);
        }
    }
    const bool deep = (well >= 0 && sinking) || std::any_of(guests.begin(), guests.end(), [](const Guest &g) { return g.here && g.well >= 0; });
    if (deep && !sunken.id)
        sunken = LoadShaderFromMemory(nullptr, "#version 120\nvoid main() { gl_FragColor = vec4(0.21, 0.22, 0.24, 1.0); }");
    if (well >= 0 && sinking) { // Up to a metre and a half below this floor, behind its edge and the foot of the walls.
        avatar.drawVisible(p, sunken);
    } else
        avatar.draw(p);
    for (int j : {0, 1}) // In real size: a short character holds the same bat.
        if (const int type = j ? p.other : p.held; type && p.grip > .1f)
            weapons.drawHeld(type - 1, avatar.held[j].offset * p.scale + Vector3{p.x, p.lift, p.z}, avatar.held[j].y, avatar.held[j].z);
    drawFriends();
    for (size_t i = 0; i < figures.size(); i++) {
        const Dummy &d = dummies[i];
        if (!figures[i].body)
            continue;
        Player q = d.player;
        bring(q, d.storey, d.flight);
        const Vector3 lies = figures[i].corpse.steps >= 0 ? figures[i].corpse.at[Ragdoll::Waist] * q.scale : Vector3{};
        const float qx = q.x + lies.x, qz = q.z + lies.z; // A body that was thrown lies away from its feet.
        if (qx < shown.x || qx > shown.right || qz < shown.z || qz > shown.front)
            continue;
        const bool holds = d.zombie.holding, own = holds && d.prey == me();
        const Mate *mate = holds && !own && d.prey < int(mates.size()) && mates[d.prey].near ? &mates[d.prey] : nullptr;
        const bool taken = std::any_of(mates.begin(), mates.end(), [&](const Mate &m) { return m.near && m.seen && m.victim == int(i); });
        // The one that has a friend, or that a friend has, is seen as long as the friend is.
        if (!world.showroom && !taken && !(mate && mate->seen) &&
            !seesActor(world, {eyes.x, head.y, eyes.z, gaze}, {qx, q.lift + 1.6f, qz, q.angle}, vision.look.sight))
            continue;
        if (own || mate) // The hands go to whom it has.
            own ? figures[i].update(q, &world, &p, &avatar) : figures[i].update(q, &world, &mate->body, &mate->avatar);
        else if (int(i) != victim && !taken)
            figures[i].update(q, &world);
        if (std::find(mouths, mouths + bitten, int(i)) != mouths + bitten) // From the mouth down to the chest.
            for (const Vector3 m : {figures[i].body->rig.eyes + Vector3{0, -.09f, 0}, figures[i].body->rig.neck + Vector3{0, -.08f, .10f}})
                figures[i].soak(q, figures[i].bones[m.y > figures[i].body->rig.neck.y ? Head : Spine].point(m) * q.scale + Vector3{q.x, q.lift, q.z}, .13f, .8f);
        // Around the feet, towards where it falls, and up by half the thickness of the body.
        for (const Spill &s : spills)
            if (s.who == int(i))
                gore.hit(figures[i], q, {q.x - .10f * s.goX, q.lift + s.y * q.scale / bodyScale, q.z - .10f * s.goZ}, {s.goX, 0, s.goZ}, s.force, s.dies);
        gore.bleed(figures[i], q, elapsed);
        figures[i].draw(q, MatrixMultiply(MatrixRotate({d.fallZ, 0, -d.fallX}, d.fallen * pi / 2), MatrixTranslate(0, .13f * d.fallen, 0)));
    }
    spills.clear();
    gore.draw(view);
    if (targetVisible)
        dummy.avatar.drawVisible(dummy.player, dummy.silhouette);
    // Furniture, doors and windows: their depth first, then only the nearest face of each pixel is blended, once.
    // Otherwise the doors, sides, back and shelves of a wardrobe add up and it turns almost black.
    auto rest = std::partition(blended, layers.end(),
                               [](const Layer &l) { return !l.glass && !solidWall(l.piece.piece); });
    if (blended != rest && seeThrough > 0) {
        solids.begin(pass, false);
        for (auto it = blended; it != rest; ++it)
            solids.add({it->id, it->piece, it->height, false, it->bare, it->joints});
        rlDrawRenderBatchActive();
        rlColorMask(false, false, false, false);
        solids.draw(vision, 0);
        rlColorMask(true, true, true, true);
        solids.again(vision, seeThrough);
    }
    if (rest != layers.end()) {
        // Increasing projection onto the camera axis, including the glass of intact windows.
        std::sort(rest, layers.end(), [](const Layer &a, const Layer &b) { return a.depth < b.depth; });
        rlDrawRenderBatchActive();
        rlDisableDepthMask();
        solids.begin(pass, false);
        for (auto it = rest; it != layers.end(); ++it)
            solids.add({it->id, it->piece, it->height, it->glass, false, it->joints});
        solids.draw(vision, .32f);
        rlEnableDepthMask();
    }
    rlDrawRenderBatchActive();
    rlDisableDepthTest();
    drawOutlines(accentOf(options));
    rlDrawRenderBatchActive();
    rlEnableDepthTest();
    drawLiftLight();
    rlEnableBackfaceCulling();
    EndMode3D();
    drawLiftShaft(w, h);
    // Fade briefly across the change of floor, but keep the stairs visible if the player stops.
    for (ObjectId id : {flight}) { // Stacked flights share a footprint: only the one the body is on.
        if (!id)
            continue;
        float depth = flightDepth(world.get(id), p.x, p.z);
        float t = std::clamp(fabsf(depth - .5f) / .3f, 0.f, 1.f);
        if (depth >= 0 && t < 1) {
            float shade = .15f + .55f * std::min(1.f, p.speed);
            DrawRectangle(0, 0, int(w), int(h), Fade(BLACK, shade * (1 - t * t * (3 - 2 * t))));
        }
    }
    if (well >= 0 && p.speed > .05f) { // The same on the landing of a stairwell, crossing to the other lane.
        const Ground at = stairLocal(world.get(world.wells[world.level][well]), p.x, p.z);
        const float t = std::clamp(fabsf(at.x - .5f) / .3f, 0.f, 1.f);
        if (at.z < wellLanding + .1f)
            DrawRectangle(0, 0, int(w), int(h), Fade(BLACK, .6f * std::min(1.f, p.speed) * (1 - t * t * (3 - 2 * t))));
    }
    if (rich) {
        EndTextureMode();
        bool first = image.texture.mipmaps == 1;
        GenTextureMipmaps(&image.texture);
        if (first)
            SetTextureFilter(image.texture, TEXTURE_FILTER_TRILINEAR);
        float texel[] = {1 / w, 1 / h};
        BeginShaderMode(vision.post);
        SetShaderValue(vision.post, vision.texelLoc, texel, SHADER_UNIFORM_VEC2);
        DrawTextureRec(image.texture, {0, 0, w, -h}, {0, 0}, WHITE); // Render textures are upside down.
        EndShaderMode();
    }
    drawLives(options);
    fever.draw(int(w), int(h), {infection.progress, holder >= 0 ? std::max(0.f, p.clutch.teeth) : 0, p.clutch.bite, p.daze.dead}, elapsed);
}
