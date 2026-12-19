#pragma once
#include "stance.h"
#include <string>
#include <vector>

// Input of one simulation step, already independent of keyboard, mouse and screen.
struct Command {
    float x = 0, z = 0; // Movement keys: -1, 0 or 1.
    float aim = 0;      // Degrees: 0 down, 90 right, 180 up, 270 left on screen.
    bool run = false;
    Stance stance = Standing;
    int action = NoAction;
    float reach = 0;    // Metres to the pointer. Zero is far away.
    bool ready = false; // Combat stance.
    bool operator==(const Command &o) const { return x == o.x && z == o.z && aim == o.aim && run == o.run &&
                                                  stance == o.stance && action == o.action && reach == o.reach && ready == o.ready; }
};
// A recorded or handwritten walk, the same every time it runs. One item per line or ";":
//   inicio -3.5 0 90       start in metres and where to look (optional)
//   1.5s sd 200 correr     time, keys ("-" for none), aim in degrees, with @metres for a near point
//                          (200@1.5), and optional words:
//                          correr, guarda (combat stance), a stance (agachado) or an action (acenar)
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
