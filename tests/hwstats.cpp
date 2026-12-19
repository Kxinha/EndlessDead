#undef NDEBUG
#include "../src/hwstats.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <thread>
// Readings depend on the machine, so only their ranges are checked. Missing sensors read -1.
int main() {
    HwStats h;
    h.init(nullptr, nullptr);
    assert(h.cores >= 0 && h.cores <= HwStats::maxCores);
    for (int i = 0; i < 2; i++) {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        auto start = std::chrono::steady_clock::now();
        h.sample();
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        printf("sample %.2f ms, %d cores, cpu %.1f%%, game %.1f%%, gpu %.0f%%, vram %.0f/%.0f MiB, ram %.0f/%.0f MiB\n",
               ms, h.cores, h.cpu, h.game, h.gpu, h.vramUsed, h.vramTotal, h.ramUsed, h.ramTotal);
    }
    auto percent = [](float v) { return v == -1 || (v >= 0 && v <= 100.5f); };
    assert(percent(h.cpu) && percent(h.game) && percent(h.gpu));
    for (int i = 0; i < h.cores; i++)
        assert(percent(h.core[i]));
    assert(h.vramUsed == -1 || h.vramUsed <= h.vramTotal);
    assert(h.ramUsed == -1 || (h.ramUsed > 0 && h.ramUsed <= h.ramTotal));
    h.close();
}
