#pragma once
#include "healthpage.h"
#include "itemui.h"
#include "options.h"
#include "portrait.h"
#include "selection.h"
#include "skillpage.h"
#include "treatment.h"

// The inventory window and the quick bar. It only shows the items and sends orders to the Carrier.
struct Inventory {
    enum Page { ItemsPage, BodyPage, SkillsPage, Pages };
    bool open = false;
    Page page = ItemsPage;

    // Keyboard and mouse of the frame. Returns true when the position or size must be saved.
    bool input(Simulation &game, Options &options, const Pointer &pointer, float elapsed, bool keyboard);
    void draw(Simulation &game, Avatar &avatar, const Anatomy &anatomy, Options &o, Font font, bool panelDrag);
    void toggle(Page wanted); // Opens the page, or closes the window when it is already there.
    void close() { portrait.close(); }
    // Esc: closes the menu, the search or the window. False when nothing was open.
    bool escape();
    bool covers() const { return open && (inside || dragging || moving || sizing || menu.item || health.asking()); }
    bool writing() const { return open && typing; }
    ItemId pointed() const { return open ? hovered : 0; }
    // Furniture to outline: the one of the nearby tab in use and the one under the mouse in the tabs.
    ObjectId chosenFurniture() const { return panels[1].shown.kind == Place::Furniture ? panels[1].shown.id : 0; }
    ObjectId touchedFurniture() const { return touched; }

  private:
    struct Line { // Of a list: the title of a container or one item.
        bool title;
        ItemId item;
        Place place; // Container of the line.
        const char *name, *where;
        float kg, litres, capacity;
        int opening, count;
        bool folded;  // Of an item: a stack that can be opened and is closed.
        int unit = 0; // From 1, one unit of the open stack above. Zero is the stack.
    };
    enum Sort { ByKind, ByName, ByCount, ByKg, ByLitres };
    struct Filter { // A tab above a list.
        Place place; // None shows everything, Body your own pockets, the others one container.
        const char *name;
        int icon;
        float litres, capacity;
    };
    struct Panel {
        std::vector<Line> lines;
        std::vector<Filter> filters;
        Place shown; // Of the tab in use.
        float scroll = 0, slide = 0; // Of the list and of the tabs.
    } panels[2]; // Carried and nearby.
    ObjectId touched = 0; // Furniture of the tab under the mouse.
    Selection selection;
    std::vector<ItemId> scratch, healing;
    std::vector<ItemId> opened; // Stacks showing their units.
    HealthPage health;
    SkillPage skills;
    float healingScroll = 0;
    Urgency urgency;      // Of the list of treatment items.
    bool everything = false, changed = false; // That list shows all of them. An option must be saved.
    std::vector<uint64_t> folded;
    Pointer mouse; // In canvas units.
    Sort sort = ByKind;
    SearchField search;
    bool typing = false, inside = false, dragging = false, moving = false, sizing = false;
    ItemId hovered = 0, pressed = 0, lastClick = 0;
    int hoveredUnit = 0, pressedUnit = 0, lastUnit = 0; // Zero is the whole stack.
    int pressedQuick = -1, targetQuick = -1; // Shortcut being dragged and under the mouse.
    bool pressedCtrl = false;
    Vector2 grabbed{};
    ItemMenu menu;
    Portrait portrait;
    int expanded = -1;    // Group of wearGroups open under the mouse.
    bool wornList = false; // The body as a list of what is worn, instead of the character and the squares.
    int wornScroll = 0;    // First line of that list.
    bool turning = false; // Spinning the portrait.
    double clock = 0, clickTime = -1; // Seconds of game, so a scripted mouse can double click too.
    Place target;             // Under the mouse while dragging.
    unsigned seenItems = 0, seenWorld = 0;
    float seenX = 0, seenZ = 0, weight = 0;
    bool dirty = true;

    void rebuild(const Simulation &game);
    void section(const Simulation &game, Panel &panel, Place place, const char *name, const char *where, float capacity, int opening);
    void bags(const Simulation &game, Panel &panel, Place place, const char *where);
    void findFilters(const Simulation &game);
    void drawFilters(const Canvas &c, Panel &panel, Rectangle area, float scale);
    bool matches(const ItemType &type) const;
    bool chosen(ItemId id) const { return selection.has(id); }
    void send(Simulation &game, Place to, bool half);
    void openMenu(const Items &items, ItemId id);
    void quickMove(Simulation &game, ItemId id, int count = 0);
    void press(Simulation &game, ItemId id, int unit = 0);
    int unitsOf(const Items &items, ItemId id) const; // Selected, as an order wants: zero is all.
    void release(Simulation &game);
    void drawWorn(Simulation &game, const Canvas &c, Rectangle area);
    void drawWornList(Simulation &game, const Canvas &c, Rectangle area);
    void drawWornTabs(const Canvas &c, Rectangle area);
    void drawCell(Simulation &game, const Canvas &c, Rectangle r, int icon, ItemId id, bool over);
    void drawPanel(Simulation &game, const Canvas &c, Panel &panel, Rectangle area, float scale);
    void findHealing(const Simulation &game);
    void drawHealing(Simulation &game, const Canvas &c, Options &options, Rectangle area, float scale);
    void drawTabs(const Canvas &c, const Options &options, Rectangle window);
    void drawItemsHead(const Canvas &c, Rectangle window);
    void leave(); // Drops what was being done in the page.
    void drawFooter(Simulation &game, const Canvas &c, Rectangle area);
    void drawDrag(Simulation &game, const Canvas &c, float scale);
    void drawQuick(Simulation &game, const Canvas &c, const Options &o, float width, bool panelDrag);
};
