#pragma once
#include "avatar.h"
#include "simulation.h"

// Photo of the character, taken again only when the equipment, the look or the angle changes.
struct Portrait {
    float yaw = 0;  // Radians. Zero faces the camera.
    float spin = 0; // Still to turn, after the wheel. Spent smoothly.
    void turn(float elapsed);
    // Borrows the avatar: it is posed again by the next frame of the room. Call outside BeginMode2D.
    void refresh(Avatar &avatar, const Simulation &game);
    void draw(Rectangle area) const; // Keeps the proportion, as large as it fits.
    void close();

  private:
    RenderTexture2D photo{};
    const Body *body = nullptr;
    unsigned seenItems = 0;
    uint64_t seenWorn = 0, shown = 0;
};
