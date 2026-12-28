#pragma once
#include "raylib.h"

// What an infected character sees: veins that grow from the edges of the screen, a sick tone, a pulse in the corners and,
// near the end, eyes that close. Also the red of the teeth. One picture made once and one read of it per pixel, so an old
// computer pays little, and nothing at all while the character is well.
struct Fever {
    struct Sight {
        float sick = 0;  // From 0 to 1, Infection::progress.
        float teeth = 0; // How near a mouth is.
        float bite = 9;  // Seconds since the last bite.
        float dead = -1; // Seconds since death.
    };
    void draw(int width, int height, const Sight &now, float elapsed);
    void close();

  private:
    Texture2D veins{}; // Red: how much of a vein. Green: how far the infection must be to reach it. Blue: stains.
    Shader shader{};
    int sickLoc = 0, pulseLoc = 0, redLoc = 0, lidLoc = 0;
    float beat = 0, clock = 0;
    void prepare();
};
