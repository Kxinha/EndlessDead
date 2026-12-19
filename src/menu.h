#pragma once
#include "options.h"
#include "raylib.h"
enum Screen { Home, Settings, Debug };
struct Menu {
    Font title, ui;
    Options draft;
    bool quit = false;
    void init();
    void close();
    // Returns true when the live options changed and must be applied.
    bool draw(Screen &, Options &live);

  private:
    Tab tab = General;
    int selected = 0;
    int *drag = nullptr, *list = nullptr; // Slider being dragged and open drop-down.
    Rectangle listBox{};
    Options before; // Restored unless a new window mode is confirmed in time.
    double deadline = 0;
    bool commit(Options &live);
};
