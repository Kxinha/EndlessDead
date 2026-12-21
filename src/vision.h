#pragma once
#include "raylib.h"
#include "look.h"
#include "world.h"
#include <string>

// Local render region. Long-range queries use World directly.
struct Vision {
    static constexpr float remembered = .6f; // Default light on explored places out of view.
    // The camera looks down this many radians from the corner at +X +Z (see Room::frame).
    static constexpr float pitch = 30 * 3.14159265f / 180;
    RenderTexture2D memory{}, shadow{};
    RenderTexture2D otherMemory{}; // Kept while exploring the other floor.
    void changeFloor(Box region);
    int shadowLoc;
    unsigned lastRevision = 0;
    Shader shader{}, solid{};
    int eyeLoc, passLoc, solidEye, solidShadow, opacityLoc;
    float oldX = 100, oldZ = 100, oldAngle = 100;
    Box area{};
    const World *source = nullptr;
    float bubbleScale = 1, explored = remembered;
    Look look; // Call prepare after changing it.
    void init(Box area);
    void resize(Box area); // For a new scene. Forgets what was explored.
    // Empty folder: the shaders built into the game. Returns false and keeps the old ones on error.
    bool loadShaders(const std::string &folder = {});
    void prepare();
    // Player preferences: bubble size and light left on explored places.
    void setLook(float bubble, float light);
    void update(const World &world, float x, float z, float angle);
    // Darkens cover on the ground plane (x, y = world x, z). Call inside a matrix that lays it down.
    void draw(Box cover) const;
    // Walls and furniture drawn between these two take their light from the view (src/props.h).
    void beginSolids(float opacity = 1) const;
    void endSolids() const;
    void close();
};
