#pragma once
#include "raylib.h"

// Small drawings made of a few shapes, so there is no image to load.
enum IconKind { BodyIcon = -1, FloorIcon = -2, FurnitureIcon = -3 }; // Zero and up are item types.
constexpr int slotIcon(int slot) { return -4 - slot; } // Grey shape of an empty place of the body.
void drawIcon(int kind, float x, float y, float size, float alpha = 1);
