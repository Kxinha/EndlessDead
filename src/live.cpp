#include "live.h"

bool Live::poll(Room &room) {
    if (folder.empty() || GetTime() < next)
        return false;
    bool replaced = false;
    next = GetTime() + .25;
    std::string source = folder + "/src/", error, text;
    // The first call only applies what differs from the build, which is harmless.
    auto changed = [](long &last, long now) {
        bool differs = now != last;
        last = now;
        return differs;
    };
    long sum = 0;
    for (auto name : {"common", "floor", "solid", "vertex", "post"})
        sum += GetFileModTime((source + "shaders/" + name + ".glsl").c_str());
    if (changed(looks, GetFileModTime((source + "look.def").c_str())) && readText(source + "look.def", text)) {
        error = room.vision.look.parse(text);
        room.vision.prepare();
        fprintf(stderr, "look.def: %s\n", error.empty() ? "reloaded" : error.c_str());
    }
    if (changed(shaders, sum))
        fprintf(stderr, "shaders: %s\n",
                room.vision.loadShaders(source + "shaders") ? "reloaded" : "error, keeping previous shaders");
    // Files of the characters, also when Blender exports over them.
    sum = GetFileModTime((folder + "/assets/characters.txt").c_str()) + GetFileModTime((folder + "/assets/animacoes.glb").c_str());
    for (auto &c : room.cast.characters)
        if (!c.file.empty())
            sum += GetFileModTime((folder + "/assets/" + c.file).c_str());
    bool loaded = models != 0;
    if (changed(models, sum) && loaded) {
        Cast fresh;
        error = fresh.open(folder + "/assets");
        if (error.empty()) {
            // Keep the library at the same address even if the replacement fails.
            std::swap(room.cast, fresh);
            const Character *who = room.cast.find(room.who);
            error = room.become(who ? *who : room.cast.characters.front());
            if (!error.empty())
                std::swap(room.cast, fresh);
            else
                replaced = true;
        }
        fresh.close();
        fprintf(stderr, "characters: %s\n", error.empty() ? "reloaded" : error.c_str());
    }
    bool first = !scenes;
    if (changed(scenes, GetFileModTime(scene.c_str())) && !first && readText(scene, text)) {
        float x = room.player.x, z = room.player.z, aim = room.player.angle * 180 / pi;
        error = room.open(text);
        if (error.empty()) {
            room.start(x, z, aim);
            replaced = true;
        }
        fprintf(stderr, "%s: %s\n", scene.c_str(), error.empty() ? "reloaded" : error.c_str());
    }
    return replaced;
}
