// Processor cost of drawing the game, by part, with one thread and with all of them. Needs a display.
// The draws themselves are skipped, so the numbers do not depend on the graphics card or on a software one.
//   ./bench_frame [SCENE [X Z [FRAMES [THREADS]]]]   e.g. ./bench_frame random:42 -2 1 600
// In a building it goes to the next storey every second instead, by the way of the stairs: X is the first one and Z
// how many it goes at a time, e.g. ./bench_frame building:commercial:1 3 1 600 4
#include "housegen.h"
#include "room.h"
#include "towergen.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>
// Raylib keeps the OpenGL entry points in these variables (glad).
extern "C" {
extern void (*glad_glDrawElements)(unsigned, int, unsigned, const void *);
extern void (*glad_glDrawArrays)(unsigned, int, int);
extern void (*glad_glClear)(unsigned);
extern void (*glad_glGenerateMipmap)(unsigned);
}
int main(int count, char **args) {
    const std::string scene = count > 1 ? args[1] : "random:42";
    const int frames = count > 4 ? atoi(args[4]) : 600;
    if (count > 5)
        Jobs::wanted = atoi(args[5]);
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(1920, 1080, "bench");
    ChangeDirectory(SOURCE_DIR);
    auto now = [] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    unsigned seed;
    int kind;
    std::string text;
    const double before = now();
    const bool tall = buildingScene(scene, kind, seed);
    if (tall)
        text = generateBuilding(kind, seed);
    else if (randomScene(scene, seed))
        text = generateHouse(seed);
    else
        readText("assets/" + scene + ".txt", text);
    Room room;
    const double made = now() - before;
    double a = now();
    std::string error = room.open(text);
    double loaded = now() - a;
    error += room.cast.open("assets");
    error += room.become(room.cast.characters.at(0));
    if (!error.empty()) {
        fprintf(stderr, "%s\n", error.c_str());
        return 1;
    }
    room.vision.init(room.world.limits);
    Options options;
    options.lighting = 1;
    room.apply(options);
    room.target = room.zoom = .55f;
    auto hall = [&](int height) { // In front of the lifts of a storey, looking along the corridor.
        const int n = std::max(0, room.world.at(height));
        const Box p = stairPart(room.world.get(room.world.wells[n][0]), 1.5f, 1.45f, 1.5f, 1.45f);
        room.start(p.x, p.z, 90);
    };
    int height = tall && count > 2 ? atoi(args[2]) : 0;
    const int rise = tall && count > 3 ? atoi(args[3]) : 0;
    if (tall)
        hall(height);
    else if (count > 3)
        room.start(atof(args[2]), atof(args[3]), 200);
    Route walk = Route::random(3, frames * 2);
    room.replay = &walk;
    glad_glDrawElements = [](unsigned, int, unsigned, const void *) {};
    glad_glDrawArrays = [](unsigned, int, int) {};
    glad_glClear = [](unsigned) {};
    glad_glGenerateMipmap = [](unsigned) {};
    std::vector<double> times;
    for (int i = 0; i < frames; i++) {
        if (rise && i && i % 60 == 0)
            hall(height += rise);
        BeginDrawing();
        ClearBackground(BLACK);
        double t = now();
        room.frame(1 / 60.f, options);
        times.push_back(now() - t);
        EndDrawing();
        if (rise) // The other cores get the time they would have in the game.
            std::this_thread::sleep_for(std::chrono::microseconds(std::max(0, 16600 - int((now() - t) * 1000))));
    }
    std::sort(times.begin(), times.end());
    double sum = 0;
    for (double t : times)
        sum += t;
    printf("%s, %d threads: made in %.0f ms, open %.0f ms, frame %.3f ms average, %.3f median, %.3f worst 1%%, %.3f worst, %zu pieces on screen\n",
           scene.c_str(), Jobs::shared().threads(), made, loaded, sum / frames, times[frames / 2], times[frames * 99 / 100], times.back(), room.visible.size());
    CloseWindow();
}
