#pragma once
#include "anatomy.h"
#include "canvas.h"
#include "options.h"
#include "pointer.h"
#include "simulation.h"

// Small human figure always on the screen. It shows where the wounds are, moves with the mouse, can be
// pinned in place, and a click opens the health page.
struct MiniHealth {
    Anatomy anatomy; // Shared with the health page.

    // Mouse of the frame. Returns true when the position must be saved.
    bool input(Options &options, const Pointer &pointer, bool enabled, Rectangle inventory);
    void draw(const Simulation &game, const Options &options);
    void close() { anatomy.close(); }
    bool covers() const { return inside || held; }
    bool clicked() const { return chosen; } // In this frame.

  private:
    bool hidden = false, inside = false, held = false, moving = false, overPin = false, chosen = false;
    Vector2 grabbed{}, start{};
};
