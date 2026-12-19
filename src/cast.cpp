#include "cast.h"
#include "route.h"
#include <sstream>

std::string readCharacters(const std::string &text, std::vector<Character> &out) {
    std::vector<Character> list;
    std::istringstream lines(text);
    std::string line;
    for (int number = 1; std::getline(lines, line); number++) {
        auto fail = [&](const std::string &why) { return "linha " + std::to_string(number) + ": " + why; };
        std::istringstream in(line.substr(0, line.find('#')));
        std::string word, extra;
        if (!(in >> word))
            continue;
        if (word == "personagem") {
            Character c;
            if (!(in >> c.name))
                return fail("use personagem NOME [ARQUIVO.glb]");
            in >> c.file;
            if (c.file.find_first_of("/\\") != std::string::npos)
                return fail("o modelo precisa ficar em assets/");
            for (auto &other : list)
                if (other.name == c.name)
                    return fail("personagem repetido: " + c.name);
            list.push_back(c);
        } else if (list.empty())
            return fail("comece com personagem NOME");
        else if (word == "cor") {
            Tint t;
            int r, g, b;
            if (!(in >> t.name >> r >> g >> b) || std::min({r, g, b}) < 0 || std::max({r, g, b}) > 255)
                return fail("use cor PARTE R G B, de 0 a 255");
            t.color = {(unsigned char)r, (unsigned char)g, (unsigned char)b, 255};
            list.back().colors.push_back(t);
        } else {
            float value;
            bool known = false;
            if (in >> value)
                for (auto &f : statFields)
                    if (word == f.name && value >= f.low && value <= f.high) {
                        list.back().stats.*f.value = value;
                        known = true;
                    }
            if (!known)
                return fail("atributo desconhecido ou fora do limite: " + word);
        }
        in.clear();
        if (in >> extra)
            return fail("sobrou '" + extra + "'");
    }
    if (list.empty())
        return "nenhum personagem";
    out = std::move(list);
    return {};
}
std::string Cast::open(const std::string &where) {
    folder = where;
    shared = {};
    std::string text, error = readText(folder + "/personagens.txt", text) ? readCharacters(text, characters) : "não abriu";
    if (characters.empty())
        characters.push_back({"padrao", "", {}, {}});
    if (!error.empty())
        return "personagens.txt: " + error;
    error = shared.loadClips(folder + "/animacoes.glb");
    return error.empty() ? error : "animacoes.glb: " + error;
}
const Character *Cast::find(const std::string &name) const {
    for (auto &c : characters)
        if (c.name == name)
            return &c;
    return nullptr;
}
std::string Cast::dress(Avatar &avatar, const Character &who) {
    auto &body = bodies[who.file];
    if (!body) {
        auto fresh = std::make_unique<Body>();
        std::string error = who.file.empty() ? "" : fresh->load(folder + "/" + who.file);
        if (!error.empty()) {
            fresh->close();
            return who.file + ": " + error;
        }
        fresh->init();
        body = std::move(fresh);
    }
    avatar.wear(*body, &shared);
    std::string error;
    for (auto &t : who.colors)
        if (!avatar.paint(t.name, t.color))
            error = who.name + ": o modelo não tem a parte " + t.name;
    return error;
}
void Cast::close() {
    for (auto &b : bodies)
        if (b.second)
            b.second->close();
    bodies.clear();
}
