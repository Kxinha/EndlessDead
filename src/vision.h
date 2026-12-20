#pragma once
#include "raylib.h"
#include "bubble.h"
#include "world.h"
#include <string>

// Local render region. Long-range queries use World directly.
struct Vision {
    static constexpr float remembered = .6f; // Default light on explored places out of view.
    RenderTexture2D memory{}, shadow{};
    RenderTexture2D otherMemory{}; // Kept while exploring the other floor.
    void changeFloor(Box region);
    int shadowLoc, depthLoc;
    unsigned lastRevision = 0;
    Shader shader{}, obstacle{};
    int turnedLoc, eyeLoc, passLoc, bubbleLoc, bubbleSizeLoc, obstacleEye, objectShadow, cutawayLoc, projectionLoc, dimLoc;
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
    // Darkens cover, which may extend past the region to include its outer walls.
    void draw(float tilt, Box cover) const;
    // Objects with open > 0 turn clear inside the bubble. Call before drawObject.
    void setBubble(float tilt, Bubble bubble);
    void drawObject(float tilt, const Fixture &item, bool inView, Texture2D sprite = {}) const;
    void close();
};
