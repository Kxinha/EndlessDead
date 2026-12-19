#pragma once
#include "hwstats.h"
#include "motion.h"
#include "options.h"
#include "raylib.h"
#include <condition_variable>
#include <mutex>
#include <thread>

struct Diagnostics {
    double nextSample = 0;
    double memory = -1;
    float frame = 0; // Smoothed, in milliseconds.
    // Starts the hardware reader. Needs the window, because the OpenGL driver tells which card draws.
    void start();
    void stop();
    ~Diagnostics() { stop(); }
    // Player is null outside the game.
    void draw(Font font, const Options &options, const Player *player);

  private:
    // NVML and sysfs reads can take a millisecond, so they run on their own thread once per second
    // and never stall a frame. The thread sleeps while no hardware row is shown.
    HwReading hw;
    HwReading shared;
    unsigned version = 0, seen = 0;
    bool want = false, quit = false;
    std::mutex lock;
    std::condition_variable wake;
    std::thread worker;
};
