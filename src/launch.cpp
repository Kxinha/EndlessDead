#include "launch.h"
#include "scene.h"
#include "simulation.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>

static const char help[] = R"(EndlessDead, opções de teste:
  --cena NOME          assets/NOME.txt ou o caminho de um arquivo de cena
  --pos X,Z            começa nesta posição, em metros
  --olhar GRAUS        0 baixo, 90 direita, 180 cima, 270 esquerda
  --personagem NOME    um dos nomes de assets/personagens.txt
  --atributo NOME=N    altura, andar, lado, correr ou mancar do personagem, em metros e m/s (repetível)
  --rolar N            desce N unidades numa aba de configurações que rola
  --procurar TEXTO     já escrito na busca dos dois painéis do topo
  --zoom N             zoom em %, de 55 a 315
  --opcao CHAVE=VALOR  muda uma opção do settings.ini só nesta execução (repetível)
  --trajeto T          arquivo ou texto, como "1.5s sd 200; 60 - 90"
  --gravar ARQUIVO     grava o que você jogar, para repetir com --trajeto
  --foto ARQUIVO.png   roda o trajeto, salva a imagem e fecha
  --fotos N            junta N momentos do trajeto na mesma imagem
  --tamanho LxA        tamanho da foto, padrão 1280x720
  --tela NOME          jogo, paineis, inventario, saude, habilidades, inicio, mapas, geral, hud, video, controles, som ou debug
  --rato T             com --tela paineis, inventario, saude ou habilidades, mouse da foto: "0.2s 300,200; 0.3s 700,300 esq"
                       palavras: esq, dir, ctrl, shift, roda+, roda-
  --ferir LUGAR=N      ferimento de 0 a 1, como "Fêmur esquerdo=0.8" (repetível). Nomes em src/health.cpp
  --efeito NOME=N      barra de status em N%, como "Fome=30" (repetível). Nomes em src/condition.h
  --temperatura NOME=N temperatura de uma região em °C, como "Mão direita=30" (repetível). Nomes em src/regions.h
  --habilidade NOME=N  nível de 0 a 10, com fração, como "Carpintaria=3.5" (repetível). Nomes em src/skills.h
  --simular            sem janela: roda o trajeto e escreve o que aconteceu
  --semente N          com --simular, anda ao acaso. A mesma semente repete tudo
  --tempo S            duração do passeio ao acaso, padrão 60
  --dev PASTA          pasta do projeto: recarrega cena, shaders e look.def ao salvar
)";
void Launch::fail(const std::string &why) {
    if (stop)
        return;
    fprintf(stderr, "%s\nUse --ajuda para ver as opções.\n", why.c_str());
    stop = true;
    code = 2;
}
Launch::Launch(int count, char **args) {
    active = count > 1;
    for (int i = 1; i < count && !stop; i++) {
        std::string name = args[i];
        if (name == "--ajuda" || name == "--help") {
            fputs(help, stdout);
            stop = true;
            return;
        }
        if (name == "--simular") {
            headless = true;
            continue;
        }
        if (i + 1 >= count) {
            fail("Opção desconhecida ou sem valor: " + name);
            return;
        }
        std::string value = args[++i];
        float *none = nullptr;
        // Paths are relative to where the command runs. The game later moves to its own folder.
        auto path = [&] { return std::filesystem::absolute(value).string(); };
        auto numbers = [&](const char *format, auto *a, auto *b) {
            char extra;
            int want = b ? 2 : 1;
            if (sscanf(value.c_str(), (std::string(format) + "%c").c_str(), a, b ? (void *)b : &extra, &extra) != want)
                fail("Valor inválido em " + name + ": " + value);
        };
        if (name == "--cena") {
            sceneFile = std::filesystem::is_regular_file(value) ? path() : "assets/" + value + ".txt";
        } else if (name == "--dev") {
            dev = path();
            if (!std::filesystem::is_directory(dev + "/src/shaders"))
                fail("--dev precisa da pasta do projeto: " + value);
        } else if (name == "--semente") {
            unsigned *single = nullptr;
            numbers("%u", &seed, single);
            seeded = true;
        } else if (name == "--tempo") {
            numbers("%f", &seconds, none);
            if (!stop && !(seconds > 0 && seconds < 1e6f))
                fail("Tempo inválido");
        } else if (name == "--pos") {
            numbers("%f,%f", &x, &z);
            placed = true;
        } else if (name == "--olhar") {
            numbers("%f", &aim, none);
            aimed = true;
        } else if (name == "--atributo") {
            size_t at = value.find('=');
            float number = 0;
            bool known = false;
            if (at != std::string::npos && sscanf(value.c_str() + at + 1, "%f", &number) == 1)
                for (auto &f : statFields)
                    if (value.substr(0, at) == f.name && number >= f.low && number <= f.high) {
                        changes.push_back({f.value, number});
                        known = true;
                    }
            if (!known)
                fail("Atributo desconhecido ou fora do limite: " + value);
        } else if (name == "--personagem") {
            character.name = value;
        } else if (name == "--procurar") {
            search = value;
        } else if (name == "--rolar") {
            numbers("%f", &scroll, none);
        } else if (name == "--zoom") {
            numbers("%f", &zoom, none);
            zoomed = true;
        } else if (name == "--tamanho") {
            numbers("%dx%d", &width, &height);
            if (!stop && (width < 64 || height < 64 || width > 4096 || height > 4096))
                fail("Tamanho fora de 64 a 4096");
        } else if (name == "--fotos") {
            int *single = nullptr;
            numbers("%d", &photos, single);
            if (!stop && (photos < 1 || photos > 64))
                fail("--fotos aceita de 1 a 64");
        } else if (name == "--foto")
            photo = path();
        else if (name == "--gravar")
            record = path();
        else if (name == "--tela")
            screen = value;
        else if (name == "--rato") {
            std::string error = pointer.parse(value);
            if (!error.empty())
                fail(error);
        } else if (name == "--ferir") {
            const size_t at = value.find('=');
            Layer layer;
            int place;
            float severity = 0;
            if (at == std::string::npos || !findPlace(value.substr(0, at).c_str(), layer, place) ||
                sscanf(value.c_str() + at + 1, "%f", &severity) != 1 || !(severity > 0 && severity <= 1))
                fail("Ferimento inválido: " + value);
            else
                health.hurt(layer, place, severity);
        } else if (name == "--efeito") {
            const size_t at = value.find('=');
            const int found = at == std::string::npos ? -1 : findNeed(value.substr(0, at).c_str());
            float level = 0;
            if (found < 0 || sscanf(value.c_str() + at + 1, "%f", &level) != 1 || !(level >= 0 && level <= 100))
                fail("Efeito inválido: " + value);
            else
                condition.level[found] = level;
        } else if (name == "--temperatura") {
            const size_t at = value.find('=');
            const int found = at == std::string::npos ? -1 : findRegion(value.substr(0, at).c_str());
            float degrees = 0;
            if (found < 0 || sscanf(value.c_str() + at + 1, "%f", &degrees) != 1 || !(degrees >= Condition::coldest && degrees <= Condition::hottest))
                fail("Temperatura inválida: " + value);
            else
                condition.celsius[found] = degrees;
        } else if (name == "--habilidade") {
            const size_t at = value.find('=');
            const int found = at == std::string::npos ? -1 : findSkill(value.substr(0, at).c_str());
            float level = 0;
            if (found < 0 || sscanf(value.c_str() + at + 1, "%f", &level) != 1 || !(level >= 0 && level <= Skills::levels))
                fail("Habilidade inválida: " + value);
            else {
                skills.level[found] = uint8_t(level);
                skills.xp[found] = skills.full(found) ? 0 : roundf((level - int(level)) * Skills::needed(found, int(level)));
            }
        } else if (name == "--opcao")
            settings.push_back(value);
        else if (name == "--trajeto") {
            std::string text;
            if (!readText(value, text))
                text = value;
            std::string error = route.parse(text);
            if (!error.empty())
                fail(error);
            if (route.placed && !placed) {
                x = route.x, z = route.z, aim = route.aim;
                placed = true;
            }
            routed = true;
        } else
            fail("Opção desconhecida: " + name);
    }
    const char *screens[] = {"jogo", "paineis", "inventario", "saude", "habilidades", "inicio", "mapas", "geral", "hud", "video", "controles", "som", "debug"};
    bool known = false;
    for (auto name : screens)
        known = known || screen == name;
    if (!known)
        fail("Tela desconhecida: " + screen);
}
void Launch::applySettings(Options &options) {
    for (auto &pair : settings) {
        size_t at = pair.find('=');
        if (at == std::string::npos || !options.set(pair.substr(0, at).c_str(), atoi(pair.c_str() + at + 1)))
            return fail("Opção do settings.ini desconhecida: " + pair);
    }
}
void Launch::loadScene() {
    if (!dev.empty())
        assets = dev + "/assets";
    std::string list;
    std::vector<Character> all;
    std::string wrong = readText(assets + "/personagens.txt", list) ? readCharacters(list, all) : "não abriu";
    bool found = false;
    for (auto &c : all)
        if (c.name == character.name) {
            character = c;
            found = true;
        }
    if (!found && (active || !wrong.empty())) {
        wrong = "personagens.txt: " + (wrong.empty() ? "não tem " + character.name : wrong);
        if (character.name != "padrao")
            return fail(wrong);
        fprintf(stderr, "%s\n", wrong.c_str());
    }
    for (auto &c : changes)
        character.stats.*c.first = c.second;
    character.stats = resolve(character.stats, {});
    bool chosen = !sceneFile.empty();
    if (!chosen)
        sceneFile = dev.empty() ? "assets/debug.txt" : dev + "/assets/debug.txt";
    World probe;
    Start entry;
    std::string error = readText(sceneFile, scene) ? readScene(scene, probe, entry) : "não abriu";
    if (error.empty())
        return;
    if (chosen || headless || !photo.empty())
        return fail(sceneFile + ": " + error);
    // A player with a damaged file still gets a room.
    fprintf(stderr, "%s: %s\n", sceneFile.c_str(), error.c_str());
    scene = "sala -1000 -800 1000 800\ninicio -350 0 90\nmovel coluna -50 -50\n";
}
int Launch::simulate() {
    Simulation game;
    game.player.stats = character.stats;
    Start entry;
    readScene(scene, game.world, entry);
    if (placed)
        entry = {x, z, aim};
    else if (aimed)
        entry.aim = aim;
    game.start(entry.x, entry.z, entry.aim);
    if (seeded)
        route = Route::random(seed, int(seconds * 120));
    else if (!routed)
        route.legs.push_back({int(seconds * 120), {0, 0, entry.aim, false}});
    auto &p = game.player;
    int total = route.steps(), now = 0;
    float walked = 0, top = 0;
    auto log = [&](const char *note) {
        float facing = p.angle * 180 / pi;
        printf("passo %d  t %.2f  x %.3f  z %.3f  vel %.2f  olhar %.0f  pes %s%s%s\n", now, now * dt, p.x, p.z,
               p.speed, facing < 0 ? facing + 360 : facing, p.feet[1].planted ? "e" : "-",
               p.feet[0].planted ? "d" : "-", note);
    };
    log("");
    Command c;
    while (route.next(c)) {
        float oldX = p.x, oldZ = p.z;
        int level = game.world.level;
        game.step(c);
        now++;
        if (level == game.world.level)
            walked += hypotf(p.x - oldX, p.z - oldZ);
        top = std::max(top, p.speed);
        std::string error = game.check();
        if (!error.empty()) {
            log(("  ERRO: " + error).c_str());
            return 1;
        }
        if (now % 60 == 0 || now == total)
            log("");
    }
    printf("fim  andou %.2f m  velocidade maxima %.2f m/s  objetos %zu  sem erros\n", walked, top,
           game.world.countObjects());
    return 0;
}
