#pragma once
#include "body.h"
#include "motion.h"
#include "pose.h"
#include "ragdoll.h"
#include <algorithm>
// What one character on screen owns: its colours and its posed vertices. The body is shared.
struct Avatar {
    const Body *body = nullptr;
    std::vector<Color> palette; // One colour per Body::tints.
    Mesh mesh{};
    Frame held[2]; // The weapon of each hand, in the space of the body: see pose(). It follows its hand in every clip.
    // The shared body only lends its clips.
    void wear(const Body &shape, const Body *shared = nullptr);
    bool paint(const std::string &part, Color color); // False when the body has no such part.
    // Poses the body. Returns the point between the eyes, in world metres.
    // The world stops a body that falls dead. The zombie is the one in the hands of this character, already posed.
    // Or the other one of the two that hold each other (Player::clutch).
    Vector3 update(const Player &p, const World *world = nullptr, const Player *zombie = nullptr, const Avatar *caught = nullptr);
    void arrange(const Player &p, const World *world, const Player *zombie, const Avatar *caught); // Only the bones.
    Frame bones[Bones]; // As they are now, in body units from the feet.
    Ragdoll corpse;
    // Blood on the skin and the clothes, one number for each vertex. It stays until the next look (src/gore.cpp).
    std::vector<unsigned char> stained;
    void soak(const Player &p, Vector3 at, float radius, float amount); // World metres. After update.
    void wash() { std::fill(stained.begin(), stained.end(), 0); }
    Color colorOf(int vertex) const; // Without light.
    bool headless = false; // The head is somewhere else, and the neck is closed.
    float crushed = 0;     // How much of the head gave in.
    float gutted = 0;      // How open the belly is.
    struct Loses {         // Where it still bleeds from: a place at rest of a bone.
        int bone = 0;
        Vector3 point{};
        float left = 0, rate = 0; // Seconds, and drops in each one.
        int knocks = 0, splashes = 0;
    } loses;
    void draw(const Player &p, Matrix tumble = MatrixIdentity()) const; // Turned around the feet first: a fall.
    void drawVisible(const Player &p, Shader silhouette) const;
    void close();

  private:
    const Body *library = nullptr;
    const Clip *stances[Stances][2] = {}; // Still and moving.
    const Clip *actions[Actions] = {};
    float fist[2] = {}; // How closed each hand is.
    void dress();
};
