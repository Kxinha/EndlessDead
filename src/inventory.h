#pragma once
#include "options.h"
#include "pointer.h"
#include "simulation.h"

// The inventory window and the quick bar. It only shows the items and sends orders to the Carrier.
struct Inventory {
    bool open = false;

    // Keyboard and mouse of the frame. Returns true when the position or size must be saved.
    bool input(Simulation &game, Options &options, const Pointer &pointer, bool keyboard);
    void draw(Simulation &game, Options &options, Font font);
    // Esc: closes the menu, the search or the window. False when nothing was open.
    bool escape();
    bool covers() const { return open && (inside || dragging || moving || sizing || menuItem); }
    bool writing() const { return open && typing; }
    ItemId pointed() const { return open ? hovered : 0; }

  private:
    struct Line { // Of a list: the title of a container or one item.
        bool title;
        ItemId item;
        Place place; // Container of the line.
        const char *name, *where;
        float kg, litres, capacity;
        int opening, count;
        bool folded;
    };
    enum Sort { ByKind, ByName, ByCount, ByKg, ByLitres };
    struct Panel {
        std::vector<Line> lines;
        float scroll = 0;
    } panels[2]; // Carried and nearby.
    std::vector<ItemId> selection, scratch;
    std::vector<uint64_t> folded;
    Pointer mouse; // In canvas units.
    Sort sort = ByKind;
    char search[32] = "", wanted[32] = ""; // Typed, and without accents or capitals.
    bool typing = false, inside = false, dragging = false, moving = false, sizing = false;
    ItemId hovered = 0, pressed = 0, menuItem = 0, lastClick = 0;
    int pressedQuick = -1, targetQuick = -1; // Shortcut being dragged and under the mouse.
    bool pressedCtrl = false;
    Vector2 grabbed{}, menuAt{};
    double clickTime = -1;
    Place target;             // Under the mouse while dragging.
    unsigned seenItems = 0, seenWorld = 0;
    float seenX = 0, seenZ = 0, weight = 0;
    bool dirty = true;

    void rebuild(const Simulation &game);
    void section(const Simulation &game, Panel &panel, Place place, const char *name, const char *where, float capacity, int opening);
    void bags(const Simulation &game, Panel &panel, Place place, const char *where);
    bool matches(const ItemType &type) const;
    bool chosen(ItemId id) const;
    void send(Simulation &game, Place to, bool half);
    void quickMove(Simulation &game, ItemId id);
    void press(Simulation &game, ItemId id);
    void release(Simulation &game);
    void drawWorn(Simulation &game, const struct Canvas &c, Rectangle area);
    void drawPanel(Simulation &game, const struct Canvas &c, Panel &panel, Rectangle area, float scale);
    void drawFooter(Simulation &game, const struct Canvas &c, Rectangle area);
    void drawMenu(Simulation &game, const struct Canvas &c);
    void drawDrag(Simulation &game, const struct Canvas &c);
    void drawQuick(Simulation &game, const struct Canvas &c, float width);
};
