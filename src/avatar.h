#pragma once
#include "body.h"
#include "motion.h"
struct Skin {
    Color skin = {182, 182, 182, 255}, shirt = {150, 150, 150, 255}, pants = {111, 111, 111, 255},
          boots = {65, 65, 65, 255};
};
Vector3 updateAvatar(Body &, const Player &, const Skin &);
void drawAvatar(Body &, const Player &);
