#pragma once
#include "stance.h"
#include <string>
#include <vector>

// Input of one simulation step, already independent of keyboard, mouse and screen.
struct Command {
    float x = 0, z = 0; // Movement keys: -1, 0 or 1.
    float aim = 0;      // Degrees: 0 along +Z, 90 along +X, 180 along -Z, 270 along -X.
    int pace = Walking;
    Stance stance = Standing;
    int action = NoAction;
    float reach = 0;    // Metres to the pointer. Zero is far away.
    bool ready = false; // Combat stance.
    bool light = false; // Toggle the nearest room switch.
    bool call = false;  // A zombie, where the scene has a caller and none is standing.
    bool use = false;   // Door, curtain or lift within reach. Nothing happens away from them.
    int lift = -1000;   // Lifts::nowhere, or the storey asked for inside a lift, counted from the ground.
    int hold = FreeHands;
    bool operator==(const Command &o) const { return x == o.x && z == o.z && aim == o.aim && pace == o.pace &&
                                                  stance == o.stance && action == o.action && reach == o.reach && ready == o.ready && light == o.light && call == o.call && use == o.use &&
                                                  lift == o.lift && hold == o.hold; }
};
// A recorded or handwritten walk, the same every time it runs. One item per line or ";":
//   start -3.5 0 90       start in metres and where to look (optional)
//   1.5s sd 200 run     time, keys ("-" for none), aim in degrees, with @metres for a near point
//                          (200@1.5), and optional words:
//                          run, sprint, a hold (onehand, otherhand, twoweapons, bothhands or longgun), lift N (the storey, inside a lift), guard (combat stance), light (switch), use (door or curtain), call (a zombie),
//                          a stance (crouch) or an action (wave, swing, jab, cross, hook, frontkick, lowkick, and the finishing moves bodyslam, headjob, hammerspin, disembowel or suplex)
// Time without "s" counts simulation steps of 1/120 s.
struct Route {
    struct Leg {
        int steps;
        Command command;
    };
    std::vector<Leg> legs;
    bool placed = false;
    float x = 0, z = 0, aim = 0;

    // Returns an empty text or the first error.
    std::string parse(const std::string &text);
    std::string write() const;
    void add(const Command &c); // Joins equal neighbours.
    int steps() const;
    // Walks, runs, stops and turns at random. The same seed always gives the same route.
    static Route random(unsigned seed, int steps);
    // Cursor for playback. Returns false after the last step.
    bool next(Command &out);

  private:
    size_t leg = 0;
    int used = 0;
};
bool readText(const std::string &path, std::string &out);
bool writeText(const std::string &path, const std::string &text);
