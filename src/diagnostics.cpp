#include "diagnostics.h"
#include <cstdio>
#include <algorithm>
#include <chrono>
#include <cmath>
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
    const char *glv = getString ? (const char *)getString(0x1F02) : nullptr; // GL_VERSION
    glVersion = glv ? glv : "";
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
struct Line {
    const char *name; // a line without value is a section title
    char value[128];
};
const char *footState(const Player &p) {
    if (p.stepping < 0)
        return "os dois no chão";
    return p.stepping == 0 ? "direito no ar" : "esquerdo no ar";
}
const char *moveState(const Player &p, bool sprinting) {
    if (p.action)
        return actionTable[p.action].whole ? "pegando algo" : "acenando";
    if (p.posture[Standing] < .5f)
        return p.speed < .05f ? "agachado" : "andando agachado";
    if (p.fastPivot)
        return "girando no lugar";
    if (p.speed < .05f)
        return p.ready > .5f ? "em guarda" : "parado";
    // Slowing down: acceleration points against the movement.
    if ((p.accelX * p.vx + p.accelZ * p.vz) / p.speed < -1)
        return "freando";
    if (p.ready > .5f)
        return "andando em guarda";
    if (p.run > .5f || sprinting)
        return "correndo";
    return "andando";
}
int floorDiv(float v, float size) { return int(floorf(v / size)); }
} // namespace

void Diagnostics::measure() {
    float ms = GetFrameTime() * 1000;
    frame += (ms - frame) * .05f;
    if (timeCount < 4096)
        times[timeCount++] = ms;
    double now = GetTime();
    if (now - windowStart < 1 || !timeCount)
        return;
    // 1% low: the average FPS of the slowest 1% of frames in the last second.
    std::sort(times, times + timeCount);
    double sum = 0, worst = 0;
    int slow = std::max(1, timeCount / 100);
    for (int i = 0; i < timeCount; i++)
        sum += times[i];
    for (int i = timeCount - slow; i < timeCount; i++)
        worst += times[i];
    average = sum > 0 ? float(timeCount * 1000 / sum) : 0;
    low = worst > 0 ? float(slow * 1000 / worst) : 0;
    fastest = times[0], slowest = times[timeCount - 1];
    timeCount = 0;
    windowStart = now;
}

void Diagnostics::draw(Font font, const Options &o, const Room *room) {
    measure();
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

    Line lines[64];
    int count = 0;
    auto title = [&](const char *name) {
        if (count < 64)
            lines[count].name = name, lines[count].value[0] = 0, count++;
    };
    auto line = [&](const char *name, const char *format, auto... args) {
        if (count < 64) {
            lines[count].name = name;
            snprintf(lines[count].value, sizeof lines[count].value, format, args...);
            count++;
        }
    };
    auto known = [](double v) { return v >= 0; };

    if (o.showFps || o.showFrame) {
        title("DESEMPENHO");
        if (o.showFps)
            line("FPS", "%d   média %.0f   1%% baixo %.0f", GetFPS(), average, low);
        if (o.showFrame)
            line("Quadro", "%.2f ms   mín %.2f   máx %.2f", frame, fastest, slowest);
    }
    if (room && o.showPlayer) {
        const Player &p = room->player;
        title("PERSONAGEM");
        line("Posição", "x %.2f   z %.2f m", p.x, p.z);
        line("Velocidade", "%.2f m/s   x %.2f   z %.2f", p.speed, p.vx, p.vz);
        line("Atributos", "%.2f m   andar %.2f   correr %.2f m/s", p.scale * modelHeight, p.stats.walk,
             p.stats.run);
        line("Aceleração", "%.2f m/s²", hypotf(p.accelX, p.accelZ));
        float degrees = fmodf(p.angle * 57.29578f + 360, 360);
        line("Direção", "%.0f°   giro %.0f°/s", degrees, p.turnVelocity * 57.29578f + 0.f);
        line("Estado", "%s", moveState(p, room->sprinting));
        line("Pés", "%s", footState(p));
        line("Tempo", "%.1f s de jogo", p.time);
    }
    if (room && o.showWorld) {
        const Player &p = room->player;
        title("MUNDO");
        int tx = floorDiv(p.x, World::tile), tz = floorDiv(p.z, World::tile);
        line("Chunk", "%d, %d   (%zu carregados)", floorDiv(p.x, World::span), floorDiv(p.z, World::span),
             room->world.countChunks());
        line("Tile", "%d, %d   piso %d", tx, tz, int(room->world.tileAt(tx, tz)));
        line("Objetos", "%zu no mundo   %zu na tela", room->world.countObjects(), room->visible.ids.size());
        line("Câmera", "x %.2f   z %.2f   zoom %.2fx", room->cameraX, room->cameraZ, room->zoom);
    }
    if (o.showRender) {
        const char *modes[] = {"janela", "sem bordas", "tela cheia"};
        title("RENDER");
        line("Tela", "%d x %d   %s", GetScreenWidth(), GetScreenHeight(), modes[o.mode]);
        if (caps[o.cap])
            line("Sincronia", "VSync %s   limite %d FPS   MSAA %s", o.vsync ? "ligado" : "desligado", caps[o.cap],
                 o.msaa ? "4x" : "desligado");
        else
            line("Sincronia", "VSync %s   sem limite   MSAA %s", o.vsync ? "ligado" : "desligado",
                 o.msaa ? "4x" : "desligado");
        if (!glVersion.empty())
            line("OpenGL", "%s", glVersion.c_str());
        line("Versão", "EndlessDead 0.4   Raylib %s", RAYLIB_VERSION);
        int up = int(GetTime());
        line("Sessão", "%d:%02d:%02d aberto", up / 3600, up / 60 % 60, up % 60);
    }
    if (wanted || o.showRam) {
        title("COMPUTADOR");
        if (o.showNames) {
            if (hw.cpuName[0])
                line("CPU", "%s", hw.cpuName);
            if (hw.gpuName[0])
                line("GPU", "%s", hw.gpuName);
        }
        if (o.showCpu) {
            if (!known(hw.cpu))
                line("CPU uso", "lendo...");
            else {
                char extra[64] = "";
                int n = 0;
                if (known(hw.ghz))
                    n += snprintf(extra + n, sizeof extra - n, "   %.2f GHz", hw.ghz);
                if (known(hw.cpuTemp))
                    snprintf(extra + n, sizeof extra - n, "   %.0f °C", hw.cpuTemp);
                line("CPU uso", "%.0f%%%s", hw.cpu, extra);
            }
            if (known(hw.game))
                line("CPU jogo", "%.1f%%", hw.game);
        }
        if (o.showCores && hw.cores) {
            // Eight cores per line, as plain numbers.
            for (int first = 0; first < hw.cores && first < 64; first += 8) {
                char text[128];
                int n = 0;
                for (int c = first; c < first + 8 && c < hw.cores; c++)
                    n += snprintf(text + n, sizeof text - n, "%s%3.0f", c > first ? "  " : "",
                                  hw.core[c] < 0 ? 0.f : hw.core[c]);
                char name[16];
                snprintf(name, sizeof name, "%d-%d", first, std::min(first + 8, hw.cores) - 1);
                line(first ? "" : "Núcleos %", "%s   (%s)", text, name);
            }
        }
        if (o.showGpu) {
            char text[128] = "";
            int n = 0;
            if (known(hw.gpu))
                n += snprintf(text + n, sizeof text - n, "%.0f%%", hw.gpu);
            if (known(hw.gpuTemp))
                n += snprintf(text + n, sizeof text - n, "%s%.0f °C", n ? "   " : "", hw.gpuTemp);
            if (known(hw.gpuMHz))
                n += snprintf(text + n, sizeof text - n, "%s%.0f MHz", n ? "   " : "", hw.gpuMHz);
            if (known(hw.gpuWatts))
                n += snprintf(text + n, sizeof text - n, "%s%.0f W", n ? "   " : "", hw.gpuWatts);
            line("GPU uso", "%s", n ? text : "N/D");
        }
        if (o.showVram) {
            if (!known(hw.vramUsed) || hw.vramTotal <= 0)
                line("VRAM", "N/D");
            else if (known(hw.vramGame))
                line("VRAM", "%.0f / %.0f MiB   jogo %.0f MiB", hw.vramUsed, hw.vramTotal, hw.vramGame);
            else
                line("VRAM", "%.0f / %.0f MiB", hw.vramUsed, hw.vramTotal);
        }
        if (o.showRam)
            line("RAM jogo", memory < 0 ? "N/D" : "%.1f MiB", memory);
        if (o.showSysRam)
            line("RAM PC", hw.ramTotal <= 0 ? "N/D" : "%.1f / %.1f GiB", hw.ramUsed / 1024, hw.ramTotal / 1024);
    }
    if (!count)
        return;

    // Plain text only: white letters on the panel's dark backing, two aligned columns.
    float s = hudScaled(std::max(1.f, GetScreenHeight() / 720.f) * o.hudScale * .01f, o.hudSize);
    float size, step, gap, pad, names, values, titles, height, column, width;
    // Everything scales with s, so a panel taller than the window shrinks to fit in one more pass.
    for (int pass = 0; pass < 2; pass++) {
        size = 17 * s, step = 20 * s, gap = 8 * s, pad = 10 * s;
        names = 0, values = 0, titles = 0, height = 2 * pad;
        for (int i = 0; i < count; i++) {
            bool heading = !lines[i].value[0] && lines[i].name[0];
            if (heading)
                titles = std::max(titles, MeasureTextEx(font, lines[i].name, size, 0).x);
            else {
                names = std::max(names, MeasureTextEx(font, lines[i].name, size, 0).x);
                values = std::max(values, MeasureTextEx(font, lines[i].value, size, 0).x);
            }
            height += step + (heading && i ? gap : 0);
        }
        column = names + 16 * s, width = 2 * pad + std::max(column + values, titles);
        float room = GetScreenHeight() - 24 * s;
        if (height <= room || pass)
            break;
        s *= room / height;
    }
    float x = o.corner % 2 ? GetScreenWidth() - width - 12 * s : 12 * s;
    float y = o.corner / 2 ? GetScreenHeight() - height - 12 * s : 12 * s;
    DrawRectangleRec({x, y, width, height}, Fade(BLACK, o.hudOpacity * .01f));
    y += pad;
    for (int i = 0; i < count; i++) {
        bool heading = !lines[i].value[0] && lines[i].name[0];
        if (heading && i)
            y += gap;
        DrawTextEx(font, lines[i].name, {x + pad, y}, size, 0, RAYWHITE);
        if (!heading)
            DrawTextEx(font, lines[i].value, {x + pad + column, y}, size, 0, RAYWHITE);
        y += step;
    }
}
