#include "live.h"

void Live::poll(Room &room) {
    if (folder.empty() || GetTime() < next)
        return;
    next = GetTime() + .25;
    std::string source = folder + "/src/", error, text;
    // The first call only applies what differs from the build, which is harmless.
    auto changed = [](long &last, long now) {
        bool differs = now != last;
        last = now;
        return differs;
    };
    long sum = 0;
    for (auto name : {"common", "floor", "object"})
        sum += GetFileModTime((source + "shaders/" + name + ".glsl").c_str());
    if (changed(looks, GetFileModTime((source + "look.def").c_str())) && readText(source + "look.def", text)) {
        error = room.vision.look.parse(text);
        room.vision.prepare();
        fprintf(stderr, "look.def: %s\n", error.empty() ? "recarregado" : error.c_str());
    }
    if (changed(shaders, sum))
        fprintf(stderr, "shaders: %s\n",
                room.vision.loadShaders(source + "shaders") ? "recarregados" : "com erro, mantidos os anteriores");
    bool first = !scenes;
    if (changed(scenes, GetFileModTime(scene.c_str())) && !first && readText(scene, text)) {
        float x = room.player.x, z = room.player.z, aim = room.player.angle * 180 / pi;
        error = room.open(text);
        if (error.empty()) // Stay where the player was. Collision pushes it out of new objects.
            room.start(x, z, aim);
        fprintf(stderr, "%s: %s\n", scene.c_str(), error.empty() ? "recarregada" : error.c_str());
    }
}
