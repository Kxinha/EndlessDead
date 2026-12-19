#pragma once
#include "avatar.h"
#include "options.h"
#include "order.h"
#include "route.h"
#include "vision.h"
struct Room {
    Player player, previous;
    Skin skin;
    Body body;
    float cameraX = 0, cameraZ = 0, previousX = 0, previousZ = 0, zoom = 1, target = 1, acc = 0;
    Vision vision;
    World world;
    std::vector<Texture2D> sprites; // Non-owning, shared by visual ID.
    DrawOrder visible;
    Room();
    bool sprinting = false; // Only for the Shift toggle.
    Route *replay = nullptr, *record = nullptr; // Non-owning. Replay replaces the live input until it ends.
    // Puts the standing player at a spot, in metres, looking at an angle in degrees.
    void start(float x, float z, float aim);
    void apply(const Options &);
    void frame(float elapsed, const Options &);
};
