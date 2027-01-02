#pragma once
#include "cast.h"
#include "condition.h"
#include "health.h"
#include "options.h"
#include "pointer.h"
#include "route.h"
#include "skills.h"
#include "session.h"
#include <string>
#include <vector>

// Command line for tests, see "--help". Without arguments the game starts normally.
struct Launch {
    bool active = false, stop = false; // stop: leave now with the code below.
    int code = 0;
    bool placed = false, aimed = false, zoomed = false, routed = false;
    float x = 0, z = 0, aim = 90, zoom = 100;
    bool dummy = false;
    float dummyX = 0, dummyZ = 0;
    bool reveal = false;
    float infected = 0; // How far the infection is, from 0 to 1.
    bool tame = false;  // Zombies that do not attack.
    float weak = 100; // Life of the zombies when the scene opens, in percent.
    bool headless = false, planOnly = false, seeded = false;
    unsigned seed = 0;
    int storey = 0; // Of a building, to start on.
    bool oneStorey = false; // It was asked for: --plan prints only that one.
    float seconds = 60;
    float scroll = 0; // Of a settings tab taller than the window.
    int width = 1280, height = 720, photos = 1;
    std::string photo, record, dev, screen = "game", search;
    std::vector<std::string> settings; // "key=value" pairs.
    Health health; // Wounds to begin with.
    Condition condition;
    Skills skills;
    Route route;
    PointerScript pointer; // Mouse of the photos of the inventory.
    Character character{"default", ""};
    std::string assets = "assets";
    int hold = -1, offhand = -1; // Item types to start with in the main hand and in the other one.
    std::string scene, sceneFile; // Text and where it came from.
    // Playing with friends (src/session.h).
    bool hosts = false;
    Address calls;
    std::string named;          // Instead of the name of the player.
    std::vector<Guest> friends; // For photos: they only stand there.
    uint16_t port = Session::usual;
    Weather lag;

    Launch(int count, char **args);
    // Photos use the default options, never the player's file, so they are repeatable.
    void applySettings(Options &options);
    // Reads the scene and the character. Call from the game folder. Only an explicit --scene can stop the game.
    void loadScene();
    // Runs without a window and prints a log. Returns the exit code.
    int simulate();

  private:
    std::vector<std::pair<float Stats::*, float>> changes; // On top of the character.
    void fail(const std::string &why);
};
