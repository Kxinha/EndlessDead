#pragma once
#include <algorithm>
struct Color;
enum Tab { General, Interface, Video, Controls, Audio, Indicators, TabCount };
// Every field is an int listed in the table of options.cpp, which drives loading, saving,
// limits and defaults. Percentages use 100 as the neutral value.
struct Options {
    // General
    int zoom = 100, cameraSpeed = 100, bubble = 100, explored = 60, wallSlide = 1, pauseAway = 1, menuScale = 100,
        checkUpdates = 1, hudSize = 1; // Small, Normal, Large.
    int wallMode = 0; // Lower, Dots, Transparent.
    int seeThrough = 50; // Percent: how much of the furniture, doors and windows in the cutaway shows through.
    // Theme colour: hue in degrees, saturation and brightness in %.
    int accentHue = 17, accentSat = 72, accentValue = 96;
    // Inventory window in canvas units (canvasScale). X of -1 centres it.
    int inventoryOpacity = 78, inventoryX = -1, inventoryY = 40, inventoryW = 1120, inventoryH = 590;
    // The two panels at the top, yours and around you. Split is where the second column starts.
    int packX = -1, packY = 0, packW = 426, packH = 240, packSplit = 250, packPinned = 0;
    int lootX = -1, lootY = 0, lootW = 426, lootH = 240, lootSplit = 250, lootPinned = 0;
    int treatAll = 0; // Health page: every treatment item, or only the ones needed now.
    // Small human figure. X of -1 keeps it in the top right corner.
    int healthX = -1, healthY = 8, healthPinned = 0;
    // Small windows of status bars and of effects (src/statushud.h). X of -1 keeps them by the figure.
    // Hidden: one bit for each bar of src/condition.h. Dropped: only bars below their first section.
    int barsX = -1, barsY = 8, barsPinned = 0, barsHidden = 0, barsDropped = 0;
    // Each small window over the game: shown or not, and the opacity of its back and of its drawing.
    int healthShown = 1, healthBack = 30, healthFront = 100;
    int barsShown = 1, barsBack = 30, barsFront = 100;
    int moodsShown = 1, moodsBack = 0, moodsFront = 100;
    // Colour of each status (bar and effect), in the order of src/condition.h. Hue -1 keeps the default.
    static constexpr int needColors = 14;
    int needHue[needColors] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
    int needSat[needColors] = {}, needValue[needColors] = {};
    int moodsX = -1, moodsY = 154, moodsPinned = 0, moodsHidden = 0;
    // Quick bar at the bottom of the screen, only its look: Small, Normal, Large; opacity in %; empty places
    // hidden; one bit for each place hidden. The keys work all the same.
    int quickSize = 1, quickOpacity = 100, quickEmpty = 0, quickHidden = 0;
    // Video. Resolution zero follows the monitor.
    // lighting: 1 adds the light of windows and lamps, finer shading and a pass over the image (Room::frame).
    int monitor = 0, mode = 2, res = 0, startFull = 1, vsync = 1, cap = 3, saveAway = 1, msaa = 1,
        brightness = 100, lighting = 0;
    // Controls
    int sprintToggle = 0, zoomSpeed = 100, zoomInvert = 0, keyInventory = 258, keyQuick = 73,
        keyHealth = 72, keySkills = 75; // Raylib key codes: Tab, I, H and K.
    // Sound. Volumes in %: the master one is over all the others (src/listener.cpp).
    int master = 80, ambient = 80, echo = 80, horror = 80, character = 80, steps = 80, doors = 80, items = 80, combat = 80, undead = 80,
        clicks = 60, music = 60, muteAway = 1;
    // Indicators. Corners: top left, top right, bottom left, bottom right.
    // hudOn is the F3 switch for the whole panel; the others pick its rows.
    int showFps = 0, showFrame = 0, showRam = 0, showPlayer = 0, corner = 0, hudScale = 100,
        hudOpacity = 85, hudOn = 1, showCpu = 0, showCores = 0, showGpu = 0, showVram = 0, showSysRam = 0,
        showNames = 0, showWorld = 0, showRender = 0;

    // Changes one value by its settings.ini name, inside its limits. False if unknown.
    bool set(const char *key, int value);
    void load();
    void save() const;
    void reset(Tab tab);
    void resizeHud(int size); // Keeps the moved windows around the same point of the screen.
    bool operator==(const Options &o) const;
    bool sameWindow(const Options &o) const { return monitor == o.monitor && mode == o.mode && res == o.res; }
    // Creates the window, already in fullscreen when possible to avoid a visible switch.
    void openWindow(const char *title);
    void applyWindow();
    void applyTiming(bool focused, bool hurried = false) const; // Hurried: nobody sees it, and it must not wait for the screen.
};
constexpr int caps[] = {30, 60, 75, 120, 144, 165, 240, 0}; // Zero is unlimited.
constexpr int capCount = sizeof(caps) / sizeof(*caps);
constexpr int sizes[][2] = {{0, 0},      {800, 600},  {1024, 768},  {1280, 720}, {1366, 768},
                            {1600, 900}, {1920, 1080}, {2560, 1440}, {3840, 2160}};
constexpr float hudSizes[] = {.7f, .85f, 1}; // Large fills a 1280 x 720 canvas.
constexpr const char *hudNames[] = {"Small", "Normal", "Large"};
// Screen pixels per unit of a size that is "whole" pixels when Large. Never shrinks text beyond reading.
constexpr float hudScaled(float whole, int size) { return std::max(whole * hudSizes[size], std::min(whole, .7f)); }
// The same for the canvas of the game HUD: at least 1280 x 720 units, more in the smaller sizes.
// Everything drawn over the game uses it, so the three sizes work without other code.
float canvasScale(const Options &options);
Color accentOf(const Options &options); // Highlight colour of the HUD and the menus.
constexpr int accentDark = 40; // Darkest allowed, or it would vanish on the black background.
constexpr float miniHealthW = 72, miniHealthH = 138; // In canvas units.
constexpr int sizeCount = sizeof(sizes) / sizeof(*sizes);
const char *keyName(int key); // In English. Valid until a few calls later.
bool keyFree(int key);        // Not used by another command and known by name.
