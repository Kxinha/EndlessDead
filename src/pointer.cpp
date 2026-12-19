#include "pointer.h"
#include <sstream>

Pointer Pointer::read() {
    Pointer p;
    p.at = GetMousePosition();
    p.down = IsMouseButtonDown(0);
    p.pressed = IsMouseButtonPressed(0);
    p.released = IsMouseButtonReleased(0);
    p.menu = IsMouseButtonPressed(1);
    p.ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    p.shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    p.wheel = GetMouseWheelMove();
    return p;
}
std::string PointerScript::parse(const std::string &text) {
    legs.clear();
    std::istringstream all(text);
    std::string part, word;
    while (std::getline(all, part, ';')) {
        std::istringstream in(part);
        Leg l{};
        char unit, comma;
        if (!(in >> l.seconds >> unit >> l.x >> comma >> l.y) || unit != 's' || comma != ',' || l.seconds <= 0)
            return "rato: use TEMPOs X,Y em '" + part + "'";
        while (in >> word) {
            if (word == "esq")
                l.left = true;
            else if (word == "dir")
                l.right = true;
            else if (word == "ctrl")
                l.ctrl = true;
            else if (word == "shift")
                l.shift = true;
            else if (word == "roda+" || word == "roda-")
                l.wheel = word == "roda+" ? 1 : -1;
            else
                return "rato: palavra desconhecida '" + word + "'";
        }
        legs.push_back(l);
    }
    return {};
}
float PointerScript::seconds() const {
    float sum = 0;
    for (auto &l : legs)
        sum += l.seconds;
    return sum;
}
Pointer PointerScript::next(float elapsed) {
    Pointer p;
    p.at = from;
    if (leg >= legs.size())
        return p;
    const Leg &l = legs[leg];
    p.wheel = used ? 0 : l.wheel; // Once per leg.
    used += elapsed;
    float t = used >= l.seconds - .0001f ? 1 : used / l.seconds;
    p.at = {from.x + (l.x - from.x) * t, from.y + (l.y - from.y) * t};
    p.down = l.left;
    p.pressed = l.left && !left;
    p.released = !l.left && left;
    p.menu = l.right && !right;
    p.ctrl = l.ctrl, p.shift = l.shift;
    left = l.left, right = l.right;
    if (t == 1) {
        from = {l.x, l.y};
        used = 0;
        leg++;
    }
    return p;
}
