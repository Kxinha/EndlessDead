#pragma once
#include "room.h"
#include <string>

// Development only ("--dev"): reloads visual files when they are saved, with the game open.
struct Live {
    std::string folder, scene; // Project folder and scene file.
    bool poll(Room &room); // True when cached item or character references must be cleared.

  private:
    double next = 0;
    long looks = 0, shaders = 0, scenes = 0, models = 0; // Last seen file times.
};
