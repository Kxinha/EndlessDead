#pragma once
#include "finish.h"
#include "ragdoll.h"

// The two bodies of a finishing move (src/finish.h). The one who does it follows keys, like a blow. The zombie is a body
// that falls (src/ragdoll.h) with some of its joints led along a path, so its limbs hang and swing by themselves, and
// what it carries when it is let go it keeps. Then the hands go to where the zombie really is, whatever the two sizes.
void act(int move, float time, float angle, const Rig &rig, Frame *bones);
// Someone in the arms of a zombie, or the zombie (Player::clutch): each one has its feet on the floor and its trunk moves
// with the teeth and with each push. After both are posed, the hands of one go to the body of the other.
void clutch(const Player &p, const Rig &rig, Frame *bones);
// A zombie on its knees that eats somebody on the floor.
void feast(const Player &p, const Rig &rig, Frame *bones);
void clutchHands(const Player &p, const Rig &rig, Frame *bones, const Player &other, const Rig &otherRig, const Frame *body);
// Where the joints of the zombie are led, in its own space, and how hard, from 0 to 1.
struct Lead {
    Vector3 to[Ragdoll::Joints];
    float pull[Ragdoll::Joints];
    float wring; // Turn of the head on the neck, in radians.
};
Lead leadOf(const Player &zombie, const Rig &rig, const Vector3 *rest, float time);
// The hands of the player onto the zombie. Both posed, each one in its own space.
void takeHold(const Player &p, const Rig &rig, Frame *bones, const Player &zombie, const Rig &other, const Frame *body);
