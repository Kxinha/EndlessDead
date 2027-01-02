#pragma once
#include "mixer.h"
#include "options.h"
#include "simulation.h"

// Decides what is heard: it turns the noises of the simulation, the place the character is in and the machines around
// it into voices of the mixer. The rules are in docs/sons.md. Only real recordings, and no music outside the menu.
struct Listener {
    // What the scary sounds of a place are, and how it sounds. By the storey, the room and what is on the floor.
    struct Scenery {
        enum Kind : uint8_t { Home, Cellar, Building, Underground, Outside, Heights } kind = Home;
        bed::Id bed = bed::None;
        float outside = 0; // How much of the wind outside gets in.
        bool operator==(const Scenery &o) const { return kind == o.kind && bed == o.bed; }
    };
    static Scenery scenery(const Simulation &game);

    struct Frame {
        Simulation *game = nullptr; // Null: no map yet.
        bool menu = true;           // Menus on the screen: music, and the game holds still.
        bool running = true;
        bool heard = true;          // The window has the focus, or it does not matter.
        Voice voice;                // Of the character.
        Voice friends[Guest::most]; // And of the ones of the friends, by number.
        const std::vector<Voice> *undead = nullptr; // Of the zombies, one after the other like their looks.
        bool clicked = false;       // On something of the interface.
        float over = 0;             // Which one the mouse is on. Zero for none.
        int page = 0;               // Of the inventory window. Zero when it is closed.
        ObjectId opened = 0;        // Furniture whose content is on show.
        float elapsed = 0;
    };
    SoundMixer mixer;
    // Turns the sound card on. Without one, or without the files, the game goes on in silence.
    void open(const std::string &folder, bool card = true);
    void frame(const Frame &now, const Options &options);
    void close();
    void leave(); // Another map: what belonged to the old one ends.
    // How the room of the character answers, from its real size, its floor and what is in it (Sabine's formula).
    static Space acoustics(const Simulation &game);
    // How much of the outside comes in here: windows, and doors to the street when they are open.
    struct Leak {
        float glass = 0, door = 0; // From 0 to 1, less when they are far.
    };
    static Leak leak(const Simulation &game);

  private:
    bool device = false;
    // Small and quick, and apart from the dice of the game: hearing changes nothing in it.
    unsigned seed = 2463534242u;
    float chance() {
        seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5;
        return float(seed >> 8) / 16777216.f;
    }
    int last[sound::Count] = {}; // Take played last, plus one.
    // How a point is heard by the character: distance, side of the screen, walls and doors in between.
    Hearing hear(const Simulation &game, float x, float z, float reach) const;
    std::vector<int> open_; // Rooms on the other side of an open door of this one.
    Leak air;
    float echo = 1;
    Space answer; // Of the room below.
    int room = 0, storey = 0;
    bool measured = false;
    int play(sound::Id id, Hearing h, float volume, bool interface = false);
    // Volumes of the options, as gains.
    struct Volumes {
        float ambience, horror, steps, voice, doors, items, combat, undead, interface, music;
    } volume{};
    void noises(const Frame &now);
    // Nobody says two things at once: a new one cuts the one before.
    struct Mouth {
        unsigned who = 0; // Noise::look, or a friend. The first mouth is the one of the player.
        int voice = 0;
    } mouths[8];
    struct Late {
        Noise noise;
        float in; // Seconds.
    };
    std::vector<Late> late; // Cries of the zombies: first the blow is heard, and then what it does to them.
    int turn = 0;      // Of the mouths of the zombies, the oldest one.
    float said = 0;    // Seconds until the player may complain again.
    void speak(const Frame &now, const Noise &n);
    void body(const Frame &now);
    void surroundings(const Frame &now);
    void machines(const Frame &now);
    void scare(const Frame &now);

    void preview(const Frame &now); // A volume that moved in the menu is heard.
    Volumes before{};
    bool known = false;
    float quiet = 0, sample = 0; // Until the example of the volume that moved, and what is left of a sample ambience.
    int moved = 0;

    Scenery place;
    bool arrived = false;
    float look = 0, effort = 0, breath = 0, beat = 0, wait = 8; // Seconds until the next look, breath, heartbeat and scary sound.
    float rain = 0; // Seconds left in the shower following a thunderclap.
    float pain = 0; // A short intake of breath once the initial shout has passed.
    int recent[4] = {-1, -1, -1, -1};
    float load = 0; // What the character carries, in kg, for this version of the items.
    unsigned loaded = ~0u;
    ObjectId lid = 0;
    int lidKind = 0, page = 0;
    Ground lidAt{};
    float over = 0;
    int ride = 0;
    bool braked = false;
    struct Machine {
        ObjectId id = 0;
        int voice = 0;
        sound::Id sound = sound::None;
        float x = 0, z = 0, reach = 6;
        bool kept = false;
    } running[6];
    int level = -1;
};
