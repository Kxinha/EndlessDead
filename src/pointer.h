#pragma once
#include "raylib.h"
#include <string>
#include <vector>

// Mouse of one frame. A script can replace the real one, so tests and photos can click and drag.
struct Pointer {
    Vector2 at{-1, -1}; // Screen pixels.
    bool down = false, pressed = false, released = false, menu = false; // menu: right button pressed.
    bool ctrl = false, shift = false;
    float wheel = 0;
    static Pointer read();
};
// "0.3s 300,200; 0.1s 300,200 left; 0.5s 700,300 left": time, where it arrives in a straight line,
// and optional words: left, right, ctrl, shift, wheel+ or wheel-.
struct PointerScript {
    struct Leg {
        float seconds, x, y, wheel;
        bool left, right, ctrl, shift;
    };
    std::vector<Leg> legs;
    std::string parse(const std::string &text); // Empty text or the first error.
    float seconds() const;
    Pointer next(float elapsed);

  private:
    size_t leg = 0;
    float used = 0;
    bool left = false, right = false;
    Vector2 from{-1, -1};
};
