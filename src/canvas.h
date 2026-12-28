#pragma once
#include "raylib.h"
#include <algorithm>
#include <cmath>

// AMOLED: the background stays at pure black, so those pixels are off.
constexpr Color orange = {246, 119, 70, 255}, paper = {236, 236, 236, 255}, muted = {150, 150, 150, 255},
                faint = {84, 84, 84, 255}, edge = {42, 42, 42, 255}, fill = {20, 20, 20, 255};

// Mouse state and widgets in the 1280 x 720 menu canvas.
struct Canvas {
    Font font;
    Vector2 mouse;
    bool click, blocked;
    int *&drag;
    float line = 1; // Width of a thin line: one unit, or one pixel where a unit is smaller.
    Color accent = orange; // Chosen by the player: accentOf(options).
    bool wheel = true;     // Sliders take the mouse wheel. Off where the wheel scrolls the page.

    // For text over the accent: readable on light and on dark colours.
    Color onAccent() const { return accent.r * 299 + accent.g * 587 + accent.b * 114 > 110000 ? BLACK : WHITE; }
    bool hover(float x, float y, float w, float h) const {
        const bool over = !blocked && CheckCollisionPointRec(mouse, {x, y, w, h});
        if (over && h <= 60) // Taller ones are whole lists and windows.
            touched = 1 + x + y * 4096;
        return over;
    }
    // The last button or row found under the mouse, for the clicks of the interface (src/listener.cpp). Zero: none
    // since somebody cleared it.
    static inline float touched = 0;
    float width(const char *text, float size) const { return MeasureTextEx(font, text, size, .5f).x; }
    void label(const char *text, float x, float y, float size, Color c) const {
        DrawTextEx(font, text, {x, y}, size, .5f, c);
    }
    void centered(const char *text, float x, float y, float size, Color c) const {
        label(text, x - width(text, size) / 2, y, size, c);
    }
    bool button(const char *text, float x, float y, float w, bool enabled = true, bool strong = false) const {
        bool over = enabled && hover(x, y, w, 34);
        DrawRectangleRec({x, y, w, 34}, over ? accent : fill);
        DrawRectangleLinesEx({x, y, w, 34}, line, strong && enabled ? accent : edge);
        centered(text, x + w / 2, y + 7, 19, over ? onAccent() : enabled ? paper : faint);
        return over && click;
    }
    void group(const char *name, float x, float y, float w, float h) const {
        float gap = width(name, 18) + 16;
        DrawRectangleRec({x, y, 18, 1}, edge);
        DrawRectangleRec({x + 18 + gap, y, w - 18 - gap, 1}, edge);
        DrawRectangleRec({x, y, 1, h}, edge);
        DrawRectangleRec({x + w - 1, y, 1, h}, edge);
        DrawRectangleRec({x, y + h, w, 1}, edge);
        label(name, x + 26, y - 10, 18, accent);
    }
    void check(const char *name, float x, float y, int &value) const {
        bool over = hover(x - 4, y - 4, 36 + width(name, 19), 28);
        DrawRectangleRec({x, y, 19, 19}, fill);
        DrawRectangleLinesEx({x, y, 19, 19}, 1, over ? accent : faint);
        if (value) {
            DrawLineEx({x + 4, y + 9}, {x + 8, y + 14}, 2.5f, accent);
            DrawLineEx({x + 7.5f, y + 14}, {x + 15, y + 5}, 2.5f, accent);
        }
        label(name, x + 30, y, 19, over ? WHITE : paper);
        if (over && click)
            value = !value;
    }
    void radio(const char *name, float x, float y, int &value, int option) const {
        bool over = hover(x - 4, y - 4, 34 + width(name, 19), 28);
        DrawRing({x + 9, y + 10}, 7.5f, 9, 0, 360, 32, over ? accent : faint);
        if (value == option)
            DrawCircleV({x + 9, y + 10}, 4.5f, accent);
        label(name, x + 28, y, 19, over ? WHITE : paper);
        if (over && click)
            value = option;
    }
    // One unit per step. Drag, wheel or the side buttons. Marks are evenly spaced stops.
    void slider(const char *name, float x, float y, float w, int &value, int low, int high,
                const char *text, int marks = 5) {
        float span = w - 156, at = span * (value - low) / (high - low), line = y + 37;
        label(name, x, y, 19, muted);
        bool over = hover(x - 8, line - 13, span + 16, 26);
        if (over && click)
            drag = &value;
        int change = over && !drag && wheel ? int(GetMouseWheelMove()) : 0;
        for (int i = 0; i < marks; i++)
            DrawRectangleRec({x + span * i / (marks - 1) - 1, line - 10, 2, 5}, faint);
        DrawRectangleRec({x, line - 1, span, 3}, edge);
        DrawRectangleRec({x, line - 1, at, 3}, accent);
        DrawRectangleRec({x + at - 4, line - 9, 8, 19}, over || drag == &value ? WHITE : paper);
        DrawRectangleRec({x + at - .5f, line - 5, 1, 11}, BLACK);
        for (int d : {-1, 1}) {
            float left = d < 0 ? x + w - 134 : x + w - 24;
            bool on = hover(left, line - 12, 24, 24);
            DrawRectangleLinesEx({left, line - 12, 24, 24}, 1, on ? accent : edge);
            DrawRectangleRec({left + 7, line - 1, 10, 2}, on ? accent : paper);
            if (d > 0)
                DrawRectangleRec({left + 11, line - 5, 2, 10}, on ? accent : paper);
            if (on && click)
                change = d;
        }
        centered(text, x + w - 67, line - 10, 19, paper);
        if (drag == &value)
            value = int(roundf(low + (mouse.x - x) / span * (high - low)));
        value = std::clamp(value + change, low, high);
    }
    void percent(const char *name, float x, float y, float w, int &value, int low, int high) {
        slider(name, x, y, w, value, low, high, TextFormat("%d%%", value));
    }
    // Draws the closed box. Returns true when clicked.
    bool dropdown(const char *name, const char *text, Rectangle box, bool enabled = true) const {
        bool over = enabled && hover(box.x, box.y, box.width, box.height);
        label(name, box.x, box.y - 25, 19, muted);
        DrawRectangleRec(box, fill);
        DrawRectangleLinesEx(box, 1, over ? accent : edge);
        label(text, box.x + 12, box.y + 6, 19, enabled ? paper : faint);
        float ax = box.x + box.width - 19, ay = box.y + box.height / 2;
        Color c = over ? accent : enabled ? muted : faint;
        DrawTriangle({ax - 6, ay - 3}, {ax, ay + 4}, {ax + 6, ay - 3}, c);
        return over && click;
    }
};
