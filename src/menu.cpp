#include "menu.h"
#include <algorithm>
#include <cmath>
namespace {
const char *tabs[] = {"Geral", "Vídeo", "Controles", "Som", "Debug"};
// AMOLED: the background stays at pure black, so those pixels are off.
constexpr Color accent = {246, 119, 70, 255}, paper = {236, 236, 236, 255}, muted = {150, 150, 150, 255},
                faint = {84, 84, 84, 255}, edge = {42, 42, 42, 255}, fill = {20, 20, 20, 255};
const char *resolutionName(int i) { return i ? TextFormat("%d x %d", sizes[i][0], sizes[i][1]) : "Automática"; }

// Mouse state and widgets in the 1280 x 720 menu canvas.
struct Canvas {
    Font font;
    Vector2 mouse;
    bool click, blocked;
    int *&drag;

    bool hover(float x, float y, float w, float h) const {
        return !blocked && CheckCollisionPointRec(mouse, {x, y, w, h});
    }
    float width(const char *text, float size) const { return MeasureTextEx(font, text, size, .5f).x; }
    void label(const char *text, float x, float y, float size, Color c) const {
        DrawTextEx(font, text, {x, y}, size, .5f, c);
    }
    void centered(const char *text, float x, float y, float size, Color c) const {
        label(text, x - width(text, size) / 2, y, size, c);
    }
    bool button(const char *text, float x, float y, float w, bool enabled = true, bool strong = false) const {
        bool over = enabled && hover(x, y, w, 34);
        DrawRectangleRec({x, y, w, 34}, over ? accent : fill);
        DrawRectangleLinesEx({x, y, w, 34}, 1, strong && enabled ? accent : edge);
        centered(text, x + w / 2, y + 7, 19, over ? BLACK : enabled ? paper : faint);
        return over && click;
    }
    void group(const char *name, float x, float y, float w, float h) const {
        float gap = width(name, 18) + 16;
        DrawRectangleRec({x, y, 18, 1}, edge);
        DrawRectangleRec({x + 18 + gap, y, w - 18 - gap, 1}, edge);
        DrawRectangleRec({x, y, 1, h}, edge);
        DrawRectangleRec({x + w - 1, y, 1, h}, edge);
        DrawRectangleRec({x, y + h, w, 1}, edge);
        label(name, x + 26, y - 10, 18, accent);
    }
    void check(const char *name, float x, float y, int &value) const {
        bool over = hover(x - 4, y - 4, 36 + width(name, 19), 28);
        DrawRectangleRec({x, y, 19, 19}, fill);
        DrawRectangleLinesEx({x, y, 19, 19}, 1, over ? accent : faint);
        if (value) {
            DrawLineEx({x + 4, y + 9}, {x + 8, y + 14}, 2.5f, accent);
            DrawLineEx({x + 7.5f, y + 14}, {x + 15, y + 5}, 2.5f, accent);
        }
        label(name, x + 30, y, 19, over ? WHITE : paper);
        if (over && click)
            value = !value;
    }
    void radio(const char *name, float x, float y, int &value, int option) const {
        bool over = hover(x - 4, y - 4, 34 + width(name, 19), 28);
        DrawRing({x + 9, y + 10}, 7.5f, 9, 0, 360, 32, over ? accent : faint);
        if (value == option)
            DrawCircleV({x + 9, y + 10}, 4.5f, accent);
        label(name, x + 28, y, 19, over ? WHITE : paper);
        if (over && click)
            value = option;
    }
    // One unit per step. Drag, wheel or the side buttons. Marks are evenly spaced stops.
    void slider(const char *name, float x, float y, float w, int &value, int low, int high,
                const char *text, int marks = 5) {
        float span = w - 156, at = span * (value - low) / (high - low), line = y + 37;
        label(name, x, y, 19, muted);
        bool over = hover(x - 8, line - 13, span + 16, 26);
        if (over && click)
            drag = &value;
        int change = over && !drag ? int(GetMouseWheelMove()) : 0;
        for (int i = 0; i < marks; i++)
            DrawRectangleRec({x + span * i / (marks - 1) - 1, line - 10, 2, 5}, faint);
        DrawRectangleRec({x, line - 1, span, 3}, edge);
        DrawRectangleRec({x, line - 1, at, 3}, accent);
        DrawRectangleRec({x + at - 4, line - 9, 8, 19}, over || drag == &value ? WHITE : paper);
        DrawRectangleRec({x + at - .5f, line - 5, 1, 11}, BLACK);
        for (int d : {-1, 1}) {
            float left = d < 0 ? x + w - 134 : x + w - 24;
            bool on = hover(left, line - 12, 24, 24);
            DrawRectangleLinesEx({left, line - 12, 24, 24}, 1, on ? accent : edge);
            DrawRectangleRec({left + 7, line - 1, 10, 2}, on ? accent : paper);
            if (d > 0)
                DrawRectangleRec({left + 11, line - 5, 2, 10}, on ? accent : paper);
            if (on && click)
                change = d;
        }
        centered(text, x + w - 67, line - 10, 19, paper);
        if (drag == &value)
            value = int(roundf(low + (mouse.x - x) / span * (high - low)));
        value = std::clamp(value + change, low, high);
    }
    void percent(const char *name, float x, float y, float w, int &value, int low, int high) {
        slider(name, x, y, w, value, low, high, TextFormat("%d%%", value));
    }
    // Draws the closed box. Returns true when clicked.
    bool dropdown(const char *name, const char *text, Rectangle box, bool enabled = true) const {
        bool over = enabled && hover(box.x, box.y, box.width, box.height);
        label(name, box.x, box.y - 25, 19, muted);
        DrawRectangleRec(box, fill);
        DrawRectangleLinesEx(box, 1, over ? accent : edge);
        label(text, box.x + 12, box.y + 6, 19, enabled ? paper : faint);
        float ax = box.x + box.width - 19, ay = box.y + box.height / 2;
        Color c = over ? accent : enabled ? muted : faint;
        DrawTriangle({ax - 6, ay - 3}, {ax, ay + 4}, {ax + 6, ay - 3}, c);
        return over && click;
    }
};
} // namespace
void Menu::init() {
    title = LoadFontEx("assets/title.ttf", 144, nullptr, 224);
    ui = LoadFontEx("assets/ui.ttf", 48, nullptr, 224);
    for (Font *f : {&title, &ui}) {
        GenTextureMipmaps(&f->texture);
        SetTextureFilter(f->texture, TEXTURE_FILTER_TRILINEAR);
    }
}
void Menu::close() {
    UnloadFont(ui);
    UnloadFont(title);
}
bool Menu::commit(Options &live) {
    bool window = !draft.sameWindow(live);
    if (window) {
        before = live;
        deadline = GetTime() + 15;
    }
    live = draft;
    if (!window)
        live.save();
    return true;
}
bool Menu::draw(Screen &screen, Options &live) {
    float w = GetScreenWidth(), h = GetScreenHeight(), scale = std::min(w / 1280, h / 720);
    if (screen == Settings)
        scale *= live.menuScale * .01f;
    Camera2D camera = {{w / 2, h / 2}, {640, 360}, 0, scale};
    bool asking = deadline > 0, esc = IsKeyPressed(KEY_ESCAPE), changed = false;
    if (!IsMouseButtonDown(0))
        drag = nullptr;
    Canvas c{ui, GetScreenToWorld2D(GetMousePosition(), camera), IsMouseButtonPressed(0),
             asking || list, drag};
    BeginMode2D(camera);
    if (screen == Home) {
        DrawTextEx(title, "ENDLESS", {87, 205}, 112, -3, paper);
        float split = 87 + MeasureTextEx(title, "ENDLESS", 112, -3).x;
        DrawTextEx(title, "DEAD", {split, 205}, 112, -3, accent);
        // The update item changes with the updater: check, install, then restart.
        Updater::State u = updater ? updater->state() : Updater::Idle;
        const char *update = u == Updater::Available ? "Instalar atualização"
                             : u == Updater::Ready   ? "Reiniciar o jogo"
                                                     : "Atualizar";
        const char *items[] = {"Modo Debug", "Configurações", update, "Sair"};
        constexpr int itemCount = 4;
        bool chosen = !asking && IsKeyPressed(KEY_ENTER);
        if (!asking)
            selected = (selected + IsKeyPressed(KEY_DOWN) - IsKeyPressed(KEY_UP) + itemCount) % itemCount;
        for (int i = 0; i < itemCount; i++) {
            float y = 368 + 64 * i;
            bool over = c.hover(94, y, 325, 54);
            if (over && (GetMouseDelta().x || GetMouseDelta().y || c.click))
                selected = i;
            chosen = chosen || (over && c.click);
            bool active = i == selected;
            if (active)
                DrawRectangleRec({94, y, 320, 54}, fill);
            bool news = i == 2 && (u == Updater::Available || u == Updater::Ready);
            DrawRectangleRec({94, y, 3, 54}, active || news ? accent : edge);
            c.label(items[i], 118, y + 11, 29, news ? accent : active ? paper : muted);
        }
        if (updater && u != Updater::Idle) {
            bool busy = u == Updater::Checking || u == Updater::Downloading;
            c.label(updater->message().c_str(), 440, 368 + 64 * 2 + 16, 19, busy || u == Updater::Failed ? muted : paper);
        }
        if (chosen) {
            draft = live;
            if (selected == 2 && updater) {
                if (u == Updater::Available)
                    updater->install();
                else if (u == Updater::Ready)
                    quit = restart = true;
                else
                    updater->check();
            } else {
                quit = selected == 3;
                if (!quit)
                    screen = selected ? Settings : Debug;
            }
        }
        c.label("BUILD 0.4", 95, 660, 16, faint);
    } else {
        constexpr float px = 90, py = 34, pw = 1100, ph = 652, left = 112, right = 650, col = 518;
        constexpr float inner = 24, row = col - 2 * inner;
        DrawRectangleRec({px, py, pw, ph}, BLACK);
        DrawTextEx(title, "CONFIGURAÇÕES", {px + 20, py + 9}, 31, 1, paper);
        bool leave = false;
        {
            bool over = c.hover(px + pw - 44, py + 6, 36, 34);
            Color x = over ? accent : muted;
            DrawLineEx({px + pw - 33, py + 16}, {px + pw - 19, py + 30}, 2, x);
            DrawLineEx({px + pw - 19, py + 16}, {px + pw - 33, py + 30}, 2, x);
            leave = over && c.click;
        }
        constexpr float bar = py + 88;
        if (!c.blocked && IsKeyPressed(KEY_TAB))
            tab = Tab((tab + (IsKeyDown(KEY_LEFT_SHIFT) ? TabCount - 1 : 1)) % TabCount);
        DrawRectangleRec({px, bar, pw, 1}, edge);
        float tx = px + 12;
        for (int i = 0; i < TabCount; i++) {
            float tw = c.width(tabs[i], 20) + 52;
            bool active = i == tab, over = c.hover(tx, bar - 38, tw, 38);
            DrawRectangleRec({tx, bar - 38, tw, active ? 39.f : 38.f}, active ? BLACK : fill);
            DrawRectangleRec({tx, bar - 38, 1, 38}, edge);
            DrawRectangleRec({tx + tw - 1, bar - 38, 1, 38}, edge);
            DrawRectangleRec({tx, bar - 38, tw, active ? 2.f : 1.f}, active ? accent : edge);
            c.centered(tabs[i], tx + tw / 2, bar - 29, 20, active || over ? paper : muted);
            if (over && c.click)
                tab = Tab(i);
            tx += tw + 4;
        }
        Options &o = draft;
        float a = left + inner, b = right + inner, y = bar + 32;
        auto select = [&](const char *name, const char *text, int &value, float x, float top, bool on = true) {
            Rectangle box = {x, top + 25, row, 32};
            if (c.dropdown(name, text, box, on)) {
                list = &value;
                listBox = box;
                c.click = false; // The click that opens the list must not choose an item.
            }
        };
        if (tab == General) {
            c.group("Câmera", left, y, col, 152);
            c.percent("Zoom inicial", a, y + 22, row, o.zoom, 55, 315);
            c.percent("Rapidez ao seguir o personagem", a, y + 84, row, o.cameraSpeed, 50, 200);
            c.group("Visibilidade", right, y, col, 152);
            c.percent("Tamanho da bolha", b, y + 22, row, o.bubble, 90, 180);
            c.percent("Luz das áreas já exploradas", b, y + 84, row, o.explored, 20, 90);
            y += 182;
            c.group("Interface", left, y, col, 92);
            c.percent("Tamanho das configurações", a, y + 22, row, o.menuScale, 70, 110);
            c.group("Jogo", right, y, col, 92);
            c.check("Pausar quando a janela perder o foco", b, y + 36, o.pauseAway);
            y += 122;
            c.group("Atualização", left, y, col, 76);
            c.check("Procurar atualização no GitHub ao abrir", a, y + 30, o.checkUpdates);
        } else if (tab == Video) {
            c.group("Tela", left, y, col, 252);
            const char *modes[] = {"Janela", "Sem bordas", "Tela cheia"};
            float x = a;
            for (int i : {2, 1, 0}) {
                c.radio(modes[i], x, y + 26, o.mode, i);
                x += 156;
            }
            select("Monitor", TextFormat("%d: %s", o.monitor + 1, GetMonitorName(o.monitor)), o.monitor, a,
                   y + 62);
            // Borderless always covers the monitor.
            select("Resolução", resolutionName(o.mode == 1 ? 0 : o.res), o.res, a, y + 130, o.mode != 1);
            c.check("Sempre abrir o jogo em tela cheia", a, y + 212, o.startFull);
            c.group("Imagem", right, y, col, 128);
            c.percent("Brilho", b, y + 22, row, o.brightness, 50, 150);
            c.check("Suavizar bordas, MSAA 4x (ao reiniciar)", b, y + 92, o.msaa);
            c.group("Desempenho", right, y + 158, col, 172);
            c.slider("Limite de FPS", b, y + 180, row, o.cap, 0, capCount - 1,
                     caps[o.cap] ? TextFormat("%d", caps[o.cap]) : "Livre", capCount);
            c.check("Sincronização vertical", b, y + 250, o.vsync);
            c.check("Reduzir a 30 FPS em segundo plano", b, y + 288, o.saveAway);
        } else if (tab == Controls) {
            c.group("Corrida", left, y, col, 76);
            c.radio("Segurar Shift", a, y + 30, o.sprintToggle, 0);
            c.radio("Alternar com Shift", a + 190, y + 30, o.sprintToggle, 1);
            c.group("Zoom", left, y + 106, col, 128);
            c.percent("Sensibilidade da roda do mouse", a, y + 128, row, o.zoomSpeed, 25, 300);
            c.check("Inverter a direção da roda", a, y + 198, o.zoomInvert);
            const char *keys[][2] = {{"W A S D", "Andar"},     {"Shift", "Correr"},    {"Mouse", "Olhar"},
                                     {"Botão direito", "Segurar: postura de combate"},
                                     {"C", "Agachar ou levantar"}, {"E", "Pegar (só o gesto)"},
                                     {"G", "Acenar"}, {"P", "Trocar personagem (teste)"},
                                     {"Roda", "Zoom"}, {"Esc", "Voltar ao menu"},
                                     {"F3", "Mostrar ou esconder o painel"}};
            c.group("Comandos", right, y, col, 434);
            for (int i = 0; i < 11; i++) {
                c.label(keys[i][0], b, y + 26 + i * 37, 19, paper);
                c.label(keys[i][1], b + 190, y + 26 + i * 37, 19, muted);
            }
        } else if (tab == Audio) {
            c.group("Volume", left, y, col, 276);
            c.percent("Ambiente", a, y + 22, row, o.ambient, 0, 100);
            c.percent("Personagem", a, y + 84, row, o.character, 0, 100);
            c.percent("Passos", a, y + 146, row, o.steps, 0, 100);
            c.percent("Música", a, y + 208, row, o.music, 0, 100);
            c.group("Aviso", right, y, col, 92);
            c.label("O jogo ainda não tem sons.", b, y + 24, 19, muted);
            c.label("Os volumes ficam salvos para quando tiver.", b, y + 50, 19, muted);
        } else {
            c.group("Mostrar na tela", left, y, col, 448);
            struct {
                const char *name;
                int &value;
            } items[] = {{"Painel ligado (tecla F3)", o.hudOn},
                         {"FPS, média e 1% baixo", o.showFps},
                         {"Tempo de quadro", o.showFrame},
                         {"Personagem: posição, velocidade, estado", o.showPlayer},
                         {"Mundo: chunk, tile, objetos, câmera", o.showWorld},
                         {"Render: tela, VSync, OpenGL, versão", o.showRender},
                         {"Uso da CPU, clock e temperatura", o.showCpu},
                         {"Uso de cada núcleo", o.showCores},
                         {"Uso da GPU, temperatura e energia", o.showGpu},
                         {"VRAM", o.showVram},
                         {"RAM usada pelo jogo", o.showRam},
                         {"RAM do computador", o.showSysRam},
                         {"Nome da CPU e da GPU", o.showNames}};
            for (int i = 0; i < 13; i++)
                c.check(items[i].name, a, y + 26 + 32 * i, items[i].value);
            c.group("Painel", right, y, col, 252);
            c.percent("Tamanho", b, y + 22, row, o.hudScale, 75, 200);
            c.percent("Opacidade do fundo", b, y + 84, row, o.hudOpacity, 0, 100);
            c.label("Posição", b, y + 148, 19, muted);
            const char *corners[] = {"Superior esquerda", "Superior direita", "Inferior esquerda",
                                     "Inferior direita"};
            for (int i = 0; i < 4; i++)
                c.radio(corners[i], b + i % 2 * 226, y + 180 + i / 2 * 36, o.corner, i);
        }
        constexpr float foot = py + ph - 46;
        DrawRectangleRec({px, foot - 12, pw, 1}, edge);
        if (c.button("Restaurar padrões da aba", px + 22, foot, 232))
            draft.reset(tab);
        bool dirty = !(draft == live);
        if (c.button("OK", px + pw - 422, foot, 126, true, true)) {
            changed = dirty && commit(live);
            screen = Home;
        }
        if (c.button("Cancelar", px + pw - 285, foot, 126))
            leave = true;
        if (c.button("Aplicar", px + pw - 148, foot, 126, dirty))
            changed = commit(live);
        DrawRectangleLinesEx({px, py, pw, ph}, 1, edge);
        if (list) {
            c.blocked = asking;
            int options[sizeCount], count = 0;
            if (list == &draft.monitor)
                for (int i = 0; i < std::min(sizeCount, GetMonitorCount()); i++)
                    options[count++] = i;
            else // Only sizes that fit the chosen monitor.
                for (int i = 0; i < sizeCount; i++)
                    if (sizes[i][0] <= GetMonitorWidth(draft.monitor) &&
                        sizes[i][1] <= GetMonitorHeight(draft.monitor))
                        options[count++] = i;
            Rectangle area = {listBox.x, listBox.y + listBox.height, listBox.width, count * 30.f};
            DrawRectangleRec(area, {10, 10, 10, 255});
            for (int i = 0; i < count; i++) {
                float top = area.y + i * 30;
                bool over = c.hover(area.x, top, area.width, 30), active = options[i] == *list;
                if (over)
                    DrawRectangleRec({area.x, top, area.width, 30}, accent);
                const char *text = list == &draft.monitor
                                       ? TextFormat("%d: %s", options[i] + 1, GetMonitorName(options[i]))
                                       : resolutionName(options[i]);
                c.label(text, area.x + 12, top + 5, 19, over ? BLACK : active ? accent : paper);
                if (over && c.click)
                    *list = options[i];
            }
            DrawRectangleLinesEx(area, 1, accent);
            if (c.click || esc)
                list = nullptr;
            // The monitor may have changed to a smaller one.
            if (sizes[draft.res][0] > GetMonitorWidth(draft.monitor) ||
                sizes[draft.res][1] > GetMonitorHeight(draft.monitor))
                draft.res = 0;
        } else if (leave || (esc && !asking))
            screen = Home;
    }
    if (asking) {
        c.blocked = false;
        DrawRectangle(-4000, -4000, 9280, 8720, {0, 0, 0, 190});
        DrawRectangleRec({390, 270, 500, 180}, BLACK);
        DrawRectangleLinesEx({390, 270, 500, 180}, 1, accent);
        c.centered("Manter esta configuração de tela?", 640, 296, 24, paper);
        int rest = std::max(0, int(ceil(deadline - GetTime())));
        c.centered(TextFormat("Voltando à anterior em %d s", rest), 640, 336, 19, muted);
        if (c.button("Manter", 440, 388, 190, true, true)) {
            live.save();
            deadline = 0;
        } else if (c.button("Reverter", 650, 388, 190) || esc || !rest) {
            live = draft = before;
            deadline = 0;
            changed = true;
        }
    }
    EndMode2D();
    return changed;
}
