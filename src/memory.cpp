// Keep Windows declarations separate from raylib's global drawing API.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define PSAPI_VERSION 2
#include <windows.h>

#include <psapi.h>
#else
#include <cstdio>
#include <unistd.h>
#endif

double residentMiB() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS info{};
    if (!GetProcessMemoryInfo(GetCurrentProcess(), &info, sizeof(info)))
        return -1;
    return double(info.WorkingSetSize) / 1048576;
#else
    FILE *file = fopen("/proc/self/statm", "r");
    if (!file)
        return -1;
    unsigned long pages = 0;
    bool ok = fscanf(file, "%*s %lu", &pages) == 1;
    fclose(file);
    long size = sysconf(_SC_PAGESIZE);
    return ok && size > 0 ? double(pages) * size / 1048576 : -1;
#endif
}
