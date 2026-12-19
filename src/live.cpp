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
    // Files of the characters, also when Blender exports over them.
    sum = GetFileModTime((folder + "/assets/personagens.txt").c_str()) + GetFileModTime((folder + "/assets/animacoes.glb").c_str());
    for (auto &c : room.cast.characters)
        if (!c.file.empty())
            sum += GetFileModTime((folder + "/assets/" + c.file).c_str());
    bool loaded = models != 0;
    if (changed(models, sum) && loaded) {
        room.avatar.close();
        room.cast.close();
        error = room.cast.open(folder + "/assets");
        const Character *who = room.cast.find(room.who);
        std::string worse = room.become(who ? *who : room.cast.characters[0]);
        if (!room.avatar.body) // Something to see until the file is right.
            room.cast.dress(room.avatar, {});
        error = error.empty() ? worse : error;
        fprintf(stderr, "personagens: %s\n", error.empty() ? "recarregados" : error.c_str());
    }
    bool first = !scenes;
    if (changed(scenes, GetFileModTime(scene.c_str())) && !first && readText(scene, text)) {
        float x = room.player.x, z = room.player.z, aim = room.player.angle * 180 / pi;
        error = room.open(text);
        if (error.empty()) // Stay where the player was. Collision pushes it out of new objects.
            room.start(x, z, aim);
        fprintf(stderr, "%s: %s\n", scene.c_str(), error.empty() ? "recarregada" : error.c_str());
    }
}
