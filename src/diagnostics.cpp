#include "diagnostics.h"
#include <cstdio>
#include <algorithm>
#include <chrono>
#include <string>
double residentMiB();

using GLproc = void (*)();
extern "C" GLproc glfwGetProcAddress(const char *name); // inside Raylib's GLFW

void Diagnostics::start() {
    using GetString = const unsigned char *(*)(unsigned);
    auto getString = (GetString)glfwGetProcAddress("glGetString");
    const char *vendor = getString ? (const char *)getString(0x1F00) : nullptr;   // GL_VENDOR
    const char *renderer = getString ? (const char *)getString(0x1F01) : nullptr; // GL_RENDERER
    std::string v = vendor ? vendor : "", r = renderer ? renderer : "";
    worker = std::thread([this, v, r] {
        HwStats stats;
        stats.init(v.empty() ? nullptr : v.c_str(), r.empty() ? nullptr : r.c_str());
        std::unique_lock<std::mutex> guard(lock);
        bool idle = true;
        while (!quit) {
            if (!want) {
                idle = true;
                wake.wait(guard, [&] { return quit || want; });
                continue;
            }
            guard.unlock();
            if (idle) {
                // Percentages compare two readings. Take a quick pair so the panel fills at once.
                stats.sample();
                std::this_thread::sleep_for(std::chrono::milliseconds(250));
                idle = false;
            }
            stats.sample();
            guard.lock();
            shared = stats;
            version++;
            wake.wait_for(guard, std::chrono::seconds(1), [&] { return quit || !want; });
        }
        guard.unlock();
        stats.close();
    });
}

void Diagnostics::stop() {
    if (!worker.joinable())
        return;
    {
        std::lock_guard<std::mutex> guard(lock);
        quit = true;
    }
    wake.notify_all();
    worker.join();
}

namespace {
constexpr Color accent = {246, 119, 70, 255}, hot = {235, 70, 60, 255}, muted = {170, 170, 170, 255};
struct Row {
    const char *name;
    char value[96];
    float bar = -1; // 0..1, or -1 for none
    Color tint = RAYWHITE;
    enum Kind { Text, Cores, Note } kind = Text;
};
Color load(float fraction) { return fraction >= .9f ? hot : accent; }
} // namespace

void Diagnostics::draw(Font font, const Options &o, const Player *player) {
    frame += (GetFrameTime() * 1000 - frame) * .05f;
    if (!o.hudOn)
        return;
    bool wanted = o.showCpu || o.showCores || o.showGpu || o.showVram || o.showSysRam || o.showNames;
    if (wanted != want && worker.joinable()) {
        {
            std::lock_guard<std::mutex> guard(lock);
            want = wanted;
        }
        wake.notify_all();
    }
    if (wanted && lock.try_lock()) {
        if (seen != version)
            hw = shared, seen = version;
        lock.unlock();
    }
    if (o.showRam && GetTime() >= nextSample) {
        memory = residentMiB();
        nextSample = GetTime() + 1;
    }

    Row rows[16];
    int count = 0;
    auto add = [&](const char *name, Row::Kind kind = Row::Text) -> Row & {
        Row &r = rows[count++];
        r.name = name, r.kind = kind;
        return r;
    };
    auto unknown = [](float v) { return v < 0; };
    if (o.showNames) {
        if (hw.cpuName[0])
            snprintf(add("", Row::Note).value, 96, "%s", hw.cpuName);
        if (hw.gpuName[0])
            snprintf(add("", Row::Note).value, 96, "%s", hw.gpuName);
    }
    if (o.showFps)
        snprintf(add("FPS").value, 96, "%d", GetFPS());
    if (o.showFrame)
        snprintf(add("Quadro").value, 96, "%.1f ms", frame);
    if (o.showCpu) {
        Row &r = add("CPU");
        if (unknown(hw.cpu))
            snprintf(r.value, 96, "...");
        else {
            int n = snprintf(r.value, 96, "%.0f %%", hw.cpu);
            if (!unknown(hw.ghz))
                n += snprintf(r.value + n, 96 - n, "   %.2f GHz", hw.ghz);
            if (!unknown(hw.cpuTemp))
                snprintf(r.value + n, 96 - n, "   %.0f °C", hw.cpuTemp);
            r.bar = hw.cpu / 100;
        }
        Row &g = add("CPU jogo");
        if (unknown(hw.game))
            snprintf(g.value, 96, "...");
        else
            snprintf(g.value, 96, "%.1f %%", hw.game), g.bar = hw.game / 100;
    }
    if (o.showCores && hw.cores)
        add("Núcleos", Row::Cores);
    if (o.showGpu) {
        Row &r = add("GPU");
        int n = 0;
        if (!unknown(hw.gpu))
            n += snprintf(r.value, 96, "%.0f %%", hw.gpu), r.bar = hw.gpu / 100;
        if (!unknown(hw.gpuTemp))
            n += snprintf(r.value + n, 96 - n, "%s%.0f °C", n ? "   " : "", hw.gpuTemp);
        if (!unknown(hw.gpuMHz))
            n += snprintf(r.value + n, 96 - n, "%s%.0f MHz", n ? "   " : "", hw.gpuMHz);
        if (!unknown(hw.gpuWatts))
            n += snprintf(r.value + n, 96 - n, "%s%.0f W", n ? "   " : "", hw.gpuWatts);
        if (!n)
            snprintf(r.value, 96, "N/D");
    }
    if (o.showVram) {
        Row &r = add("VRAM");
        if (unknown(hw.vramUsed) || hw.vramTotal <= 0)
            snprintf(r.value, 96, "N/D");
        else {
            int n = snprintf(r.value, 96, "%.0f / %.0f MiB", hw.vramUsed, hw.vramTotal);
            if (hw.vramGame >= 0)
                snprintf(r.value + n, 96 - n, "   jogo %.0f", hw.vramGame);
            r.bar = float(hw.vramUsed / hw.vramTotal);
        }
    }
    if (o.showRam)
        snprintf(add("RAM jogo").value, 96, memory < 0 ? "N/D" : "%.1f MiB", memory);
    if (o.showSysRam) {
        Row &r = add("RAM PC");
        if (hw.ramTotal <= 0)
            snprintf(r.value, 96, "N/D");
        else
            snprintf(r.value, 96, "%.1f / %.1f GiB", hw.ramUsed / 1024, hw.ramTotal / 1024),
                r.bar = float(hw.ramUsed / hw.ramTotal);
    }
    if (o.showPlayer && player) {
        snprintf(add("Posição").value, 96, "%.2f  %.2f m", player->x, player->z);
        snprintf(add("Veloc.").value, 96, "%.2f m/s", player->speed);
    }
    if (!count)
        return;

    float s = std::max(1.f, GetScreenHeight() / 720.f) * o.hudScale * .01f;
    float size = 19 * s, small = 15 * s, line = 24 * s;
    float names = 0, values = 120 * s, notes = 0, height = 10 * s;
    for (int i = 0; i < count; i++) {
        Row &r = rows[i];
        if (r.kind == Row::Note) {
            notes = std::max(notes, MeasureTextEx(font, r.value, small, 0).x);
            height += 20 * s;
            continue;
        }
        names = std::max(names, MeasureTextEx(font, r.name, size, s).x);
        if (r.kind == Row::Cores)
            values = std::max(values, std::min(hw.cores, 64) * 7 * s);
        else
            values = std::max(values, MeasureTextEx(font, r.value, size, 0).x);
        height += r.kind == Row::Cores ? 28 * s : line;
    }
    float valueX = 13 * s + names + 14 * s;
    float width = std::max(valueX + values, 13 * s + notes) + 14 * s;
    float x = o.corner % 2 ? GetScreenWidth() - width - 12 * s : 12 * s;
    float y = o.corner / 2 ? GetScreenHeight() - height - 12 * s : 12 * s;
    DrawRectangleRec({x, y, width, height}, Fade(BLACK, o.hudOpacity * .01f));
    DrawRectangleRec({x, y, 3 * s, height}, accent);
    y += 7 * s;
    for (int i = 0; i < count; i++) {
        Row &r = rows[i];
        if (r.kind == Row::Note) {
            DrawTextEx(font, r.value, {x + 13 * s, y}, small, 0, muted);
            y += 20 * s;
            continue;
        }
        DrawTextEx(font, r.name, {x + 13 * s, y}, size, s, muted);
        if (r.kind == Row::Cores) {
            // One bar per logical core, as tall as the row, filled from the bottom.
            int shown = std::min(hw.cores, 64);
            float step = values / shown, bw = std::max(1.f, step - 2 * s), top = y + 2 * s, h = 20 * s;
            for (int c = 0; c < shown; c++) {
                float f = std::clamp(hw.core[c] < 0 ? 0.f : hw.core[c] / 100, 0.f, 1.f);
                float bx = x + valueX + c * step;
                DrawRectangleRec({bx, top, bw, h}, {40, 40, 40, 255});
                DrawRectangleRec({bx, top + h * (1 - f), bw, h * f}, load(f));
            }
            y += 28 * s;
            continue;
        }
        DrawTextEx(font, r.value, {x + valueX, y}, size, 0, r.tint);
        if (r.bar >= 0) {
            float f = std::clamp(r.bar, 0.f, 1.f);
            DrawRectangleRec({x + valueX, y + 20 * s, values, 2 * s}, {40, 40, 40, 255});
            DrawRectangleRec({x + valueX, y + 20 * s, values * f, 2 * s}, load(f));
        }
        y += line;
    }
}
