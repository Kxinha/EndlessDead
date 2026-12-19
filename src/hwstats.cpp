#include "hwstats.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#include <unistd.h>
#endif

#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
#include <intrin.h>
#elif defined(__x86_64__) || defined(__i386__)
#include <cpuid.h>
#endif

// NVML ships with every NVIDIA driver on Linux and Windows. It is loaded at run time, so the game
// still starts on machines without it.
struct Nvml {
    struct Usage {
        unsigned gpu, memory;
    };
    struct Memory {
        unsigned long long total, free, used;
    };
    struct Process {
        unsigned pid;
        unsigned long long used;
        unsigned gpuInstance, computeInstance;
    };
    void *library = nullptr, *device = nullptr;
    int (*shutdown)();
    int (*usage)(void *, Usage *);
    int (*memory)(void *, Memory *);
    int (*temperature)(void *, int, unsigned *);
    int (*clock)(void *, int, unsigned *);
    int (*power)(void *, unsigned *);
    int (*processes)(void *, unsigned *, Process *);
};

namespace {
double seconds() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}
void *openLibrary(const char *name) {
#ifdef _WIN32
    return (void *)LoadLibraryA(name);
#else
    return dlopen(name, RTLD_NOW | RTLD_LOCAL);
#endif
}
void *symbol(void *library, const char *name) {
#ifdef _WIN32
    return (void *)GetProcAddress((HMODULE)library, name);
#else
    return dlsym(library, name);
#endif
}
void closeLibrary(void *library) {
#ifdef _WIN32
    FreeLibrary((HMODULE)library);
#else
    dlclose(library);
#endif
}
template <class F> bool bind(void *library, F &f, const char *name) {
    f = reinterpret_cast<F>(symbol(library, name));
    return f != nullptr;
}
void trim(char *text) {
    char *start = text;
    while (*start == ' ')
        start++;
    memmove(text, start, strlen(start) + 1);
    for (size_t n = strlen(text); n && (text[n - 1] == ' ' || text[n - 1] == '\n'); n--)
        text[n - 1] = 0;
}
#ifndef _WIN32
// Reads the first number of a small sysfs or procfs file.
bool readNumber(const char *path, double &value) {
    FILE *f = fopen(path, "r");
    if (!f)
        return false;
    bool ok = fscanf(f, "%lf", &value) == 1;
    fclose(f);
    return ok;
}
bool readText(const char *path, char *out, int size) {
    FILE *f = fopen(path, "r");
    if (!f)
        return false;
    bool ok = fgets(out, size, f) != nullptr;
    fclose(f);
    if (ok)
        trim(out);
    return ok;
}
// Finds the hwmon directory below base whose name is one of names.
bool findHwmon(const char *base, const char *const *names, int count, char *out, int size) {
    char path[160], name[64];
    for (int i = 0; i < 64; i++) {
        snprintf(path, sizeof path, "%s/hwmon%d/name", base, i);
        if (!readText(path, name, sizeof name))
            continue;
        for (int j = 0; j < count; j++)
            if (!strcmp(name, names[j])) {
                snprintf(out, size, "%s/hwmon%d", base, i);
                return true;
            }
    }
    return false;
}
#endif
void cpuBrand(char *out, int size) {
    unsigned words[12] = {};
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
    int r[4];
    __cpuid(r, 0x80000000);
    if (unsigned(r[0]) < 0x80000004)
        return;
    for (int i = 0; i < 3; i++)
        __cpuid((int *)words + 4 * i, 0x80000002 + i);
#elif defined(__x86_64__) || defined(__i386__)
    if (__get_cpuid_max(0x80000000, nullptr) < 0x80000004)
        return;
    for (unsigned i = 0; i < 3; i++)
        __get_cpuid(0x80000002 + i, &words[4 * i], &words[4 * i + 1], &words[4 * i + 2], &words[4 * i + 3]);
#endif
    snprintf(out, size, "%.48s", (const char *)words);
    trim(out);
}
bool contains(const char *text, const char *part) { return text && strstr(text, part); }
} // namespace

void HwStats::init(const char *vendor, const char *renderer) {
    cpuBrand(cpuName, sizeof cpuName);
#ifdef _WIN32
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    cores = info.dwNumberOfProcessors;
#else
    cores = 0;
    if (FILE *f = fopen("/proc/stat", "r")) {
        char line[512];
        while (fgets(line, sizeof line, f) && !strncmp(line, "cpu", 3))
            cores += line[3] >= '0' && line[3] <= '9';
        fclose(f);
    }
    const char *sensors[] = {"k10temp", "coretemp", "zenpower", "cpu_thermal"};
    if (findHwmon("/sys/class/hwmon", sensors, 4, cpuSensor, sizeof cpuSensor))
        strcat(cpuSensor, "/temp1_input");
#endif
    if (cores > maxCores)
        cores = maxCores;
    if (renderer) {
        snprintf(gpuName, sizeof gpuName, "%s", renderer);
        if (char *mesa = strstr(gpuName, " ("))
            *mesa = 0;
    }

    bool any = !vendor && !renderer;
    if (any || contains(vendor, "NVIDIA") || contains(renderer, "NVIDIA")) {
        void *library = nullptr;
#ifdef _WIN32
        library = openLibrary("nvml.dll");
        if (!library)
            library = openLibrary("C:\\Program Files\\NVIDIA Corporation\\NVSMI\\nvml.dll");
#else
        library = openLibrary("libnvidia-ml.so.1");
#endif
        int (*start)() = nullptr, (*count)(unsigned *) = nullptr, (*handle)(unsigned, void **) = nullptr;
        int (*name)(void *, char *, unsigned) = nullptr;
        Nvml n;
        n.library = library;
        bool ok = library && bind(library, start, "nvmlInit_v2") && bind(library, n.shutdown, "nvmlShutdown") &&
                  bind(library, count, "nvmlDeviceGetCount_v2") &&
                  bind(library, handle, "nvmlDeviceGetHandleByIndex_v2") &&
                  bind(library, name, "nvmlDeviceGetName") &&
                  bind(library, n.usage, "nvmlDeviceGetUtilizationRates") &&
                  bind(library, n.memory, "nvmlDeviceGetMemoryInfo") &&
                  bind(library, n.temperature, "nvmlDeviceGetTemperature") &&
                  bind(library, n.clock, "nvmlDeviceGetClockInfo") &&
                  bind(library, n.power, "nvmlDeviceGetPowerUsage");
        unsigned devices = 0;
        if (ok && start() == 0) {
            // Optional: older drivers lack it, and then the game's own VRAM stays unknown.
            if (!bind(library, n.processes, "nvmlDeviceGetGraphicsRunningProcesses_v3"))
                n.processes = nullptr;
            if (count(&devices) == 0 && devices && handle(0, &n.device) == 0) {
                name(n.device, gpuName, sizeof gpuName);
                nvml = new Nvml(n);
                source = Nvidia;
            } else
                n.shutdown();
        }
        if (!nvml && library)
            closeLibrary(library);
    }
#ifndef _WIN32
    bool amd = contains(vendor, "AMD") || contains(vendor, "ATI") || contains(renderer, "AMD") ||
               contains(renderer, "Radeon");
    bool intel = contains(vendor, "Intel") || contains(renderer, "Intel");
    if (source == None && (any || amd || intel)) {
        // With two cards of the same brand, the one with more VRAM is the discrete card.
        double best = -1;
        for (int i = 0; i < 16; i++) {
            char path[96], id[16];
            snprintf(path, sizeof path, "/sys/class/drm/card%d/device/vendor", i);
            if (!readText(path, id, sizeof id))
                continue;
            if ((any || amd) && !strcmp(id, "0x1002")) {
                double total = 0;
                snprintf(path, sizeof path, "/sys/class/drm/card%d/device/mem_info_vram_total", i);
                readNumber(path, total);
                if (total > best) {
                    best = total;
                    source = Amd;
                    snprintf(card, sizeof card, "/sys/class/drm/card%d", i);
                }
            } else if ((any || intel) && !strcmp(id, "0x8086") && source == None) {
                source = Intel;
                snprintf(card, sizeof card, "/sys/class/drm/card%d", i);
            }
        }
        if (source != None) {
            char base[96];
            const char *names[] = {"amdgpu", "i915", "xe"};
            snprintf(base, sizeof base, "%s/device/hwmon", card);
            findHwmon(base, names, 3, gpuHwmon, sizeof gpuHwmon);
        }
    }
#endif
    lastTime = seconds();
    primed = false;
    sampleCpu(lastTime);
}

void HwStats::close() {
    if (nvml) {
        nvml->shutdown();
        closeLibrary(nvml->library);
        delete nvml;
        nvml = nullptr;
    }
    source = None;
}

void HwStats::sample() {
    sampleCpu(seconds());
    sampleGpu();
}

void HwStats::sampleCpu(double now) {
    double elapsed = now - lastTime;
    lastTime = now;
    unsigned long long busy[maxCores + 1] = {}, total[maxCores + 1] = {}, gameTicks = 0;
    bool gotGame = false;
    double tickRate = 1;
    int found = 0;
#ifdef _WIN32
    // Kernel time already contains idle time.
    struct Times {
        LARGE_INTEGER idle, kernel, user, reserved[2];
        ULONG interrupts;
    };
    static_assert(sizeof(Times) == 48, "SYSTEM_PROCESSOR_PERFORMANCE_INFORMATION layout");
    using Query = LONG(WINAPI *)(int, void *, ULONG, ULONG *);
    auto query = (Query)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQuerySystemInformation");
    Times times[maxCores];
    if (query && query(8, times, sizeof(Times) * cores, nullptr) >= 0) {
        for (int i = 0; i < cores; i++) {
            unsigned long long all = times[i].kernel.QuadPart + times[i].user.QuadPart;
            total[i + 1] = all;
            busy[i + 1] = all - times[i].idle.QuadPart;
            total[0] += total[i + 1];
            busy[0] += busy[i + 1];
        }
        found = cores;
    }
    FILETIME created, exited, kernel, user;
    if (GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) {
        for (FILETIME t : {kernel, user})
            gameTicks += (unsigned long long)t.dwHighDateTime << 32 | t.dwLowDateTime;
        gotGame = true;
    }
    tickRate = 1e7; // 100 ns units
    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof memory;
    if (GlobalMemoryStatusEx(&memory)) {
        ramTotal = memory.ullTotalPhys / 1048576.0;
        ramUsed = (memory.ullTotalPhys - memory.ullAvailPhys) / 1048576.0;
    }
#else
    if (FILE *f = fopen("/proc/stat", "r")) {
        char line[512];
        for (int row = 0; row <= cores && fgets(line, sizeof line, f) && !strncmp(line, "cpu", 3); row++) {
            unsigned long long v[8] = {};
            const char *p = strchr(line, ' ');
            if (!p || sscanf(p, "%llu %llu %llu %llu %llu %llu %llu %llu", &v[0], &v[1], &v[2], &v[3], &v[4],
                             &v[5], &v[6], &v[7]) < 4)
                break;
            for (auto x : v)
                total[row] += x;
            busy[row] = total[row] - v[3] - v[4]; // idle and waiting for disk
            found = row;
        }
        fclose(f);
    }
    if (FILE *f = fopen("/proc/self/stat", "r")) {
        char line[1024];
        if (fgets(line, sizeof line, f))
            if (const char *p = strrchr(line, ')')) {
                unsigned long long user = 0, system = 0;
                if (sscanf(p + 2, "%*c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %llu %llu", &user, &system) == 2)
                    gameTicks = user + system, gotGame = true;
            }
        fclose(f);
    }
    tickRate = sysconf(_SC_CLK_TCK);
    if (FILE *f = fopen("/proc/meminfo", "r")) {
        char line[256];
        double kib, all = -1, available = -1;
        while (fgets(line, sizeof line, f)) {
            if (sscanf(line, "MemTotal: %lf", &kib) == 1)
                all = kib;
            else if (sscanf(line, "MemAvailable: %lf", &kib) == 1)
                available = kib;
        }
        fclose(f);
        if (all > 0 && available >= 0)
            ramTotal = all / 1024, ramUsed = (all - available) / 1024;
    }
    double khz = 0;
    int counted = 0;
    for (int i = 0; i < cores; i++) {
        char path[96];
        double value;
        snprintf(path, sizeof path, "/sys/devices/system/cpu/cpu%d/cpufreq/scaling_cur_freq", i);
        if (readNumber(path, value))
            khz += value, counted++;
    }
    ghz = counted ? float(khz / counted / 1e6) : -1;
    double milli;
    cpuTemp = cpuSensor[0] && readNumber(cpuSensor, milli) ? float(milli / 1000) : -1;
#endif
    if (primed && elapsed > 0) {
        auto percent = [](unsigned long long b, unsigned long long t) { return t ? 100.f * b / t : 0.f; };
        if (found) {
            cpu = percent(busy[0] - lastBusy[0], total[0] - lastTotal[0]);
            for (int i = 0; i < cores; i++)
                core[i] = i < found ? percent(busy[i + 1] - lastBusy[i + 1], total[i + 1] - lastTotal[i + 1]) : -1;
        }
        if (gotGame && cores)
            game = float((gameTicks - lastGame) / tickRate / elapsed / cores * 100);
    }
    memcpy(lastBusy, busy, sizeof busy);
    memcpy(lastTotal, total, sizeof total);
    lastGame = gameTicks;
    primed = true;
}

void HwStats::sampleGpu() {
    if (source == Nvidia) {
        Nvml &n = *nvml;
        Nvml::Usage usage;
        Nvml::Memory memory;
        unsigned value;
        gpu = n.usage(n.device, &usage) == 0 ? float(usage.gpu) : -1;
        if (n.memory(n.device, &memory) == 0)
            vramUsed = memory.used / 1048576.0, vramTotal = memory.total / 1048576.0;
        gpuTemp = n.temperature(n.device, 0, &value) == 0 ? float(value) : -1;
        gpuMHz = n.clock(n.device, 0, &value) == 0 ? float(value) : -1;
        gpuWatts = n.power(n.device, &value) == 0 ? value / 1000.f : -1;
        vramGame = -1;
        if (n.processes) {
            Nvml::Process list[64];
            unsigned count = 64;
#ifdef _WIN32
            unsigned self = GetCurrentProcessId();
#else
            unsigned self = getpid();
#endif
            if (n.processes(n.device, &count, list) == 0)
                for (unsigned i = 0; i < count && i < 64; i++)
                    if (list[i].pid == self && list[i].used != ~0ULL)
                        vramGame = list[i].used / 1048576.0;
        }
        return;
    }
#ifndef _WIN32
    char path[160];
    double value;
    if (source == Amd) {
        snprintf(path, sizeof path, "%s/device/gpu_busy_percent", card);
        gpu = readNumber(path, value) ? float(value) : -1;
        snprintf(path, sizeof path, "%s/device/mem_info_vram_used", card);
        vramUsed = readNumber(path, value) ? value / 1048576 : -1;
        snprintf(path, sizeof path, "%s/device/mem_info_vram_total", card);
        vramTotal = readNumber(path, value) ? value / 1048576 : -1;
        snprintf(path, sizeof path, "%s/freq1_input", gpuHwmon);
        gpuMHz = gpuHwmon[0] && readNumber(path, value) ? float(value / 1e6) : -1;
    } else if (source == Intel) {
        snprintf(path, sizeof path, "%s/gt_act_freq_mhz", card);
        gpuMHz = readNumber(path, value) ? float(value) : -1;
    }
    if (source != None && gpuHwmon[0]) {
        snprintf(path, sizeof path, "%s/temp1_input", gpuHwmon);
        gpuTemp = readNumber(path, value) ? float(value / 1000) : -1;
        snprintf(path, sizeof path, "%s/power1_average", gpuHwmon);
        if (!readNumber(path, value)) {
            snprintf(path, sizeof path, "%s/power1_input", gpuHwmon);
            if (!readNumber(path, value))
                value = -1e6;
        }
        gpuWatts = value >= 0 ? float(value / 1e6) : -1;
    }
#endif
}
