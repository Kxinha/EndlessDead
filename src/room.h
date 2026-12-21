#pragma once
#include "cast.h"
#include "options.h"
#include "scene.h"
#include "simulation.h"
#include "vision.h"
struct Room : Simulation {
    Player previous;
    Cast cast;
    Avatar avatar;
    std::string who; // Name of the character.
    float cameraX = 0, cameraZ = 0, previousX = 0, previousZ = 0, zoom = 1, target = 1, acc = 0;
    Vision vision;
    void loadDecor();
    void closeDecor();
    Texture2D flooring[2]{};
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
