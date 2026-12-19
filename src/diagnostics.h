#pragma once
#include "motion.h"
#include "options.h"
#include "raylib.h"

struct Diagnostics {
    double nextSample = 0;
    double memory = -1;
    float frame = 0; // Smoothed, in milliseconds.
    // Player is null outside the game.
    void draw(Font font, const Options &options, const Player *player);
};
