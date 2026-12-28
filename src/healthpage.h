#pragma once
#include "anatomy.h"
#include "itemui.h"
#include "options.h"

// Health page of the inventory window: the status bars, the body with the life and the list of wounds.
// The healing items at its right belong to the window (src/healing.cpp), as every item does.
struct HealthPage {
    enum View { Anatomical, Heat, Insulation, Windproof, Permeable, Ballistic, Cutproof, Views }; // Tabs. From Insulation on, as in guard.
    // Options: what the small windows of src/statushud.h show. changed: one of them must be saved.
    void draw(Simulation &game, const Canvas &c, const Anatomy &anatomy, const Pointer &mouse, Rectangle area, float scale,
              Options &options, bool &changed);
    void drawMenu(Simulation &game, const Canvas &c, const Pointer &mouse, float scale); // Over everything.
    bool asking() const { return menu; } // The menu takes the next click.
    void leave() { menu = false; }
    const char *hint() const; // For the bottom of the window.

  private:
    View view = Anatomical;
    enum Sort { Worst, Mildest, Newest } sort = Worst;
    std::vector<size_t> order; // Of the wounds in the list.
    float scroll = 0, conditionScroll = 0;
    int pointedLayer = -1, pointedPlace = 0; // Under the mouse in the last frame, in the list or in the body.
    bool menu = false;
    Vector2 corner{};
    int choices[Layers] = {-1, -1, -1};

    void drawCondition(Simulation &game, const Canvas &c, const Pointer &mouse, Rectangle a, float scale, Options &o,
                       bool &changed); // src/conditionpage.cpp
    void drawBody(Simulation &game, const Canvas &c, const Anatomy &anatomy, const Pointer &mouse, Rectangle a);
    void drawInsides(Simulation &game, const Canvas &c, const Anatomy &anatomy, const Pointer &mouse, const Figure &f, Rectangle a);
    // src/bodymaps.cpp
    int drawViews(const Canvas &c, Rectangle a);
    void drawViewName(const Canvas &c, Rectangle a, int view);
    void drawMap(Simulation &game, const Canvas &c, const Anatomy &anatomy, const Pointer &mouse, const Figure &f, Rectangle a);
    void drawWounds(Simulation &game, const Canvas &c, const Pointer &mouse, Rectangle a, float scale);
};
Color needTint(int need, const Options &options); // Of the bar, or of the wounds.
void needBar(Rectangle r, float level, Color tint, float alpha = 1); // Five sections, filled up to the level in percent.
void drawEffect(Rectangle r, int need, Color tint, int strength, float pulse, float alpha = 1); // Square of an effect, with its marks.
const char *effectLevelName(int strength); // leve, moderado...
void drawEye(float x, float y, bool open, Color color); // Centred on the point.
float healthPulse(const Simulation &game); // From 0 to 1 and back, for what must call attention.
void lifeBar(Rectangle r, float life, float line, float alpha = 1); // Upright or lying down, by the larger side.
