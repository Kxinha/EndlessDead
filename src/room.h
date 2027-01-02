#pragma once
#include "bake.h"
#include "dummy.h"
#include "wallcuts.h"
#include "cast.h"
#include "fever.h"
#include "gore.h"
#include "options.h"
#include "scene.h"
#include "session.h"
#include "simulation.h"
#include "solids.h"
#include "vision.h"
#include "weapons.h"
struct Room : Simulation {
    Player previous;
    bool lightPressed = false, finishPressed = false;
    WallCuts cuts;
    Joints joints;
    struct Layer {
        ObjectId id;
        Fixture piece;
        float height, depth;
        bool glass;
        Joints::Span joints;
        bool bare; // Door or window without its wall.
    };
    int peek = 0;          // Room seen from outside through a door or window close by (Room::frame).
    double peekUntil = 0;
    float seeThrough = .5f; // Opacity of furniture, doors and windows in the cutaway.
    std::vector<Layer> layers;
    Solids solids;
    Weapons weapons;
    std::vector<char> noticed; // Of the visible pieces: seen for the first time in this frame.
    Cast cast;
    Avatar avatar;
    Watcher dummy;
    // The training dummies on show: one shape, and the pose of each.
    Body mannequin;
    std::vector<Avatar> figures;
    std::vector<unsigned> looks; // Which zombie each one is dressed as.
    void dressDead();
    Gore gore;
    Gore::Feet feet;
    Fever fever;
    // The friends in this world (src/session.h), by number: how each one is shown (src/friends.cpp).
    struct Mate {
        Avatar avatar;
        std::string look;  // Whom it is dressed as.
        Gore::Feet feet;
        float bledTo = 0;  // Of its finishing move, as the one of the player.
        Player body;       // As it is shown now, on the storey of the player.
        bool near = false, seen = false; // On that storey and about the screen, and in sight.
        int victim = -1;   // Which zombie it finishes now.
        bool fell = false; // Dead in the last frame.
    };
    std::vector<Mate> mates;
    Session *net = nullptr; // Non-owning.
    bool online() const { return net && net->online(); }
    void dressFriends();
    // Poses each one, with the zombie that has it or that it has.
    void poseFriends(const Box &shown, Ground eyes);
    void drawFriends() const;
    // Where the name of one goes, in pixels and maybe outside the screen. False: it is on another storey.
    bool over(int n, Vector2 &at, bool &seen) const;
    Start entry; // Of the scene, where a new life begins.
    void gather();  // The dummies and the zombies of the scene, as when it opened.
    void restart(); // After dying: whole again, in the same place. With friends the world goes on.
    void drawDeath(const Options &options, Font font) const;
    float bledTo = 0; // Of a finishing move: up to where its blood has been drawn.
    void drawSmears() const;
    void closeFigures();
    std::string who; // Name of the character.
    float cameraX = 0, cameraZ = 0, previousX = 0, previousZ = 0, zoom = 1, target = 1, acc = 0;
    float cameraY = 0, previousY = 0; // Follows the body up and down stairs.
    float eyeReach = .1f;             // Eyes ahead of the body on the ground, smoothed: see Room::frame.
    Shader cutout{}; // Floors with depth and a hole over the stairwell.
    Shader sunken{}; // One flat tone, for the part of the body the floor hides in the stairwells of buildings.
    Vision vision;
    // The pictures of a storey (src/bake.h). A house has all of them from the start. A tower only those around the
    // player: the next ones are made in the background while the player walks (stream).
    struct Decor {
        Texture2D floor{};
        Texture2D paint{}; // Of the walls, 10 cm per texel (see shaders/solid.glsl).
        Texture2D light{}; // For both quality levels, 20 cm per texel.
        std::vector<Color> base, pixels; // Of the light: without the switches, and as it is on the card.
        std::shared_ptr<Baked> baked;    // Being made by the job.
        Jobs::Ticket job;
        unsigned used = 0;
    };
    std::vector<Decor> decor;
    unsigned streamed = 0;
    void loadDecor();
    void prepare(int level); // Starts the job of a storey.
    void show(int level);    // Sends it to the card, waiting for the job when it has not finished.
    void drop(Decor &d);
    void stream();           // Each frame, in a tower.
    bool settled();          // Starts the pictures of the storey on show and tells when they are ready.
    void updateLights(int level);
    void closeDecor();
    void closeImage();
    RenderTexture2D image{}; // The 3D view, before shaders/post.glsl, with rich lighting.
    void prompt(const Options &options, Font font) const;
    std::vector<ObjectId> visible; // Reused between frames.
    bool sprinting = false; // Only for the Shift toggle.
    bool crouching = false, usePressed = false, callPressed = false;
    // Set by the inventory window: the mouse is over it, or the keyboard is writing in it.
    bool covered = false, typing = false;
    int liftOrder = Lifts::nowhere; // Storey chosen on the panel of a lift, for the next step.
    ItemId marked = 0; // Item on the floor to outline.
    ObjectId outlined[2] = {}; // Furniture: the container on show and the one under the mouse.
    ObjectId around[16] = {};  // Also lit: every container in reach, while the tab of all of them is on show.
    int aroundCount = 0;
    bool aiming = false;       // Right button held over the game: clicks do not open containers, they hit.
    Route *replay = nullptr, *record = nullptr; // Non-owning. Replay replaces the live input until it ends.
    // Replaces the world with a scene. On error keeps the current one and returns the reason.
    std::string open(const std::string &scene);
    std::string text; // Of the scene that is open.
    void start(float x, float z, float aim); // Also centres the camera.
    // Changes the character in the game, with its look and stats. On error keeps the current look.
    std::string become(const Character &character);
    void apply(const Options &);
    bool freshView = true; // No wall animation on the first frame of a new floor.
    bool slide = true; // Walls ease down instead of jumping to the stub.
    ObjectId pick(Vector2 screen) const; // Furniture drawn at a point. Zero if none.
    void frame(float elapsed, const Options &);
    void idle(float elapsed, const Options &); // The world goes on behind a menu, with friends in it.

  private:
    void advance(float elapsed, const Options &options, Command asked, int finish);
    // A body on the other half of the stairs that are seen from here comes up or down in one piece.
    void bring(Player &body, int storey, ObjectId on) const;
    Camera3D view{}; // Diagonal camera of the last frame, for the mouse.
    float heldAim = 0, heldReach = 0; // Degrees and metres, kept while the mouse is covered.
    float cutHeight(const Fixture &o) const;
    void drawOutlines(Color accent) const;
    float liftDark() const, liftSway() const; // Riding a lift: src/liftride.cpp.
    void drawLiftLight() const;
    void drawLiftShaft(float w, float h) const;
    void drawItems(const Box &view, Color accent) const;
    void drawLives(const Options &options) const; // Bar over the dummies that were just hit.
    void drawWeapons(const Box &view) const; // Lying on the floor.
};
