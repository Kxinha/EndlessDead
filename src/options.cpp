#include "options.h"
#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>
namespace {
struct Field {
    const char *key;
    int Options::*value;
    int low, high;
    Tab tab;
};
constexpr Field fields[] = {
    {"zoom", &Options::zoom, 55, 315, General},
    {"camera_speed", &Options::cameraSpeed, 50, 200, General},
    {"bubble", &Options::bubble, 90, 180, General},
    {"explored", &Options::explored, 20, 90, General},
    {"wall_mode", &Options::wallMode, 0, 2, General},
    {"see_through", &Options::seeThrough, 0, 100, General},
    {"wall_slide", &Options::wallSlide, 0, 1, General},
    {"pause_away", &Options::pauseAway, 0, 1, General},
    {"menu_scale", &Options::menuScale, 70, 110, General},
    {"hud_size", &Options::hudSize, 0, 2, Interface},
    {"check_updates", &Options::checkUpdates, 0, 1, General},
    {"accent_hue", &Options::accentHue, 0, 359, Interface},
    {"accent_saturation", &Options::accentSat, 0, 100, Interface},
    {"accent_value", &Options::accentValue, accentDark, 100, Interface},
    {"inventory_opacity", &Options::inventoryOpacity, 30, 100, Interface},
    {"inventory_x", &Options::inventoryX, -1, 4000, Interface},
    {"inventory_y", &Options::inventoryY, 0, 1000, Interface},
    {"inventory_w", &Options::inventoryW, 980, 4000, Interface},
    {"inventory_h", &Options::inventoryH, 416, 1030, Interface},
    {"pack_x", &Options::packX, -1, 4000, Interface},
    {"pack_y", &Options::packY, 0, 1000, Interface},
    {"pack_w", &Options::packW, 300, 1000, Interface},
    {"pack_h", &Options::packH, 130, 1000, Interface},
    {"pack_split", &Options::packSplit, 120, 900, Interface},
    {"pack_pinned", &Options::packPinned, 0, 1, Interface},
    {"loot_x", &Options::lootX, -1, 4000, Interface},
    {"loot_y", &Options::lootY, 0, 1000, Interface},
    {"loot_w", &Options::lootW, 300, 1000, Interface},
    {"loot_h", &Options::lootH, 130, 1000, Interface},
    {"loot_split", &Options::lootSplit, 120, 900, Interface},
    {"loot_pinned", &Options::lootPinned, 0, 1, Interface},
    {"treatment_all", &Options::treatAll, 0, 1, Interface},
    {"health_x", &Options::healthX, -1, 4000, Interface},
    {"health_y", &Options::healthY, 0, 1000, Interface},
    {"health_pinned", &Options::healthPinned, 0, 1, Interface},
    {"bars_x", &Options::barsX, -1, 4000, Interface},
    {"bars_y", &Options::barsY, 0, 1000, Interface},
    {"bars_pinned", &Options::barsPinned, 0, 1, Interface},
    {"bars_hidden", &Options::barsHidden, 0, 16383, Interface},
    {"bars_dropped", &Options::barsDropped, 0, 1, Interface},
    {"moods_x", &Options::moodsX, -1, 4000, Interface},
    {"moods_y", &Options::moodsY, 0, 1000, Interface},
    {"moods_pinned", &Options::moodsPinned, 0, 1, Interface},
    {"moods_hidden", &Options::moodsHidden, 0, 16383, Interface},
    {"quick_size", &Options::quickSize, 0, 2, Interface},
    {"quick_opacity", &Options::quickOpacity, 10, 100, Interface},
    {"quick_empty", &Options::quickEmpty, 0, 1, Interface},
    {"quick_hidden", &Options::quickHidden, 0, 1023, Interface},
    {"health_shown", &Options::healthShown, 0, 1, Interface},
    {"health_back", &Options::healthBack, 0, 100, Interface},
    {"health_front", &Options::healthFront, 10, 100, Interface},
    {"bars_shown", &Options::barsShown, 0, 1, Interface},
    {"bars_back", &Options::barsBack, 0, 100, Interface},
    {"bars_front", &Options::barsFront, 10, 100, Interface},
    {"moods_shown", &Options::moodsShown, 0, 1, Interface},
    {"moods_back", &Options::moodsBack, 0, 100, Interface},
    {"moods_front", &Options::moodsFront, 10, 100, Interface},
    {"monitor", &Options::monitor, 0, 31, Video},
    {"mode", &Options::mode, 0, 2, Video},
    {"resolution", &Options::res, 0, sizeCount - 1, Video},
    {"start_fullscreen", &Options::startFull, 0, 1, Video},
    {"vsync", &Options::vsync, 0, 1, Video},
    {"fps_limit", &Options::cap, 0, capCount - 1, Video},
    {"save_away", &Options::saveAway, 0, 1, Video},
    {"msaa", &Options::msaa, 0, 1, Video},
    {"brightness", &Options::brightness, 50, 150, Video},
    {"lighting", &Options::lighting, 0, 1, Video},
    {"sprint_toggle", &Options::sprintToggle, 0, 1, Controls},
    {"zoom_speed", &Options::zoomSpeed, 25, 300, Controls},
    {"zoom_invert", &Options::zoomInvert, 0, 1, Controls},
    {"key_inventory", &Options::keyInventory, 32, 348, Controls},
    {"key_quick", &Options::keyQuick, 32, 348, Controls},
    {"key_health", &Options::keyHealth, 32, 348, Controls},
    {"key_skills", &Options::keySkills, 32, 348, Controls},
    {"volume_master", &Options::master, 0, 100, Audio},
    {"room_echo", &Options::echo, 0, 100, Audio},
    {"volume_horror", &Options::horror, 0, 100, Audio},
    {"volume_doors", &Options::doors, 0, 100, Audio},
    {"volume_items", &Options::items, 0, 100, Audio},
    {"volume_combat", &Options::combat, 0, 100, Audio},
    {"volume_undead", &Options::undead, 0, 100, Audio},
    {"volume_interface", &Options::clicks, 0, 100, Audio},
    {"mute_away", &Options::muteAway, 0, 1, Audio},
    {"volume_ambient", &Options::ambient, 0, 100, Audio},
    {"volume_character", &Options::character, 0, 100, Audio},
    {"volume_steps", &Options::steps, 0, 100, Audio},
    {"volume_music", &Options::music, 0, 100, Audio},
    {"show_fps", &Options::showFps, 0, 1, Indicators},
    {"show_frame", &Options::showFrame, 0, 1, Indicators},
    {"show_ram", &Options::showRam, 0, 1, Indicators},
    {"show_player", &Options::showPlayer, 0, 1, Indicators},
    {"corner", &Options::corner, 0, 3, Indicators},
    {"hud_scale", &Options::hudScale, 75, 200, Indicators},
    {"hud_opacity", &Options::hudOpacity, 0, 100, Indicators},
    {"hud_on", &Options::hudOn, 0, 1, Indicators},
    {"show_cpu", &Options::showCpu, 0, 1, Indicators},
    {"show_cores", &Options::showCores, 0, 1, Indicators},
    {"show_gpu", &Options::showGpu, 0, 1, Indicators},
    {"show_vram", &Options::showVram, 0, 1, Indicators},
    {"show_system_ram", &Options::showSysRam, 0, 1, Indicators},
    {"show_names", &Options::showNames, 0, 1, Indicators},
    {"show_world", &Options::showWorld, 0, 1, Indicators},
    {"show_render", &Options::showRender, 0, 1, Indicators},
};
} // namespace
// The colours of the statuses are arrays, kept out of the table: need_hue_3, need_saturation_3...
namespace {
struct Colours {
    const char *key;
    int (Options::*values)[Options::needColors];
    int low, high;
} colours[] = {{"need_hue_%d", &Options::needHue, -1, 359},
               {"need_saturation_%d", &Options::needSat, 0, 100},
               {"need_value_%d", &Options::needValue, accentDark, 100}};
} // namespace
bool Options::set(const char *key, int value) {
    for (auto &list : colours)
        for (int i = 0; i < needColors; i++)
            if (!strcmp(key, TextFormat(list.key, i))) {
                (this->*list.values)[i] = std::clamp(value, list.low, list.high);
                return true;
            }
    for (auto &field : fields)
        if (!strcmp(key, field.key)) {
            this->*field.value = std::clamp(value, field.low, field.high);
            return true;
        }
    return false;
}
void Options::load() {
    FILE *f = fopen("settings.ini", "r");
    if (!f)
        return;
    const int wanted = hudSize;
    hudSize = 2; // Files from before this option hold positions of the Large size.
    bool sized = false;
    int old[12], count = 0;
    while (count < 12 && fscanf(f, "%d", &old[count]) == 1)
        count++;
    if (count >= 10) {
        // Version 0.1 files hold bare numbers. Window mode and size restart from the defaults.
        constexpr int oldCaps[] = {7, 0, 1, 3, 4, 5, 6};
        monitor = old[0];
        vsync = old[3];
        if (unsigned(old[4]) < 7)
            cap = oldCaps[old[4]];
        msaa = old[5];
        ambient = old[6], character = old[7], steps = old[8], music = old[9];
        if (count == 12)
            showFps = old[10], showRam = old[11];
    } else {
        rewind(f);
        char line[128], key[64];
        int value;
        while (fgets(line, sizeof line, f))
            if (sscanf(line, "%63[a-z_0-9] = %d", key, &value) == 2) {
                set(key, value);
                sized = sized || !strcmp(key, "hud_size");
            }
    }
    fclose(f);
    for (auto &field : fields)
        this->*field.value = std::clamp(this->*field.value, field.low, field.high);
    if (!sized)
        resizeHud(wanted);
    // A refused or repeated key goes back to the first one of these that is left.
    int *const keys[] = {&keyInventory, &keyQuick, &keyHealth, &keySkills};
    const int spare[] = {KEY_TAB, KEY_I, KEY_H, KEY_K};
    for (int i = 0; i < 4; i++) {
        auto used = [&](int key) { return std::any_of(keys, keys + i, [&](const int *other) { return *other == key; }); };
        for (int k = i; !keyFree(*keys[i]) || used(*keys[i]); k = (k + 1) % 4)
            *keys[i] = spare[k];
    }
}
void Options::save() const {
    if (FILE *f = fopen("settings.ini", "w")) {
        for (auto &field : fields)
            fprintf(f, "%s = %d\n", field.key, this->*field.value);
        for (auto &list : colours)
            for (int i = 0; i < needColors; i++)
                fprintf(f, "%s = %d\n", TextFormat(list.key, i), (this->*list.values)[i]);
        fclose(f);
    }
}
void Options::reset(Tab tab) {
    const Options defaults;
    for (auto &field : fields)
        if (field.tab == tab)
            this->*field.value = defaults.*field.value;
    if (tab == Interface)
        for (auto &list : colours)
            std::copy(std::begin(defaults.*list.values), std::end(defaults.*list.values), std::begin(this->*list.values));
}
void Options::resizeHud(int size) {
    const float k = hudSizes[hudSize] / hudSizes[size];
    hudSize = size;
    const struct {
        int &x, &y, w;
    } windows[] = {{inventoryX, inventoryY, inventoryW}, {packX, packY, packW}, {lootX, lootY, lootW}, {healthX, healthY, int(miniHealthW)},
                  {barsX, barsY, 130}, {moodsX, moodsY, 42}};
    for (auto &at : windows) {
        if (at.x >= 0) // Not centred.
            at.x = std::max(0, int(roundf((at.x + at.w * .5f) * k - at.w * .5f)));
        at.y = int(roundf(at.y * k));
    }
}
float canvasScale(const Options &o) {
    return hudScaled(std::max(.01f, std::min(GetScreenWidth() / 1280.f, GetScreenHeight() / 720.f)), o.hudSize);
}
Color accentOf(const Options &o) { return ColorFromHSV(o.accentHue, o.accentSat * .01f, o.accentValue * .01f); }
bool Options::operator==(const Options &o) const {
    return std::all_of(std::begin(fields), std::end(fields),
                       [&](const Field &field) { return this->*field.value == o.*field.value; }) &&
           std::all_of(std::begin(colours), std::end(colours), [&](const Colours &list) {
               return std::equal(std::begin(this->*list.values), std::end(this->*list.values), std::begin(o.*list.values));
           });
}
void Options::openWindow(const char *title) {
    if (startFull)
        mode = 2;
    bool direct = mode == 2 && !res && !monitor;
    SetConfigFlags((msaa ? FLAG_MSAA_4X_HINT : 0) | (direct ? FLAG_FULLSCREEN_MODE : 0));
    InitWindow(direct ? 0 : 1280, direct ? 0 : 720, title);
    if (!direct)
        applyWindow();
}
void Options::applyWindow() {
    monitor = std::clamp(monitor, 0, std::max(0, GetMonitorCount() - 1));
    if (IsWindowFullscreen())
        ToggleFullscreen();
    ClearWindowState(FLAG_WINDOW_UNDECORATED | FLAG_WINDOW_RESIZABLE);
    int fullW = GetMonitorWidth(monitor), fullH = GetMonitorHeight(monitor);
    int width = sizes[res][0], height = sizes[res][1];
    if (mode == 1 || !res)
        width = fullW, height = fullH;
    if (mode == 0 && !res)
        width = width * 3 / 4, height = height * 3 / 4;
    if (mode == 1)
        SetWindowState(FLAG_WINDOW_UNDECORATED);
    // A normal window can be resized and maximized; every frame reads the current screen size.
    if (mode == 0)
        SetWindowState(FLAG_WINDOW_RESIZABLE);
    SetWindowSize(width, height);
    if (mode == 1) {
        Vector2 pos = GetMonitorPosition(monitor);
        SetWindowPosition(pos.x, pos.y);
    } else
        SetWindowMonitor(monitor);
    if (mode == 2)
        ToggleFullscreen();
}
void Options::applyTiming(bool focused, bool hurried) const {
    if (vsync && !hurried)
        SetWindowState(FLAG_VSYNC_HINT);
    else
        ClearWindowState(FLAG_VSYNC_HINT);
    const int fps = saveAway && !focused ? 30 : caps[cap];
    SetTargetFPS(hurried && (!fps || fps > 60) ? 60 : fps); // Without the screen to wait for, it would take a whole core.
}
const char *keyName(int key) {
    static const struct {
        int key;
        const char *name;
    } special[] = {{KEY_TAB, "Tab"}, {KEY_SPACE, "Space"}, {KEY_BACKSPACE, "Backspace"}, {KEY_INSERT, "Insert"},
                   {KEY_DELETE, "Delete"}, {KEY_HOME, "Home"}, {KEY_END, "End"}, {KEY_PAGE_UP, "Page Up"},
                   {KEY_PAGE_DOWN, "Page Down"}, {KEY_CAPS_LOCK, "Caps Lock"}};
    for (auto &s : special)
        if (s.key == key)
            return s.name;
    if (key >= KEY_F1 && key <= KEY_F12)
        return TextFormat("F%d", key - KEY_F1 + 1);
    if ((key >= KEY_A && key <= KEY_Z) || (key >= KEY_ZERO && key <= KEY_NINE))
        return TextFormat("%c", key);
    return "That key";
}
bool keyFree(int key) {
    if (key == KEY_F3 || key == KEY_SPACE || (key < 128 && strchr("WASDCEGPZ0123456789", key)))
        return false;
    return strcmp(keyName(key), "That key") != 0;
}
