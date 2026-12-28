#pragma once
#include "canvas.h"
#include "options.h"
#include "pointer.h"
#include "simulation.h"

// Shared by the inventory window and the panels at the top of the screen.
constexpr Color tones[Categories] = {{196, 92, 70, 255}, {214, 222, 222, 255}, {222, 160, 60, 255}, {150, 162, 176, 255},
                                     {190, 70, 64, 255}, {164, 122, 80, 255}, {96, 128, 176, 255}, {112, 146, 92, 255}};
constexpr Color warning = {232, 84, 70, 255};
const Place bodyPlace{Place::Body, 0, 0, 0, 0}, nearbyPlace{Place::Nearby, 0, 0, 0, 0}, floorPlace{Place::Floor, 0, 0, 0, 0};

bool sameContainer(const Place &a, const Place &b); // All the floor counts as one.
bool isBag(const Item &item, uint32_t who); // Worn or held, with its own tab. Pockets of clothes are not.
const char *number(float v, int digits);
const char *amount(float v); // Small things need more digits: one nail weighs 4 g.
// Lower case without accents, for searching and sorting. Only Latin-1 letters appear in the names.
void fold(const char *in, char *out, size_t size);
// Search typed by the player, folded: the name or the category holds it. Empty finds everything.
bool searchMatch(const ItemType &type, const char *wanted);
// A search box: up to 32 letters, a caret moved by arrows or the mouse, and the text sliding to follow it.
struct SearchField {
    static constexpr int most = 32; // Letters, not bytes.
    char text[most * 2 + 1] = "", wanted[most * 2 + 1] = ""; // Typed, and folded for comparing.
    int caret = 0, first = 0; // Byte offsets: where letters go, and the first one shown.
    bool type(int limit = most); // Keys of this frame. True when the text changed.
    void clear() { text[0] = wanted[0] = 0, caret = first = 0; }
    // Draws the text inside the box. A click on it places the caret.
    void draw(const Canvas &c, Rectangle box, float size, bool active, const char *hint, Color ink, Color faint);
};
void clip(Rectangle r, float scale);
// Cuts the text with dots when it does not fit.
void fitted(const Canvas &c, const char *text, float x, float y, float size, float width, Color color);
void rightLabel(const Canvas &c, const char *text, float right, float y, float size, Color color);
void bar(float x, float y, float w, float part);
void star(float x, float y, Color color);

constexpr float quickH = 36, quickW = 104; // One place of the quick bar, at the bottom of the screen.
const char *quickLabel(int slot); // "1" to "9", then "0".
int quickKey(int slot);
constexpr float quickSizes[] = {.8f, 1, 1.25f}; // Small, Normal, Large of the bar at the bottom.
// Places of the bottom bar that show, one bit each. Hidden ones keep their key; empty ones, when hidden,
// come back while an item is dragged, so it can be dropped there.
unsigned quickShown(const Options &o, const Simulation &game, bool dragging);
// Shown places sit side by side in the middle. Outside the screen when hidden.
Rectangle quickPlace(int slot, float scale, const Options &o, unsigned shown);
int quickUnder(Vector2 at, float scale, const Options &o, unsigned shown); // -1 outside the bar.

// Menu of the right button. It only sends orders.
struct ItemMenu {
    struct Target {
        Place place;
        const char *name;
    };
    ItemId item = 0; // Zero is closed.
    std::vector<Order> picks; // What it acts on. The destination is filled in later.
    std::vector<Target> targets; // Containers offered by name. May be empty.
    Place take = bodyPlace, away = nearbyPlace;
    bool strict = false; // Favourites never leave the body.

    void open(ItemId id, Vector2 at);
    void draw(Simulation &game, const Canvas &c, const Pointer &mouse, float scale);

  private:
    Vector2 corner{};
    void send(Simulation &game, Place to, bool half = false);
};
