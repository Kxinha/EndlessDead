#pragma once
#include "../src/rooms.h"
#include <string>

// Doors open into a room, beside the nearest wall across, over nothing. Returns what is wrong with one, or nothing.
inline std::string doorFault(const World &world, const Rooms &rooms, ObjectId id) {
    const Fixture door = world.get(id);
    const bool plus = door.visual & swingPlus, far = door.visual & hingeFar;
    if (!(door.visual & hungDoor))
        return "a door nobody hung";
    if (!(plus ? rooms.ahead(door) : rooms.behind(door)))
        return "a door that opens to the street";
    Box leaf = openLeaf(door);
    leaf = {leaf.x + .02f, leaf.z + .02f, leaf.right - .02f, leaf.front - .02f};
    std::string over;
    world.visit(leaf, [&](ObjectId other, const Fixture &o) {
        const int k = o.piece - 1;
        if (other == id || k == Door || k == Jamb || (isWall(o.piece) && o.turn == door.turn) || (k < KindCount && catalog[k].above > 200))
            return;
        over = k < KindCount ? catalog[k].name : "?";
    });
    if (!over.empty())
        return "a door that opens over " + over;
    // Walks along the wall, half a leaf away from it, until another wall on each side.
    const Ground c = door.center();
    auto wallAt = [&](float along, float step) {
        const float x = door.turn ? c.x + (plus ? .55f : -.55f) : c.x + along, z = door.turn ? c.z + along : c.z + (plus ? .55f : -.55f);
        bool wall = false;
        world.visit(door.turn ? Box{x, z, x + .01f, z + step} : Box{x, z, x + step, z + .01f}, [&](ObjectId, const Fixture &o) {
            wall |= isWall(o.piece) || o.piece == Pane + 1 || o.piece == Jamb + 1 || o.piece == Door + 1;
        });
        return wall;
    };
    for (float t = .4f; t < 4; t += .05f) {
        const bool before = wallAt(-t - .05f, .05f), after = wallAt(t, .05f);
        if (before && after)
            break;
        // The next step might find the other wall at the same distance, to the centimetre.
        if (before || after)
            return after == far || wallAt(after ? -t - .15f : t, .15f) ? "" : "a door hinged away from its wall";
    }
    return "";
}
