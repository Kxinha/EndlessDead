#pragma once
#include "raylib.h"

// Small drawings made of a few shapes, so there is no image to load.
enum IconKind { BodyIcon = -1, FloorIcon = -2, FurnitureIcon = -3 }; // Zero and up are item types.
void drawIcon(int kind, float x, float y, float size, float alpha = 1);
