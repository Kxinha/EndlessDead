#include "diagnostics.h"
double residentMiB();

void Diagnostics::draw(Font font, const Options &o, const Player *player) {
    frame += (GetFrameTime() * 1000 - frame) * .05f;
    bool body = o.showPlayer && player;
    int rows = o.showFps + o.showFrame + o.showRam + 2 * body;
    if (!rows)
        return;
    if (o.showRam && GetTime() >= nextSample) {
        memory = residentMiB();
        nextSample = GetTime() + 1;
    }
    float s = std::max(1.f, GetScreenHeight() / 720.f) * o.hudScale * .01f;
    float width = (body ? 208 : 176) * s, height = (10 + 24 * rows) * s;
    float x = o.corner % 2 ? GetScreenWidth() - width - 12 * s : 12 * s;
    float y = o.corner / 2 ? GetScreenHeight() - height - 12 * s : 12 * s;
    DrawRectangleRec({x, y, width, height}, Fade(BLACK, o.hudOpacity * .01f));
    DrawRectangleRec({x, y, 3 * s, height}, {246, 119, 70, 255});
    y += 7 * s;
    auto row = [&](const char *name, const char *value) {
        DrawTextEx(font, name, {x + 13 * s, y}, 19 * s, s, {170, 170, 170, 255});
        DrawTextEx(font, value, {x + 90 * s, y}, 19 * s, 0, RAYWHITE);
        y += 24 * s;
    };
    if (o.showFps)
        row("FPS", TextFormat("%d", GetFPS()));
    if (o.showFrame)
        row("Quadro", TextFormat("%.1f ms", frame));
    if (o.showRam)
        row("RAM", memory < 0 ? "N/D" : TextFormat("%.1f MiB", memory));
    if (body) {
        row("Posição", TextFormat("%.2f  %.2f m", player->x, player->z));
        row("Veloc.", TextFormat("%.2f m/s", player->speed));
    }
}
