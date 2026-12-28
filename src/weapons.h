#pragma once
#include "raylib.h"
#include <string>
#include <vector>
// 3D models of the items that hands hold, made of a few lofts each (weapons.cpp) over one texture
// (assets/weapons.png, from scripts/armas.py). In metres: +Y from the butt to the head, +Z the side that hits.
struct WeaponModel {
    const char *item; // Id in items.cpp.
    float grip;       // Middle of the main fist, from the butt.
    float roll;       // Degrees around the handle when held, for heads that hit with another side.
    float rest;       // The same when it lies on the floor. Zero lies on its flank.
};
// The triangles, without a window. Three floats a position and a normal, two a texture point.
struct WeaponShape {
    std::vector<float> points, normals, uvs;
    std::vector<unsigned short> faces;
};
extern const WeaponModel weaponModels[];
extern const int weaponModelCount;
int weaponModel(int itemType); // -1 when the item has no model.
WeaponShape weaponShape(int model);

struct Weapons {
    void open(const std::string &assets);
    void close();
    bool ready() const { return !meshes.empty(); }
    // Held: the fist, the direction to the head and the side that hits. Offset in world metres.
    void drawHeld(int itemType, Vector3 fist, Vector3 along, Vector3 edge) const;
    // On the floor, centred on a point, with its shadow. Turn in radians. Needs the depth test.
    void drawLying(int itemType, float x, float z, float turn) const;

  private:
    struct Piece {
        Mesh mesh{};
        float length = 0, low = 0, slope = 0; // How it lies: on its two lowest points, one on each side of the middle.
    };
    std::vector<Piece> meshes;
    Material material{}, shadow{};
};
