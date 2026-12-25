#pragma once
#include "canvas.h"
#include "options.h"
#include "pointer.h"
#include "room.h"

// The number and the name of a storey for a moment after getting to it. Only in tall buildings.
struct StoreyNote {
    void draw(const Room &room, const Options &options, Font font);

    void pass(float elapsed) { age += elapsed; }

  private:
    int shown = Lifts::nowhere;
    float age = 0;
};
// The buttons inside a lift, on the right of the screen while the character stands in one. A click only asks:
// the simulation decides (Command::lift), the same for a recorded route or a server.
struct LiftPanel {
    void input(Room &room, const Options &options, const Pointer &mouse, bool free);
    void draw(const Room &room, const Options &options, Font font) const;
    bool covers() const { return over; }

  private:
    struct Button {
        Rectangle box;
        int height;
    };
    std::vector<Button> buttons;
    Rectangle window{};
    bool over = false;
    int pointed = Lifts::nowhere;
    void layout(const Room &room, const Options &options);
};
