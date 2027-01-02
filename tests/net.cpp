// The network without a network: everything runs in one process, in a time that the test moves, with packets that get
// lost, arrive late and change their order. Only the last test opens real sockets, on this computer.
#include "../src/maps.h"
#include "../src/pack.h"
#include "../src/session.h"
#include "../src/weather.h"
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <functional>
#include <map>

namespace {
#define need(what) ((what) ? void() : fail(#what, __LINE__))
[[noreturn]] void fail(const char *what, int line) {
    fprintf(stderr, "FAILED: %s (tests/net.cpp:%d)\n", what, line);
    exit(1);
}
// The post office: what one sends to an address waits there.
struct Office {
    struct Letter {
        Address from;
        std::vector<uint8_t> data;
    };
    std::map<uint64_t, std::deque<Letter>> boxes;
    size_t bytes = 0, letters = 0;
    static uint64_t key(const Address &a) { return uint64_t(a.ip) << 16 | a.port; }
};
struct Line : Mail {
    Office *office = nullptr;
    Address me;
    bool send(const Address &to, const uint8_t *data, size_t size) override {
        office->bytes += size, office->letters++;
        auto box = office->boxes.find(Office::key(to));
        if (box != office->boxes.end())
            box->second.push_back({me, {data, data + size}});
        return true;
    }
    int receive(Address &from, uint8_t *data, size_t room) override {
        auto &box = office->boxes[Office::key(me)];
        if (box.empty())
            return -1;
        const auto letter = box.front();
        box.pop_front();
        from = letter.from;
        const size_t n = std::min(room, letter.data.size());
        memcpy(data, letter.data.data(), n);
        return int(n);
    }
};
void bytes() {
    Encoder w;
    float a = .25f, zero = 0, low = -3, pi = -3.1f, real = 1e-7f;
    uint32_t big = 4000000000u, small = 5;
    bool yes = true;
    std::string name = "Ana Cl\xc3\xa1udia";
    w.near(a, 0, 1), w.near(zero, -2, 2), w.fine(zero, -7, 7), w.near(low, -2, 2), w.turn(pi), w.real(real), w.number(big), w.number(small), w.flag(yes), w.text(name, 40);
    Decoder r(w.bytes);
    float v;
    r.near(v, 0, 1), need(fabsf(v - .25f) < .003f);
    r.near(v, -2, 2), need(v == 0); // At rest is at rest on the other side too.
    r.fine(v, -7, 7), need(v == 0);
    r.near(v, -2, 2), need(v == -2);
    r.turn(v), need(fabsf(v + 3.1f) < 1e-4f);
    r.real(v), need(v == 1e-7f);
    uint32_t n;
    r.number(n), need(n == big);
    r.number(n), need(n == 5);
    bool b;
    r.flag(b), need(b);
    std::string s;
    r.text(s, 40), need(s == name && !r.bad && !r.left());
    r.u32(n), need(r.bad && !n); // Past the end.
    Decoder shorter(w.bytes.data(), w.bytes.size() - 3);
    for (int i = 0; i < 9; i++)
        shorter.u16(reinterpret_cast<uint16_t &>(n));
    shorter.text(s, 4);
    need(shorter.bad && s.empty());
    const uint8_t endless[] = {255, 255, 255, 255, 255, 255, 255};
    Decoder wrong(endless, sizeof endless);
    wrong.number(n), need(wrong.bad && !n);
    const uint8_t nan[] = {0, 0, 192, 127};
    Decoder odd(nan, 4);
    odd.real(v), need(odd.bad && v == 0);
    Address at;
    need(Address::parse("192.168.0.7", 27777, at) && at.text() == "192.168.0.7:27777");
    need(Address::parse(" 10.66.1.2:99 ", 27777, at) && at.port == 99 && at.ip == 0x0a420102);
    need(Address::parse("localhost", 5, at) && at.text() == "127.0.0.1:5");
    for (const char *bad : {"", "1.2.3", "1.2.3.4.5", "1.2.3.256", "a.b.c.d", "1.2.3.4:", "1.2.3.4:0", "1.2.3.4:70000", "1.2.3.4:5x", "0.1.2.3", "1.2.3.4 or so, far away"})
        need(!Address::parse(bad, 27777, at));
}
// Long and short messages both ways, over ways from good to terrible. All arrive, once, in order.
void messages(float delay, float swing, float loss, unsigned seed) {
    Office office;
    Line lines[2];
    Weather air[2];
    Link links[2];
    for (int i : {0, 1}) {
        lines[i].office = &office, lines[i].me = {uint32_t(i + 1), 9};
        office.boxes[Office::key(lines[i].me)];
        air[i].under = &lines[i], air[i].delay = delay, air[i].swing = swing, air[i].loss = loss, air[i].seed = seed + unsigned(i) * 7919;
        links[i].open(0);
    }
    unsigned dice = seed;
    auto roll = [&](unsigned n) { return dice = dice * 1664525u + 1013904223u, (dice >> 8) % n; };
    std::vector<std::vector<uint8_t>> sent[2];
    size_t got[2] = {}, all = 0;
    for (int i : {0, 1})
        for (int k = 0; k < 120; k++) {
            const size_t size = k == 40 ? 700000 * size_t(i == 0) : roll(9) ? roll(60) : roll(9000);
            std::vector<uint8_t> m(size);
            for (auto &b : m)
                b = uint8_t(roll(256));
            all += size;
            sent[i].push_back(m);
        }
    size_t said[2] = {};
    double now = 0, done = 0;
    int pictures = 0;
    for (int frame = 0; now < 120; frame++, now += 1 / 60.) {
        for (int i : {0, 1}) {
            air[i].now = now;
            if (said[i] < sent[i].size() && frame % 3 == 0)
                links[i].send(sent[i][said[i]++]);
            uint8_t data[2048];
            Address from;
            for (int n; (n = air[i].receive(from, data, sizeof data)) >= 0;) {
                Decoder in(data, size_t(n));
                need(links[i].unpack(in, now));
                if (in.left() == 500)
                    pictures++;
                else
                    need(in.left() == 0);
            }
            while (!links[i].inbox.empty()) {
                need(links[i].inbox.front() == sent[1 - i][got[1 - i]++]);
                links[i].inbox.pop_front();
            }
            Encoder out;
            const std::vector<uint8_t> picture(500, 7);
            for (int k = 0; k < 40; k++) {
                out.bytes.clear();
                if (!links[i].pack(out, now, k || frame % 2 ? nullptr : &picture))
                    break;
                need(out.bytes.size() <= Link::packet - 7);
                air[i].send(lines[1 - i].me, out.bytes.data(), out.bytes.size());
            }
        }
        if (!done && got[0] == 120 && got[1] == 120)
            done = now;
        if (done && now > done + 3)
            break;
    }
    need(got[0] == 120 && got[1] == 120);
    need(!links[0].waiting() && !links[1].waiting());
    const float trip = 2 * delay + swing;
    need(links[0].rtt() > .5f * trip && links[0].rtt() < trip + .06f);
    need(pictures > (1 - loss) * .8f * float(now) * 60);
    printf("  %3.0f ms each way, +%2.0f, %2.0f%% lost: %4.0f kB in %4.1f s, round trip %3.0f ms, %d pieces sent again, %zu kB on the way\n", delay * 1000, swing * 1000, loss * 100,
           double(all) / 1000, done, links[0].rtt() * 1000, links[0].again() + links[1].again(), office.bytes / 1000);
}
// What is shown of the other computer goes on evenly and only a little late, whatever the way does to the packets.
void pace(float delay, float swing, float loss, float slower) {
    Clock p;
    unsigned dice = 3;
    auto roll = [&] { return dice = dice * 1664525u + 1013904223u, float(dice >> 8) / 16777216.f; };
    std::multimap<double, double> way; // Arrival, and the moment it tells.
    double shown = 0, worst = 1, most = 1, late = 0, holes = 0, newest = 0;
    int counted = 0;
    for (int i = 0; i < 120 * 60; i++) {
        const double now = 100 + i / 120.;
        const double there = i / 120. * slower; // Its clock, which may be a slow computer.
        if (i % 4 == 0 && roll() >= loss)
            way.insert({now + delay + swing * roll() * roll(), there});
        while (!way.empty() && way.begin()->first <= now)
            p.heard(way.begin()->second, now, 4 / 120.), newest = std::max(newest, way.begin()->second), way.erase(way.begin());
        const double was = shown;
        shown = p.pass(now, 1 / 120.);
        if (i < 600 || !p.running)
            continue;
        worst = std::min(worst, (shown - was) * 120), most = std::max(most, (shown - was) * 120);
        late = std::max(late, there - shown), holes += shown > newest, counted++;
    }
    printf("  way %3.0f ms, +%3.0f, %2.0f%% lost: shown %3.0f ms after it happens at the most, at %.2f to %.2f of the speed, nothing to show %.1f%% of the time\n", delay * 1000, swing * 1000, loss * 100, late * 1000, worst, most, 100 * holes / counted);
    need(worst > .89 && most < 1.11 && late < delay + swing + .19 && holes < .03 * counted);
}

// --- whole games --------------------------------------------------------------------------------------------------------
std::string sceneText(const std::string &name) {
    if (name.find('\n') != std::string::npos)
        return name;
    if (const std::string made = MapMaker::named(name); !made.empty())
        return MapMaker::make(made);
    std::string text;
    need(readText(std::string(SOURCE_DIR) + "/assets/" + name, text));
    return text;
}
// One computer with its game, in the same building as the others.
struct Seat {
    Simulation game;
    Session net;
    Line line;
    Weather air;
    std::function<Command(Seat &, int)> hands; // What its player does in each step.
    int step = 0;
    std::string why; // The first rule that broke.
    std::deque<std::pair<double, Ground>> walked; // Where it really was.
};
struct Table {
    Office office;
    std::vector<std::unique_ptr<Seat>> seats;
    double now = 50;
    float delay = .015f, swing = .01f, loss = .005f;
    std::string text, title;
    Seat &sit(const char *name) {
        seats.push_back(std::make_unique<Seat>());
        Seat &s = *seats.back();
        const uint32_t n = uint32_t(seats.size());
        s.line.office = &office, s.line.me = {n << 8 | 0x0a000000u, uint16_t(n == 1 ? Session::usual : 40000 + n)};
        office.boxes[Office::key(s.line.me)];
        s.air.under = &s.line, s.air.delay = delay, s.air.swing = swing, s.air.loss = loss, s.air.seed = n * 31;
        s.net.mail = &s.air, s.net.name = name, s.net.look = "beto";
        s.hands = [](Seat &me, int) { Command c; c.aim = me.game.player.angle * 180 / pi; return c; };
        return s;
    }
    static void open(Seat &s, const std::string &text, int number) {
        World world;
        Start start;
        Items items;
        need(readScene(text, world, start, &items).empty());
        s.game.world = std::move(world), s.game.items = std::move(items);
        s.game.rooms[0].labels.clear();
        s.game.findRooms();
        s.game.lifts = {};
        s.game.carrier = {};
        s.game.carrier.who = uint32_t(number), s.game.carrier.asks = s.game.follows;
        s.game.raiseDummies();
        const Ground at = s.game.beginning({start.x, start.z}, number);
        s.game.start(at.x, at.z, start.aim);
    }
    Seat &host(const std::string &name) {
        Seat &s = sit("Hosts");
        text = sceneText(name), title = name;
        open(s, text, 0);
        need(s.net.host(s.game, text, title, {s.game.player.x, s.game.player.z, 0}).empty());
        return s;
    }
    Seat &guest(const char *name) {
        Seat &s = sit(name);
        s.net.join(seats[0]->line.me);
        return s;
    }
    void frame() {
        now += 1 / 60.;
        for (auto &p : seats) {
            Seat &s = *p;
            s.air.now = now, s.air.carry();
            s.net.listen(s.game, now);
            if (s.net.mapWaits) {
                const std::string map = s.net.mapText;
                need(map == text);
                open(s, map, s.game.me());
                s.net.opened(s.game);
            }
            if (s.net.state == Session::Off || s.game.rooms[0].labels.empty())
                continue;
            for (int i = 0; i < 2; i++) {
                s.net.before(s.game);
                s.game.step(s.hands(s, s.step++));
                s.net.after(s.game);
                if (const std::string broke = s.game.check(); !broke.empty() && s.why.empty())
                    s.why = broke;
            }
            s.game.noises.clear(), s.game.spills.clear();
            s.walked.push_back({now, {s.game.player.x, s.game.player.z}});
            if (s.walked.size() > 120)
                s.walked.pop_front();
        }
        for (auto &p : seats)
            p->net.flush(now);
    }
    // Until something is true. Returns the seconds it took, or a failure.
    double until(const std::function<bool()> &what, double most, const char *name) {
        const double from = now;
        while (!what()) {
            if (now - from > most) {
                fprintf(stderr, "never happened: %s\n", name);
                exit(1);
            }
            frame();
        }
        return now - from;
    }
    void wait(double seconds) {
        for (const double to = now + seconds; now < to;)
            frame();
    }
    void together() { // Everybody is in the same world.
        until([&] {
            for (size_t i = 1; i < seats.size(); i++) {
                if (seats[i]->net.state != Session::Playing)
                    return false;
                for (size_t k = 0; k < seats.size(); k++)
                    if (k != i && !seats[i]->game.present(seats[k]->game.me()))
                        return false;
                if (!seats[0]->game.present(seats[i]->game.me()))
                    return false;
            }
            return true;
        }, 20, "everybody is in");
    }
    // The same doors, lamps, lifts and items everywhere.
    void same() {
        const Simulation &a = seats[0]->game;
        for (size_t i = 1; i < seats.size(); i++) {
            const Simulation &b = seats[i]->game;
            need(a.items.sum() == b.items.sum());
            need(b.items.check().empty());
            for (ObjectId id = 1; id < a.world.slots(); id++)
                need(a.world.get(id).flags == b.world.get(id).flags);
            for (size_t k = 0; k < a.rooms.size(); k++)
                for (size_t n = 1; n < a.rooms[k].lamps.size(); n++)
                    need(a.rooms[k].lamps[n].on == b.rooms[k].lamps[n].on);
            for (size_t k = 0; k < a.lifts.all.size(); k++)
                need(a.lifts.all[k].state == b.lifts.all[k].state && a.lifts.all[k].at == b.lifts.all[k].at);
        }
    }
};
// Everybody walks about at random, uses doors, lamps and things, and fights. At the end the worlds are the same.
void crowd(const char *map, int friends, float delay, float swing, float loss, float seconds) {
    Table t;
    t.delay = delay, t.swing = swing, t.loss = loss;
    t.host(map);
    const char *const names[] = {"Ana", "Beto", "Carla", "Davi", "Eva", "Fabio", "Gil", "Helena", "Ivo"};
    for (int i = 0; i < friends; i++)
        t.guest(names[i]);
    std::vector<Route> routes;
    for (size_t i = 0; i < t.seats.size(); i++)
        routes.push_back(Route::random(unsigned(i) * 11 + 3, 120 * 200));
    unsigned dice = 17;
    auto roll = [&](unsigned n) { return dice = dice * 1664525u + 1013904223u, (dice >> 8) % n; };
    bool acts = true;
    for (size_t i = 0; i < t.seats.size(); i++)
        t.seats[i]->hands = [&, i](Seat &me, int step) {
            Command c;
            routes[i].next(c);
            if (!acts) {
                c = {};
                c.aim = me.game.player.angle * 180 / pi;
                return c;
            }
            c.use = roll(90) == 0, c.light = roll(300) == 0, c.call = roll(600) == 0;
            if (step / 90 % 4 == 1)
                c.ready = true, c.action = Swinging;
            if (me.game.held())
                c.action = step / 12 % 2 ? int(FrontKick) : int(NoAction);
            else if (me.game.broken() >= 0 && roll(20) == 0)
                c.action = BodySlam + int(roll(5));
            if (me.game.lifts.inside >= 0 && roll(200) == 0)
                c.lift = int(roll(6));
            Simulation &g = me.game;
            if (g.dead() && g.player.daze.dead > 3)
                g.revive(g.player.x, g.player.z, 0);
            if (g.carrier.orders().empty() && roll(200) == 0) { // Something in reach, to somewhere else.
                std::vector<ItemId> things;
                g.items.each([&](ItemId id, const Item &item) {
                    if (g.carrier.reaches(g.items, g.world, item.place))
                        things.push_back(id);
                });
                if (!things.empty()) {
                    const ItemId id = things[roll(unsigned(things.size()))];
                    const Place to[] = {{Place::Body, 0, 0, 0, 0}, {Place::Nearby, 0, 0, 0, 0}, {Place::Floor, 0, 0, 0, 0}, Place::worn(MainHand, g.carrier.who)};
                    g.carrier.order({id, roll(3) ? 0 : 1, to[roll(4)]});
                    if (roll(6) == 0)
                        g.like(id, roll(2));
                }
            }
            return c;
        };
    t.together();
    double apart = 0, most = 0;
    int looks = 0;
    const size_t before = t.office.bytes;
    const double from = t.now;
    while (t.now - from < seconds) {
        t.frame();
        // Each one is shown to the others where it was a moment ago.
        for (auto &a : t.seats)
            for (auto &b : t.seats) {
                const int n = b->game.me();
                if (a == b || !a->game.present(n) || b->game.world.level != a->game.guests[size_t(n)].storey)
                    continue;
                double best = 9;
                const Player &p = a->game.body(n);
                for (const auto &[when, at] : b->walked)
                    best = std::min(best, double(hypotf(at.x - p.x, at.z - p.z)));
                apart += best, looks++, most = std::max(most, best);
            }
    }
    const double each = double(t.office.bytes - before) / seconds / 1000;
    acts = false;
    t.wait(1.5);
    for (auto &s : t.seats) {
        need(s->net.state != Session::Off);
        if (!s->why.empty())
            fprintf(stderr, "%s: %s\n", s->net.name.c_str(), s->why.c_str());
        need(s->why.empty());
    }
    t.wait(1);
    t.same();
    int alive = 0;
    for (const Dummy &d : t.seats[0]->game.dummies)
        alive += d.solid();
    printf("  %-24s %d friends, %3.0f ms +%2.0f, %2.0f%% lost, %3.0f s: %6.1f kB/s in all, people shown %.0f mm off the way they went (%.0f at the most), %zu zombies, %d standing\n", map, friends, delay * 1000, swing * 1000, loss * 100,
           double(seconds), each, 1000 * apart / std::max(1, looks), 1000 * most, t.seats[0]->game.dummies.size(), alive);
    need(most < .2);
}

const std::string hall = "room -900 -700 900 700\nfloor -900 -700 1800 1400 concrete\nstart 0 0 0\nwear tshirt\nwear belt\nwear backpack\n";
// Keys and mouse to get near a place, looking at another one.
Command go(const Seat &me, Ground to, float near, Ground look) {
    const Player &p = me.game.player;
    Command c;
    const float dx = to.x - p.x, dz = to.z - p.z;
    if (hypotf(dx, dz) > near)
        c.x = fabsf(dx) > .08f ? copysignf(1, dx) : 0, c.z = fabsf(dz) > .08f ? copysignf(1, dz) : 0;
    c.aim = atan2f(look.x - p.x, look.z - p.z) * 180 / pi;
    return c;
}
Ground at(const Player &p) { return {p.x, p.z}; }
// Two computers, the second one with a way of its own to the first.
struct Pair : Table {
    Seat *a, *b;
    Pair(const std::string &scene, float way = .03f, const char *more = nullptr) {
        delay = way, swing = way / 2, loss = way > .002f ? .02f : 0;
        a = &host(scene), b = &guest("Ana");
        together(); // So that it has number 1.
        if (more)
            guest(more), together();
    }
    Dummy &zombie(int i = 0) { return a->game.dummies[size_t(i)]; }
    Dummy &shown(int i = 0) { return b->game.dummies[size_t(i)]; }
    void walk(Seat &s, Ground to) { s.hands = [to](Seat &me, int) { return go(me, to, .1f, {to.x, to.z + 5}); }; }
    void stay(Seat &s) { s.hands = [](Seat &me, int) { return go(me, at(me.game.player), 1, {me.game.player.x + sinf(me.game.player.angle), me.game.player.z + cosf(me.game.player.angle)}); }; }
};
void fights(float way) {
    { // A friend hits a zombie. It reels there at once, and its wounds are the same in both.
        Pair t(hall + "zombie 300 0 270\n", way);
        t.a->game.tame = true;
        t.walk(*t.a, {-6, -4});
        bool hits = true;
        t.b->hands = [&](Seat &me, int step) {
            Command c = go(me, {2, 0}, 9, at(me.game.dummies[0].player));
            c.ready = true;
            if (hits && hypotf(me.game.dummies[0].player.x - me.game.player.x, me.game.dummies[0].player.z - me.game.player.z) < 1.1f)
                c.action = step / 20 % 2 ? int(Cross) : int(NoAction);
            return c;
        };
        t.until([&] { return t.b->game.shed.size() || t.shown().since < .05f; }, 20, "the blow of a friend");
        const double reels = t.until([&] { return fabsf(t.shown().player.daze.neck.at) > .1f; }, 1, "it reels on the screen of who hit");
        const double hurts = t.until([&] { return t.zombie().health.life < 100; }, 1, "the wound");
        need(reels < .12 && t.zombie().prey == 1);
        t.until([&] { return fabsf(t.shown().health.life - t.zombie().health.life) < .5f; }, 1, "the same life in both");
        need(t.shown().zombie.stun > 0 || t.shown().health.life > 0);
        const double dies = t.until([&] { return t.zombie().player.daze.dead >= 0; }, 60, "it dies of the blows");
        const double seen = t.until([&] { return t.shown().player.daze.dead >= 0; }, 1, "its death on the other screen");
        printf("  a blow: reels %.0f ms later there, hurts %.0f ms later here. Dead after %.1f s, and seen %.0f ms later\n", reels * 1000, hurts * 1000, dies, seen * 1000);
        hits = false;
        t.until([&] { return t.a->game.dummies.size() == 2 && t.b->game.dummies.size() == 2 && t.shown(1).look == t.zombie(1).look && t.shown(1).solid(); }, 12, "the next zombie comes for both");
        need(t.b->game.dead() == false && t.b->game.health.life == 100);
    }
    { // It gets hold of a friend, who shakes it off. Then again, and nobody helps.
        Pair t(hall + "zombie 300 0 270\n", way);
        t.walk(*t.a, {-8, -6});
        t.until([&] { return t.a->game.guests[1].player.x < 9 && hypotf(t.a->game.player.x - t.b->game.player.x, t.a->game.player.z - t.b->game.player.z) > 7; }, 9, "apart");
        t.stay(*t.b);
        t.until([&] { return t.b->game.held() == 1; }, 25, "a zombie gets hold of a friend");
        need(t.zombie().zombie.holding && t.zombie().prey == 1 && !t.a->game.held());
        const float gap = hypotf(t.shown().player.x - t.b->game.player.x, t.shown().player.z - t.b->game.player.z);
        t.wait(.6);
        need(t.b->game.held() == 1 && t.a->game.guests[1].holders[0] == 0 && t.a->game.guests[1].player.clutch.hold > .5f);
        need(t.zombie().player.clutch.mouth && t.shown().player.clutch.mouth && gap < 1.5f);
        t.b->hands = [](Seat &me, int step) { Command c = go(me, at(me.game.player), 1, {0, 9}); c.action = step / 9 % 2 ? int(FrontKick) : int(NoAction); return c; };
        const double fights = t.until([&] { return !t.b->game.held(); }, 6, "the friend shakes it off");
        need(t.b->game.health.life == 100 && !t.b->game.infection.caught);
        const double lets = t.until([&] { return !t.zombie().zombie.holding; }, 1, "the zombie knows it");
        need(t.zombie().zombie.stun > 0 && t.a->game.guests[1].holders[0] < 0);
        t.stay(*t.b);
        for (int i = 0; i < 20; i++) { // And it does not come back by itself.
            t.frame();
            need(!t.b->game.held());
        }
        t.until([&] { return t.b->game.held() == 1; }, 20, "it comes again");
        t.until([&] { return t.b->game.infection.caught; }, 8, "the bite");
        t.until([&] { return t.a->game.guests[1].sick > 0 && t.a->game.guests[1].life < 100; }, 1, "the others know of the wound");
        t.until([&] { return t.b->game.dead(); }, 60, "the friend dies");
        t.until([&] { return t.a->game.dead(1); }, 1, "its death on the other screen");
        t.until([&] { return t.zombie().player.daze.feed > .8f && t.shown().player.daze.feed > .8f; }, 9, "it eats the friend, in both");
        need(t.zombie().prey == 1);
        t.b->game.revive(7, 5, 0);
        t.until([&] { return !t.a->game.dead(1) && t.a->game.guests[1].player.x > 6.5f; }, 1, "alive again");
        need(t.a->game.guests[1].life == 100);
        t.until([&] { return t.zombie().player.daze.feed < .1f; }, 6, "nothing left to eat");
        printf("  a hold: free after %.1f s, and the zombie knows it %.0f ms later\n", fights, lets * 1000);
    }
    { // One has a friend, and the other one gets it off.
        Pair t(hall + "zombie 300 0 270\n", way);
        t.walk(*t.a, {-3, -3});
        t.until([&] { return hypotf(t.a->game.player.x + 3, t.a->game.player.z + 3) < .3f; }, 9, "there");
        t.stay(*t.b);
        t.until([&] { return t.b->game.held() == 1 || t.a->game.held() == 1; }, 25, "a hold");
        need(t.b->game.held() == 1);
        t.a->hands = [&](Seat &me, int step) {
            Command c = go(me, at(t.zombie().player), .8f, at(t.zombie().player));
            c.ready = true;
            if (hypotf(t.zombie().player.x - me.game.player.x, t.zombie().player.z - me.game.player.z) < 1)
                c.action = step / 20 % 2 ? int(Hook) : int(NoAction);
            return c;
        };
        t.until([&] { return !t.zombie().zombie.holding; }, 9, "the other one hits it");
        need(t.zombie().prey == 0 && t.zombie().zombie.stun > 0);
        const double free = t.until([&] { return !t.b->game.held(); }, 1, "the friend is free");
        need(t.a->game.guests[1].holders[0] < 0);
        printf("  help: free %.0f ms after the blow of the other one\n", free * 1000);
    }
    { // A finishing move of a friend. Then of both at once: only one may.
        Pair t(hall + "zombie 300 0 270\nzombie -300 300 90\n", way);
        t.a->game.tame = true;
        for (Dummy &d : t.a->game.dummies)
            d.weaken(44);
        t.walk(*t.a, {-8, -6});
        t.wait(2.5);
        auto finisher = [&](int move, int which) {
            return [&t, move, which](Seat &me, int step) {
                const Dummy &z = me.game.dummies[size_t(which)];
                const float far = hypotf(z.player.x - me.game.player.x, z.player.z - me.game.player.z);
                Command c = go(me, at(z.player), 1, at(z.player));
                c.ready = true;
                if (me.game.broken() >= 0)
                    c.action = move;
                else if (far < 1.1f && z.zombie.stun <= 0 && z.solid())
                    c.action = step / 20 % 2 ? int(Cross) : int(NoAction);
                return c;
            };
        };
        t.b->hands = finisher(Disembowel, 0);
        t.until([&] { return t.b->game.victim == 0; }, 20, "a friend finishes a zombie");
        const double begins = t.until([&] { return t.zombie().player.grasp.by == Disembowel && t.zombie().by == 1; }, 1, "the zombie is in its hands");
        t.until([&] { return t.zombie().player.daze.dead >= 0; }, 3, "it dies");
        const float here = t.zombie().player.grasp.time;
        need(fabsf(here - finishOf(Disembowel).kill) < .1f);
        t.until([&] { return t.b->game.victim < 0; }, 4, "the move ends");
        need(!t.shown().solid() && t.shown().health.life <= 0);
        t.stay(*t.b);
        t.wait(.5);
        need(t.shown().player.daze.dead > 1 && t.shown().player.grasp.by == Disembowel);
        // Both want the other one.
        auto both = finisher(BodySlam, 1);
        t.a->hands = t.b->hands = [&](Seat &me, int step) {
            Command c = both(me, step);
            const bool all = t.a->game.broken() >= 0 && t.b->game.broken() >= 0;
            if (c.action == BodySlam && !all && !isFinish(t.a->game.player.action) && !isFinish(t.b->game.player.action))
                c.action = NoAction;
            return c;
        };
        t.until([&] { return t.zombie(1).player.grasp.by; }, 30, "one of them has it");
        const int winner = t.zombie(1).by;
        t.until([&] { return t.zombie(1).player.daze.dead >= 0; }, 4, "it dies once");
        need((winner == 0) == (t.a->game.victim == 1) && (winner == 1) == (t.b->game.victim == 1));
        t.until([&] { return t.a->game.victim < 0 && t.b->game.victim < 0; }, 5, "nobody has it any more");
        printf("  a finishing move: the zombie is taken %.0f ms later. Of two at once, number %d had it\n", begins * 1000, winner);
    }
    { // Three zombies and three people: each one has somebody, and at the end nobody is forgotten.
        Pair t(hall + "zombie 500 -300 270\nzombie 500 0 270\nzombie 500 300 270\n", way, "Bia");
        Seat &c = *t.seats[2];
        t.walk(*t.a, {2, -4}), t.walk(*t.b, {2, 0}), t.walk(c, {2, 4});
        t.until([&] { return t.b->game.held(); }, 60, "one of them is held");
        t.until([&] { return t.a->game.guests[1].player.clutch.hold > 0 && c.game.guests[1].player.clutch.hold > 0; }, 1, "and the others see it");
        t.until([&] { return t.a->game.dead() && t.b->game.dead() && c.game.dead(); }, 120, "everybody dies");
        t.wait(1);
        for (auto &s : t.seats)
            for (int n = 0; n < 3; n++)
                need(s->game.dead(n));
        t.a->game.revive(0, 0, 0), c.game.revive(1, 0, 0);
        t.wait(1);
        need(!t.b->game.dead(0) && t.b->game.dead(1) && !t.b->game.dead(2));
    }
}

ObjectId pieceIn(const World &w, int piece, int storey) {
    for (ObjectId id = 1; id < w.slots(); id++)
        if (w.get(id).piece == piece + 1 && w.get(id).box.overlaps(w.levels[size_t(storey)]))
            return id;
    return 0;
}
void things(float way) {
    { // A door, a curtain and a lamp, used by both.
        Pair t("house.txt", way);
        for (Seat *s : {t.a, t.b}) {
            Simulation &g = s->game;
            const ObjectId door = pieceIn(g.world, Door, Street), pane = pieceIn(g.world, Pane, Street);
            const Ground c = g.world.get(door).center();
            g.player.shift(c.x + .7f - g.player.x, c.z + .7f - g.player.z); // Beside it. Where is enough for the rule.
            t.wait(1);
            const unsigned was = t.a->game.world.get(door).flags;
            g.interact(door);
            need(g.world.get(door).flags != was);
            t.until([&] { return t.a->game.world.get(door).flags == t.b->game.world.get(door).flags && t.a->game.world.get(door).flags != was; }, 1, "the same door");
            const Ground w = g.world.get(pane).center();
            g.player.shift(w.x - g.player.x, w.z + .8f - g.player.z);
            t.wait(1);
            const unsigned curtain = t.a->game.world.get(pane).flags;
            g.interact(pane);
            t.until([&] { return t.a->game.world.get(pane).flags == t.b->game.world.get(pane).flags && t.a->game.world.get(pane).flags != curtain; }, 1, "the same curtain");
            for (size_t k = 1; k < g.rooms[0].lamps.size(); k++)
                if (g.rooms[0].lamps[k].jamb) {
                    g.rooms[0].lamps[k].on = !g.rooms[0].lamps[k].on;
                    g.did({Deed::Lit, 0, int(k)});
                    break;
                }
            t.wait(.6);
            t.same();
        }
        // Somebody in the doorway: the other one cannot close it, and sees it open again.
        Simulation &a = t.a->game, &b = t.b->game;
        const ObjectId door = pieceIn(a.world, Door, Street);
        a.set(door, 0, false), b.set(door, 0, false);
        const Ground c = a.world.get(door).center();
        a.player.shift(c.x - a.player.x, c.z - a.player.z);
        b.player.shift(c.x - b.player.x + 1, c.z - b.player.z + 1);
        t.wait(1);
        b.guests[0].player.x += 9; // It does not see who is there.
        b.did({Deed::Turned, door});
        b.set(door, Solid, false);
        need(b.world.get(door).flags & Solid);
        t.until([&] { return !(b.world.get(door).flags & Solid); }, 1, "the door opens again");
        need(!(a.world.get(door).flags & Solid));
    }
    { // Items: one moves them, the other one sees it. Both want the same one, and only one gets it.
        Pair t(hall + "item nail 40 60 30\nitem fire_axe -40 40\nitem bandage 30 20 5\n", way);
        auto find = [&](const Simulation &g, const char *id) {
            ItemId found = 0;
            g.items.each([&](ItemId i, const Item &item) { found = item.type == findItemType(id) && item.place.kind == Place::Floor ? i : found; });
            return found;
        };
        Simulation &a = t.a->game, &b = t.b->game;
        need(b.items.worn(Torso, 1) && b.items.worn(Back, 1) && a.items.worn(Torso, 1) && a.items.worn(Torso, 0) && b.items.carried(1) > .5f);
        const ItemId nails = find(a, "nail"), axe = find(a, "fire_axe");
        need(nails && axe && find(b, "nail") == nails);
        for (Simulation *g : {&a, &b})
            g->player.shift(.2f - g->player.x, .5f - g->player.z);
        t.wait(1);
        b.carrier.order({nails, 12, {Place::Body, 0, 0, 0, 0}});
        const double took = t.until([&] { return b.items.get(nails)->count == 18; }, 9, "part of a stack");
        t.until([&] { return a.items.get(nails)->count == 18 && b.carrier.orders().empty(); }, 1, "the same stack");
        t.same();
        // An axe for two.
        a.carrier.order({axe, 0, Place::worn(MainHand, 0)}), b.carrier.order({axe, 0, Place::worn(MainHand, 1)});
        t.until([&] { return a.carrier.orders().empty() && b.carrier.orders().empty(); }, 9, "both had a try");
        need((a.items.worn(MainHand, 0) == axe) != (a.items.worn(MainHand, 1) == axe));
        need(!(a.items.worn(MainHand, 0) == axe ? b : a).carrier.notice.empty());
        t.wait(.5);
        t.same();
        const int winner = a.items.worn(MainHand, 0) == axe ? 0 : 1;
        for (Simulation *g : {&a, &b})
            t.until([&] { return g->body(winner).held == findItemType("fire_axe") + 1 && g->body(winner).hold == BothHands; }, 2, "the axe in the hands, for both");
        // A shortcut and a star, and a bag that goes with what is in it.
        b.carrier.assign(b.items, 2, b.items.worn(Belt, 1));
        b.like(b.items.worn(Belt, 1), true);
        t.until([&] { return a.items.get(a.items.worn(Belt, 1))->favorite && b.items.get(b.items.worn(Belt, 1))->favorite; }, 1, "the star");
        const ItemId bag = b.items.worn(Back, 1);
        b.carrier.order({bag, 0, Place::floor(0, 0)});
        t.until([&] { return a.items.get(bag)->place.kind == Place::Floor && b.items.get(bag)->place.kind == Place::Floor; }, 9, "the bag on the floor");
        t.same();
        // A list that is no longer the same is noticed, and made right.
        b.items.put(nails, 3, Place::floor(1, 1));
        need(a.items.sum() != b.items.sum());
        const double heals = t.until([&] { return a.items.sum() == b.items.sum(); }, 7, "the same list again");
        printf("  items: taken after %.2f s, and a list that is wrong is right again after %.1f s\n", took, heals);
        // It leaves: what it had stays on the floor.
        const float kg = a.items.carried(1);
        need(kg > 0);
        t.b->net.leave();
        t.seats[1]->game.guests.clear();
        t.until([&] { return !a.guests[1].here && t.a->net.people().size() == 1; }, 2, "one left");
        need(a.items.carried(1) == 0 && a.items.check().empty());
        for (int n = 0; n < Slots; n++)
            need(!a.items.worn(Slot(n), 1));
    }
    { // The stairs of a house, with a zombie after a friend, and somebody who comes when all of it has happened.
        Pair t("zombies:3", way);
        Simulation &a = t.a->game, &b = t.b->game;
        a.tame = true;
        const int up = a.world.has(Upstairs) ? int(Upstairs) : int(Cellar);
        const Flight f = flightTo(b.world, Street, up);
        need(f.id);
        b.player.shift(f.entry.x - b.player.x, f.entry.z - b.player.z);
        t.b->hands = [&](Seat &me, int) { return go(me, me.game.world.level == Street ? f.inner : Ground{f.inner.x + f.moved.x, f.inner.z + f.moved.z}, .1f, {f.inner.x, f.inner.z}); };
        t.until([&] { return b.world.level == up; }, 12, "a friend on the other storey");
        t.until([&] { return a.guests[1].storey == up; }, 1, "and seen there");
        need(b.guests[0].storey == Street && a.guests[1].well < 0);
        t.stay(*t.b);
        for (const Box &level : {a.world.levels[size_t(up)]})
            need(a.guests[1].player.x > level.x && a.guests[1].player.x < level.right);
        const ObjectId door = pieceIn(a.world, Door, Street);
        a.set(door, a.world.get(door).flags & Solid ? 0u : unsigned(Solid), false), a.did({Deed::Turned, door});
        a.light(0, 1, !a.rooms[0].lamps[1].on), a.did({Deed::Lit, 0, 1});
        a.items.put(a.items.worn(Belt, 0), 0, Place::floor(a.player.x, a.player.z));
        t.wait(1);
        Seat &c = t.guest("Late");
        t.together();
        t.wait(.5);
        need(c.game.guests[1].storey == up && c.game.guests[1].name == "Ana" && c.game.guests[0].name == "Hosts" && c.net.people().size() == 3);
        need(c.game.dummies.size() == a.dummies.size());
        t.same();
        need(c.game.world.get(door).flags == a.world.get(door).flags && c.game.rooms[0].lamps[1].on == a.rooms[0].lamps[1].on);
        // It leaves, and comes back. A new look is seen by everybody.
        c.net.end(c.game);
        need(c.game.guests.empty() && !c.game.follows && !c.game.carrier.asks && c.game.carrier.who == 0);
        for (int i = 0; i < 120; i++) // Alone it goes on with what was there.
            c.game.step({});
        c.net.join(t.a->line.me);
        t.together();
        b.noises.clear();
        t.b->net.wear("carla");
        t.until([&] { return a.guests[1].look == "carla" && c.game.guests[1].look == "carla"; }, 1, "the new look");
        t.a->net.wear("leo");
        t.until([&] { return b.guests[0].look == "leo" && c.game.guests[0].look == "leo"; }, 1, "and of who opened the world");
        t.wait(.5);
        t.same();
        // Another map takes everybody along.
        t.text = sceneText("zombies:9");
        Table::open(*t.a, t.text, 0);
        t.a->net.changeMap(a, t.text, "another", {a.player.x, a.player.z, 0});
        t.together();
        t.until([&] { return b.dummies.size() == a.dummies.size() && c.game.dummies.size() == a.dummies.size() && !a.dummies.empty(); }, 5, "the zombies of the new map");
        t.wait(1);
        t.same();
        need(b.items.worn(Torso, 1) && b.items.worn(Torso, 2) && c.net.mapTitle == "another");
        for (size_t i = 0; i < a.dummies.size(); i++)
            need(b.dummies[i].storey == a.dummies[i].storey && hypotf(b.dummies[i].player.x - a.dummies[i].player.x, b.dummies[i].player.z - a.dummies[i].player.z) < .5f);
    }
    { // A lift, with somebody in it who asks for a storey and somebody who waits outside.
        Pair t("building:construction:7", way);
        Simulation &a = t.a->game, &b = t.b->game;
        need(!a.lifts.all.empty());
        const World::Stop stop = a.world.stops[Street][0];
        const Ground cabin = a.world.get(stop.cabin).center(), door = a.world.get(stop.door).center();
        const float dx = door.x - cabin.x, dz = door.z - cabin.z, far = hypotf(dx, dz);
        const Ground before{door.x + dx / far * .9f, door.z + dz / far * .9f};
        for (Simulation *g : {&a, &b})
            g->player.shift(before.x - g->player.x + (g == &a ? .5f * dz / far : 0), before.z - g->player.z + (g == &a ? .5f * dx / far : 0));
        t.wait(1);
        b.interact(stop.door);
        t.until([&] { return a.lifts.all[0].state == Lifts::Open && b.lifts.all[0].state == Lifts::Open; }, 4, "the doors open for both");
        t.b->hands = [&](Seat &me, int) { return go(me, cabin, .12f, before); };
        t.until([&] { return b.lifts.inside == 0; }, 5, "in the cabin");
        t.wait(.5);
        int height = 0;
        for (int n = 0; n < a.world.storeys(); n++)
            if (a.world.has(n) && a.world.heights[size_t(n)] == 3 && Lifts::stop(a.world, 3, 0))
                height = 3;
        need(height == 3);
        bool asked = false;
        t.b->hands = [&](Seat &me, int) { Command c = go(me, at(me.game.player), 1, before); c.lift = asked ? Lifts::nowhere : 3; asked = true; return c; };
        t.until([&] { return b.world.level == b.world.at(3); }, 14, "on the third storey");
        t.until([&] { return a.guests[1].storey == a.world.at(3) && a.world.level == Street; }, 1, "seen there");
        t.until([&] { return b.lifts.all[0].state == Lifts::Open && !(b.world.get(b.world.stops[size_t(b.world.level)][0].door).flags & Solid); }, 4, "the doors open up there");
        t.stay(*t.b);
        a.interact(stop.door); // The other one calls it, but there is somebody in it with the door open.
        t.until([&] { return a.lifts.all[0].at == 0 && a.lifts.all[0].state == Lifts::Open; }, 20, "it comes back");
        t.until([&] { return b.world.level == Street; }, 1, "with who was in it");
        t.wait(.5);
        t.same();
        printf("  a lift with a friend in it: there and back\n");
    }
}
// Who may come in, and how it ends.
void doorway() {
    Table t;
    Seat &a = t.host("debug.txt");
    for (int i = 0; i < 9; i++)
        t.guest("One");
    t.together();
    need(a.net.people().size() == 10);
    Seat &extra = t.guest("Too many");
    t.until([&] { return extra.net.state == Session::Off; }, 5, "the game is full");
    need(extra.net.ended == "That game is full.");
    a.net.kick(t.seats[3]->game.me());
    t.until([&] { return a.net.people().size() == 9 && t.seats[3]->net.state == Session::Off; }, 2, "one is removed");
    need(t.seats[3]->net.ended == "You were removed from the game.");
    t.seats[3]->net.join(a.line.me);
    t.until([&] { return t.seats[3]->net.state == Session::Off; }, 5, "and stays out");
    need(t.seats[3]->net.ended == "You were removed from that game.");
    // One whose computer stops: the others notice.
    const int silent = t.seats[4]->game.me();
    t.seats[4]->air.loss = 2;
    t.until([&] { return a.net.people().size() == 8; }, 17, "one lost the connection");
    need(!a.game.guests[size_t(silent)].here);
    t.until([&] { return t.seats[4]->net.state == Session::Off; }, 1, "it knows too");
    need(t.seats[4]->net.ended.find("was lost") != std::string::npos);
    // A search finds it, and nobody answers where there is nothing.
    Seat &looks = t.sit("Looks");
    looks.net.also = a.line.me;
    looks.net.search(true);
    t.until([&] { return looks.net.found.size() == 1; }, 3, "the game is found");
    need(looks.net.found[0].name == "Hosts" && looks.net.found[0].people == 8 && looks.net.found[0].same() && looks.net.found[0].map == "debug.txt");
    looks.net.join({0x0a00ff01, 9});
    t.until([&] { return looks.net.state == Session::Off; }, 12, "no answer");
    need(looks.net.ended.rfind("No answer from 10.0.255.1:9", 0) == 0);
    // Another version stays out, and says which one.
    looks.net.says = "0.21";
    looks.net.join(a.line.me);
    t.until([&] { return looks.net.state == Session::Off; }, 5, "another version");
    need(looks.net.ended == "That game is version 0.20 and this one is 0.21. Everybody needs the same one.");
    looks.net.says = Session::version;
    looks.net.name = "  \x01 A name that is much longer than\xc3\xa7\xc3\xa3o ", looks.net.look = "nobody";
    looks.net.join(a.line.me);
    t.until([&] { return looks.net.state == Session::Playing && a.game.present(looks.game.me()); }, 5, "one with an odd name");
    need(a.game.guests[size_t(looks.game.me())].name == "A name that is much longer than");
    a.net.leave();
    t.until([&] { return std::all_of(t.seats.begin(), t.seats.end(), [](auto &s) { return s->net.state == Session::Off; }); }, 3, "it closes for everybody");
    need(t.seats[1]->net.ended == "Hosts closed the game.");
    // Opened in the middle of a game: what was already changed there is also for who comes.
    {
        Table u;
        Seat &first = u.sit("Hosts");
        u.text = sceneText("zombies:3"), u.title = "later";
        Table::open(first, u.text, 0);
        const ObjectId door = pieceIn(first.game.world, Door, Street);
        first.game.set(door, first.game.world.get(door).flags & Solid ? 0u : unsigned(Solid), false);
        first.game.light(0, 2, !first.game.rooms[0].lamps[2].on);
        first.game.items.put(first.game.items.worn(Torso, 0), 0, Place::floor(first.game.player.x, first.game.player.z));
        for (int i = 0; i < 600; i++)
            first.game.step({});
        need(first.net.host(first.game, u.text, u.title, {first.game.player.x, first.game.player.z, 0}).empty());
        Seat &second = u.guest("Ana");
        u.together();
        u.wait(.5);
        u.same();
        need(second.game.world.get(door).flags == first.game.world.get(door).flags && second.game.items.worn(Torso, 1));
        first.net.end(first.game);
        need(first.game.guests.empty() && first.game.items.check().empty());
        for (int i = 0; i < 600; i++)
            first.game.step({});
    }
    printf("  full, removed, silent, found and closed\n");
}
// Whatever arrives, nothing breaks: real packets with wrong bytes, and nonsense.
void nonsense(unsigned seed, double seconds) {
    Pair t("zombies:3", .01f);
    struct Liar : Mail { // Between a computer and its mail.
        Mail *under = nullptr;
        unsigned dice = 1;
        unsigned roll(unsigned n) { return dice = dice * 1664525u + 1013904223u, (dice >> 8) % n; }
        bool on = false;
        bool send(const Address &to, const uint8_t *data, size_t size) override {
            const bool instead = on && roll(12) == 0; // Otherwise the good one came first, and the others are of no use.
            if (!instead)
                under->send(to, data, size);
            if (!on)
                return true;
            std::vector<uint8_t> copy(data, data + size);
            for (int i = 0; i < 3; i++) {
                std::vector<uint8_t> bad = copy;
                const int how = int(roll(4));
                const size_t from = how == 3 ? 3 : 7; // The token stays, so that it gets further in.
                for (unsigned k = 1 + roll(6); k--;)
                    bad[from + roll(unsigned(bad.size() - from))] = uint8_t(roll(256));
                if (how == 1)
                    bad.resize(7 + roll(unsigned(bad.size() - 6)));
                if (how == 2)
                    for (size_t k = 17; k < bad.size(); k++)
                        bad[k] = uint8_t(roll(256));
                under->send(to, bad.data(), bad.size());
            }
            return true;
        }
        int receive(Address &from, uint8_t *data, size_t room) override { return under->receive(from, data, room); }
    } liars[2];
    for (int i : {0, 1})
        liars[i].under = &t.seats[size_t(i)]->air, liars[i].dice = seed + unsigned(i) * 99, t.seats[size_t(i)]->net.mail = &liars[i], liars[i].on = true;
    std::vector<Route> routes{Route::random(seed, 120 * 200), Route::random(seed + 1, 120 * 200)};
    for (size_t i : {0, 1})
        t.seats[i]->hands = [&, i](Seat &me, int step) {
            Command c;
            routes[i].next(c);
            c.ready = step / 60 % 2, c.action = c.ready ? int(Cross) : 0, c.use = step % 50 == 0;
            me.why.clear();
            return c;
        };
    const double until = t.now + seconds;
    int games = 1;
    while (t.now < until) {
        t.frame();
        for (auto &s : t.seats)
            s->why.clear();
        if (t.b->net.state == Session::Off && t.a->net.state == Session::Hosting) { // It ended with that: it comes back.
            t.b->game.guests.clear();
            t.b->net.join(t.a->line.me);
            games++;
        }
    }
    need(t.a->net.state == Session::Hosting);
    liars[0].on = liars[1].on = false;
    printf("  %.0f s of wrong packets: %d games\n", seconds, games);
}
// The same over the real sockets of this computer.
void sockets() {
    Table t;
    Seat a, b;
    t.text = sceneText("debug.txt");
    Table::open(a, t.text, 0);
    uint16_t port = 0;
    for (uint16_t p = 27791; p < 27850 && !port; p++)
        if (a.net.host(a.game, t.text, "debug", {0, 0, 0}, p).empty())
            port = p;
    need(port && a.net.port() == port);
    Session twice;
    Simulation other;
    Table::open(b, t.text, 0);
    need(twice.host(other, t.text, "x", {}, port).find("in use") != std::string::npos);
    b.net.name = "Real", b.net.look = "ana";
    Address to;
    need(Address::parse("127.0.0.1", port, to));
    b.net.join(to);
    const auto begins = std::chrono::steady_clock::now();
    auto now = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - begins).count(); };
    Seat *both[] = {&a, &b};
    auto run = [&](double seconds, const std::function<bool()> &done) {
        for (const double end = now() + seconds; now() < end && !done();) {
            for (Seat *s : both) {
                s->net.listen(s->game, now());
                if (s->net.mapWaits) {
                    const std::string map = s->net.mapText;
                    Table::open(*s, map, s->game.me());
                    s->net.opened(s->game);
                }
                Command c;
                c.x = 1;
                s->net.before(s->game), s->game.step(c), s->net.after(s->game), s->net.flush(now());
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(8));
        }
        return done();
    };
    need(run(5, [&] { return a.game.present(1) && b.game.present(0); }));
    need(run(3, [&] { return fabsf(a.game.guests[1].player.x - b.game.player.x) < .3f && a.game.guests[1].player.x > 1; }));
    need(a.game.guests[1].name == "Real");
    b.net.leave();
    need(run(3, [&] { return !a.game.present(1); }));
    printf("  real sockets on port %u, %zu kB. This computer has %zu networks\n", port, (a.net.sent + b.net.sent) / 1000, Udp::adapters().size());
}
}
int main(int count, char **args) {
    const std::string only = count > 1 ? args[1] : "";
    auto asked = [&](const char *name) { return only.empty() || only == name; };
    if (asked("bytes"))
        bytes(), printf("bytes ok\n");
    if (asked("link")) {
        printf("messages:\n");
        messages(0, 0, 0, 1);
        messages(.02f, .01f, .01f, 2);
        messages(.06f, .08f, .05f, 3);
        messages(.15f, .1f, .2f, 4);
    }
    if (asked("pace")) {
        printf("pictures:\n");
        pace(.001f, .002f, 0, 1);
        pace(.03f, .02f, .01f, 1);
        pace(.08f, .12f, .05f, 1);
        pace(.03f, .02f, .01f, .97f);
    }
    if (asked("crowd")) {
        printf("games:\n");
        crowd("debug.txt", 1, .001f, .001f, 0, 30);
        crowd("zombies:3", 2, .02f, .015f, .01f, 60);
        crowd("zombie_call.txt", 3, .05f, .05f, .05f, 60);
        crowd("building:construction:7", 2, .03f, .01f, .01f, 40);
        crowd("zombies:9", 9, .03f, .02f, .01f, 30);
    }
    for (float way : {.0005f, .03f, .09f})
        if (asked("fights"))
            printf("fights, %.0f ms each way:\n", way * 1000), fights(way);
    for (float way : {.0005f, .04f})
        if (asked("things"))
            printf("things, %.0f ms each way:\n", way * 1000), things(way);
    if (asked("doorway"))
        printf("who comes in:\n"), doorway();
    if (asked("nonsense"))
        printf("nonsense:\n"), nonsense(count > 2 ? unsigned(atoi(args[2])) : 1, count > 3 ? atof(args[3]) : 40);
    if (asked("sockets"))
        printf("sockets:\n"), sockets();
    printf("network ok\n");
}
