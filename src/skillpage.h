#pragma once
#include "itemui.h"

// Skills page of the inventory window: two columns of groups. Each skill has its name with the XP multiplier, ten
// sections and, after them, the XP of the level being learned.
struct SkillPage {
    void draw(Skills &skills, const Canvas &c, const Pointer &mouse, Rectangle area, float scale);
    static const char *hint() { return "Test mode · Click a bar to set the level. Right-click to cycle through study bonuses."; }

  private:
    float scroll = 0;
    void drawRow(const Skills &skills, const Canvas &c, int i, Rectangle row, Rectangle bar, bool over);
    void drawBox(const Skills &skills, const Canvas &c, int i, Rectangle area);
};
