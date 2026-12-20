#pragma once
#include "condition.h"
#include "items.h"
#include "raylib.h"

// Small drawings made of a few shapes, so there is no image to load.
enum IconKind { BodyIcon = -1, FloorIcon = -2, FurnitureIcon = -3 }; // Zero and up are item types.
constexpr int slotIcon(int slot) { return -4 - slot; } // Grey shape of an empty place of the body.
constexpr int needIcon(int need) { return slotIcon(Slots) - need; } // Of src/condition.h.
constexpr int viewIcon(int view) { return needIcon(need::Count) - view; } // Tabs of the body, of HealthPage::View.
void drawIcon(int kind, float x, float y, float size, float alpha = 1);
void drawListIcon(float x, float y, Color accent, float alpha); // "Everything": three lines, centred on x.
