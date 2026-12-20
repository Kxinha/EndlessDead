#pragma once
#include "anatomy.h"
#include "itemui.h"

// Health page of the inventory window: the status bars, the body with the life and the list of wounds.
// The healing items at its right belong to the window (src/healing.cpp), as every item does.
struct HealthPage {
    void draw(Simulation &game, const Canvas &c, const Anatomy &anatomy, const Pointer &mouse, Rectangle area, float scale);
    void drawMenu(Health &health, const Canvas &c, const Pointer &mouse, float scale); // Over everything.
    bool asking() const { return menu; } // The menu takes the next click.
    void leave() { menu = false; }

  private:
    enum Sort { Worst, Mildest, Newest } sort = Worst;
    std::vector<size_t> order; // Of the wounds in the list.
    float scroll = 0, conditionScroll = 0;
    int pointedLayer = -1, pointedPlace = 0; // Under the mouse in the last frame, in the list or in the body.
    bool menu = false;
    Vector2 corner{};
    int choices[Layers] = {-1, -1, -1};

    void drawCondition(Simulation &game, const Canvas &c, const Pointer &mouse, Rectangle a, float scale); // src/conditionpage.cpp
    void drawBody(Simulation &game, const Canvas &c, const Anatomy &anatomy, const Pointer &mouse, Rectangle a);
    void drawWounds(Simulation &game, const Canvas &c, const Pointer &mouse, Rectangle a, float scale);
};
Color needTint(int need); // Of the bar, or of the wounds.
float healthPulse(const Simulation &game); // From 0 to 1 and back, for what must call attention.
void lifeBar(Rectangle r, float life, float line); // Upright or lying down, by the larger side.
