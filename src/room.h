#pragma once
#include "dummy.h"
#include "wallcuts.h"
#include "cast.h"
#include "options.h"
#include "scene.h"
#include "simulation.h"
#include "vision.h"
struct Room : Simulation {
    Player previous;
    bool lightPressed = false;
    WallCuts cuts;
    struct Layer {
        Fixture piece;
        float height, depth;
        bool glass;
        float alpha;
        bool bare; // Door or window without its wall.
    };
    // Rooms whose camera-side walls are down, each until a moment after it was last marked.
    struct Marks {
        int room[6] = {};
        double until[6] = {};
        void add(int r, double now, float hold) {
            if (!r)
                return;
            int slot = 0;
            for (int i = 0; i < 6; ++i) {
                if (room[i] == r) {
                    slot = i;
                    break;
                }
                if (until[i] < until[slot])
                    slot = i;
            }
            room[slot] = r;
            until[slot] = now + hold;
        }
        bool has(int r, double now) const {
            for (int i = 0; i < 6; ++i)
                if (r && room[i] == r && until[i] >= now)
                    return true;
            return false;
        }
    } marks;
    float seeThrough = .3f; // Opacity of furniture, doors and windows in the cutaway.
    std::vector<Layer> layers;
    Cast cast;
    Avatar avatar;
    Dummy dummy;
    std::string who; // Name of the character.
    float cameraX = 0, cameraZ = 0, previousX = 0, previousZ = 0, zoom = 1, target = 1, acc = 0;
    float cameraY = 0, previousY = 0; // Follows the body up and down stairs.
    float eyeReach = .1f;             // Eyes ahead of the body on the ground, smoothed: see Room::frame.
    Shader cutout{}; // Floors with depth and a hole over the stairwell.
    Vision vision;
    void loadDecor();
    void loadLights();
    void updateLights(int level);
    struct LightPixels {
        std::vector<Color> base, pixels;
    } lightPixels[storeys];
    void closeDecor();
    void closeImage();
    Texture2D flooring[storeys]{};
    Texture2D painting[storeys]{}; // Paint of the walls per floor, 10 cm per texel (see shaders/solid.glsl).
    Texture2D lighting[storeys]{}; // Light map per floor for both quality levels, 20 cm per texel.
    RenderTexture2D image{}; // The 3D view, before shaders/post.glsl, with rich lighting.
    Texture2D makeFloor(Box region) const;
    void prompt(const Options &options, Font font) const;
    std::vector<ObjectId> visible; // Reused between frames.
    bool sprinting = false; // Only for the Shift toggle.
    bool crouching = false, usePressed = false;
    // Set by the inventory window: the mouse is over it, or the keyboard is writing in it.
    bool covered = false, typing = false;
    ItemId marked = 0; // Item on the floor to outline.
    ObjectId outlined[2] = {}; // Furniture: the container on show and the one under the mouse.
    ObjectId around[16] = {};  // Also lit: every container in reach, while the tab of all of them is on show.
    int aroundCount = 0;
    bool aiming = false;       // Right button held over the game: clicks do not open containers.
    Route *replay = nullptr, *record = nullptr; // Non-owning. Replay replaces the live input until it ends.
    // Replaces the world with a scene. On error keeps the current one and returns the reason.
    std::string open(const std::string &scene);
    void start(float x, float z, float aim); // Also centres the camera.
    // Changes the character in the game, with its look and stats. On error keeps the current look.
    std::string become(const Character &character);
    void apply(const Options &);
    bool freshView = true; // No wall animation on the first frame of a new floor.
    bool slide = true; // Walls ease down instead of jumping to the stub.
    ObjectId pick(Vector2 screen) const; // Furniture drawn at a point. Zero if none.
    void frame(float elapsed, const Options &);

  private:
    Camera3D view{}; // Diagonal camera of the last frame, for the mouse.
    float heldAim = 0, heldReach = 0; // Degrees and metres, kept while the mouse is covered.
    float cutHeight(const Fixture &o) const;
    void drawOutlines(Color accent) const;
    void drawItems(const Box &view, Color accent) const;
};
