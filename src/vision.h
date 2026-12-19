#pragma once
#include "raylib.h"
#include "bubble.h"
#include "world.h"

// Local render region. Long-range queries use World directly.
struct Vision {
    static constexpr float halfAngle = 95.f * DEG2RAD;
    static constexpr float softness = .12f;  // Edge ramp in metres.
    static constexpr float remembered = .6f; // Default light on explored places out of view.
    RenderTexture2D memory{}, shadow{};
    int shadowLoc, depthLoc;
    unsigned lastRevision = 0;
    Shader shader{}, obstacle{};
    int turnedLoc, eyeLoc, passLoc, bubbleLoc, obstacleEye, objectShadow, cutawayLoc, projectionLoc, dimLoc;
    float oldX = 100, oldZ = 100, oldAngle = 100;
    Box area{};
    const World *source = nullptr;
    float bubbleScale = 1, explored = remembered;
    void init(Box area);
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
