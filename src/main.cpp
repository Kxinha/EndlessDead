#include "diagnostics.h"
#include "inventory.h"
#include "launch.h"
#include "liftpanel.h"
#include "listener.h"
#include "live.h"
#include "maps.h"
#include "menu.h"
#include "minihealth.h"
#include "panels.h"
#include "party.h"
#include "statushud.h"
#include "rlgl.h"
#include "room.h"
// Blending over the finished frame keeps black pixels black and needs no extra buffer.
static void drawBrightness(int percent) {
    if (percent == 100)
        return;
    int w = GetScreenWidth(), h = GetScreenHeight();
    if (percent < 100) {
        DrawRectangle(0, 0, w, h, Fade(BLACK, (100 - percent) * .01f));
        return;
    }
    unsigned char gain = (percent - 100) * 255 / 100;
    rlSetBlendFactors(RL_DST_COLOR, RL_ONE, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM);
    DrawRectangle(0, 0, w, h, {gain, gain, gain, 255});
    EndBlendMode();
}
// Everything over the game that uses the mouse.
struct Hud {
    MiniHealth mini;
    StatusHud status;
    Panels panels;
    Inventory inventory;
    LiftPanel lift;
    StoreyNote storey;
    Party party;

    // Returns true when the layout must be saved.
    bool input(Room &room, Options &opts, const Pointer &mouse, float elapsed, bool keyboard) {
        storey.pass(elapsed);
        party.pass(room, elapsed);
        bool save = inventory.input(room, opts, mouse, elapsed, keyboard && !panels.writing());
        // In the combat stance the small windows ignore the mouse: passing over them must not drop it.
        const bool free = !inventory.covers() && !panels.covers() && !room.aiming;
        // Do not show HUD widgets through inventory labels or leave invisible click targets.
        Rectangle window{};
        if (inventory.open)
            window = {float(opts.inventoryX), float(opts.inventoryY), float(opts.inventoryW), float(opts.inventoryH)};
        save |= mini.input(opts, mouse, free, window);
        save |= status.input(room, opts, mini.covers() ? Pointer{} : mouse, free, window);
        if (mini.clicked() || status.clicked())
            inventory.toggle(Inventory::BodyPage);
        lift.input(room, opts, mouse, free && !mini.covers() && !status.covers());
        const bool small = mini.covers() || status.covers() || lift.covers();
        save |= panels.input(room, opts, small ? Pointer{} : mouse, elapsed, !inventory.open, keyboard);
        room.covered = inventory.covers() || panels.covers() || small;
        room.typing = inventory.writing() || panels.writing();
        // A click on a container opens it, as in Project Zomboid, but not in the combat stance.
        if (mouse.pressed && !inventory.open && !room.covered && !room.aiming && room.player.ready < .1f)
            panels.reveal(room.pick(mouse.at));
        room.marked = inventory.open ? inventory.pointed() : panels.pointed();
        room.outlined[0] = inventory.open ? inventory.chosenFurniture() : panels.shown();
        room.outlined[1] = inventory.open ? inventory.touchedFurniture() : panels.touched();
        room.aroundCount = inventory.open ? 0 : panels.around(room.around, 16);
        return save;
    }
    void draw(Room &room, Options &opts, Font font) {
        party.draw(room, opts, font);
        if (!inventory.open && !room.typing)
            room.prompt(opts, font);
        if (inventory.open && inventory.page == Inventory::BodyPage)
            mini.anatomy.prepare(); // The full health page also works with its HUD widget disabled.
        mini.draw(room, opts);
        status.draw(room, opts, font);
        panels.draw(room, opts, font);
        if (!inventory.open)
            lift.draw(room, opts, font), storey.draw(room, opts, font);
        inventory.draw(room, room.avatar, mini.anatomy, opts, font, panels.draggingItem());
    }
    void close() {
        mini.close();
        inventory.close();
    }
};
// Runs the route at a fixed pace, as fast as possible, and saves one image or a contact sheet.
static bool takePhotos(Launch &launch, Options &opts, Room &room, Menu &menu, Diagnostics &diagnostics) {
    constexpr int pace = 4; // Simulation steps per drawn frame.
    // Without a route, half a second lets the pose and the bubble settle.
    if (!launch.routed)
        launch.route.legs.push_back({std::max(60, int(launch.pointer.seconds() * 120)), {0, 0, room.player.angle * 180 / pi, false}});
    room.replay = &launch.route;
    const char *tabs[] = {"general", "hud", "video", "controls", "sound", "debug"};
    Hud hud;
    if (launch.screen == "inventory" || launch.screen == "health" || launch.screen == "skills")
        hud.inventory.toggle(launch.screen == "health" ? Inventory::BodyPage : launch.screen == "inventory" ? Inventory::ItemsPage : Inventory::SkillsPage);
    const bool holding = hud.inventory.open || launch.screen == "panels";
    Screen screen = launch.screen == "game" || holding ? Debug : launch.screen == "start" ? Home :
                    launch.screen == "friends" ? Together : launch.screen == "character" ? Creation : launch.screen == "maps" ? Maps : launch.screen == "buildings" ? Buildings : launch.screen == "zombies" ? Zombies : Settings;
    for (int i = 0; i < TabCount; i++)
        if (launch.screen == tabs[i])
            menu.open(Tab(i), opts);
    menu.hudScroll = launch.scroll;
    if (!launch.search.empty())
        hud.panels.find(launch.search.c_str());
    const int steps = launch.route.steps();
    int frames = std::max(1, (steps + pace - 1) / pace), n = launch.photos, columns = 1;
    while (columns * columns < n)
        columns++;
    int w = launch.width, h = launch.height, taken = 0;
    Image sheet = GenImageColor(w * columns, h * ((n + columns - 1) / columns), BLACK);
    for (int frame = 0; frame <= frames; frame++) {
        BeginDrawing();
        ClearBackground(BLACK);
        const float elapsed = frame ? std::min(pace, steps - (frame - 1) * pace) * dt : 0;
        Pointer mouse;
        if (holding) {
            mouse = launch.pointer.next(elapsed);
            hud.input(room, opts, mouse, elapsed, false);
        }
        if (screen == Debug) {
            room.frame(elapsed, opts);
            diagnostics.draw(menu.ui, opts, &room);
        }
        if (holding) {
            room.dead() ? room.drawDeath(opts, menu.ui) : hud.draw(room, opts, menu.ui);
            if (mouse.at.x >= 0) { // The photo has no cursor of its own.
                DrawCircleV(mouse.at, 5, mouse.down ? ORANGE : WHITE);
                DrawCircleLinesV(mouse.at, 5, BLACK);
            }
        }
        if (screen != Debug)
            menu.draw(screen, opts);
        drawBrightness(opts.brightness);
        if (screen != Settings && screen != Debug)
            diagnostics.draw(menu.ui, opts, nullptr);
        while (taken < n && frame == (n == 1 ? frames : int64_t(frames) * taken / (n - 1))) {
            rlDrawRenderBatchActive();
            Image shot = LoadImageFromScreen();
            ImageDraw(&sheet, shot, {0, 0, float(w), float(h)},
                      {float(taken % columns * w), float(taken / columns * h), float(w), float(h)}, WHITE);
            UnloadImage(shot);
            taken++;
        }
        EndDrawing();
    }
    hud.close();
    room.replay = nullptr;
    bool ok = ExportImage(sheet, launch.photo.c_str());
    UnloadImage(sheet);
    auto &p = room.player;
    printf("photo %s  position %.2f,%.2f  speed %.2f\n", ok ? launch.photo.c_str() : "FAILED", p.x, p.z, p.speed);
    if (holding) // Where everything ended, to check a script without looking.
        room.items.each([&](ItemId id, const Item &item) {
            const Place &at = item.place;
            const char *where = at.kind == Place::Worn ? slotNames[at.slot] : at.kind == Place::Inside ? room.items.type(at.id).name
                                : at.kind == Place::Furniture ? "Cabinet" : "Ground";
            printf("%s: %s x%d%s\n", where, room.items.type(id).name, item.count, item.favorite ? " *" : "");
        });
    return ok;
}
int main(int count, char **args) {
    Launch launch(count, args);
    if (launch.stop)
        return launch.code;
    bool testing = !launch.photo.empty();
    ChangeDirectory(GetApplicationDirectory());
    launch.loadScene();
    if (launch.stop)
        return launch.code;
    if (launch.headless)
        return launch.simulate();
    Updater::cleanup();
    Options opts;
    if (!testing)
        opts.load();
    launch.applySettings(opts);
    if (launch.stop)
        return launch.code;
    if (testing) {
        SetTraceLogLevel(LOG_WARNING);
        SetConfigFlags((opts.msaa ? FLAG_MSAA_4X_HINT : 0) | FLAG_WINDOW_UNDECORATED);
        InitWindow(launch.width, launch.height, "EndlessDead");
    } else
        opts.openWindow("EndlessDead");
    SetExitKey(KEY_NULL);
    bool focused = true;
    if (!testing)
        opts.applyTiming(focused);
    Options active = opts;
    Diagnostics diagnostics;
    diagnostics.start();
    Updater updater;
    if (opts.checkUpdates && !launch.active)
        updater.check(); // only looks; installing always waits for a click
    Session net;
    if (launch.lag.delay || launch.lag.swing || launch.lag.loss)
        net.lag = &launch.lag;
    Menu menu;
    menu.own = launch.named;
    menu.init();
    menu.updater = &updater;
    menu.net = &net;
    Screen screen = Home;
    Room room;
    room.net = &net;
    room.player.stats = launch.character.stats;
    room.open(launch.scene);
    room.world.showroom |= launch.reveal;
    for (Dummy &d : room.dummies)
        if (d.undead)
            d.weaken(launch.weak);
    for (auto [type, slot] : {std::pair{launch.hold, MainHand}, {launch.offhand, OffHand}})
        if (type >= 0) {
            if (const ItemId busy = room.items.worn(slot)) // What the scene puts there falls to the floor.
                room.items.put(busy, 0, Place::floor(room.player.x, room.player.z));
            room.items.add(type, 1, Place::worn(slot));
        }
    room.health = launch.health;
    room.tame = launch.tame;
    room.infection = {launch.infected > 0, launch.infected};
    room.condition = launch.condition;
    room.skills = launch.skills;
    Hud hud;
    Live live;
    live.folder = launch.dev;
    live.scene = launch.sceneFile;
    std::string error = room.cast.open(launch.assets);
    // The last choice of the player, unless the command line asks for a character.
    menu.people.open(room.cast, !testing);
    menu.lobby.remember(menu.people.who.address);
    if (launch.active)
        menu.people.choose(launch.character.name);
    auto wear = [&] {
        const Character *chosen = menu.people.chosen();
        if (!chosen)
            return std::string();
        room.named = menu.people.name();
        return chosen->name == room.who ? std::string() : room.become(*chosen);
    };
    std::string worse = launch.active || testing || !menu.people.chosen() ? room.become(launch.character) : wear();
    error = error.empty() ? worse : error;
    if (!room.avatar.body)
        room.become({"default", "", Character::Nobody, "", launch.character.stats, {}, {}});
    if (!error.empty()) {
        fprintf(stderr, "%s\n", error.c_str());
        launch.code = testing ? 1 : 0;
    }
    if (launch.dummy)
        room.dummy.place(launch.dummyX, launch.dummyZ);
    room.vision.init(room.world.limits);
    room.weapons.open(launch.assets);
    room.gore.init();
    room.target = room.zoom = opts.zoom * .01f;
    room.apply(opts);
    // Raylib logs every mipmap refresh in the lighting pass. Keep runtime warnings and errors.
    SetTraceLogLevel(LOG_WARNING);
    if (launch.placed)
        room.start(launch.x, launch.z, launch.aim);
    else if (launch.aimed)
        room.start(room.player.x, room.player.z, launch.aim);
    if (launch.zoomed)
        room.target = room.zoom = std::clamp(launch.zoom * .01f, launch.reveal ? .1f : .55f, 3.15f);
    if (!launch.friends.empty()) { // Number 0 is the player.
        room.guests = {Guest{}};
        room.guests.insert(room.guests.end(), launch.friends.begin(), launch.friends.end());
        for (Guest &g : room.guests)
            for (int i = 0; i < room.world.storeys(); i++)
                if (const Box &b = room.world.levels[i]; room.world.has(i) && g.player.x > b.x && g.player.x < b.right && g.player.z > b.z && g.player.z < b.front)
                    g.storey = i;
    }
    Route recording;
    if (!launch.record.empty()) {
        recording.placed = true;
        recording.x = room.player.x, recording.z = room.player.z, recording.aim = room.player.angle * 180 / pi;
        room.record = &recording;
    }
    if (launch.routed)
        room.replay = &launch.route;
    if (launch.active)
        screen = Debug;
    if (testing) {
        if (!takePhotos(launch, opts, room, menu, diagnostics))
            launch.code = 1;
        menu.quit = true;
    }
    Listener listener;
    if (!testing) // Photos are silent.
        listener.open(launch.assets);
    std::string current = launch.sceneFile;
    menu.resume = MapMaker::named(current);
    MapMaker maker;
    bool opening = false; // The new map is open and its floor is still being made.
    bool hurried = false;
    auto arrive = [&](const std::string &path) {
        current = live.scene = path;
        menu.resume = MapMaker::named(path);
        hud.close();
        hud = Hud{};
        listener.leave();
        room.health = {};
        room.condition = {};
        room.infection = {};
        room.skills = {};
        room.practice = 0;
        room.crouching = room.sprinting = false;
    };
    // The world that is open is for the friends too, from now on.
    auto share = [&] {
        net.name = launch.named.empty() ? menu.people.name() : launch.named, net.look = room.who;
        const std::string title = Menu::titleOf(current);
        if (net.online()) {
            net.changeMap(room, room.text, title, room.entry);
            return;
        }
        menu.lobby.message = net.host(room, room.text, title, room.entry, launch.port);
        if (!menu.lobby.message.empty())
            screen = Together;
    };
    if (launch.hosts) {
        if (launch.placed) // The others begin there too.
            room.entry = {launch.x, launch.z, launch.aim};
        menu.friends = true, share();
    }
    else if (launch.calls.ip) {
        menu.friends = true, screen = Together;
        net.name = launch.named.empty() ? menu.people.name() : launch.named, net.look = room.who;
        net.join(launch.calls);
    }
    while (!menu.quit && !WindowShouldClose()) {
        net.listen(room, GetTime());
        if (net.mapWaits) { // The map of a friend.
            const std::string map = net.mapText, wrong = room.open(map);
            if (wrong.empty()) {
                arrive("");
                wear();
                menu.wanted.clear();
                room.entry = net.mapEntry; // Beside where the one who opened it began.
                const Ground at = room.beginning({room.entry.x, room.entry.z}, room.me());
                room.start(at.x, at.z, room.entry.aim);
                net.opened(room);
                opening = true, screen = Loading;
            } else
                net.leave(), menu.lobby.message = "The map could not be opened: " + wrong;
        }
        if (menu.leaves || (!net.online() && !room.guests.empty())) {
            const bool theirs = room.follows;
            menu.leaves = false;
            net.end(room);
            if (theirs) { // That world is no longer there. The next map opens whatever it is.
                current.clear();
                screen = Together;
            }
        }
        // A window that nobody sees may be drawn once a second, and the friends would wait for it.
        if (const bool hurries = net.online() && !IsWindowFocused(); focused != IsWindowFocused() || hurries != hurried) {
            focused = IsWindowFocused(), hurried = hurries;
            opts.applyTiming(focused, hurried);
        }
        // Raylib stops the whole game while the window is minimised.
        if (net.online() != IsWindowState(FLAG_WINDOW_ALWAYS_RUN))
            net.online() ? SetWindowState(FLAG_WINDOW_ALWAYS_RUN) : ClearWindowState(FLAG_WINDOW_ALWAYS_RUN);
        const bool minimised = IsWindowMinimized();
        bool changed = false, playing = screen == Debug;
        if (screen != Settings && IsKeyPressed(KEY_F3)) {
            // F3 must show something even when every row is off.
            if (!(opts.showFps || opts.showFrame || opts.showCpu || opts.showCores ||
                  opts.showGpu || opts.showVram || opts.showRam || opts.showSysRam ||
                  opts.showNames || opts.showPlayer || opts.showWorld || opts.showRender))
                opts.hudOn = opts.showFps = 1;
            else
                opts.hudOn = !opts.hudOn;
            opts.save();
            active = opts;
        }
        BeginDrawing();
        ClearBackground(BLACK);
        Canvas::touched = 0;
        if (live.poll(room)) {
            hud.close();
            hud = Hud{};
            listener.leave();
        }
        if (minimised) { // Nothing to draw, and on Windows nowhere to: the window has no size.
            if (net.inside())
                room.idle(std::min(.25f, GetFrameTime()), opts);
        } else if (playing) {
            bool run = focused || !opts.pauseAway || net.online();
            const bool over = room.dead();
            if (over) { // Only the end is on the screen, and nothing takes the mouse nor the keys.
                hud.inventory.open = false;
                room.covered = room.typing = true;
                if (room.player.daze.dead > 1.8f && IsKeyPressed(KEY_ENTER))
                    room.restart(), listener.leave(), hud.close(), hud = Hud{};
            } else if (hud.inventory.open = hud.inventory.open && !room.held(); hud.input(room, opts, Pointer::read(), GetFrameTime(), true)) {
                opts.save();
                active = opts;
            }
            room.frame(run ? std::min(net.online() ? .25f : .1f, GetFrameTime()) : 0, opts);
            diagnostics.draw(menu.ui, opts, &room); // Under the inventories.
            over ? room.drawDeath(opts, menu.ui) : hud.draw(room, opts, menu.ui);
            if (IsKeyPressed(KEY_ESCAPE) && !hud.inventory.escape() && !hud.panels.escape()) {
                if (room.carrier.orders().empty())
                    screen = net.online() ? Together : Home;
                else
                    room.carrier.cancel();
            }
        } else {
            if (net.inside()) // The friends do not wait for a menu.
                room.idle(std::min(.25f, GetFrameTime()), opts);
            changed = menu.draw(screen, opts);
            if (screen == Debug) {
                const std::string before = room.who, wrong = wear();
                if (!wrong.empty())
                    fprintf(stderr, "%s\n", wrong.c_str());
                if (net.online() && room.who != before)
                    net.wear(room.who);
                // The menu closed on a map: a file, one to be made now, or the one that is open, which needs no name.
                const std::string made = MapMaker::named(menu.wanted);
                const std::string path = menu.wanted.empty() ? current : made.empty() ? launch.assets + "/" + menu.wanted : made;
                if (path != current && !made.empty()) {
                    menu.wanted = made;
                    maker.start(made);
                    screen = Loading;
                } else if (path != current) {
                    std::string text;
                    menu.mapError = readText(path, text) ? room.open(text) : "Could not open " + path;
                    if (!menu.mapError.empty())
                        screen = Maps;
                    else if (arrive(path); menu.friends)
                        share();
                } else if (menu.friends && !net.online())
                    share();
            } else if (screen == Loading && maker.busy()) {
                menu.done = maker.done(), menu.total = maker.total();
                if (maker.ready() && !opening) {
                    menu.mapError = room.open(maker.take());
                    if (!menu.mapError.empty())
                        screen = menu.wanted.rfind("building:", 0) == 0 ? Buildings : Maps;
                    else if (arrive(menu.wanted), opening = true; menu.friends)
                        share();
                }
            } else if (screen != Loading && maker.busy())
                maker.cancel();
            opening = opening && screen == Loading; // Leaving with Esc keeps the new map, to resume it.
            if (opening && room.settled()) // The floor of the first storey is ready: no wait on the first frame.
                opening = false, screen = Debug;
        }
        if (!minimised) {
            // Brightness previews while its slider moves.
            drawBrightness(screen == Settings ? menu.draft.brightness : opts.brightness);
            // The indicators would cover the tabs.
            if (screen != Settings && !playing)
                diagnostics.draw(menu.ui, opts, nullptr);
        }
        Listener::Frame heard;
        heard.game = &room;
        heard.menu = screen != Debug && !net.inside(); // With friends the world is still heard.
        heard.running = focused || !opts.pauseAway || net.online();
        heard.heard = focused || !opts.muteAway;
        if (const Character *who = room.cast.find(room.who))
            heard.voice = who->voice;
        for (size_t n = 0; n < room.guests.size(); n++)
            if (const Character *who = room.cast.find(room.guests[n].look))
                heard.friends[n] = who->voice;
        heard.undead = &room.cast.undead;
        heard.clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        heard.over = Canvas::touched;
        heard.page = hud.inventory.open ? 1 + hud.inventory.page : 0;
        heard.opened = room.outlined[0];
        heard.elapsed = std::min(.1f, GetFrameTime());
        listener.frame(heard, screen == Settings ? menu.draft : opts); // The volumes are heard while they move.
        net.flush(GetTime());
        EndDrawing();
        if (changed) {
            if (!opts.sameWindow(active))
                opts.applyWindow();
            opts.applyTiming(focused, hurried);
            if (opts.zoom != active.zoom)
                room.target = opts.zoom * .01f;
            room.apply(opts);
            active = opts;
        }
    }
    if (room.record && !writeText(launch.record, recording.write()))
        launch.code = 1;
    net.leave();
    listener.close();
    diagnostics.stop();
    hud.close();
    room.closeDecor();
    room.closeImage();
    room.solids.close();
    room.gore.close();
    room.fever.close();
    room.weapons.close();
    if (room.cutout.id)
        UnloadShader(room.cutout);
    if (room.sunken.id)
        UnloadShader(room.sunken);
    room.vision.close();
    room.dummy.close();
    room.closeFigures();
    room.guests.clear(), room.dressFriends();
    if (room.mannequin.material.maps)
        room.mannequin.close();
    room.avatar.close();
    room.cast.close();
    menu.close();
    CloseWindow();
    if (menu.restart)
        updater.relaunch();
    return launch.code;
}
