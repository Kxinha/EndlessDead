#pragma once
#include "weapons.h"
// Everything that is not a weapon: clothes, bags, food, medicine, tools. Its model stands on the floor as it was left
// there, with +Y up and its front to +Z, over assets/goods.png (scripts/objetos.py).
struct Builder;
bool goodsShape(const char *item, WeaponShape &shape); // False when there is none.
// Weapons and tools over the same texture, made as in weapons.cpp: +Y from the butt to the head. False if it is not one.
bool toolShape(const char *item, WeaponShape &shape);
