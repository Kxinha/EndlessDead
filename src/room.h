#pragma once
#include "avatar.h"
#include "options.h"
#include "order.h"
#include "scene.h"
#include "simulation.h"
#include "vision.h"
struct Room : Simulation {
    Player previous;
    Skin skin;
    Body body;
    float cameraX = 0, cameraZ = 0, previousX = 0, previousZ = 0, zoom = 1, target = 1, acc = 0;
    Vision vision;
    std::vector<Texture2D> sprites; // Non-owning, shared by visual ID.
    DrawOrder visible;
    bool sprinting = false; // Only for the Shift toggle.
    Route *replay = nullptr, *record = nullptr; // Non-owning. Replay replaces the live input until it ends.
    // Replaces the world with a scene. On error keeps the current one and returns the reason.
    std::string open(const std::string &scene);
    void start(float x, float z, float aim); // Also centres the camera.
    void apply(const Options &);
    void frame(float elapsed, const Options &);
};
