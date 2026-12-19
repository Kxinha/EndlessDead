#pragma once
#include "raylib.h"
#include <vector>
enum Bone { Pelvis, Spine, Head, Thigh, Shin, Foot, Arm, Forearm, LeftHand = 13, RightHand, LeftToe, RightToe, Bones };
struct Point {
    Vector3 rest, normal;
    int a, b;
    float blend;
    int tint;
};
struct Body {
    std::vector<Point> points;
    Mesh mesh{};
    Material material{};
    std::vector<unsigned short> geometry();
    void init();
    void close();
};
