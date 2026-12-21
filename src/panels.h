#pragma once
#include "itemui.h"
#include "options.h"

// Quick inventory: two panels at the top of the screen, like the ones of Project Zomboid. One shows
// what you carry and the other what is around. Each one shows a single container at a time, chosen in
// the strip at its side, and shrinks to its title when the mouse leaves. Orders go to the Carrier.
struct Panels {
    // Mouse and key of the frame. Disabled while the big window is open. True when the layout must be saved.
    bool input(Simulation &game, Options &options, const Pointer &pointer, float elapsed, bool enabled, bool keyboard);
    void draw(Simulation &game, Options &options, Font font);
    bool escape();              // Closes a menu or stops a drag. False when there was nothing.
    void reveal(ObjectId id);   // Clicked in the scenery: opens the panel with that container.
    bool covers() const { return on && (inside || drag || menu.item || sortMenu >= 0); }
    bool draggingItem() const { return on && drag == Holding; }
    bool writing() const { return on && typing >= 0; } // Keys go to a search box.
    void find(const char *text); // Search already typed in both panels, for photos.
    ItemId pointed() const { return on ? hovered : 0; }
    // Furniture to outline: the container on show and the one under the mouse in the strip.
    ObjectId shown() const;
    ObjectId touched() const { return on ? under : 0; }
    // With the tab of everything around on show: every piece of furniture in reach. Returns how many.
    int around(ObjectId *out, int most) const;

  private:
    enum Sorting { NameUp, NameDown, KindUp, KindDown, KgUp, KgDown, LitresUp, LitresDown };
    enum Drag { Nothing, Moving, Sizing, Stretching, Splitting, Scrolling, Boxing, Holding };
    struct Button { // Of the strip of containers.
        Place place;
        const char *name;
        int icon;
        float litres, capacity;
    };
    struct Row { // A group of equal items, or one unit of an open group.
        ItemId id;
        int unit; // -1 is the line of the group.
        int first, size, count; // Items of the group, inside members.
        uint32_t key;
        bool open;
    };
    struct Pick {
        ItemId id;
        int unit;
    };
    struct Side {
        std::vector<Button> buttons;
        std::vector<ItemId> members;
        std::vector<Row> rows;
        std::vector<uint32_t> opened; // Groups.
        std::vector<Pick> picked;
        Place place;                  // Container on show.
        int current = 0, anchor = -1, over = -1; // Button, first line of a Shift range, line under the mouse.
        Sorting order = NameUp;
        float scroll = 0, away = 0; // away: seconds since the mouse left.
        SearchField search;
        bool visible = true, collapsed = true, help = false;
    } sides[2]; // Yours and around you.
    struct Frame {
        Rectangle all, title, head, list, strip, controls, foot;
        float split;
    };
    struct Held { // Being dragged.
        Order order;
        const char *why; // Null when it fits.
    };
    Pointer mouse; // In canvas units.
    ItemMenu menu;
    int sortMenu = -1, typing = -1; // typing: side whose search box takes the keys.
    Vector2 sortAt{}, grabbed{};
    bool on = false, inside = false, moved = false, dirty = true, pressedPicked = false;
    bool layoutChanged = false;        // Pinned while drawing: saved in the next frame.
    const char *tip = nullptr;         // Name of the container under the mouse.
    Drag drag = Nothing;
    int from = 0, pressed = -1; // Side and line of the drag.
    ItemId hovered = 0, lastClick = 0;
    int lastUnit = 0;
    ObjectId under = 0;
    float clock = 0, clickTime = -1;
    Place target;                 // Where the dragged items would go.
    std::vector<Held> held;
    Place heldFor;
    unsigned heldVersion = 0;
    std::vector<ItemId> scratch;
    struct Group {
        uint32_t key;
        int first, size, count;
        float kg, litres;
    };
    std::vector<Group> groups;
    ItemId seenQuick[Carrier::quickSlots] = {};
    unsigned seenItems = 0, seenWorld = 0;
    float seenX = 0, seenZ = 0, weight = 0;
    int seenAngle = 99;

    static bool everything(const Place &p) { return p.kind == Place::Nearby || (p.kind == Place::Body && !p.slot); }
    Frame frame(const Options &options, int side) const;
    bool strong(int side) const; // Has a row of buttons below.
    void rebuild(const Simulation &game);
    void findButtons(const Simulation &game);
    void list(const Simulation &game, int side);
    bool belongs(const Simulation &game, const Item &item, const Place &place) const;
    void show(int side, int button);
    bool isPicked(const Side &side, const Row &row) const;
    void pick(Side &side, int row);
    void gather(const Simulation &game, const Side &side, std::vector<Order> &out) const;
    void gatherRow(const Simulation &game, const Side &side, int row, std::vector<Order> &out) const;
    const char *refuse(const Simulation &game, Order &order, float &room) const;
    void prepare(const Simulation &game, std::vector<Order> &orders, Place to);
    void send(Simulation &game, std::vector<Order> &orders, Place to);
    void press(Simulation &game, int side, int row, bool arrow);
    void twice(Simulation &game, int side, int row);
    void release(Simulation &game, float scale, const Options &o);
    void openMenu(const Simulation &game, int side, int row, ItemId item);
    bool shares(const Simulation &game, int side, int type) const;
    void transfer(Simulation &game, int side, int what);
    void drawSide(Simulation &game, Options &options, Canvas &c, int side, float scale);
    void drawRows(Simulation &game, const Frame &f, Canvas &c, int side, float scale, bool matching);
    void drawRow(const Simulation &game, const Canvas &c, const Side &side, const Row &row, Rectangle r, float split, bool dragged) const;
    void drawHeld(const Simulation &game, const Canvas &c, const Options &options);
    void drawTip(const Simulation &game, const Canvas &c, float scale) const;
    void drawSort(const Canvas &c);
};
