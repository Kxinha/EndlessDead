#pragma once
#include "actor_sight.h"
#include "avatar.h"
#include "simulation.h"

// Stationary target of the visibility tests (--dummy), not the one that takes blows (combat.h). The pose, mesh and shader are prepared once at launch.
struct Watcher {
    Body body;
    Avatar avatar;
    Player player;
    ActorEyes target{};
    Shader silhouette{};

    void place(float x, float z) {
        player = standing({}, x, z, 0);
        body.init();
        avatar.wear(body);
        avatar.paint("shirt", {182, 58, 40, 255});
        Vector3 head = avatar.update(player);
        target = {head.x, head.y, head.z, player.angle};
        silhouette = LoadShaderFromMemory(nullptr,
            "#version 120\nvoid main() { gl_FragColor = vec4(1.0, 0.38, 0.12, 1.0); }");
    }
    void close() {
        if (!avatar.body)
            return;
        UnloadShader(silhouette);
        avatar.close();
        body.close();
    }
};
