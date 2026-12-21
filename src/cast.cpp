#include "cast.h"
#include "route.h"
#include <sstream>

std::string readCharacters(const std::string &text, std::vector<Character> &out) {
    std::vector<Character> list;
    std::istringstream lines(text);
    std::string line;
    for (int number = 1; std::getline(lines, line); number++) {
        auto fail = [&](const std::string &why) { return "line " + std::to_string(number) + ": " + why; };
        std::istringstream in(line.substr(0, line.find('#')));
        std::string word, extra;
        if (!(in >> word))
            continue;
        if (word == "character") {
            Character c;
            if (!(in >> c.name))
                return fail("use character NAME [FILE.glb]");
            in >> c.file;
            if (c.file.find_first_of("/\\") != std::string::npos)
                return fail("model must be in assets/");
            for (auto &other : list)
                if (other.name == c.name)
                    return fail("duplicate character: " + c.name);
            list.push_back(c);
        } else if (list.empty())
            return fail("start with character NAME");
        else if (word == "color") {
            Tint t;
            int r, g, b;
            if (!(in >> t.name >> r >> g >> b) || std::min({r, g, b}) < 0 || std::max({r, g, b}) > 255)
                return fail("use color PART R G B, from 0 to 255");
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
                return fail("unknown or out-of-range stat: " + word);
        }
        in.clear();
        if (in >> extra)
            return fail("unexpected '" + extra + "'");
    }
    if (list.empty())
        return "no characters";
    out = std::move(list);
    return {};
}
std::string Cast::open(const std::string &where) {
    folder = where;
    shared = {};
    std::string text, error = readText(folder + "/characters.txt", text) ? readCharacters(text, characters) : "could not open file";
    if (characters.empty())
        characters.push_back({"default", "", {}, {}});
    if (!error.empty())
        return "characters.txt: " + error;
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
            error = who.name + ": model has no part named " + t.name;
    return error;
}
void Cast::close() {
    for (auto &b : bodies)
        if (b.second)
            b.second->close();
    bodies.clear();
}
