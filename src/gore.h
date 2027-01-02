#pragma once
#include "avatar.h"
#include "world.h"

// The blood: drops that fly and fall where they must, stains and pools on the floor, smears on the walls, and what comes
// off a body. Only for the eyes, with fixed seeds. Everything has a limit: the oldest stain gives its place.
struct Gore {
    void init();
    void close();
    void clear(); // Another scene.
    // What a blow takes out: from where, to where, how hard, and whether it kills.
    void hit(Avatar &zombie, const Player &z, Vector3 at, Vector3 along, float force, bool dies);
    // A finishing move, for the part of it between two moments. Both bodies are already posed.
    void finish(int move, float before, float now, Avatar &zombie, const Player &z, Avatar &player, const Player &p);
    // What a body still loses, and how it lands.
    void bleed(Avatar &zombie, const Player &z, float elapsed);
    struct Feet { // Of somebody who may step on it.
        float wet[2] = {};
        bool stood[2] = {true, true};
    };
    void walk(const Player &p, Feet &feet); // Footprints.
    void step(float elapsed, const World &world);
    // On the ground plane laid down, as the floor (src/room.cpp).
    void drawFloor(const Box &shown) const;
    void draw(const Camera3D &view) const; // In the air, and the pieces.
    // On a wall: the piece it is on, and its height, to hide it when the wall is lowered.
    struct Smear {
        ObjectId wall;
        bool alongX;
        float x, y, z, size, run, age;
        int cell;
    };
    std::vector<Smear> smears;
    void drawSmear(const Smear &s) const;

  private:
    struct Drop {
        Vector3 at, go;
        float size, left; // Seconds until it lands.
        ObjectId wall;    // What it lands on. Zero is the floor.
    };
    struct Stain {
        float x, z, size, goal, stretch, turn, age, strength;
        int cell;
    };
    struct Head { // Off a neck, in the hand and then on the floor.
        Mesh mesh{};
        Material material{};
        std::vector<Vector3> points, normals;
        std::vector<Color> colors;
        Vector3 at{}, go{}, axis{1, 0, 0};
        Quaternion turn{0, 0, 0, 1};
        float scale = 1, spin = 0, drips = 0;
        bool held = false;
        Vector3 inHand{}; // Where the hand has it.
        Quaternion grip{0, 0, 0, 1};
    };
    struct Gut { // A chain of points. The first one stays in the belly.
        static constexpr int count = 18;
        Vector3 at[count], was[count];
        float link = 0, whole = .07f, thick = .022f;
        const Avatar *body = nullptr;
        bool asleep = false, torn = false; // Off the belly.
        int still = 0, held = -1;          // The hand that has it.
        Vector3 hand{}, belly{};
        Vector3 flesh[3][2]{}; // The trunk and the thighs it hangs from: it slides over them.
    };
    static constexpr size_t dropsMost = 2200, stainsMost = 3200, smearsMost = 300, headsMost = 5, gutsMost = 8;
    std::vector<Drop> drops;
    std::vector<Stain> stains;
    size_t oldest = 0, oldestSmear = 0;
    std::vector<Head> heads;
    std::vector<Gut> guts;
    Texture2D shapes{};
    unsigned seed = 7;
    const World *place = nullptr;
    Vector3 swung{}; // The head of the body in the hammer spin, a moment ago.
    float clock = 0, spare = 0;
    float roll();             // From 0 to 1.
    int part(float expected); // Drops of this moment, on average as many as this.
    void drop(Vector3 at, Vector3 go, float size);
    void burst(Vector3 at, Vector3 along, int count, float speed, float spread, float size = 1);
    void stain(float x, float z, float size, int cell, float stretch = 1, float turn = 0, float strength = 1);
    void pool(float x, float z, float grows, float most);
    void behead(Avatar &zombie, const Player &z, const Avatar &player, const Player &p);
    void pull(const Avatar &zombie, const Player &z, Vector3 right, Vector3 left);
    void drawGut(const Gut &g) const;
};
