#pragma once
#include "body.h"
#include "motion.h"
#include "raymath.h"
// Rigid transform from the rest position of a bone to its posed one. Columns are the
// lateral, long and front axes.
struct Frame {
    Vector3 x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}, offset{};
    Vector3 rotate(Vector3 v) const { return x * v.x + y * v.y + z * v.z; }
    Vector3 point(Vector3 v) const { return rotate(v) + offset; }
};
// Maps a rest segment onto a posed one, with a stable lateral axis.
Frame placed(Vector3 start, Vector3 end, Vector3 origin, Vector3 target, Vector3 right);
// Bends an arm so that the wrist gets to a point, or as near as it can, with the elbow towards the pole.
void reachFor(const Rig &rig, Vector3 shoulder, Vector3 hand, Vector3 pole, Vector3 &elbow, Vector3 &wrist);
Quaternion toQuaternion(const Frame &f);
Frame toFrame(Quaternion q);
Frame turned(const Frame &a, const Frame &b); // Rotation b followed by a, without offset.
Frame inverse(const Frame &f);                // Of the rotation.
// Axes of a bone at rest, so a clip made on one body can play on another.
Frame restBasis(const Rig &rig, int bone);
// Walk, run, turns, crouch and limp, from the state of the simulation.
// Held receives the weapon: the middle of the main fist, y to its head and z to the side that hits.
// Other receives the one of the other hand. Only the hands of the hold (hold.h) fill theirs.
void pose(const Player &p, const Rig &rig, Frame *bones, Frame *held = nullptr, Frame *other = nullptr);
// Last step, after the clips: turns only the head to the pointer.
void look(const Player &p, const Rig &rig, Frame *bones);
// Goes from one posed body to another, for the whole of it. Of the ankles goes the place, so no foot sinks.
void blend(const Frame *goal, float weight, float angle, const Rig &rig, Frame *bones);
Pose mix(const Pose &a, const Pose &b, float t);
Pose sample(const Clip &clip, float position); // From 0 to 1.
// Blends a clip over the pose. A clip for the whole body replaces the legs too. Otherwise its arms
// ride on the current torso, and an arm that the clip never moves keeps its own movement.
void play(const Pose &clip, const Clip &from, bool whole, float weight, float angle, const Rig &rig, Frame *bones);
