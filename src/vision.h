#pragma once
#include "raylib.h"
#include "look.h"
#include "world.h"
#include <string>
#include <vector>

// Local render region. Long-range queries use World directly.
struct Vision {
    static constexpr float remembered = .6f; // Default light on explored places out of view.
    // The camera looks down this many radians from the corner at +X +Z (see Room::frame).
    static constexpr float pitch = 30 * 3.14159265f / 180;
    RenderTexture2D memory{}, shadow{};
    // What was explored on the floors out of view. The last ones stay on the card. In a tall building the others are
    // packed in memory, without losing anything: a floor has long runs of equal texels.
    struct Kept {
        RenderTexture2D memory{}, shadow{};
        std::vector<unsigned char> packed; // Red, green and how many times they repeat.
        unsigned left = 0;                 // When the player left it.
    };
    std::vector<Kept> kept;
    static constexpr int room = 6000000; // Texels of floors out of view that stay on the card.
    int floor = Street;
    unsigned changes = 0;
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
    // The whole place counts as explored: the cabin of a lift, seen at a glance.
    void remember(Box place);
    // Darkens cover on the ground plane (x, y = world x, z). Call inside a matrix that lays it down.
    void draw(Box cover) const;
    // The shader, numbers and textures of walls and furniture, which take their light from the view (src/solids.cpp).
    // Negative opacity selects the screen-door pass, with normal depth writes.
    void bindSolids(float opacity) const;
    void releaseSolids() const;
    void close();

  private:
    void forget(); // Unloads what was kept of the other floors.
    void tidy();
};
