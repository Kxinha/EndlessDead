#include "lobby.h"
#include <cstring>

namespace {
constexpr float left = 95, wide = 474, right = 625, span = 560, top = 176, foot = 612;
// Two or more lines of small text.
void lines(const Canvas &c, std::initializer_list<const char *> text, float x, float y, Color ink = muted) {
    for (const char *line : text)
        c.label(line, x, y, 18, ink), y += 24;
}
std::string shown(const Address &a) { return a.text(a.port != Session::usual); } // Everybody has the same port.
} // namespace

Lobby::Answer Lobby::draw(const Canvas &c, Session &net, const char *own, bool esc) {
    if (!net.ended.empty())
        message = std::move(net.ended), net.ended.clear();
    c.label("PLAY WITH FRIENDS", left, 62, 19, c.accent);
    c.label(TextFormat("Playing as %s", own), right, 62, 19, muted);
    const Answer answer = net.inside() ? inside(c, net, esc) : net.state != Session::Off ? waiting(c, net, esc) : outside(c, net, esc);
    // Nobody asks the network for games when it is not for this page.
    net.search(answer == Stay && !net.online() && net.state != Session::Calling);
    return answer;
}
void Lobby::remember(const std::string &last) {
    snprintf(address.text, sizeof address.text, "%s", last.c_str());
    address.caret = int(strlen(address.text));
}
void Lobby::call(Session &net, const Address &to) {
    message.clear();
    called = shown(to);
    net.join(to);
}
Lobby::Answer Lobby::outside(const Canvas &c, Session &net, bool esc) {
    lines(c, {"There is no server: your computers talk straight to each other.", "You have to be on the same home network, or on the same VPN."}, left, 100);
    Answer answer = esc ? Back : Stay;

    c.group("Open a game", left, top, wide, 138);
    lines(c, {"You choose the map, and up to nine friends come in.", "Only you need UDP port 27777 open in the firewall."}, left + 22, top + 24);
    if (c.button("Choose the map", left + 22, top + 86, 220, true, true))
        answer = Choose;

    c.group("Go to an address", left, top + 168, wide, 138);
    lines(c, {"The one that the computer of your friend shows."}, left + 22, top + 192);
    const Rectangle box{left + 22, top + 254 - 24, wide - 44 - 122, 34};
    if (!c.blocked)
        address.type(21);
    DrawRectangleRec(box, fill);
    DrawRectangleLinesEx(box, c.line, c.accent);
    address.draw(c, box, 20, true, "192.168.0.10", paper, faint);
    Address to;
    const bool good = Address::parse(address.text, Session::usual, to);
    if (c.button("Join", left + wide - 132, box.y, 110, good) || (good && !c.blocked && IsKeyPressed(KEY_ENTER)))
        call(net, to), typed = address.text;
    net.also = good ? to : Address{};
    lines(c, {good || !address.text[0] ? "" : "Four numbers with dots, and maybe :port."}, left + 22, box.y + 42);

    c.group("Games on your networks", right, top, span, 306);
    float y = top + 22;
    for (const Session::Found &f : net.found) {
        if (y > top + 306 - 50)
            break;
        const Rectangle r{right + 12, y, span - 24, 46};
        const bool same = f.same(), room = f.people < f.most, over = same && room && c.hover(r.x, r.y, r.width, r.height);
        DrawRectangleRec(r, over ? c.accent : fill);
        const Color ink = over ? c.onAccent() : same && room ? paper : faint, small = over ? c.onAccent() : same && room ? muted : faint;
        fitted(c, TextFormat("%s, in %s", f.name.c_str(), f.map.c_str()), r.x + 12, r.y + 4, 20, r.width - 120, ink);
        c.label(same ? shown(f.at).c_str() : TextFormat("Version %s. Everybody needs the same one.", f.version.c_str()), r.x + 12, r.y + 26, 16, small);
        rightLabel(c, TextFormat("%d of %d", f.people, f.most), r.x + r.width - 12, r.y + 13, 18, small);
        if (over && c.click) {
            call(net, f.at);
            return Stay; // The list is another one now.
        }
        y += 52;
    }
    if (net.found.empty())
        lines(c, {"Looking for games...", "The ones that do not show up here may still answer at their address."}, right + 22, top + 26);
    else
        lines(c, {"Click on one to go in."}, right + 22, std::min(y + 4, top + 306 - 28), faint);

    fitted(c, message.c_str(), left, 560 - 26, 19, 1090, c.accent);
    if (c.button("Back", left, foot - 24, 152))
        answer = Back;
    return answer;
}
// On the way in.
Lobby::Answer Lobby::waiting(const Canvas &c, Session &net, bool esc) {
    const bool calling = net.state == Session::Calling;
    c.group(calling ? "Calling" : "Coming in", left, top, wide, 138);
    c.label(calling ? called.c_str() : TextFormat("The map of %s is on its way", net.people().empty() ? "your friend" : net.people()[0].name.c_str()), left + 22, top + 30, 22, paper);
    const float part = calling ? .5f + .5f * sinf(float(GetTime()) * 3) : net.mapProgress(), w = wide - 44;
    DrawRectangleRec({left + 22, top + 68, w, 6}, edge);
    calling ? DrawRectangleRec({left + 22 + (w - 90) * part, top + 68, 90, 6}, c.accent) : DrawRectangleRec({left + 22, top + 68, w * part, 6}, c.accent);
    if (c.button("Cancel", left + 22, top + 88, 152) || esc)
        return Leave;
    return Stay;
}
Lobby::Answer Lobby::inside(const Canvas &c, Session &net, bool esc) {
    const bool host = net.state == Session::Hosting;
    const std::vector<Session::Person> people = net.people();
    lines(c, {host ? TextFormat("Your game is open, in %s. It goes on while you are here.", net.mapTitle.c_str())
                   : TextFormat("You are in the game of %s, in %s. It goes on while you are here.", people.empty() ? "a friend" : people[0].name.c_str(), net.mapTitle.c_str())}, left, 100);
    Answer answer = esc ? Resume : Stay;
    float y = top - 20;
    if (c.button("Back to the game", left, y, 230, true, true))
        answer = Resume;
    if (host && c.button("Another map", left, y += 44, 230))
        answer = Choose;
    if (c.button("Settings", left, y += 44, 230))
        answer = Setup;
    if (c.button(host ? "Close the game" : "Leave the game", left, y += 44, 230))
        answer = Leave;

    if (host) {
        const float from = top + 190, tall = 240;
        c.group("Your address", left, from, wide, tall);
        lines(c, {"On the same network they find your game by themselves.", "If not, they type the one of the network you share:"}, left + 22, from + 20);
        float at = from + 76;
        if (net.networks().empty())
            c.label("This computer is on no network now.", left + 22, at, 18, paper);
        for (const Adapter &a : net.networks()) {
            if (at > from + tall - 52)
                break;
            const std::string text = shown({a.ip, net.port()});
            c.label(text.c_str(), left + 22, at, 22, paper);
            fitted(c, a.name.c_str(), left + 240, at + 3, 18, wide - 262, muted);
            at += 28;
        }
        c.label(TextFormat("The firewall has to let UDP port %d in.", int(net.port())), left + 22, from + tall - 30, 17, faint);
    }

    c.group(TextFormat("Players, %d of %d", int(people.size()), Session::most), right, top - 20, span, 28 + 42.f * std::max<float>(float(people.size()), 3));
    y = top;
    for (const Session::Person &p : people) {
        const Rectangle r{right + 12, y, span - 24, 36};
        DrawRectangleRec(r, fill);
        fitted(c, p.name.c_str(), r.x + 12, r.y + 7, 20, 230, paper);
        const char *text = !p.number ? "opened the game" : !p.ready ? "opening the map" : TextFormat("%.0f ms", p.ping * 1000);
        c.label(text, r.x + 256, r.y + 9, 18, muted);
        if (host && p.number && c.button("Remove", r.x + r.width - 101, r.y + 1, 100))
            net.kick(p.number);
        y += 42;
    }
    fitted(c, message.c_str(), left, 652, 19, 1090, c.accent);
    return answer;
}
