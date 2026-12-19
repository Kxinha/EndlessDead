#include "diagnostics.h"
#include "menu.h"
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
int main() {
    ChangeDirectory(GetApplicationDirectory());
    Updater::cleanup();
    Options opts;
    opts.load();
    opts.openWindow("EndlessDead");
    SetExitKey(KEY_NULL);
    bool focused = true;
    opts.applyTiming(focused);
    Options active = opts;
    Diagnostics diagnostics;
    diagnostics.start();
    Updater updater;
    if (opts.checkUpdates)
        updater.check(); // only looks; installing always waits for a click
    Menu menu;
    menu.init();
    menu.updater = &updater;
    Screen screen = Home;
    Room room;
    room.body.init();
    room.vision.init(room.world.limits);
    room.target = room.zoom = opts.zoom * .01f;
    room.apply(opts);
    while (!WindowShouldClose() && !menu.quit) {
        if (focused != IsWindowFocused()) {
            focused = !focused;
            opts.applyTiming(focused);
        }
        bool changed = false, playing = screen == Debug;
        if (screen != Settings && IsKeyPressed(KEY_F3)) {
            opts.hudOn = !opts.hudOn;
            // F3 must show something even when every row is off.
            if (opts.hudOn && !(opts.showFps || opts.showFrame || opts.showCpu || opts.showCores ||
                                opts.showGpu || opts.showVram || opts.showRam || opts.showSysRam ||
                                opts.showNames || opts.showPlayer || opts.showWorld || opts.showRender))
                opts.showFps = 1;
            opts.save();
            active = opts;
        }
        BeginDrawing();
        ClearBackground(BLACK);
        if (playing) {
            bool run = focused || !opts.pauseAway;
            room.frame(run ? std::min(.1f, GetFrameTime()) : 0, opts);
            if (IsKeyPressed(KEY_ESCAPE))
                screen = Home;
        } else
            changed = menu.draw(screen, opts);
        // Brightness previews while its slider moves.
        drawBrightness(screen == Settings ? menu.draft.brightness : opts.brightness);
        // The indicators would cover the tabs.
        if (screen != Settings)
            diagnostics.draw(menu.ui, opts, playing ? &room : nullptr);
        EndDrawing();
        if (changed) {
            if (!opts.sameWindow(active))
                opts.applyWindow();
            opts.applyTiming(focused);
            if (opts.zoom != active.zoom)
                room.target = opts.zoom * .01f;
            room.apply(opts);
            active = opts;
        }
    }
    diagnostics.stop();
    room.vision.close();
    room.body.close();
    menu.close();
    CloseWindow();
    if (menu.restart)
        updater.relaunch();
}
