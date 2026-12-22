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
    struct Kept {
        RenderTexture2D memory, shadow;
    } kept[storeys]{}; // Of the floors out of view.
    int floor = Street;
    void changeFloor(int to, Box region);
    int shadowLoc;
    unsigned lastRevision = 0;
    Shader shader{}, solid{};
    int eyeLoc, passLoc, solidEye, solidShadow, opacityLoc, detailLoc[2]{};
    Texture2D detail[2]{}; // Materials of walls and furniture, see src/paints.h.
    Texture2D paint{}, unpainted{}; // Paint of the walls of the floor on show (Room::loadDecor), or none.
    int paintLoc = -1;
    // Rich lighting (Options::lighting): the light map of the floor on show (Room::loadDecor), and the pass over
    // the whole image (shaders/post.glsl). Basic mode uses only room lights, defaulting to white.
    Texture2D light{}, white{}, basicLight{};
    Texture2D activeLight() const {
        auto map = rich > 0 ? light : basicLight;
        return map.id ? map : white;
    }
    Shader post{};
    int lightLoc[2]{-1, -1}, richLoc[2]{-1, -1}, texelLoc = -1;
    float rich = 0;
    void setRich(bool on);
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
    // Negative opacity selects the screen-door pass, with normal depth writes.
    void beginSolids(float opacity = 1) const;
    void endSolids() const;
    void close();

  private:
    void forget(); // Unloads what was kept of the other floors.
};
