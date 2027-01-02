#include "session.h"
#include "pack.h"
#include <random>

namespace {
constexpr uint16_t mark = 0xED20; // Begins every packet of the game.
enum Kind : uint8_t { Ask = 1, Here, Join, Welcome, No, Data, Bye };
enum Why : uint8_t { Left, Closed, Kicked, Silent };
// Messages. The first ones are of number 0, and the others of a friend.
enum Said : uint8_t { Map = 1, Begun, People, Changed, Refused, Sum, LiftNow, Thing, Lamp, Ready, Ride, Summon, Blow, Want, Like, LooksLike, Again };
enum Entry : uint8_t { Somebody = 1, Creature };
constexpr size_t askSize = 120;    // An answer is never longer than the question, so nobody is flooded in our name.
constexpr uint32_t zombiesMost = 1024;
constexpr double patience = 15;    // Seconds without news. After that the other one is gone.

Encoder letterOf(Kind kind) {
    Encoder w;
    w.raw(mark, 2), w.raw(kind, 1);
    return w;
}
Encoder messageOf(Said what) {
    Encoder w;
    w.raw(what, 1);
    return w;
}
uint32_t chance() {
    static std::random_device source;
    uint32_t n = source();
    return n ? n : 1;
}
template <class S> void exchange(S &s, Hurt &h) {
    uint8_t how = uint8_t(h.harm | h.fromRight << 2 | h.low << 3), path = uint8_t(h.path + 1), bare = uint8_t(h.bare + 1);
    s.u8(how), s.u8(path), s.u8(bare);
    s.near(h.reach, 0, 3), s.near(h.force, 0, 1);
    h.harm = std::min(how & 3, int(Pierce)), h.fromRight = how & 4, h.low = how & 8;
    h.path = path <= SideBlows ? path - 1 : -1, h.bare = bare <= LowKick - Jab + 1 ? bare - 1 : -1;
}
template <class S> void exchange(S &s, Items::Change &c) {
    uint8_t kind = c.kind, where = c.to.kind;
    s.u8(kind), s.number(c.item), s.number(c.count, Items::maxCount);
    c.kind = Items::Change::Kind(kind < Items::Change::Kinds ? kind : 0);
    if (c.kind == Items::Change::Liked)
        return;
    s.u8(where), s.u8(c.to.slot), s.number(c.to.id);
    c.to.kind = where < Place::Body ? Place::Kind(where) : Place::None;
    if (c.to.kind == Place::Floor)
        s.real(c.to.x), s.real(c.to.z);
}
template <class S> void exchange(S &s, Lifts::Lift &l) {
    uint8_t how = uint8_t(l.state | l.ordered << 3);
    uint16_t at = uint16_t(l.at + 500), to = uint16_t(l.to + 500);
    s.u8(how), s.u16(at), s.u16(to), s.fine(l.clock, 0, 60), s.near(l.total, 0, 12.7f);
    l.state = Lifts::State(std::min(how & 7, int(Lifts::Moving))), l.ordered = how & 8;
    l.at = int(at) - 500, l.to = int(to) - 500;
}
template <class S> void exchange(S &s, Noise &n, const World &world) {
    uint8_t id = n.id;
    s.u8(id), s.number(n.storey, uint32_t(world.storeys()));
    if (s.bad || !world.has(n.storey)) {
        s.bad = true;
        return;
    }
    n.id = id <= sound::Choke ? sound::Id(id) : sound::None;
    const Box r = world.levels[n.storey];
    s.fine(n.x, r.x - 2, r.right + 2), s.fine(n.z, r.z - 2, r.front + 2), s.near(n.power, 0, 2), s.number(n.look);
}
template <class S> void exchange(S &s, Simulation::Spill &p) {
    uint32_t who = uint32_t(p.who < 0 ? -2 * p.who - 1 : 2 * p.who);
    s.number(who, 2 * zombiesMost);
    p.who = who & 1 ? -int(who / 2) - 1 : int(who / 2);
    s.near(p.y, 0, 2.5f), s.near(p.goX, -1, 1), s.near(p.goZ, -1, 1), s.near(p.force, 0, 1.5f), s.flag(p.dies);
}
std::string cleaned(const std::string &text, size_t most) { // Of somebody else, to be drawn here.
    std::string s;
    for (char c : text)
        if (const char seen = uint8_t(c) < 32 || c == 127 ? ' ' : c; seen != ' ' || !s.empty())
            s += seen;
    if (s.size() > most) {
        while (most && uint8_t(s[most]) >> 6 == 2) // Never half a letter.
            most--;
        s.resize(most);
    }
    while (!s.empty() && s.back() == ' ')
        s.pop_back();
    return s.empty() ? "Survivor" : s;
}
}
// --- to begin and to end ------------------------------------------------------------------------------------------------
std::string Session::host(Simulation &game, const std::string &text, const std::string &title, const Start &entry, uint16_t port) {
    end(game);
    searching = false;
    if (!mail)
        if (const std::string wrong = socket.open(port); !wrong.empty())
            return wrong;
    state = Hosting, secret = chance(), ended.clear(), banned.clear(), name = cleaned(name, 32);
    announced = -9;
    begin(game, 0);
    changeMap(game, text, title, entry);
    return {};
}
void Session::join(const Address &to) {
    leave();
    ended.clear();
    if (!mail && !socket.isOpen())
        if (ended = socket.open(0); !ended.empty())
            return;
    state = Calling, goal = to, nonce = chance(), cookie = 0, name = cleaned(name, 32);
    calledAt = -1, asked = -9;
}
void Session::leave() {
    if (online())
        for (auto &p : peers) {
            Encoder w = letterOf(Bye);
            w.u32(p->token), w.raw(state == Hosting ? Closed : Left, 1);
            for (int i = 0; i < 3; i++) // Nobody answers: if all get lost, the silence says it.
                post(p->at, w);
        }
    peers.clear();
    state = Off, mapWaits = false, mapText.clear();
    if (!searching)
        socket.close();
    news++;
}
void Session::finish(const std::string &why) {
    peers.clear();
    state = Off, mapWaits = false, mapText.clear();
    ended = why;
    if (!searching)
        socket.close();
    news++;
}
void Session::end(Simulation &game) {
    leave();
    if (game.guests.empty())
        return;
    if (!game.follows)
        for (int n = 1; n < most; n++)
            if (game.guests[size_t(n)].here)
                game.part(n);
    game.release();
    game.guests.clear(), game.ghosts.clear(), game.deeds.clear(), game.told.clear(), game.shed.clear();
    game.follows = game.carrier.asks = game.items.tells = false;
    game.carrier.cancel();
    game.carrier.who = 0;
    game.items.changes.clear();
}
void Session::begin(Simulation &game, int me) {
    game.guests.assign(most, {});
    game.carrier.cancel();
    game.carrier.who = uint32_t(me);
    game.follows = game.carrier.asks = me != 0;
    game.items.tells = me == 0;
    game.freed = 0;
    for (Dummy &d : game.dummies)
        d.prey = 0;
    for (Source &s : sources)
        s.forget();
    dead.clear(), named.clear(), notes.clear();
    steps = 0, serial = 0;
    news++;
}
void Session::changeMap(Simulation &game, const std::string &text, const std::string &title, const Start &entry) {
    serial = uint8_t(serial % 250 + 1);
    packed = pack(text);
    mapTitle = title, mapEntry = entry;
    // What is no longer as the text says: for who comes in the middle of a game.
    Simulation fresh;
    Start ignored;
    readScene(text, fresh.world, ignored, &fresh.items);
    fresh.findRooms();
    turned.clear(), lit.clear();
    for (ObjectId id = 1; id < fresh.world.slots() && id < game.world.slots(); id++)
        if (const Fixture &a = fresh.world.get(id), &b = game.world.get(id); (a.piece == Door + 1 || a.piece == Pane + 1) && a.flags != b.flags)
            turned.push_back(id);
    for (size_t i = 0; i < fresh.rooms.size() && i < game.rooms.size(); i++)
        for (size_t k = 1; k < fresh.rooms[i].lamps.size() && k < game.rooms[i].lamps.size(); k++)
            if (fresh.rooms[i].lamps[k].on != game.rooms[i].lamps[k].on)
                lit.push_back({int(i), int(k)});
    first = std::move(fresh.items);
    lifts = game.lifts.all;
    game.items.tells = true;
    game.items.changes.clear(), game.deeds.clear(), game.told.clear(), game.shed.clear();
    for (int n = 1; n < most; n++)
        game.guests[size_t(n)] = {};
    for (Source &s : sources)
        s.forget();
    for (auto &p : peers) {
        p->ready = false;
        tellMap(game, *p);
    }
    news++;
}
void Session::kick(int number) {
    for (auto &p : peers)
        if (p->number == number && state == Hosting) {
            banned.push_back(p->at.ip);
            p->out = true; // listen() drops it.
        }
}
void Session::wear(const std::string &character) {
    look = character;
    if (state == Hosting)
        tellPeople();
    else if (state == Playing) {
        Encoder w = messageOf(LooksLike);
        w.text(look, 40);
        peers[0]->link.send(w.bytes);
    }
}
std::vector<Session::Person> Session::people() const {
    std::vector<Person> all;
    if (state == Hosting) {
        all.push_back({0, name, look});
        for (auto &p : peers)
            all.push_back({p->number, p->name, p->look, p->link.rtt(), p->ready});
    } else if (state == Playing)
        all = named;
    return all;
}
float Session::mapProgress() const {
    return peers.empty() || state != Playing ? 0 : mapWaits || serial ? 1 : std::min(.99f, float(peers[0]->link.arriving()) / 200000);
}
Mail &Session::way() {
    if (mail || !lag)
        return mail ? *mail : socket;
    lag->under = &socket, lag->now = clock;
    return *lag;
}
// --- packets ------------------------------------------------------------------------------------------------------------
void Session::post(const Address &to, const Encoder &w) {
    sent += w.bytes.size();
    way().send(to, w.bytes.data(), w.bytes.size());
}
// What only somebody who really gets mail at that address can know. It needs no memory of who asked.
uint32_t Session::stamp(const Address &at, uint32_t nonce, int ago) const {
    uint32_t h = secret ^ uint32_t(int64_t(clock / 10) - ago);
    for (uint32_t v : {at.ip, uint32_t(at.port), nonce})
        h = (h ^ v) * 2654435761u, h ^= h >> 15, h *= 2246822519u, h ^= h >> 13;
    return h ? h : 1;
}
void Session::listen(Simulation &game, double now) {
    clock = now;
    if (calledAt < 0)
        calledAt = now;
    uint8_t data[2048];
    Address from;
    for (int count = 0, n; count < 4000 && (state != Off || searching) && (n = way().receive(from, data, sizeof data)) >= 0; count++) {
        received += size_t(n);
        Decoder in(data, size_t(n));
        uint16_t begins;
        uint8_t kind;
        uint32_t token;
        in.u16(begins), in.u8(kind);
        if (in.bad || begins != mark)
            continue;
        if (kind != Data && kind != Bye) {
            in.at--;
            letter(game, from, in);
            continue;
        }
        in.u32(token);
        size_t i = 0;
        while (i < peers.size() && !(peers[i]->at == from && peers[i]->token == token))
            i++;
        if (in.bad || i == peers.size() || !token)
            continue;
        if (kind == Bye) {
            const uint32_t why = in.raw(1);
            if (state == Hosting)
                drop(game, i, peers[i]->name + " left", Left);
            else
                finish(why == Kicked ? "You were removed from the game." : why == Silent ? "The connection with " + peers[0]->name + " was lost." : peers[0]->name + " closed the game.");
            continue;
        }
        if (peers[i]->link.unpack(in, now) && in.left())
            picture(game, *peers[i], in);
    }
    for (size_t i = 0; i < peers.size();) {
        Peer &p = *peers[i];
        const size_t count = peers.size();
        while (!p.link.inbox.empty() && !mapWaits && count == peers.size()) {
            const Bytes message = std::move(p.link.inbox.front());
            p.link.inbox.pop_front();
            Decoder in(message);
            said(game, p, in);
        }
        if (count != peers.size()) // It ended with that.
            continue;
        // A slow computer says nothing while it opens the map.
        const bool gone = p.link.quiet(now) > (p.ready || state == Playing ? patience : 4 * patience);
        if (state == Hosting && (p.out || gone))
            drop(game, i, p.name + (p.out ? " was removed" : " lost the connection"), p.out ? Kicked : Silent);
        else if (state == Playing && gone)
            finish("The connection with " + p.name + " was lost.");
        else
            i++;
    }
    if (state == Calling && now - calledAt > 9)
        finish(heardAt > calledAt ? "The game at " + goal.text() + " did not let you in."
                                  : "No answer from " + goal.text() + ". The game has to be open there, and its firewall has to let UDP port " + std::to_string(goal.port) + " in.");
    found.erase(std::remove_if(found.begin(), found.end(), [&](const Found &f) { return now - f.seen > 7; }), found.end());
}
void Session::flush(double now) {
    clock = now;
    for (auto &p : peers) {
        size_t i = 0;
        for (int burst = 0; burst < 60; burst++) {
            Encoder w = letterOf(Data);
            w.u32(p->token);
            const Bytes *picture = i < p->pictures.size() ? &p->pictures[i++] : nullptr;
            if (!p->link.pack(w, now, picture))
                break;
            post(p->at, w);
        }
        p->pictures.clear();
    }
    if (state == Calling && now - asked > .5) {
        asked = now;
        Encoder w = letterOf(cookie ? Join : Ask);
        std::string mine = says;
        w.text(mine, 12), w.u32(nonce);
        if (cookie) {
            std::string who = name, as = look;
            w.u32(cookie), w.text(who, 32), w.text(as, 40);
        }
        w.bytes.resize(std::max(w.bytes.size(), askSize));
        post(goal, w);
    }
    if ((state == Hosting || searching) && now - looked > 10)
        looked = now, cards = Udp::adapters();
    // Whoever looks for games asks on every network. Who has one says so too, from the port of the game: some VPNs only
    // let in what answers to a port that asked first.
    const bool tells = state == Hosting && now - announced > 5, asks = searching && now - announced > 1.5;
    if (!tells && !asks)
        return;
    announced = now;
    Encoder w = letterOf(tells ? Here : Ask);
    std::string mine = says;
    uint32_t none = 0;
    w.text(mine, 12), w.u32(asks ? nonce : none);
    w.bytes.resize(std::max(w.bytes.size(), asks ? askSize : size_t(24)));
    std::vector<Address> all{{0xffffffff, usual}};
    for (const Adapter &a : cards)
        if (a.all)
            all.push_back({a.all, usual});
    if (asks) {
        all.push_back({0x7f000001, usual});
        if (!mail)
            for (uint32_t ip : Udp::neighbours())
                all.push_back({ip, usual});
        if (also.ip)
            all.push_back(also);
    }
    for (const Address &a : all)
        post(a, w);
}
void Session::search(bool on) {
    if (on == searching)
        return;
    searching = on;
    found.clear();
    announced = -9, nonce = chance();
    if (on && !mail && !socket.isOpen())
        socket.open(0);
    if (!on && state == Off)
        socket.close();
}
void Session::letter(Simulation &game, const Address &from, Decoder &in) {
    const bool whole = in.left() >= askSize - 2;
    uint8_t kind;
    std::string theirs, who, map;
    uint32_t n = 0, token = 0;
    in.u8(kind);
    if (kind == Welcome || kind == No) {
        in.u32(n);
        if (in.bad || state != Calling || from != goal || n != nonce)
            return;
        heardAt = clock;
        uint8_t number = 0;
        if (kind == No) {
            in.text(who, 90);
            finish(in.bad ? "The game did not let you in." : cleaned(who, 90));
            return;
        }
        in.u32(token), in.u8(number);
        if (in.bad || !token || !number || number >= most)
            return;
        peers.clear();
        peers.push_back(std::make_unique<Peer>());
        Peer &p = *peers[0];
        p.at = from, p.token = token, p.name = "The other computer";
        p.link.open(clock);
        state = Playing;
        begin(game, number);
        return;
    }
    in.text(theirs, 12), in.u32(n);
    if (in.bad)
        return;
    if (kind == Ask && state == Hosting && whole) {
        Encoder w = letterOf(Here);
        std::string mine = says, me = name, title = mapTitle;
        uint32_t pass = stamp(from, n, 0);
        uint8_t here = uint8_t(peers.size() + 1), room = most;
        w.text(mine, 12), w.u32(n), w.u32(pass), w.text(me, 32), w.text(title, 48), w.u8(here), w.u8(room);
        post(from, w);
    } else if (kind == Here && n && n == nonce) {
        uint8_t here = 0, room = 0;
        in.u32(token), in.text(who, 32), in.text(map, 48), in.u8(here), in.u8(room);
        if (in.bad)
            return;
        if (from == goal)
            heardAt = clock;
        if (state == Calling && from == goal && !cookie) {
            if (theirs != says)
                finish("That game is version " + cleaned(theirs, 12) + " and this one is " + says + ". Everybody needs the same one.");
            else
                cookie = token, asked = -9;
        }
        if (searching) {
            auto at = std::find_if(found.begin(), found.end(), [&](const Found &f) { return f.at == from; });
            // The same one may answer through two networks: once is enough.
            if (at == found.end())
                at = std::find_if(found.begin(), found.end(), [&](const Found &f) { return f.name == cleaned(who, 32) && f.at.port == from.port && f.map == map; });
            if (at == found.end() && found.size() < 30)
                found.push_back({from, cleaned(who, 32)}), at = found.end() - 1;
            if (at != found.end())
                at->map = cleaned(map, 48), at->version = theirs, at->people = here, at->most = room, at->seen = clock;
        }
    } else if (kind == Join && state == Hosting && whole) {
        in.u32(token), in.text(who, 32), in.text(map, 40);
        if (in.bad || theirs != says || (token != stamp(from, n, 0) && token != stamp(from, n, 1)))
            return;
        welcome(game, from, n, cleaned(who, 32), map);
    }
}
void Session::welcome(Simulation &game, const Address &from, uint32_t n, const std::string &who, const std::string &character) {
    auto answer = [&](const Peer &p) {
        Encoder w = letterOf(Welcome);
        uint32_t token = p.token;
        uint8_t number = uint8_t(p.number);
        w.u32(n), w.u32(token), w.u8(number);
        post(from, w);
    };
    for (size_t i = 0; i < peers.size(); i++)
        if (peers[i]->at == from) {
            if (peers[i]->nonce == n) {
                answer(*peers[i]); // The first answer got lost.
                return;
            }
            drop(game, i, peers[i]->name + " left", Left);
            break;
        }
    bool taken[most] = {true};
    for (auto &p : peers)
        taken[p->number] = true;
    const int number = int(std::find(taken, taken + most, false) - taken);
    std::string why = std::find(banned.begin(), banned.end(), from.ip) != banned.end() ? "You were removed from that game." : number == most ? "That game is full." : "";
    if (!why.empty()) {
        Encoder w = letterOf(No);
        w.u32(n), w.text(why, 90);
        post(from, w);
        return;
    }
    peers.push_back(std::make_unique<Peer>());
    Peer &p = *peers.back();
    p.at = from, p.nonce = n, p.token = chance(), p.number = number, p.name = who, p.look = character;
    p.link.open(clock);
    answer(p);
    tellPeople();
    tellMap(game, p);
    news++;
}
void Session::drop(Simulation &game, size_t i, const std::string &why, uint8_t reason) {
    Peer &p = *peers[i];
    const int number = p.number;
    if (reason != Left) {
        Encoder w = letterOf(Bye);
        uint32_t token = p.token;
        w.u32(token), w.raw(reason, 1);
        for (int k = 0; k < 3; k++)
            post(p.at, w);
    }
    peers.erase(peers.begin() + long(i));
    if (game.guests[size_t(number)].here || p.ready)
        game.part(number);
    sources[number].forget();
    notes.push_back(why);
    tellPeople();
    news++;
}
// --- messages -----------------------------------------------------------------------------------------------------------
void Session::tellAll(const Encoder &w) {
    for (auto &p : peers)
        if (p->ready)
            p->link.send(w.bytes);
}
void Session::tellPeople() {
    Encoder w = messageOf(People);
    uint8_t count = uint8_t(peers.size() + 1);
    w.u8(count);
    for (Person &p : people()) {
        uint16_t ping = uint16_t(std::min(p.ping, 9.f) * 1000);
        w.number(p.number), w.text(p.name, 32), w.text(p.look, 40), w.u16(ping), w.flag(p.ready);
    }
    for (auto &p : peers)
        p->link.send(w.bytes);
}
void Session::tellMap(Simulation &, Peer &p) {
    Encoder w = messageOf(Map);
    w.u8(serial), w.text(mapTitle, 48), w.real(mapEntry.x), w.real(mapEntry.z), w.real(mapEntry.aim);
    w.bytes.insert(w.bytes.end(), packed.begin(), packed.end());
    p.link.send(w.bytes);
}
void Session::tellItems(Simulation &game, Peer &p) {
    Encoder w = messageOf(Again);
    game.items.write(w, first);
    p.link.send(w.bytes);
}
void Session::tellState(Simulation &game, Peer &p) {
    Encoder w = messageOf(Begun);
    uint32_t count = uint32_t(turned.size());
    w.u8(serial), w.number(count);
    for (uint32_t id : turned) {
        uint8_t flags = uint8_t(game.world.get(id).flags);
        w.number(id), w.u8(flags);
    }
    count = uint32_t(lit.size());
    w.number(count);
    for (auto [storey, room] : lit) {
        bool on = game.rooms[size_t(storey)].lamps[size_t(room)].on;
        w.number(storey), w.number(room), w.flag(on);
    }
    count = uint32_t(game.lifts.all.size());
    w.number(count);
    for (Lifts::Lift l : game.lifts.all)
        exchange(w, l);
    game.items.write(w, first);
    p.link.send(w.bytes);
}
void Session::tellLift(Simulation &game, size_t k, Peer *only) {
    Encoder w = messageOf(LiftNow);
    Lifts::Lift l = game.lifts.all[k];
    w.number(k), exchange(w, l);
    only ? only->link.send(w.bytes) : tellAll(w);
}
// What happened to the items since the last time, done by one of them.
void Session::carry(Simulation &game) {
    if (state == Hosting) {
        for (Items::Change c : std::exchange(game.items.changes, {})) {
            Encoder w = messageOf(Changed);
            uint8_t who = 0;
            w.u8(who), exchange(w, c);
            tellAll(w);
        }
        for (size_t k = 0; k < game.lifts.all.size(); k++) {
            lifts.resize(game.lifts.all.size());
            const Lifts::Lift &now = game.lifts.all[k];
            Lifts::Lift &was = lifts[k];
            if (now.state != was.state || now.at != was.at || now.to != was.to || now.ordered != was.ordered)
                tellLift(game, k, nullptr);
            was = now;
        }
    }
    for (const Deed &d : std::exchange(game.deeds, {})) {
        Encoder w;
        uint32_t id = d.id;
        int number = d.number;
        switch (d.kind) {
        case Deed::Turned: {
            uint8_t flags = uint8_t(game.world.get(id).flags);
            w = messageOf(Thing);
            w.number(id), w.u8(flags);
            if (state == Hosting && std::find(turned.begin(), turned.end(), id) == turned.end())
                turned.push_back(id);
            break;
        }
        case Deed::Lit: {
            bool on = game.rooms[id].lamps[size_t(number)].on;
            w = messageOf(Lamp);
            w.number(id), w.number(number), w.flag(on);
            if (state == Hosting && std::find(lit.begin(), lit.end(), std::pair{int(id), number}) == lit.end())
                lit.push_back({int(id), number});
            break;
        }
        case Deed::Struck:
        case Deed::Swept: {
            Hurt blow = d.blow;
            bool swept = d.kind == Deed::Swept;
            float x = d.x, z = d.z;
            w = messageOf(Blow);
            w.number(id), w.number(number), w.flag(swept), exchange(w, blow), w.real(x), w.real(z);
            break;
        }
        case Deed::Summoned: w = messageOf(Summon); break;
        case Deed::Rode: {
            uint16_t to = uint16_t(number + 500);
            w = messageOf(Ride);
            w.number(id), w.u16(to);
            break;
        }
        case Deed::Liked: {
            bool on = number;
            w = messageOf(Like);
            w.number(id), w.flag(on);
            break;
        }
        }
        if (state == Hosting)
            (d.kind == Deed::Turned || d.kind == Deed::Lit) ? tellAll(w) : void();
        else if (!peers.empty())
            peers[0]->link.send(w.bytes);
    }
    if (state == Playing && game.carrier.answer == Carrier::Wanted && !peers.empty()) {
        const Order o = game.carrier.wanted();
        Items::Change c{Items::Change::Put, o.item, o.count, o.to};
        Encoder w = messageOf(Want);
        exchange(w, c);
        peers[0]->link.send(w.bytes);
        game.carrier.answer = Carrier::Waiting;
    }
}
// A friend moves an item. The same rules as for the one who plays here.
void Session::order(Simulation &game, Peer &from, Decoder &in) {
    Items::Change c;
    exchange(in, c);
    const int n = from.number;
    const Guest &g = game.guests[size_t(n)];
    const char *why = in.bad || c.kind != Items::Change::Put || !game.items.sound(c) ? "no longer there" : nullptr;
    auto reaches = [&](Place p) {
        p = game.items.root(p);
        if (p.kind == Place::Worn)
            return p.id == uint32_t(n);
        if (p.kind == Place::Floor)
            return hypotf(p.x - g.player.x, p.z - g.player.z) < 3.5f;
        if (p.kind != Place::Furniture || p.id >= game.world.slots() || !game.world.get(p.id).piece)
            return false;
        const Ground near = game.world.get(p.id).nearest(g.player.x, g.player.z);
        return hypotf(near.x - g.player.x, near.z - g.player.z) < 3.2f;
    };
    if (!why && (!g.here || !reaches(game.items.get(c.item)->place) || !reaches(c.to)))
        why = "out of reach";
    if (!why && c.to.kind == Place::Floor && !game.world.levels[size_t(g.storey)].overlaps({c.to.x, c.to.z, c.to.x, c.to.z}))
        why = "out of reach";
    if (!why)
        why = game.items.refuse(c.item, c.count, c.to, Carrier::storage(game.world, c.to));
    if (why) {
        Encoder w = messageOf(Refused);
        std::string text = why;
        w.text(text, 60);
        from.link.send(w.bytes);
        return;
    }
    carry(game); // What this computer did before goes first.
    game.items.follow(c);
    for (Items::Change done : std::exchange(game.items.changes, {})) {
        Encoder w = messageOf(Changed);
        uint8_t who = uint8_t(n);
        w.u8(who), exchange(w, done);
        tellAll(w);
    }
}
void Session::said(Simulation &game, Peer &from, Decoder &in) {
    uint8_t what;
    in.u8(what);
    const int n = from.number;
    if (state == Playing)
        switch (what) {
        case Map: {
            uint8_t which;
            in.u8(which), in.text(mapTitle, 48), in.real(mapEntry.x), in.real(mapEntry.z), in.real(mapEntry.aim);
            if (in.bad || !which || !unpack(in, mapText)) {
                finish("The map did not arrive well.");
                return;
            }
            mapWaits = true, serial = which, from.ready = false;
            return;
        }
        case People: {
            uint8_t count;
            in.u8(count);
            std::vector<Person> all;
            for (int i = 0; i < count && !in.bad; i++) {
                Person p{};
                uint16_t ping;
                in.number(p.number, most - 1), in.text(p.name, 32), in.text(p.look, 40), in.u16(ping), in.flag(p.ready);
                p.name = cleaned(p.name, 32), p.ping = float(ping) * .001f;
                all.push_back(p);
            }
            if (in.bad)
                return;
            for (const Person &p : all)
                if (p.ready && p.number != game.me() && !named.empty() && std::none_of(named.begin(), named.end(), [&](const Person &o) { return o.number == p.number && o.ready; }))
                    notes.push_back(p.name + " is here");
            for (const Person &o : named)
                if (std::none_of(all.begin(), all.end(), [&](const Person &p) { return o.number == p.number; }))
                    notes.push_back(o.name + " left");
            named = std::move(all);
            from.name = named.empty() ? from.name : named[0].name;
            listed(game);
            news++;
            return;
        }
        case Begun: {
            uint8_t which;
            uint32_t count = 0, id = 0;
            in.u8(which), in.number(count, 100000);
            if (which != serial)
                return;
            for (uint32_t i = 0; i < count && !in.bad; i++) {
                uint8_t flags;
                in.number(id), in.u8(flags);
                game.set(id, flags, false);
            }
            in.number(count, 100000);
            for (uint32_t i = 0; i < count && !in.bad; i++) {
                int storey, room;
                bool on;
                in.number(storey, 4096), in.number(room, 100000), in.flag(on);
                game.light(storey, room, on);
            }
            in.number(count, 100);
            for (uint32_t k = 0; k < count && !in.bad; k++) {
                Lifts::Lift l;
                exchange(in, l);
                game.lifts.obey(game.world, k, l);
            }
            Items now = first;
            if (in.bad || !now.read(in)) {
                finish("The state of the game did not arrive well.");
                return;
            }
            game.items = std::move(now);
            from.ready = true;
            return;
        }
        case Again: {
            Items now = first;
            if (now.read(in))
                game.items = std::move(now);
            return;
        }
        case Changed: {
            uint8_t who;
            Items::Change c;
            in.u8(who), exchange(in, c);
            const Item *item = c.kind == Items::Change::Put ? game.items.get(c.item) : nullptr;
            const Place was = item ? item->place : Place{};
            const bool whole = item && c.count >= item->count;
            const ItemId now = in.bad ? 0 : game.items.follow(c);
            if (!now)
                break;
            if (who == game.me() && c.kind == Items::Change::Put && !game.carrier.orders().empty() && game.carrier.orders()[0].item == c.item)
                game.carrier.granted(now, was, whole);
            return;
        }
        case Refused: {
            std::string why;
            in.text(why, 60);
            static const char *const reasons[] = {"no longer there", "out of reach", "cannot go inside itself", "too long", "no space", "remove attachments first", "cannot equip there",
                                                  "requires a helmet mount", "requires a vest mount", "requires a belt mount", "slot occupied", "too heavy to carry"};
            const char *shown = "not possible now";
            for (const char *r : reasons)
                shown = why == r ? r : shown;
            game.carrier.refused(game.items, shown);
            return;
        }
        case Sum: {
            uint32_t sum;
            in.u32(sum);
            if (in.bad || sum == game.items.sum())
                return;
            break;
        }
        case LiftNow: {
            uint32_t k;
            Lifts::Lift l;
            in.number(k, 100), exchange(in, l);
            if (!in.bad)
                game.lifts.obey(game.world, k, l);
            return;
        }
        case Thing: {
            uint32_t id;
            uint8_t flags;
            in.number(id), in.u8(flags);
            if (!in.bad)
                game.set(id, flags, false);
            return;
        }
        case Lamp: {
            int storey, room;
            bool on;
            in.number(storey, 4096), in.number(room, 100000), in.flag(on);
            if (!in.bad)
                game.light(storey, room, on);
            return;
        }
        default: return;
        }
    if (state == Playing) { // The two lists of items are not the same any more: all of it again.
        from.link.send(messageOf(Again).bytes);
        return;
    }
    Guest &g = game.guests[size_t(n)];
    if (what != Ready && what != LooksLike && !from.ready)
        return; // Of the map before.
    switch (what) {
    case Ready: {
        uint8_t which;
        in.u8(which);
        if (in.bad || which != serial || from.ready)
            return;
        carry(game);
        from.ready = true;
        tellState(game, from);
        game.dress(n, first);
        carry(game);
        g = {};
        listed(game);
        notes.push_back(from.name + " is here");
        tellPeople();
        news++;
        return;
    }
    case LooksLike:
        in.text(from.look, 40);
        listed(game);
        tellPeople();
        news++;
        return;
    case Again: tellItems(game, from); return;
    case Want: order(game, from, in); return;
    case Like: {
        ItemId item;
        bool on;
        in.number(item), in.flag(on);
        if (!in.bad && game.items.get(item))
            game.items.favorite(item, on);
        return;
    }
    case Thing: {
        uint32_t id;
        uint8_t flags;
        in.number(id), in.u8(flags);
        if (in.bad || id >= game.world.slots())
            return;
        const Ground near = game.world.get(id).nearest(g.player.x, g.player.z);
        const bool done = hypotf(near.x - g.player.x, near.z - g.player.z) < 4 && game.set(id, flags, true);
        flags = uint8_t(game.world.get(id).flags);
        Encoder w = messageOf(Thing);
        w.number(id), w.u8(flags);
        if (!done) {
            from.link.send(w.bytes); // As it really is.
            return;
        }
        if (std::find(turned.begin(), turned.end(), id) == turned.end())
            turned.push_back(id);
        tellAll(w);
        return;
    }
    case Lamp: {
        int storey, room;
        bool on;
        in.number(storey, 4096), in.number(room, 100000), in.flag(on);
        if (in.bad || !game.light(storey, room, on))
            return;
        if (std::find(lit.begin(), lit.end(), std::pair{storey, room}) == lit.end())
            lit.push_back({storey, room});
        Encoder w = messageOf(Lamp);
        w.number(storey), w.number(room), w.flag(on);
        tellAll(w);
        return;
    }
    case Ride: {
        uint32_t k;
        uint16_t to;
        in.number(k, 100), in.u16(to);
        if (!in.bad)
            game.lifts.send(game.world, k, int(to) - 500);
        return;
    }
    case Summon:
        if (const int post = g.here ? game.caller(n) : -1; post >= 0)
            game.send(post, n);
        return;
    case Blow: {
        uint32_t i;
        unsigned which;
        bool swept;
        Hurt blow;
        float x, z;
        in.number(i), in.number(which), in.flag(swept), exchange(in, blow), in.real(x), in.real(z);
        if (in.bad || i >= game.dummies.size() || !g.here)
            return;
        const Dummy &d = game.dummies[i];
        if (d.look != which || !d.solid() || hypotf(d.player.x - x, d.player.z - z) > 4.5f || hypotf(g.player.x - x, g.player.z - z) > 4)
            return;
        game.struckBy(n, int(i), blow, {x, z}, swept);
        return;
    }
    default: return;
    }
}
void Session::listed(Simulation &game) {
    for (const Person &p : people())
        if (p.number != game.me())
            game.guests[size_t(p.number)].name = p.name, game.guests[size_t(p.number)].look = p.look;
    if (state == Playing)
        for (int n = 0; n < most; n++)
            if (n != game.me() && std::none_of(named.begin(), named.end(), [&](const Person &p) { return p.number == n; }))
                game.guests[size_t(n)] = {}, sources[n].forget();
}
// The map is open here. From now on the others see this player.
void Session::opened(Simulation &game) {
    mapWaits = false;
    mapText.clear(), mapText.shrink_to_fit();
    first = game.items;
    first.tells = false;
    game.carrier.who = uint32_t(game.me());
    game.freed = 0;
    for (Source &s : sources)
        s.forget();
    dead.clear();
    for (Guest &g : game.guests)
        g = {};
    listed(game);
    game.dummies.clear(); // They come from the other computer.
    game.items.tells = false;
    game.items.changes.clear(), game.deeds.clear(), game.told.clear(), game.shed.clear();
    if (peers.empty())
        return;
    Encoder w = messageOf(Ready);
    w.u8(serial);
    peers[0]->link.send(w.bytes);
}
// --- pictures -----------------------------------------------------------------------------------------------------------
PersonShot Session::shot(const Simulation &game) const {
    PersonShot s;
    s.player = game.player;
    s.storey = game.world.level;
    s.stairs = game.well >= 0 ? BodyShot::Well : !game.flight ? BodyShot::Floor : game.flight == game.world.down[size_t(s.storey)] ? BodyShot::Down : BodyShot::Up;
    s.well = uint8_t(std::max(game.well, 0));
    s.life = game.dead() ? 0 : game.health.life, s.sick = game.infection.caught ? std::max(.004f, game.infection.progress) : 0;
    s.freed = game.freed;
    s.victim = game.victim;
    s.turned = game.victim >= 0 ? game.dummies[size_t(game.victim)].player.grasp.angle : 0;
    s.safe = game.grace > 0 || game.victim >= 0;
    return s;
}
void Session::picture(Simulation &game, Peer &from, Decoder &in) {
    uint8_t which;
    uint32_t step;
    in.u8(which), in.u32(step);
    if (in.bad || which != serial || !from.ready || mapWaits)
        return;
    while (in.left() && !in.bad) {
        uint8_t kind;
        in.u8(kind);
        if (kind == Creature && state == Playing) {
            uint32_t i;
            DeadShot d;
            in.number(i, zombiesMost), exchange(in, d, game.world);
            if (in.bad)
                return;
            if (i >= dead.size())
                dead.resize(i + 1);
            dead[i].add(step * double(dt), d);
            continue;
        }
        if (kind != Somebody)
            return;
        uint8_t n, count;
        uint32_t when;
        PersonShot p;
        std::vector<Noise> noises;
        std::vector<Simulation::Spill> spills;
        in.u8(n), in.u32(when), exchange(in, p, game.world), in.u8(count);
        for (int i = 0; i < count && !in.bad; i++)
            noises.push_back({}), exchange(in, noises.back(), game.world);
        in.u8(count);
        for (int i = 0; i < count && !in.bad; i++)
            spills.push_back({}), exchange(in, spills.back());
        if (in.bad || n >= most || n == game.me() || (state == Hosting && n != from.number))
            return;
        Source &s = sources[n];
        const double moment = when * double(dt);
        if (!s.any || when > s.newest) {
            s.pace.heard(moment, clock, often * double(dt));
            s.track.add(moment, p);
            s.last = p, s.newest = when, s.any = true;
        }
        for (Noise &o : noises) {
            o.who = uint8_t(n + 1);
            if (s.later.size() < 200)
                s.later.push_back({moment, true, o, {}});
            if (state == Hosting && s.noises.size() < 100)
                s.noises.push_back(o);
        }
        for (Simulation::Spill &o : spills) {
            o.of = n;
            if (s.later.size() < 200)
                s.later.push_back({moment, false, {}, o});
            if (state == Hosting && s.spills.size() < 100)
                s.spills.push_back(o);
        }
    }
}
// What to do with what came, a moment before the simulation goes on.
void Session::before(Simulation &game) {
    if (!online())
        return;
    game.behind = (state == Playing ? peers[0]->link.rtt() : 0) + float(sources[0].pace.late);
    for (int n = 0; n < most; n++) {
        Source &s = sources[n];
        if (n == game.me() || !s.any)
            continue;
        const double moment = s.pace.pass(clock, dt);
        placeGuest(game, n, moment);
        for (size_t i = 0; i < s.later.size();)
            if (Later &l = s.later[i]; l.at <= moment) {
                if (l.heard) {
                    game.hear(l.noise, l.noise.storey);
                    if (state == Hosting)
                        game.stir(l.noise);
                } else if (game.spills.size() < 64)
                    game.spills.push_back(l.spill);
                s.later.erase(s.later.begin() + long(i));
            } else
                i++;
    }
    if (state == Playing)
        placeDead(game, sources[0].pace.shown);
}
void Session::placeGuest(Simulation &game, int n, double moment) {
    const Source &s = sources[n];
    const PersonShot *a, *b;
    float share;
    if (!s.track.around(moment, a, b, share))
        return;
    const double seconds = a == b ? 1 : s.track.back(0).at - s.track.back(1).at;
    PersonShot now = share < .5f ? *a : *b;
    between(game.world, *a, *b, share, float(std::clamp(seconds, .001, 1.)), now);
    Guest &g = game.guests[size_t(n)];
    const float time = g.player.time, breath = g.player.breath;
    g.player = now.player;
    g.player.time = time + dt;
    g.player.breath = wrap(breath + dt * (2.35f + 2.9f * now.player.effort));
    g.storey = now.storey;
    g.flight = now.stairs == BodyShot::Down ? game.world.down[size_t(now.storey)] : now.stairs == BodyShot::Up ? game.world.up[size_t(now.storey)] : 0;
    g.well = now.stairs == BodyShot::Well ? now.well : -1;
    g.life = now.life, g.sick = now.sick, g.safe = now.safe, g.freed = now.freed;
    if (a->freed != b->freed && b->player.clutch.shove < 1) // It got out with a push: at the moment of it.
        g.freed = now.player.clutch.shove < 1 ? b->freed : a->freed;
    g.victim = now.victim, g.turned = now.turned;
    if (!g.here) {
        g.here = true;
        g.grabs = now.freed;
        for (int j : {0, 1})
            g.stood[j] = now.player.feet[j].planted;
    }
}
void Session::placeDead(Simulation &game, double moment) {
    if (game.dummies.size() < dead.size()) {
        const size_t was = game.dummies.size();
        game.dummies.resize(dead.size());
        for (size_t i = was; i < dead.size(); i++)
            game.dummies[i].look = 0, game.dummies[i].health.life = 0, game.dummies[i].undead = true, game.dummies[i].player.daze.dead = 99;
    }
    for (Guest &g : game.guests)
        std::fill(g.holders, g.holders + clinch::most, -1);
    for (size_t i = 0; i < dead.size(); i++) {
        const DeadShot *a, *b;
        float share;
        if (!dead[i].around(moment, a, b, share))
            continue;
        if (a->look != b->look || a->undead != b->undead)
            a = b = share < .5f ? a : b;
        int k = 0;
        while (k + 1 < std::min(dead[i].count, Track<DeadShot>::most) && &dead[i].back(k).what != b)
            k++;
        const double seconds = a == b ? 1 : dead[i].back(k).at - dead[i].back(k + 1).at;
        DeadShot now = share < .5f ? *a : *b;
        between(game.world, *a, *b, share, float(std::clamp(seconds, .001, 9.)), now);
        now.fallen = a->fallen + (b->fallen - a->fallen) * share;
        Dummy &d = game.dummies[i];
        if (d.look != now.look || d.undead != now.undead || !d.player.stats.walk) { // Another one.
            d = {};
            d.player = standing({}, now.player.x, now.player.z, now.player.angle * 180 / pi);
            d.look = now.look, d.undead = now.undead;
            if (d.undead)
                d.zombie.rise(d.player);
            d.stood[0] = now.player.feet[0].planted, d.stood[1] = now.player.feet[1].planted;
        }
        const bool holds = std::find(game.holders, game.holders + clinch::most, int(i)) != game.holders + clinch::most;
        d.has = now.has, d.taken = now.taken, d.grab = now.grab;
        if (d.has >= 0 && d.has != game.me()) { // The ones that have a friend, in any order.
            int *h = game.guests[size_t(d.has)].holders, *free = std::find(h, h + clinch::most, -1);
            if (free != h + clinch::most)
                *free = int(i);
        }
        if (game.victim == int(i)) // This player has it.
            continue;
        if (now.life < d.health.life - .3f)
            d.since = 0;
        d.health.life = now.life;
        if (holds)
            continue;
        const Player was = d.player;
        d.player = now.player;
        d.player.stats = was.stats, d.player.time = was.time + dt;
        d.player.breath = wrap(was.breath + dt * (2.35f + 2.9f * now.player.effort));
        d.storey = now.storey;
        d.flight = now.stairs == BodyShot::Down ? game.world.down[size_t(now.storey)] : now.stairs == BodyShot::Up ? game.world.up[size_t(now.storey)] : 0;
        d.zombie.stun = now.stunned ? .2f : 0;
        d.zombie.holding = now.has >= 0;
        d.prey = std::max(now.has, 0), d.by = std::max(now.taken, 0);
        d.fallen = now.fallen, d.fallX = now.fallX, d.fallZ = now.fallZ;
    }
}
void Session::paintOne(Peer &to, Simulation &game) {
    const Guest &eyes = game.guests[size_t(to.number)];
    Encoder page;
    auto begins = [&] {
        page.bytes.clear();
        page.u8(serial), page.u32(steps);
    };
    auto add = [&](const Encoder &entry) {
        if (page.bytes.size() + entry.bytes.size() > Link::packet - Link::head) {
            to.pictures.push_back(page.bytes);
            begins();
        }
        page.bytes.insert(page.bytes.end(), entry.bytes.begin(), entry.bytes.end());
    };
    auto person = [&](int n, uint32_t when, PersonShot s, const std::vector<Noise> &noises, const std::vector<Simulation::Spill> &spills) {
        Encoder w;
        w.raw(Somebody, 1), w.raw(uint32_t(n), 1), w.u32(when), exchange(w, s, game.world);
        uint8_t count = uint8_t(std::min<size_t>(noises.size(), 20));
        w.u8(count);
        for (size_t i = noises.size() - count; i < noises.size(); i++) {
            Noise o = noises[i];
            exchange(w, o, game.world);
        }
        std::vector<Simulation::Spill> seen;
        for (const Simulation::Spill &o : spills)
            if (o.by != to.number && (state == Hosting || o.who < 0) && seen.size() < 20)
                seen.push_back(o);
        count = uint8_t(seen.size());
        w.u8(count);
        for (Simulation::Spill &o : seen)
            exchange(w, o);
        add(w);
    };
    begins();
    person(game.me(), steps, shot(game), game.told, game.shed);
    if (state == Hosting) {
        for (int n = 1; n < most; n++)
            if (const Source &s = sources[n]; n != to.number && s.any)
                person(n, s.newest, s.last, s.noises, s.spills);
        const int tick = int(steps / often);
        for (size_t i = 0; i < game.dummies.size() && i <= zombiesMost; i++) {
            const Dummy &d = game.dummies[i];
            const bool rests = d.undead ? d.player.daze.dead > 4 : d.since > 4 && d.fallen == 0;
            // The ones nobody sees from there come less often: on another storey that is not next to it, or far away.
            bool near = true;
            if (eyes.here) {
                Ground at{d.player.x, d.player.z}, moved{};
                if (d.storey != eyes.storey) {
                    const Flight f = flightTo(game.world, d.storey, eyes.storey);
                    moved = f.moved, near = f.to == eyes.storey;
                }
                near = near && hypotf(at.x + moved.x - eyes.player.x, at.z + moved.z - eyes.player.z) < 32;
            }
            if ((tick + int(i)) % (rests ? 15 : near ? 1 : 6))
                continue;
            DeadShot s;
            s.player = d.player, s.storey = d.storey, s.life = d.health.life;
            s.stairs = !d.flight ? BodyShot::Floor : d.flight == game.world.down[size_t(d.storey)] ? BodyShot::Down : BodyShot::Up;
            s.look = d.look, s.undead = d.undead, s.stunned = d.zombie.stun > 0;
            s.has = d.zombie.holding ? d.prey : -1, s.taken = d.player.grasp.by ? d.by : -1, s.grab = d.grab;
            s.fallen = d.fallen, s.fallX = d.fallX, s.fallZ = d.fallZ;
            Encoder w;
            uint32_t index = uint32_t(i);
            w.raw(Creature, 1), w.number(index), exchange(w, s, game.world);
            add(w);
        }
    }
    to.pictures.push_back(page.bytes);
}
void Session::after(Simulation &game) {
    if (!online())
        return;
    steps++;
    carry(game);
    if (steps % often)
        return;
    for (auto &p : peers)
        if (p->ready)
            paintOne(*p, game);
    game.told.clear(), game.shed.clear();
    for (Source &s : sources)
        s.noises.clear(), s.spills.clear();
    if (state == Hosting && steps % (120 * 5) == 0) {
        Encoder w = messageOf(Sum);
        uint32_t sum = game.items.sum();
        w.u32(sum);
        tellAll(w);
        tellPeople(); // The pings.
    }
}
