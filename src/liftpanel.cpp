#include "liftpanel.h"

namespace {
const char *numberOf(int height) { return height == 0 ? "L" : height < 0 ? TextFormat("B%d", -height) : TextFormat("%d", height); }
} // namespace

void StoreyNote::draw(const Room &room, const Options &options, Font font) {
    const World &world = room.world;
    const std::string &name = world.titles[world.level];
    const int height = world.heights[world.level];
    if (name.empty() || room.lifts.inside >= 0) { // Houses have no names, and the panel of the lift already tells.
        shown = room.lifts.inside >= 0 ? Lifts::nowhere : height;
        return;
    }
    if (height != shown)
        shown = height, age = 0;
    const float seen = std::min({1.f, age * 5, (2.6f - age) * 2});
    if (seen <= 0)
        return;
    int *drag = nullptr;
    const Canvas c{font, {}, false, true, drag, 1, accentOf(options)};
    const float scale = canvasScale(options), middle = GetScreenWidth() / scale / 2;
    BeginMode2D({{}, {}, 0, scale});
    const float w = std::max(120.f, MeasureTextEx(font, name.c_str(), 19, 0).x + 48);
    DrawRectangleRec({middle - w / 2, 22, w, 84}, Fade(BLACK, .8f * seen));
    c.centered(numberOf(height), middle, 28, 44, Fade(c.accent, seen));
    c.centered(name.c_str(), middle, 77, 19, Fade(paper, seen));
    EndMode2D();
}

void LiftPanel::layout(const Room &room, const Options &options) {
    buttons.clear();
    window = {};
    const int k = room.lifts.inside;
    if (k < 0)
        return;
    std::vector<int> heights;
    for (int n = 0; n < room.world.storeys(); ++n)
        if (room.world.has(n) && k < int(room.world.stops[n].size()))
            heights.push_back(room.world.heights[n]);
    std::sort(heights.begin(), heights.end(), [](int a, int b) { return a > b; });
    const float scale = canvasScale(options), size = 44, gap = 6, head = 92, foot = 44;
    const int columns = heights.size() > 24 ? 5 : heights.size() > 8 ? 4 : 2, rows = (int(heights.size()) + columns - 1) / columns;
    const float w = columns * (size + gap) + gap + 20, h = head + rows * (size + gap) + foot;
    window = {GetScreenWidth() / scale - w - 24, std::max(12.f, (GetScreenHeight() / scale - h) / 2), w, h};
    // The lowest storeys at the bottom, counted from the left like any real panel.
    for (size_t i = 0; i < heights.size(); ++i) {
        const int fromBottom = int(heights.size() - 1 - i);
        buttons.push_back({{window.x + 13 + fromBottom % columns * (size + gap), window.y + head + (rows - 1 - fromBottom / columns) * (size + gap), size, size}, heights[i]});
    }
}
void LiftPanel::input(Room &room, const Options &options, const Pointer &mouse, bool free) {
    layout(room, options);
    pointed = Lifts::nowhere;
    const float scale = canvasScale(options);
    const Vector2 at{mouse.at.x / scale, mouse.at.y / scale};
    over = free && !buttons.empty() && CheckCollisionPointRec(at, window);
    if (!over)
        return;
    for (const Button &b : buttons)
        if (CheckCollisionPointRec(at, b.box)) {
            pointed = b.height;
            if (mouse.pressed)
                room.liftOrder = b.height;
        }
}
void LiftPanel::draw(const Room &room, const Options &options, Font font) const {
    if (buttons.empty() || room.lifts.inside < 0)
        return;
    const Lifts::Lift &lift = room.lifts.all[room.lifts.inside];
    int *drag = nullptr;
    const Canvas c{font, {}, false, true, drag, 1, accentOf(options)};
    BeginMode2D({{}, {}, 0, canvasScale(options)});
    DrawRectangleRec(window, Fade(BLACK, .92f));
    DrawRectangleLinesEx(window, 1, edge);
    // Where it is, and which way it goes.
    const int now = lift.passing();
    const bool moving = lift.state == Lifts::Moving;
    DrawRectangleRec({window.x + 13, window.y + 13, window.width - 26, 66}, fill);
    c.centered(numberOf(now), window.x + window.width / 2, window.y + 20, 48, c.accent);
    if (moving || lift.ordered) {
        const float x = window.x + window.width - 44, y = window.y + 46;
        lift.to > lift.at ? DrawTriangle({x - 11, y + 8}, {x + 11, y + 8}, {x, y - 11}, c.accent)
                          : DrawTriangle({x - 11, y - 8}, {x, y + 11}, {x + 11, y - 8}, c.accent);
    }
    for (const Button &b : buttons) {
        const bool here = !moving && b.height == lift.at, going = lift.ordered && b.height == lift.to, on = b.height == pointed;
        DrawRectangleRec(b.box, going ? c.accent : on ? edge : fill);
        DrawRectangleLinesEx(b.box, 1, here || on ? c.accent : edge);
        c.centered(numberOf(b.height), b.box.x + b.box.width / 2, b.box.y + 12, 21, going ? c.onAccent() : here || on ? paper : muted);
    }
    const int shown = pointed != Lifts::nowhere ? pointed : lift.ordered ? lift.to : now;
    const int n = room.world.at(shown);
    if (n >= 0)
        c.centered(room.world.titles[n].c_str(), window.x + window.width / 2, window.y + window.height - 33, 19, paper);
    EndMode2D();
}
