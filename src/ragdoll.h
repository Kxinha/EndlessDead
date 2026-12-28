#pragma once
#include "pose.h"

// A body that falls dead: its joints are points tied by rods that fall, hit the floor and the walls, and pull each other.
// It starts from the last pose, so no fall is like another one. Only for the eyes: the simulation knows that it is dead.
struct Ragdoll {
    enum Joint { Waist, Top, Shoulder, Elbow = 4, Wrist = 6, Hip = 8, Knee = 10, Ankle = 12, Ball = 14, Joints = 16 };
    Vector3 at[Joints], was[Joints]; // In the space of the body. The right side first, the left one after it.
    int steps = -1;                  // Taken so far. Negative before the fall.
    bool asleep = false;
    // Moves it to this many seconds after the death and writes the bones. They arrive with the pose of someone standing.
    void fall(const Player &p, const Rig &rig, const World *world, Frame *bones);

  private:
    struct Rod {
        int a, b;
        float low, high, pull; // Between these lengths, and how hard.
    };
    std::vector<Rod> rods;
    Frame last[Bones];
    int still = 0;
    void begin(const Player &p, const Rig &rig, const Frame *bones);
    void step(const Player &p, const Rig &rig, const World *world);
    void write(const Rig &rig, Frame *bones);
};
