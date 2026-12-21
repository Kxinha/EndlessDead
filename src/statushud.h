#pragma once
#include "canvas.h"
#include "options.h"
#include "pointer.h"
#include "simulation.h"

// Two small windows over the game, chosen in the health page: the status bars marked with the eye, and a
// column of effect squares like the moodles of Project Zomboid. Each one moves with the mouse, can be
// pinned, and a click opens the health page. With nothing to show, a window is not drawn.
struct StatusHud {
    // Mouse of the frame. Returns true when the layout must be saved.
    bool input(const Simulation &game, Options &options, const Pointer &pointer, bool enabled, Rectangle inventory);
    void draw(const Simulation &game, const Options &options, Font font);
    bool covers() const { return bars.inside || bars.held || moods.inside || moods.held; }
    bool clicked() const { return chosen; } // In this frame.

  private:
    struct Window { // Moved and pinned like the small human figure.
        bool inside = false, held = false, moving = false, overPin = false;
        Vector2 grabbed{}, start{};
    } bars, moods;
    int shownBars[need::Count], shownMoods[need::Count];
    int barCount = 0, moodCount = 0, named = -1; // named: effect under the mouse.
    bool chosen = false;
    Vector2 at{}; // Mouse of the frame, in canvas units.

    void choose(const Simulation &game, const Options &options);
    Rectangle barsBox(const Options &options) const;
    Rectangle moodsBox(const Options &options) const;
    bool move(Window &w, int &x, int &y, int &pinned, Rectangle box, bool wide, Vector2 at, const Pointer &mouse, bool enabled);
};
