#pragma once
#include "hwstats.h"
#include "options.h"
#include "raylib.h"
#include "room.h"
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>

struct Diagnostics {
    double nextSample = 0;
    double memory = -1;
    float frame = 0; // Smoothed, in milliseconds.
    // Starts the hardware reader. Needs the window, because the OpenGL driver tells which card draws.
    void start();
    void stop();
    ~Diagnostics() { stop(); }
    // Room is null outside the game.
    void draw(Font font, const Options &options, const Room *room);

  private:
    // Frame times of the current second; the summary below is refreshed once per second.
    float times[4096];
    int timeCount = 0;
    double windowStart = 0;
    float average = 0, low = 0, fastest = 0, slowest = 0; // FPS, FPS, ms, ms
    std::string glVersion;
    void measure();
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
