#pragma once
#include "raylib.h"
#include <string>
#include <vector>
// Mirrored bones: the first of each pair is the anatomical right, at negative x when facing +Z.
// Limbs of the other side are five places ahead.
enum Bone { Pelvis, Spine, Head, Thigh, Shin, Foot, Arm, Forearm, LeftHand = 13, RightHand, LeftToe, RightToe, Bones };
struct Point {
    Vector3 rest, normal;
    int a, b;
    float blend;
    int tint;
    // Only imported models use more than two bones or a texture.
    int c = 0, d = 0;
    float third = 0, fourth = 0;
    Vector2 uv = {0, 0};
};
// Rest joints in body units (the whole body is 1.79 tall), with the mirrored ones at positive x.
// The animation reads these, so a body with other proportions moves without new animations.
struct Rig {
    Vector3 hip = {.098f, .937f, 0}, knee = {.098f, .502f, .014f}, ankle = {.098f, .084f, 0};
    Vector3 ball = {.098f, .010f, .115f}; // Where the toes bend.
    Vector3 chest = {0, 1.437f, 0}, neck = {0, 1.55f, 0}, eyes = {0, 1.69f, .128f};
    Vector3 shoulder = {.185f, 1.434f, 0}, elbow = {.277f, 1.131f, 0}, wrist = {.336f, .852f, .039f};
    Vector3 hand = {0, -1, 0}; // Direction of the palm from the wrist.
    float heel = -.065f;       // Behind the ankle.
    float thigh = .435f, shin = .418f, upper = .311f, fore = .277f;
};
// Bone orientations that do not depend on the proportions, so any body can play them.
struct Pose {
    Vector3 hip, chest; // Relative to the hip height and to the hip-chest distance.
    Quaternion turn[Bones];
};
struct Clip {
    static constexpr int rate = 30;
    std::string name;
    std::vector<Pose> poses; // The last one repeats the first in a loop.
    bool arms[2] = {};       // Which ones leave the rest position.
    float seconds() const { return float(poses.size() - 1) / rate; }
};
struct Tint {
    std::string name;
    Color color;
};
// Shape shared by every character that uses it. See Avatar for what each one owns.
struct Body {
    std::vector<Point> points;
    std::vector<unsigned short> faces;
    std::vector<Tint> tints;
    std::vector<Clip> clips;
    Rig rig;
    Material material{};
    Image image{}; // Until init sends it to the card.
    // The built-in body.
    std::vector<unsigned short> geometry();
    // A model made in Blender, see modelos/LEIA.md. Needs no window. Returns an empty text or the error.
    std::string load(const std::string &path);
    // Only the animations of a file, which needs bones but no mesh.
    std::string loadClips(const std::string &path);
    const Clip *clip(const std::string &name) const;
    void init();
    void close();
};
