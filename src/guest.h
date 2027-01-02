#pragma once
#include "combat.h"
#include "sounds.h"
#include <string>

// Somebody who plays on another computer, in the same world. The body, its health and what it does come from there
// (src/session.h). What the zombies do about it is decided by the computer that has them. No Raylib.
struct Guest {
    static constexpr int most = 10; // People in one world, with who opened it. The number of each one is Carrier::who.
    bool here = false;              // The body has arrived.
    std::string name, look;         // As the player typed it, and the character of assets/characters.txt.
    Player player;
    int storey = Street;
    ObjectId flight = 0; // The stairs it is on.
    int well = -1;       // Or the stairwell of a tower.
    float life = 100, sick = 0; // Percent of the life, and how far the infection is, from 0 to 1.
    bool safe = false;   // Nobody can get hold of it now.
    int victim = -1;     // The zombie in its hands.
    float turned = 0;    // Where it turned to, to take that one.
    int holders[clinch::most] = {-1, -1, -1}; // The zombies that have it.
    // Each time one gets hold of it has a number. Freed: the last one it got out of, as its own computer says.
    uint8_t grabs = 0, freed = 0;
    float begun = 0, chew = 0; // As in Simulation, which has the ones of the player.
    bool stood[2] = {true, true}; // Its feet in the step before.
};
// What somebody here did that changes the world of everybody. Only kept with friends: src/session.cpp sends it.
struct Deed {
    enum Kind : uint8_t {
        Turned,  // A door or a curtain: id.
        Lit,     // A lamp: id is the storey and number the room.
        Struck,  // A zombie or a training dummy: id is which, number its Dummy::look.
        Swept,   // The same, by the body swung in a hammer spin. It dies.
        Summoned, // A zombie, with the call key.
        Rode,    // A lift: id is which, number the height asked for.
        Liked    // An item that bulk moves leave alone: id is which, number if it is.
    } kind;
    uint32_t id = 0;
    int number = 0;
    Hurt blow{};
    float x = 0, z = 0; // Where the one who hits stands.
};
