#pragma once
#include "lobby.h"
#include "options.h"
#include "people.h"
#include "raylib.h"
#include "updater.h"
enum Screen { Home, Creation, Maps, Buildings, Zombies, Together, Loading, Settings, Debug };
struct Menu {
    Font title, ui;
    // What the player chose: a file of assets ("house.txt") or a generated map (src/maps.h). Empty means to go on
    // with the one that is open.
    std::string wanted;
    std::string resume; // The generated map that is open, to go back to it.
    std::string mapError;
    int done = 0, total = 0; // Storeys, while a building is being made.
    Options draft;
    bool quit = false, restart = false; // restart: quit and open the updated game
    Updater *updater = nullptr;
    People people; // Between Play and the maps.
    Lobby lobby;
    Session *net = nullptr; // Non-owning.
    bool friends = false;   // The next map is for playing with friends.
    std::string own;        // The name of the player for them, when it is not the one of the character page.
    bool leaves = false;    // The player left the game with friends: whoever reads it clears it.
    static std::string titleOf(const std::string &map); // The name of a map for the others.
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
