#pragma once
#include "canvas.h"
#include "options.h"
#include "room.h"

// The friends over the game (src/session.h): a name above each one, an arrow at the edge of the screen for who is out of
// it, a list with the life of everybody, and for a moment who came, died and left. Nothing when playing alone.
struct Party {
    void pass(Room &room, float elapsed); // Each frame: takes the news.
    void draw(const Room &room, const Options &options, Font font) const;

  private:
    struct Line {
        std::string text;
        float age = 0;
    };
    std::vector<Line> lines;
    bool fell[Guest::most] = {};
    float clock = 0;
    void drawNames(const Room &room, const Canvas &c, float w, float h, float scale) const;
    void drawList(const Room &room, const Canvas &c, float top) const;
};
