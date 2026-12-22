#pragma once
#include "options.h"
#include "raylib.h"
#include "updater.h"
enum Screen { Home, Maps, Settings, Debug };
struct Menu {
    Font title, ui;
    int map = 0;             // Empty Tiles, House, Random House, Showroom.
    unsigned houseSeed = 0;  // Of the random house, new each time it is chosen.
    bool canResume = false;
    unsigned currentSeed = 0;
    std::string mapError;
    Options draft;
    bool quit = false, restart = false; // restart: quit and open the updated game
    Updater *updater = nullptr;
    float hudScroll = 0; // The HUD tab is taller than the window.
    void init();
    void close();
    void open(Tab first, const Options &live) { tab = first, draft = live; }
    // Returns true when the live options changed and must be applied.
    bool draw(Screen &, Options &live);

  private:
    Tab tab = General;
    int selected = 0, taken = 0; // taken: refused key, shown while binding.
    int binding = 0; // Waiting for a new key: 1 panels, 2 window, 3 health.
    int *drag = nullptr, *list = nullptr; // Slider being dragged and open drop-down.
    Rectangle listBox{};
    int colorNeed = 0;   // Status whose colour is being chosen.
    Options before; // Restored unless a new window mode is confirmed in time.
    double deadline = 0;
    bool commit(Options &live);
};
