#include "cast.h"
#include "route.h"
#include <algorithm>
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
        else if (word == "person") {
            std::string group;
            if (!(in >> group >> list.back().title) || (group != "male" && group != "female"))
                return fail("use person male NAME or person female NAME");
            list.back().group = group == "male" ? Character::Man : Character::Woman;
        } else if (word == "undead") {
            list.back().group = Character::Undead;
        } else if (word == "voice") {
            std::string name;
            Character &c = list.back();
            if (!(in >> name) || !findVoice(name, c.group == Character::Undead, c.voice))
                return fail("no such voice in scripts/sons.txt: " + name);
            if (float speed; in >> speed) {
                if (speed < .7f || speed > 1.4f)
                    return fail("the speed of a voice goes from 0.7 to 1.4");
                c.voice.pitch = speed;
            }
        } else if (word == "color") {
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
std::vector<Voice> undeadVoices(const std::vector<Character> &all) {
    std::vector<Voice> voices;
    for (const Character &c : all)
        if (c.group == Character::Undead)
            voices.push_back(c.voice);
    return voices;
}
std::string Cast::open(const std::string &where) {
    folder = where;
    shared = {};
    std::string text, error = readText(folder + "/characters.txt", text) ? readCharacters(text, characters) : "could not open file";
    if (characters.empty())
        characters.push_back({"default", ""});
    undead = undeadVoices(characters);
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
    for (const auto &t : who.colors)
        if (std::none_of(body->tints.begin(), body->tints.end(), [&](const Tint &part) { return part.name == t.name; }))
            return who.name + ": model has no part named " + t.name;
    avatar.wear(*body, &shared);
    for (const auto &t : who.colors)
        avatar.paint(t.name, t.color);
    return {};
}
void Cast::close() {
    for (auto &b : bodies)
        if (b.second)
            b.second->close();
    bodies.clear();
}
