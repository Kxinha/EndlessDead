#pragma once
enum Tab { General, Video, Controls, Audio, Indicators, TabCount };
// Every field is an int listed in the table of options.cpp, which drives loading, saving,
// limits and defaults. Percentages use 100 as the neutral value.
struct Options {
    // General
    int zoom = 100, cameraSpeed = 100, bubble = 100, explored = 60, pauseAway = 1, menuScale = 100,
        checkUpdates = 1;
    // Inventory window in its 720-line canvas. X of -1 centres it.
    int inventoryOpacity = 78, inventoryX = -1, inventoryY = 40, inventoryW = 1120, inventoryH = 590;
    // The two panels at the top, yours and around you. Split is where the second column starts.
    int packX = -1, packY = 0, packW = 426, packH = 240, packSplit = 250, packPinned = 0;
    int lootX = -1, lootY = 0, lootW = 426, lootH = 240, lootSplit = 250, lootPinned = 0;
    // Video. Resolution zero follows the monitor.
    int monitor = 0, mode = 2, res = 0, startFull = 1, vsync = 1, cap = 3, saveAway = 1, msaa = 1,
        brightness = 100;
    // Controls
    int sprintToggle = 0, zoomSpeed = 100, zoomInvert = 0, keyInventory = 258, keyQuick = 73; // Raylib key codes, Tab and I.
    // Sound
    int ambient = 80, character = 80, steps = 80, music = 60;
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
    bool operator==(const Options &o) const;
    bool sameWindow(const Options &o) const { return monitor == o.monitor && mode == o.mode && res == o.res; }
    // Creates the window, already in fullscreen when possible to avoid a visible switch.
    void openWindow(const char *title);
    void applyWindow();
    void applyTiming(bool focused) const;
};
constexpr int caps[] = {30, 60, 75, 120, 144, 165, 240, 0}; // Zero is unlimited.
constexpr int capCount = sizeof(caps) / sizeof(*caps);
constexpr int sizes[][2] = {{0, 0},      {800, 600},  {1024, 768},  {1280, 720}, {1366, 768},
                            {1600, 900}, {1920, 1080}, {2560, 1440}, {3840, 2160}};
constexpr int sizeCount = sizeof(sizes) / sizeof(*sizes);
const char *keyName(int key); // In Portuguese. Valid until a few calls later.
bool keyFree(int key);        // Not used by another command and known by name.
