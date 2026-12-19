#include "launch.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>

static const char help[] = R"(EndlessDead, opções de teste:
  --pos X,Z            começa nesta posição, em metros
  --olhar GRAUS        0 baixo, 90 direita, 180 cima, 270 esquerda
  --zoom N             zoom em %, de 55 a 315
  --opcao CHAVE=VALOR  muda uma opção do settings.ini só nesta execução (repetível)
  --trajeto T          arquivo ou texto, como "1.5s sd 200; 60 - 90"
  --gravar ARQUIVO     grava o que você jogar, para repetir com --trajeto
  --foto ARQUIVO.png   roda o trajeto, salva a imagem e fecha
  --fotos N            junta N momentos do trajeto na mesma imagem
  --tamanho LxA        tamanho da foto, padrão 1280x720
  --tela NOME          jogo, inicio, geral, video, controles, som ou debug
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
        if (i + 1 >= count) {
            fail("Opção desconhecida ou sem valor: " + name);
            return;
        }
        std::string value = args[++i];
        // Paths are relative to where the command runs. The game later moves to its own folder.
        auto path = [&] { return std::filesystem::absolute(value).string(); };
        auto numbers = [&](const char *format, auto *a, auto *b) {
            char extra;
            int want = b ? 2 : 1;
            if (sscanf(value.c_str(), (std::string(format) + "%c").c_str(), a, b ? (void *)b : &extra, &extra) != want)
                fail("Valor inválido em " + name + ": " + value);
        };
        float *none = nullptr;
        if (name == "--pos") {
            numbers("%f,%f", &x, &z);
            placed = true;
        } else if (name == "--olhar")
            numbers("%f", &aim, none);
        else if (name == "--zoom") {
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
        else if (name == "--opcao")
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
    const char *screens[] = {"jogo", "inicio", "geral", "video", "controles", "som", "debug"};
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
