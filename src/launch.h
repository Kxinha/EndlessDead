#pragma once
#include "options.h"
#include "route.h"
#include <string>
#include <vector>

// Command line for tests, see "--ajuda". Without arguments the game starts normally.
struct Launch {
    bool active = false, stop = false; // stop: leave now with the code below.
    int code = 0;
    bool placed = false, zoomed = false, routed = false;
    float x = 0, z = 0, aim = 90, zoom = 100;
    int width = 1280, height = 720, photos = 1;
    std::string photo, record, screen = "jogo";
    std::vector<std::string> settings; // "key=value" pairs.
    Route route;

    Launch(int count, char **args);
    // Photos use the default options, never the player's file, so they are repeatable.
    void applySettings(Options &options);

  private:
    void fail(const std::string &why);
};
