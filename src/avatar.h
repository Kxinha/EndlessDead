#pragma once
#include "body.h"
#include "motion.h"
#include "pose.h"
#include "ragdoll.h"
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
    Vector3 update(const Player &p, const World *world = nullptr); // The world stops a body that falls dead.
    Ragdoll corpse;
    void draw(const Player &p, Matrix tumble = MatrixIdentity()) const; // Turned around the feet first: a fall.
    void drawVisible(const Player &p, Shader silhouette) const;
    void close();

  private:
    const Body *library = nullptr;
    const Clip *stances[Stances][2] = {}; // Still and moving.
    const Clip *actions[Actions] = {};
    void dress();
};
