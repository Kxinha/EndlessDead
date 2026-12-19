#undef NDEBUG
#include "../src/look.h"
#include "../src/scene.h"
#include "../src/simulation.h"
#include <cassert>
#include <cstdio>
static std::string file(const std::string &name) {
    std::string text;
    assert(readText(std::string(SOURCE_DIR) + "/" + name, text));
    return text;
}
static std::string sceneError(const std::string &text) {
    World world;
    Start start;
    return readScene(text, world, start);
}
int main() {
    // Scenes: the two files load, and mistakes name their line.
    std::string scenes[] = {file("assets/debug.txt"), file("tests/cenas/moveis.txt")};
    for (auto &text : scenes)
        assert(sceneError(text).empty());
    std::string room = "sala -500 -500 500 500\ninicio 0 0 90\n";
    assert(sceneError(room).empty());
    assert(!sceneError("").empty() && !sceneError("sala -500 -500 500 500\n").empty());
    for (auto bad : {"movel meza 0 0", "movel mesa", "movel mesa 450 0", "movel mesa 0 0 5", "movel parede 0 0 0 100",
                     "girado parede 0 0 45", "piso 10 0 50 50 90", "piso 0 0 50 50 300", "inicio 900 0 0",
                     "sala 0 0 500 500", "movel mesa 0 0 0 100 50 9", "abc"})
        assert(sceneError(room + bad).find("linha 3") != std::string::npos);
    assert(sceneError(room + "movel mesa 0 100\nmovel mesa 50 120").find("linha 4") != std::string::npos);
    // Routes: text and back, with exact values.
    Route route;
    assert(route.parse("inicio 1 2 90; 1.5s sd 200 correr # nota\n60 - 12.5").empty());
    assert(route.placed && route.x == 1 && route.steps() == 240 && route.legs[0].command.run);
    for (auto bad : {"abc", "1s", "1s q 0", "1s w 0 pular", "-1s w 0", "inicio 1"})
        assert(!Route().parse(bad).empty());
    // Every seed, in every scene, keeps the rules and repeats exactly, also after being saved.
    for (auto &text : scenes)
        for (unsigned seed = 1; seed <= 25; seed++) {
            Route live = Route::random(seed, 120 * 60), saved;
            for (auto &leg : live.legs)
                leg.command.aim += .1f / 3;
            assert(saved.parse(live.write()).empty());
            Simulation a, b;
            Start start;
            readScene(text, a.world, start);
            readScene(text, b.world, start);
            a.start(start.x, start.z, start.aim);
            b.start(start.x, start.z, start.aim);
            Command c, d;
            for (int step = 0; live.next(c); step++) {
                assert(saved.next(d));
                a.step(c);
                b.step(d);
                std::string error = a.check();
                if (!error.empty()) {
                    printf("semente %u passo %d x %.3f z %.3f: %s\n", seed, step, a.player.x, a.player.z, error.c_str());
                    return 1;
                }
            }
            assert(a.player.x == b.player.x && a.player.z == b.player.z && a.player.angle == b.player.angle);
        }
    // Visual numbers: the reader understands the embedded file.
    Look look, fresh;
    assert(look.parse("\n" + file("src/look.def")).empty() && look.bubbleClear == fresh.bubbleClear);
    assert(look.parse("\nLOOK(sight, 100.f, 1, 2)").empty() && look.sight == 100);
    assert(!look.parse("\nLOOK(nada, 1.f, 1, 2)").empty() && look.sight == 100);
}
