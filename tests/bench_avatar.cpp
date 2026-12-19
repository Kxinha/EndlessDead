// Processor cost of posing and skinning a crowd. Needs a display.
#include "cast.h"
#include "route.h"
#include "simulation.h"
#include <chrono>
#include <cstdio>
int main() {
    constexpr int crowd = 40, frames = 600;
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(64, 64, "bench");
    Cast cast;
    std::string error = cast.open(std::string(SOURCE_DIR) + "/assets");
    for (auto &who : cast.characters) {
        std::vector<Avatar> avatars(crowd);
        std::vector<Simulation> games(crowd);
        std::vector<Route> routes;
        for (int i = 0; i < crowd; i++) {
            error += cast.dress(avatars[i], who);
            games[i].world.limits = {-10, -8, 10, 8};
            games[i].start(0, 0, 0);
            routes.push_back(Route::random(i + 1, frames * 2));
        }
        double spent[2] = {};
        auto now = [] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
        for (int f = 0; f < frames; f++) {
            double a = now();
            for (int i = 0; i < crowd; i++)
                for (int k = 0; k < 2; k++) {
                    Command c;
                    routes[i].next(c);
                    games[i].step(c);
                }
            double b = now();
            for (int i = 0; i < crowd; i++)
                avatars[i].update(games[i].player);
            spent[0] += b - a, spent[1] += now() - b;
        }
        printf("%s: %d triangles, %d vertices, %d characters: simulation %.3f ms, pose and skin %.3f ms per frame\n",
               who.name.c_str(), avatars[0].mesh.triangleCount, avatars[0].mesh.vertexCount, crowd, spent[0] / frames, spent[1] / frames);
        for (auto &a : avatars)
            a.close();
    }
    cast.close();
    CloseWindow();
    if (!error.empty())
        printf("%s\n", error.c_str());
    return !error.empty();
}
