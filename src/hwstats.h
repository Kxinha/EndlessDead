#pragma once
// Processor, graphics card and memory readings for the performance panel.
// No Raylib and no OpenGL here, so it can be tested without a window. Every value is -1 when the
// system does not expose it. Call sample() about once per second: percentages are averages since
// the previous call.
struct HwReading {
    static constexpr int maxCores = 256;
    char cpuName[64] = "", gpuName[128] = "";
    int cores = 0;
    float cpu = -1, game = -1, ghz = -1, cpuTemp = -1;
    float core[maxCores];
    float gpu = -1, gpuTemp = -1, gpuMHz = -1, gpuWatts = -1;
    double vramUsed = -1, vramTotal = -1, vramGame = -1; // MiB
    double ramUsed = -1, ramTotal = -1;                  // MiB, whole system
    HwReading() {
        for (float &c : core)
            c = -1;
    }
};
struct HwStats : HwReading {

    // The OpenGL vendor and renderer choose which card is read: NVIDIA through NVML, AMD and
    // Intel through sysfs on Linux. Either may be null.
    void init(const char *glVendor, const char *glRenderer);
    void sample();
    void close();

  private:
    enum Source { None, Nvidia, Amd, Intel } source = None;
    char card[64] = "";   // sysfs directory of the AMD or Intel card
    char gpuHwmon[96] = "", cpuSensor[96] = "";
    struct Nvml *nvml = nullptr;
    double lastTime = 0;
    unsigned long long lastBusy[maxCores + 1] = {}, lastTotal[maxCores + 1] = {}, lastGame = 0;
    bool primed = false;
    void sampleCpu(double now);
    void sampleGpu();
};
