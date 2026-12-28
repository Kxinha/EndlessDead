#include "route.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <sstream>

std::string Route::parse(const std::string &text) {
    std::string clean = text;
    for (char &c : clean)
        if (c == ';')
            c = '\n';
    int total = steps();
    std::istringstream lines(clean);
    std::string line;
    for (int number = 1; std::getline(lines, line); number++) {
        auto fail = [&](const std::string &why) { return "route, line " + std::to_string(number) + ": " + why; };
        std::istringstream in(line.substr(0, line.find('#')));
        std::string first, keys, last;
        if (!(in >> first))
            continue;
        if (first == "start") {
            if (!(in >> x >> z >> aim) || in >> last)
                return fail("use start X Z AIM");
            placed = true;
            continue;
        }
        char *end = nullptr;
        double time = strtod(first.c_str(), &end);
        std::string unit = end;
        Leg item{};
        if (end == first.c_str() || (!unit.empty() && unit != "s") || !(time > 0) || time > 1e6)
            return fail("invalid duration '" + first + "'");
        item.steps = int(std::lround(unit == "s" ? time * 120 : time));
        char at = 0;
        if (!(in >> keys >> item.command.aim) ||
            (in.peek() == '@' && (!(in >> at >> item.command.reach) || !(item.command.reach > 0))))
            return fail("use TIME KEYS AIM[@METERS] [run] [sprint] [guard] [crouch] [wave] [use]");
        if (keys != "-")
            for (char key : keys) {
                if (key == 'w' || key == 's')
                    item.command.z += key == 's' ? 1 : -1;
                else if (key == 'a' || key == 'd')
                    item.command.x += key == 'd' ? 1 : -1;
                else
                    return fail("invalid keys '" + keys + "'");
            }
        while (in >> last) {
            bool known = last == "run" || last == "sprint";
            if (known)
                item.command.pace = last == "run" ? Running : Sprinting;
            for (int i = 1; i < Holds; i++)
                if (last == holdTable[i].name) {
                    item.command.hold = i;
                    known = true;
                }
            if (last == "light")
                item.command.light = known = true;
            if (last == "call")
                item.command.call = known = true;
            if (last == "use")
                item.command.use = known = true;
            if (last == "lift")
                known = bool(in >> item.command.lift);
            if (last == "guard")
                item.command.ready = known = true;
            for (int i = 1; i < Stances; i++)
                if (last == stanceTable[i].name) {
                    item.command.stance = Stance(i);
                    known = true;
                }
            for (int i = 1; i < Actions; i++)
                if (last == actionTable[i].name) {
                    item.command.action = i;
                    known = true;
                }
            if (!known)
                return fail("unknown word '" + last + "'");
        }
        if (item.steps < 1 || item.steps > 120000000 - total)
            return fail("route needs at least one step per leg and at most 1000000 seconds in total");
        total += item.steps;
        legs.push_back(item);
    }
    return {};
}
std::string Route::write() const {
    std::string out;
    char line[96];
    if (placed) {
        snprintf(line, sizeof line, "start %.9g %.9g %.9g\n", x, z, aim);
        out = line;
    }
    for (auto &item : legs) {
        auto &c = item.command;
        std::string keys = c.z < 0 ? "w" : c.z > 0 ? "s" : "";
        keys += c.x < 0 ? "a" : c.x > 0 ? "d" : "";
        snprintf(line, sizeof line, "%d %s %.9g", item.steps, keys.empty() ? "-" : keys.c_str(), c.aim);
        out += line;
        if (c.reach > 0) {
            snprintf(line, sizeof line, "@%.9g", c.reach);
            out += line;
        }
        if (c.pace)
            out += c.pace == Running ? " run" : " sprint";
        if (c.hold)
            out += std::string(" ") + holdTable[c.hold].name;
        if (c.light)
            out += " light";
        if (c.call)
            out += " call";
        if (c.use)
            out += " use";
        if (c.lift != Command().lift)
            out += " lift " + std::to_string(c.lift);
        if (c.ready)
            out += " guard";
        if (c.stance)
            out += std::string(" ") + stanceTable[c.stance].name;
        if (c.action)
            out += std::string(" ") + actionTable[c.action].name;
        out += "\n";
    }
    return out;
}
void Route::add(const Command &c) {
    if (!legs.empty() && legs.back().command == c)
        legs.back().steps++;
    else
        legs.push_back({1, c});
}
Route Route::random(unsigned seed, int steps) {
    Route out;
    std::mt19937 dice(seed); // Its raw output is the same on every system, unlike the distributions.
    while (steps > 0) {
        Leg item;
        item.steps = std::min(steps, int(12 + dice() % 170));
        item.command = {float(int(dice() % 3) - 1), float(int(dice() % 3) - 1), float(dice() % 360)};
        unsigned rest = dice();
        item.command.pace = rest % 2 ? Walking : rest / 65536 % 3 ? Running : Sprinting;
        item.command.hold = rest / 262144 % Holds;
        item.command.stance = Stance(std::max(0, int(rest / 8 % 8) - 5));
        const int act = int(rest / 64 % 8);
        item.command.action = act == 6 ? Waving : act == 5 ? Swinging : NoAction;
        item.command.use = act == 7;
        item.command.ready = rest / 512 % 4 == 0;
        item.command.reach = rest / 2048 % 5 * .8f;
        out.legs.push_back(item);
        steps -= item.steps;
    }
    return out;
}
int Route::steps() const {
    int total = 0;
    for (auto &item : legs)
        total += item.steps;
    return total;
}
bool Route::next(Command &out) {
    if (leg >= legs.size())
        return false;
    out = legs[leg].command;
    if (++used >= legs[leg].steps) {
        used = 0;
        leg++;
    }
    return true;
}
bool readText(const std::string &path, std::string &out) {
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return false;
    char chunk[4096];
    out.clear();
    while (size_t n = fread(chunk, 1, sizeof chunk, f))
        out.append(chunk, n);
    bool ok = !ferror(f); // A folder opens but cannot be read.
    fclose(f);
    return ok;
}
bool writeText(const std::string &path, const std::string &text) {
    FILE *f = fopen(path.c_str(), "wb");
    if (!f)
        return false;
    bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
    return fclose(f) == 0 && ok;
}
