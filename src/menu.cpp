#include "menu.h"
#include "canvas.h"
#include "condition.h"
#include "healthpage.h"
#include "itemui.h"
#include <algorithm>
#include <cmath>
namespace {
const char *tabs[] = {"Geral", "HUD", "Vídeo", "Controles", "Som", "Debug"};
const char *resolutionName(int i) { return i ? TextFormat("%d x %d", sizes[i][0], sizes[i][1]) : "Automática"; }

// Any colour: saturation and brightness in the square, hue in the strip, and some ready ones.
void colorPicker(Canvas &c, int &hue, int &sat, int &value, float x, float y, float w) {
    constexpr float tall = 190, strip = 22;
    const float hueY = y + tall + 16, readyY = hueY + strip + 18;
    const Color pure = ColorFromHSV(hue, 1, 1);
    DrawRectangleGradientH(int(x), int(y), int(w), int(tall), WHITE, pure);
    DrawRectangleGradientV(int(x), int(y), int(w), int(tall), BLANK, Fade(BLACK, 1 - accentDark * .01f));
    for (int i = 0; i < 6; i++) {
        const int from = int(x + w * i / 6), to = int(x + w * (i + 1) / 6);
        DrawRectangleGradientH(from, int(hueY), to - from, int(strip), ColorFromHSV(i * 60, 1, 1), ColorFromHSV((i + 1) % 6 * 60, 1, 1));
    }
    if (c.click && c.hover(x, y, w, tall))
        c.drag = &sat;
    if (c.click && c.hover(x, hueY, w, strip))
        c.drag = &hue;
    if (c.drag == &sat) {
        sat = std::clamp(int(roundf((c.mouse.x - x) / w * 100)), 0, 100);
        value = std::clamp(int(roundf(100 - (c.mouse.y - y) / tall * (100 - accentDark))), accentDark, 100);
    } else if (c.drag == &hue)
        hue = std::clamp(int((c.mouse.x - x) / w * 360), 0, 359);
    const Vector2 at{x + w * sat * .01f, y + tall * (100 - value) / (100 - accentDark)};
    DrawCircleV(at, 9, BLACK);
    DrawCircleV(at, 7.5f, WHITE);
    DrawCircleV(at, 5.5f, ColorFromHSV(hue, sat * .01f, value * .01f));
    const float hueX = x + w * hue / 360;
    DrawRectangleRec({hueX - 4, hueY - 4, 8, strip + 8}, BLACK);
    DrawRectangleRec({hueX - 2.5f, hueY - 2.5f, 5, strip + 5}, WHITE);
    constexpr int ready[][3] = {{17, 72, 96}, {0, 78, 92}, {45, 80, 96}, {95, 62, 82}, {165, 70, 82}, {195, 72, 94}, {218, 68, 98}, {268, 58, 98}, {325, 60, 96}, {0, 0, 92}};
    constexpr int count = sizeof ready / sizeof *ready;
    for (int i = 0; i < count; i++) {
        const int *hsv = ready[i];
        const Rectangle r{x + i * (w - 32) / (count - 1), readyY, 32, 32};
        const bool over = c.hover(r.x, r.y, r.width, r.height);
        DrawRectangleRec(r, ColorFromHSV(hsv[0], hsv[1] * .01f, hsv[2] * .01f));
        if (over || (hue == hsv[0] && sat == hsv[1] && value == hsv[2]))
            DrawRectangleLinesEx({r.x - 4, r.y - 4, 40, 40}, 1.5f, over ? WHITE : paper);
        if (over && c.click)
            hue = hsv[0], sat = hsv[1], value = hsv[2];
    }
    const Color now = ColorFromHSV(hue, sat * .01f, value * .01f);
    DrawRectangleRec({x, readyY + 54, 64, 28}, now);
    c.label(TextFormat("#%02X%02X%02X", now.r, now.g, now.b), x + 78, readyY + 59, 19, paper);
}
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
    if (screen != Settings || tab != Controls)
        binding = false;
    bool asking = deadline > 0, esc = IsKeyPressed(KEY_ESCAPE) && !binding, changed = false;
    if (!IsMouseButtonDown(0))
        drag = nullptr;
    Canvas c{ui, GetScreenToWorld2D(GetMousePosition(), camera), IsMouseButtonPressed(0),
             asking || list, drag, 1, accentOf(screen == Settings ? draft : live)}; // Previews while choosing.
    BeginMode2D(camera);
    if (screen == Home || screen == Maps) {
        DrawTextEx(title, "ENDLESS", {87, 205}, 112, -3, paper);
        float split = 87 + MeasureTextEx(title, "ENDLESS", 112, -3).x;
        DrawTextEx(title, "DEAD", {split, 205}, 112, -3, c.accent);
        // The update item changes with the updater: check, install, then restart.
        Updater::State u = updater ? updater->state() : Updater::Idle;
        const char *update = u == Updater::Available ? "Instalar atualização"
                             : u == Updater::Ready   ? "Reiniciar o jogo"
                                                     : "Atualizar";
        const bool maps = screen == Maps;
        const char *home[] = {"Jogar", "Configurações", update, "Sair"};
        const char *places[] = {"Empty Tiles", "Casa", "Voltar"};
        const char **items = maps ? places : home;
        const int itemCount = maps ? 3 : 4;
        if (maps) {
            c.label("ESCOLHA O MAPA", 95, 322, 19, c.accent);
            c.label("Sala de testes com itens e armário.", 440, 384, 20, muted);
            c.label("Casa com quintal e porão. Use E nas portas e na escada.", 440, 448, 20, muted);
            c.label(mapError.c_str(), 95, 584, 19, c.accent);
        }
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
            bool news = !maps && i == 2 && (u == Updater::Available || u == Updater::Ready);
            DrawRectangleRec({94, y, 3, 54}, active || news ? c.accent : edge);
            c.label(items[i], 118, y + 11, 29, news ? c.accent : active ? paper : muted);
        }
        if (!maps && updater && u != Updater::Idle) {
            bool busy = u == Updater::Checking || u == Updater::Downloading;
            c.label(updater->message().c_str(), 440, 368 + 64 * 2 + 16, 19, busy || u == Updater::Failed ? muted : paper);
        }
        if (maps && (esc || chosen)) {
            if (esc || selected == 2)
                screen = Home;
            else {
                house = selected == 1;
                screen = Debug;
            }
            selected = 0;
            mapError.clear();
        } else if (chosen) {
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
                    screen = selected ? Settings : Maps;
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
            Color x = over ? c.accent : muted;
            DrawLineEx({px + pw - 33, py + 16}, {px + pw - 19, py + 30}, 2, x);
            DrawLineEx({px + pw - 19, py + 16}, {px + pw - 33, py + 30}, 2, x);
            leave = over && c.click;
        }
        constexpr float bar = py + 88;
        if (!c.blocked && !binding && IsKeyPressed(KEY_TAB))
            tab = Tab((tab + (IsKeyDown(KEY_LEFT_SHIFT) ? TabCount - 1 : 1)) % TabCount);
        DrawRectangleRec({px, bar, pw, 1}, edge);
        float tx = px + 12;
        for (int i = 0; i < TabCount; i++) {
            float tw = c.width(tabs[i], 20) + 52;
            bool active = i == tab, over = c.hover(tx, bar - 38, tw, 38);
            DrawRectangleRec({tx, bar - 38, tw, active ? 39.f : 38.f}, active ? BLACK : fill);
            DrawRectangleRec({tx, bar - 38, 1, 38}, edge);
            DrawRectangleRec({tx + tw - 1, bar - 38, 1, 38}, edge);
            DrawRectangleRec({tx, bar - 38, tw, active ? 2.f : 1.f}, active ? c.accent : edge);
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
            c.group("Câmera", left, y, col, 190);
            c.percent("Zoom inicial", a, y + 22, row, o.zoom, 55, 315);
            c.percent("Rapidez ao seguir o personagem", a, y + 84, row, o.cameraSpeed, 50, 200);
            c.group("Visibilidade", right, y, col, 190);
            c.percent("Tamanho da bolha", b, y + 22, row, o.bubble, 90, 180);
            c.percent("Luz das áreas já exploradas", b, y + 84, row, o.explored, 20, 90);
            c.check("Animar paredes que abaixam", b, y + 150, o.wallSlide);
            y += 220;
            c.group("Interface", left, y, col, 92);
            c.percent("Tamanho das configurações", a, y + 22, row, o.menuScale, 70, 110);
            c.group("Jogo", right, y, col, 92);
            c.check("Pausar quando a janela perder o foco", b, y + 36, o.pauseAway);
            c.group("Atualização", left, y + 122, col, 76);
            c.check("Procurar atualização no GitHub ao abrir", a, y + 152, o.checkUpdates);
        } else if (tab == Interface) {
            // Taller than the window: the wheel scrolls it, and what is out of sight takes no clicks.
            const Rectangle view{px + 1, bar + 1, pw - 2, py + ph - 59 - bar - 1};
            const float most = std::max(0.f, 1180 - view.height);
            const bool inView = CheckCollisionPointRec(c.mouse, view), wasBlocked = c.blocked;
            if (inView && !c.blocked)
                hudScroll -= GetMouseWheelMove() * 60;
            hudScroll = std::clamp(hudScroll, 0.f, most);
            y -= hudScroll;
            const Vector2 corner = GetWorldToScreen2D({view.x, view.y}, camera),
                          far = GetWorldToScreen2D({view.x + view.width, view.y + view.height}, camera);
            BeginScissorMode(int(corner.x), int(corner.y), int(far.x - corner.x), int(far.y - corner.y));
            c.blocked = c.blocked || !inView;
            c.wheel = false;
            c.group("Cor do tema", left, y, col, 384);
            colorPicker(c, o.accentHue, o.accentSat, o.accentValue, a, y + 28, row);
            c.group("Tamanho da HUD no jogo", right, y, col, 76);
            int size = o.hudSize;
            for (int i = 0; i < 3; i++)
                c.radio(hudNames[i], b + i * 156, y + 30, size, i);
            if (size != o.hudSize)
                o.resizeHud(size);
            c.group("Inventário", right, y + 384, col, 76);
            c.percent("Opacidade do fundo", b, y + 398, row, o.inventoryOpacity, 30, 100);
            // The three small windows over the game: shown or not, and the opacity of back and drawing.
            c.group("Janelinhas na tela", right, y + 106, col, 254);
            struct { const char *name, *front; int &shown, &back, &drawing; } small[] = {
                {"Miniatura do corpo", "Corpo", o.healthShown, o.healthBack, o.healthFront},
                {"Barras de status", "Barras", o.barsShown, o.barsBack, o.barsFront},
                {"Efeitos", "Ícones", o.moodsShown, o.moodsBack, o.moodsFront}};
            const float half = (row - 16) / 2;
            for (int i = 0; i < 3; i++) {
                const float top = y + 126 + i * 80;
                c.check(small[i].name, b, top, small[i].shown);
                c.percent("Fundo", b, top + 20, half, small[i].back, 0, 100);
                c.percent(small[i].front, b + half + 16, top + 20, half, small[i].drawing, 10, 100);
            }
            // One colour per status, used by its bar and by its effect square.
            const float top = y + 490;
            c.group("Cores dos status (barra e efeito)", left, top, right + col - left, 440);
            for (int i = 0; i < need::Count; i++) {
                const Rectangle r{a - 6, top + 24 + i * 29, row + 12, 27};
                const bool over = c.hover(r.x, r.y, r.width, r.height), on = i == colorNeed;
                if (on || over)
                    DrawRectangleRec(r, on ? fill : Fade(WHITE, .05f));
                if (on)
                    DrawRectangleRec({r.x, r.y, 3, r.height}, c.accent);
                DrawRectangleRec({a + 4, r.y + 4, 40, 19}, needTint(i, o));
                c.label(needNames[i], a + 58, r.y + 3, 19, on || over ? paper : muted);
                if (o.needHue[i] >= 0)
                    c.label("alterada", a + row - 80, r.y + 5, 16, faint);
                if (over && c.click)
                    colorNeed = i;
            }
            const int k = colorNeed;
            c.label(needNames[k], b, top + 24, 19, paper);
            // Until it is touched, the status keeps the default colour, which the picker starts from.
            if (o.needHue[k] < 0 && c.click && c.hover(b, top + 56, row, 300)) {
                const Vector3 hsv = ColorToHSV(needTint(k, o));
                o.needHue[k] = int(hsv.x) % 360, o.needSat[k] = int(roundf(hsv.y * 100));
                o.needValue[k] = std::max(accentDark, int(roundf(hsv.z * 100)));
            }
            if (o.needHue[k] < 0) { // Shows the default colour without changing anything.
                const Vector3 hsv = ColorToHSV(needTint(k, o));
                int hue = int(hsv.x) % 360, sat = int(roundf(hsv.y * 100)), value = int(roundf(hsv.z * 100));
                colorPicker(c, hue, sat, value, b, top + 56, row);
            } else
                colorPicker(c, o.needHue[k], o.needSat[k], o.needValue[k], b, top + 56, row);
            if (c.button("Cor padrão", b + row - 140, top + 380, 140, o.needHue[k] >= 0))
                o.needHue[k] = -1;
            // Only the look of the bar at the bottom of the screen: the one of the inventory and the keys stay.
            const float quick = top + 470;
            c.group("Barra rápida na tela", left, quick, right + col - left, 160);
            for (int i = 0; i < 3; i++)
                c.radio(hudNames[i], a + i * 156, quick + 30, o.quickSize, i);
            c.check("Esconder atalhos vazios", a, quick + 76, o.quickEmpty);
            c.percent("Opacidade", b, quick + 14, row, o.quickOpacity, 10, 100);
            c.label("Mostrar os atalhos (clique para esconder):", b, quick + 76, 17, muted);
            for (int i = 0; i < 10; i++) {
                const Rectangle r{b + i * 38.f, quick + 104, 34, 34};
                const bool on = !(o.quickHidden >> i & 1), over = c.hover(r.x, r.y, r.width, r.height);
                DrawRectangleRec(r, on ? c.accent : fill);
                DrawRectangleLinesEx(r, 1, over ? paper : edge);
                c.centered(quickLabel(i), r.x + 17, r.y + 7, 18, on ? c.onAccent() : muted);
                if (over && c.click)
                    o.quickHidden ^= 1 << i;
            }
            EndScissorMode();
            c.blocked = wasBlocked;
            c.wheel = true;
            if (most > 0) { // Where the page is.
                const float h = view.height * view.height / (view.height + most);
                DrawRectangleRec({view.x + view.width - 6, view.y + hudScroll / most * (view.height - h), 4, h}, faint);
            }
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
            c.group("Teclas das janelas", left, y + 264, col, 196);
            int *const bound[] = {&o.keyQuick, &o.keyInventory, &o.keyHealth, &o.keySkills};
            constexpr const char *names[] = {"Painéis do topo", "Janela completa", "Saúde", "Habilidades"};
            bool asked = false;
            for (int i : {0, 1, 2, 3}) {
                float by = y + 282 + i * 38;
                c.label(names[i], a, by + 7, 19, muted);
                if (c.button(binding == i + 1 ? "Nova tecla, ou Esc" : keyName(*bound[i]), a + 160, by, 190, true, binding == i + 1))
                    binding = binding == i + 1 ? 0 : i + 1, asked = true;
            }
            if (!asked && binding) {
                int key = GetKeyPressed();
                if (key == KEY_ESCAPE || c.click)
                    binding = 0;
                else if (key && keyFree(key) && std::none_of(bound, bound + 4, [&](const int *b) { return b != bound[binding - 1] && *b == key; })) {
                    *bound[binding - 1] = key;
                    binding = 0;
                } else if (key)
                    taken = key;
            }
            if (!binding)
                taken = 0;
            if (taken)
                c.label(TextFormat("%s já tem uso.", keyName(taken)), a + 160, y + 434, 19, c.accent);
            const char *keys[][2] = {{"W A S D", "Andar"},     {"Shift", "Correr"},    {"Mouse", "Olhar"},
                                     {"Botão direito", "Segurar: postura de combate"},
                                     {"C", "Agachar ou levantar"}, {"E", "Portas, escada ou gesto de pegar"},
                                     {keyName(o.keyQuick), "Painéis do topo: inventário rápido"},
                                     {keyName(o.keyInventory), "Inventário completo"},
                                     {keyName(o.keyHealth), "Saúde: corpo, ferimentos e cura"},
                                     {keyName(o.keySkills), "Habilidades: níveis e XP"},
                                     {"1 a 9, 0", "Barra rápida: pegar ou guardar"},
                                     {"G", "Acenar"}, {"P", "Trocar personagem (teste)"},
                                     {"Roda", "Zoom"}, {"Esc", "Voltar ao menu"},
                                     {"F3", "Painel de desempenho"}};
            c.group("Comandos", right, y, col, 460);
            for (int i = 0; i < 16; i++) {
                c.label(keys[i][0], b, y + 18 + i * 28, 19, paper);
                c.label(keys[i][1], b + 190, y + 18 + i * 28, 19, muted);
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
                    DrawRectangleRec({area.x, top, area.width, 30}, c.accent);
                const char *text = list == &draft.monitor
                                       ? TextFormat("%d: %s", options[i] + 1, GetMonitorName(options[i]))
                                       : resolutionName(options[i]);
                c.label(text, area.x + 12, top + 5, 19, over ? c.onAccent() : active ? c.accent : paper);
                if (over && c.click)
                    *list = options[i];
            }
            DrawRectangleLinesEx(area, 1, c.accent);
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
        DrawRectangleLinesEx({390, 270, 500, 180}, 1, c.accent);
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
