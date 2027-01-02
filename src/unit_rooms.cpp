#include "unit.h"
#include <cstring>
// What each room of a tall building gets, in which order and how much floor it keeps free.

namespace housegen {
// Desks in islands, two rows back to back, and rows against the long walls, with lanes to walk between them.
void Unit::desks(const Space &room) {
    const Axes a = axes(room);
    const int desk = catalog[Workstation].width, deep = catalog[Workstation].depth, chair = 60, lane = 90;
    const int single = deep + chair, island = 2 * (deep + chair);
    // The rows across the room: a wall row, islands, and another wall row while they fit.
    struct Row {
        int size;
        bool island, far;
    };
    std::vector<Row> rows;
    int used = 0;
    const bool walls = rng.chance(75);
    if (walls)
        rows.push_back({single, false, false}), used = single;
    while (used + (rows.empty() ? 0 : lane) + island <= a.width() - (walls ? 0 : lane))
        used += (rows.empty() ? 0 : lane) + island, rows.push_back({island, true, false});
    if (walls && used + lane + single <= a.width())
        used += lane + single, rows.push_back({single, false, true});
    if (rows.empty())
        rows.push_back({single, false, false}), used = single;
    const int gaps = int(rows.size()) - 1 + (walls ? 0 : 2), spare = a.width() - used + (int(rows.size()) - 1) * lane;
    int v = walls ? 0 : spare / std::max(1, gaps) / 10 * 10;
    for (size_t r = 0; r < rows.size(); ++r) {
        const Row &row = rows[r];
        if (row.far)
            v = a.width() - single;
        for (int u = lane; u + desk <= a.length() - 40;) {
            const int most = 2 + rng.below(3);
            int count = std::min(most, (a.length() - 40 - u) / desk);
            // Fewer desks where a door or another room is in the way.
            for (; count > 0; --count) {
                std::vector<Piece> set;
                for (int i = 0; i < count; ++i) {
                    const int at = u + i * desk;
                    if (row.island) {
                        set.push_back(a.at(Workstation, at, v + chair, 2));
                        set.push_back(a.at(Workstation, at, v + chair + deep, 0));
                        if (!rng.chance(8))
                            set.push_back(a.at(OfficeChair, at + 40, v, 0));
                        if (!rng.chance(8))
                            set.push_back(a.at(OfficeChair, at + 40, v + chair + 2 * deep, 2));
                    } else {
                        set.push_back(a.at(Workstation, at, row.far ? v + chair : v, row.far ? 2 : 0));
                        if (!rng.chance(8))
                            set.push_back(a.at(OfficeChair, at + 40, row.far ? v : v + deep, row.far ? 0 : 2));
                    }
                }
                if (group(room, set))
                    break;
            }
            u += count > 0 ? count * desk + (count == most ? 110 : 20) : 50;
        }
        v += row.size + spare / std::max(1, gaps) / 10 * 10;
    }
    run(FileCabinet, room, 3, 70);
    if (room.area() > 45)
        corner(Copier, room, 80);
    corner(WaterCooler, room, 60);
    if (room.area() > 60)
        run(FileCabinet, room, 4, 70);
    hang(room);
    for (int i = 1 + int(room.area() / 40); i > 0; --i)
        corner(rng.chance(60) ? Fern : binModel(), room, 0);
}
void Unit::meeting(const Space &room) {
    const Axes a = axes(room);
    // The largest table that leaves a way around it, as near the middle as the door lets.
    for (int across : {120, 100, 80})
        for (int length = std::min(560, (a.length() - 200) / 80 * 80); length >= 160; length -= 80)
            for (int shift : {0, 1, -1, 2, -2, 3, -3})
                for (int aside : {0, 1, -1, 2, -2}) {
                    const int u = (a.length() - length) / 20 * 10 + shift * 20, v = (a.width() - across) / 20 * 10 + aside * 20;
                    std::vector<Piece> set{a.at(MeetingTable, u, v, 0, length, across)};
                    for (int i = 0; i < length / 80; ++i) {
                        set.push_back(a.at(OfficeChair, u + i * 80 + 10, v - 60, 0));
                        set.push_back(a.at(OfficeChair, u + i * 80 + 10, v + across, 2));
                    }
                    if (!shift && a.length() - length >= 400)
                        set.push_back(a.at(OfficeChair, u - 60, v + across / 20 * 10 - 30, 3));
                    if (!group(room, set))
                        continue;
                    hang(room);
                    if (rng.chance(60))
                        middle(Console, room, 60);
                    corner(Fern, room, 0);
                    return;
                }
}
// Whoever works here looks at the door, with the visitors across the desk.
void Unit::boss(const Space &room, bool two) {
    const int width = two ? 140 : 160, deep = two ? 70 : 80;
    int left = two ? 2 : 1;
    for (auto &s : spotsFor(room, width, 230, [&](const Frame &f, int t, const Rect &r) {
             return off(f, t, width) + std::max(0, 220 - doorGap(room, r)) + (atWindow(room, r) ? 0 : 30);
         })) {
        const size_t mark = placed.size(), zones = here().clear.size();
        const int chair = snap(s.t + width / 2 - 30, 10);
        bool all = put(two ? Workstation : Desk, room, s.f, s.t, 80, 2, 0, width, deep) && put(OfficeChair, room, s.f, chair, 20, 0, 0);
        for (int i : two ? std::vector<int>{45} : std::vector<int>{15, 95})
            all = all && put(Chair, room, s.f, snap(s.t + i, 10), 80 + deep, 2, 0);
        if (all)
            here().clear.push_back(s.f.map(chair, 0, chair + 60, 80));
        if (all && keep(mark)) {
            if (--left == 0)
                break;
            continue;
        }
        while (placed.size() > mark)
            undo();
        here().clear.resize(zones);
    }
    corner(two ? FileCabinet : Shelf, room, 70);
    if (two)
        corner(FileCabinet, room, 70);
    else if (room.area() >= 13)
        rng.chance(50) ? middle(Couch2, room, 70) : corner(Armchair, room, 60);
    if (rng.chance(60))
        corner(Shelves, room, 70);
    if (!two && room.area() > 20)
        table(room, false);
    if (!two && rng.chance(50))
        middle(Console, room, 70);
    corner(Fern, room, 0);
    corner(binModel(), room, 0);
}
void Unit::rest(const Space &room) {
    corner(Fridge, room, 90);
    const size_t first = placed.size();
    middle(Sink, room, 90, 120);
    extendCounter(room, first, false);
    run(Vending, room, 2, 90);
    for (int i = 0; i < 1 + int(room.area() / 14); ++i)
        table(room, true);
    corner(WaterCooler, room, 60);
    if (room.area() > 18)
        middle(Couch, room, 80);
    corner(binModel(), room, 0);
    corner(Fern, room, 0);
}
void Unit::servers(const Space &room) {
    const Axes a = axes(room);
    for (int v = 90; v + 100 <= a.width() - 80; v += 220)
        for (int count = std::min(8, (a.length() - 180) / 60); count > 1; --count) {
            std::vector<Piece> set;
            for (int i = 0; i < count; ++i)
                set.push_back(a.at(ServerRack, 90 + i * 60, v, 0));
            if (group(room, set))
                break;
        }
    if (here().bodies.empty() || !std::any_of(placed.begin(), placed.end(), [&](const Placed &p) { return world.get(p.id).piece == ServerRack + 1; }))
        run(ServerRack, room, 4, 80);
    corner(AirUnit, room, 60);
    corner(FileCabinet, room, 70);
}
void Unit::files(const Space &room) {
    if (axes(room).width() >= 330 && room.area() > 16)
        aisles(room, Archive, 110, 120);
    run(FileCabinet, room, 4, 70);
    run(Archive, room, 2, 80);
    posts(room, 1);
    corner(Crate, room, 60);
    corner(binModel(), room, 0);
}
void Unit::copy(const Space &room) {
    corner(Copier, room, 80);
    if (room.area() > 9)
        corner(Copier, room, 80);
    run(FileCabinet, room, 3, 70);
    corner(Rack, room, 70);
    if (room.area() > 12)
        middle(Bench, room, 90);
    corner(binModel(), room, 0);
}
void Unit::front(const Space &room) {
    for (int width : {240, 180, 160})
        if ([&] {
                for (auto &s : spotsFor(room, width, 160, [&](const Frame &f, int t, const Rect &r) {
                         return off(f, t, width) + std::max(0, 260 - doorGap(room, r));
                     })) {
                    const size_t mark = placed.size(), zones = here().clear.size();
                    if (put(Reception, room, s.f, s.t, 80, 2, 0, width, 80) && put(OfficeChair, room, s.f, snap(s.t + width / 2 - 30, 10), 20, 0, 0)) {
                        here().clear.push_back(s.f.map(s.t, 160, s.t + width, 230));
                        if (keep(mark))
                            return true;
                    }
                    while (placed.size() > mark)
                        undo();
                    here().clear.resize(zones);
                }
                return false;
            }())
            break;
    run(Seats, room, room.area() > 20 ? 2 : 1, 60, 0, true);
    corner(Fern, room, 0);
    if (rng.chance(60))
        corner(WaterCooler, room, 60);
    corner(Fern, room, 0);
}
void Unit::stalls(const Space &room, bool men) {
    const int bowl = catalog[Toilet].width;
    tight = true;
    for (int count = 3; count > 0; --count) {
        const int length = count * 90 + 10;
        bool done = false;
        for (auto &s : spotsFor(room, length, 150, [&](const Frame &f, int t, const Rect &r) { return edge(f, t, length) + std::max(0, 160 - doorGap(room, r)); })) {
            const size_t mark = placed.size(), zones = here().clear.size();
            bool all = true;
            for (int i = 0; i <= count && all; ++i)
                all = (i == 0 && s.t == s.f.start()) || (i == count && s.t + length == s.f.end()) || put(StallPanel, room, s.f, s.t + i * 90, 0, 0, 0);
            for (int i = 0; i < count && all; ++i)
                all = put(Toilet, room, s.f, s.t + i * 90 + 10 + (80 - bowl) / 20 * 10, 0, 0, 0) != 0;
            for (int i = 0; i < count && all; ++i)
                here().clear.push_back(s.f.map(s.t + i * 90 + 10, 70, s.t + i * 90 + 90, 160));
            if (all && keep(mark)) {
                done = true;
                break;
            }
            while (placed.size() > mark)
                undo();
            here().clear.resize(zones);
        }
        if (done)
            break;
    }
    tight = false;
    run(Basin, room, men ? 1 : 2, 60, 10);
    if (men)
        run(Urinal, room, 2, 60, 20);
    corner(binModel(), room, 0);
}
void Unit::gym(const Space &room) {
    run(Treadmill, room, 5, 60, 30, true);
    const Axes a = axes(room);
    for (int u = 160, n = 0; u + 130 <= a.length() - 120 && n < 4; u += 210)
        n += group(room, {a.at(Weights, u, a.width() / 20 * 10 - 40, 0)});
    run(Lockers, room, 2, 80);
    run(Weights, room, 2, 60, 80, true);
    corner(WaterCooler, room, 60);
    run(Bench, room, 1, 60);
    corner(Laundry, room, 0);
    corner(Fern, room, 0);
}
void Unit::party(const Space &room) {
    const Axes a = axes(room);
    for (int u : {(a.length() * 2 / 3) / 10 * 10 - 130, a.length() / 3 / 10 * 10 - 130})
        if (group(room, {a.at(PoolTable, u, (a.width() - 140) / 20 * 10, 0)}))
            break;
    sofaSet(room);
    corner(Fridge, room, 90);
    const size_t first = placed.size();
    middle(Sink, room, 90, 120);
    extendCounter(room, first, false);
    for (int i = 0; i < 2; ++i)
        table(room, false);
    middle(Console, room, 70);
    corner(Shelf, room, 80);
    for (int i = 0; i < 3; ++i)
        corner(Fern, room, 0);
    corner(FloorLamp, room, 0);
}
void Unit::washers(const Space &room) {
    run(Washer, room, 8, 90);
    run(Washer, room, 6, 90);
    island(room, Table, 4, 60, false); // To fold on.
    corner(Sink, room, 80, 120);
    run(Seats, room, 2, 60, 0, true);
    run(Rack, room, 2, 80);
    for (int i = 0; i < 5; ++i)
        corner(Laundry, room, 0);
    corner(Vending, room, 80);
}
// Tables for four in a grid.
void Unit::tables(const Space &room) {
    run(Vending, room, 3, 90);
    run(CounterCorner, room, 0, 90);
    for (int i = 0; i < 2; ++i)
        run(Counter, room, 4, 100);
    const Axes a = axes(room);
    const int across = 80, reach = across + 100, pitch = 270;
    const int rowsOf = std::max(1, (a.width() - 90) / pitch), columns = std::max(1, (a.length() - 90) / 210);
    const int du = (a.length() - columns * 120) / (columns + 1) / 10 * 10, dv = (a.width() - rowsOf * reach) / (rowsOf + 1) / 10 * 10;
    for (int j = 0; j < rowsOf; ++j)
        for (int i = 0; i < columns; ++i) {
            const int u = du + i * (120 + du), v = dv + 50 + j * (reach + dv);
            std::vector<Piece> set{a.at(Dining, u, v, 0, 120, across)};
            for (int k : {0, 70}) {
                if (!rng.chance(6))
                    set.push_back(a.at(Chair, u + k, v - 50, 0));
                if (!rng.chance(6))
                    set.push_back(a.at(Chair, u + k, v + across, 2));
            }
            group(room, set);
        }
    corner(binModel(), room, 0);
    corner(binModel(), room, 0);
    for (int i = 0; i < 3; ++i)
        corner(Fern, room, 0);
}
// The bench of the judges at one end, the parties before it and the public in rows.
void Unit::hearing(const Space &room) {
    const Axes a = axes(room);
    bool flip = rng.chance(50);
    const int L = a.length(), W = a.width();
    // Along u, seen from the bench at u = 0, or mirrored.
    auto spot = [&](Kind k, int u, int v, int facing, int along = 0, int across = 0) {
        const int w = along ? along : facing & 1 ? catalog[k].depth : catalog[k].width;
        return a.at(k, flip ? L - u - w : u, v, flip && facing & 1 ? 4 - facing : facing, along, across);
    };
    if (!group(room, {spot(Dais, 90, (W - 300) / 20 * 10, 1)})) {
        flip = !flip;
        group(room, {spot(Dais, 90, (W - 300) / 20 * 10, 1)});
    }
    for (int i : {0, 1, 2})
        group(room, {spot(OfficeChair, 20, (W - 300) / 20 * 10 + 20 + i * 100, 3)});
    for (int v : {30, W - 70})
        group(room, {spot(Flag, 30, v, 3)});
    group(room, {spot(Lectern, 260, W / 20 * 10 - 30, 3)});
    for (int v : {W / 4 / 10 * 10 - 60, W * 3 / 4 / 10 * 10 - 60})
        group(room, {spot(Desk, 330, v, 3), spot(Chair, 390, v, 1), spot(Chair, 390, v + 60, 1)});
    const int seat = std::min(300, (W - 110 - 80) / 2 / 50 * 50);
    for (int u = 540; u + 60 <= L - 90; u += 130)
        for (int v : {40, W - 40 - seat})
            group(room, {spot(Seats, u, v, 1, 60, seat)});
    corner(Fern, room, 0);
    corner(Fern, room, 0);
}
void Unit::tellers(const Space &room) {
    const Axes a = axes(room);
    const int L = a.length(), W = a.width();
    // The counters stand across the short way when the room is long enough, else along it.
    const int w = catalog[Teller].width;
    const bool far = rng.chance(50);
    int count = std::min(7, (L - 220) / (w + 10));
    const int start = (L - count * w) / 20 * 10;
    const int v = far ? W - 200 - 80 : 200;
    for (int i = 0; i < count; ++i)
        group(room, {a.at(Teller, start + i * w, v, far ? 0 : 2), a.at(OfficeChair, start + i * w + 50, far ? v + 80 : v - 60, far ? 2 : 0)});
    // The public waits in rows, facing them.
    for (int row = 0; row < 3; ++row) {
        const int at = far ? v - 200 - row * 140 : v + 80 + 140 + row * 140;
        if (at < 30 || at + 60 > W - 30)
            break;
        for (int u = 120; u + 200 <= L - 100; u += 300)
            group(room, {a.at(Seats, u, at, far ? 0 : 2)});
    }
    run(FileCabinet, room, 3, 60);
    corner(Copier, room, 70);
    corner(WaterCooler, room, 60);
    for (int i = 0; i < 3; ++i)
        corner(Fern, room, 0);
    corner(Flag, room, 0);
}
void Unit::lobby(const Space &room) {
    front(room);
    const bool state = !strcmp(what.plan.name, "lobby_service"), homes = std::string(what.uses).find("mail") != std::string::npos;
    // Whoever works here crosses the gates in front of the lifts. In a public building, the detectors by the entrance.
    for (const auto &o : room.openings) {
        if (!o.passage)
            continue;
        const Frame f{o.side, o.line, 0, 0};
        if (o.width >= 300 && !homes) {
            const size_t mark = placed.size();
            auto &zones = here().clear;
            const auto before = zones;
            zones.clear();
            const int lanes = 4, wide = lanes * 110 + 30, from = snap(o.at - wide / 2, 10);
            for (int i = 0; i <= lanes; ++i)
                put(Turnstile, room, f, from + i * 110, 110, 0, 0);
            zones.insert(zones.begin(), before.begin(), before.end());
            zones.push_back(f.map(o.at - o.width / 2, 0, o.at + o.width / 2, 320));
            if (!keep(mark))
                break;
            break;
        }
    }
    if (state)
        for (const auto &o : room.openings)
            if (o.passage && o.width == 100 && o.side == opposite(street)) {
                const size_t mark = placed.size();
                const auto before = here().clear;
                here().clear.clear();
                put(Detector, room, Frame{o.side, o.line, 0, 0}, snap(o.at - 45, 10), 160, 0, 0);
                here().clear = before;
                keep(mark);
            }
    for (int i = 0; i < 2; ++i)
        run(Seats, room, 2, 70, 10, true);
    for (int i = 0; i < 1 + int(room.area() / 90); ++i)
        sofaSet(room);
    run(Vending, room, 1, 90);
    if (homes)
        run(Mailboxes, room, 2, 90, 10);
    if (state)
        corner(Flag, room, 0), corner(Flag, room, 0);
    for (int i = 0; i < 4; ++i)
        corner(Fern, room, 0);
    corner(binModel(), room, 0);
}
void Unit::shop(const Space &room) {
    front(room);
    aisles(room, Rack, 130, 130);
    run(DoubleFridge, room, 3, 90);
    run(Vending, room, 2, 90);
    corner(Crate, room, 60);
}
void Unit::mail(const Space &room) {
    run(Mailboxes, room, 4, 90, 10);
    run(Mailboxes, room, 3, 90, 10);
    if (axes(room).width() >= 400)
        island(room, Table, 3, 70, true); // Where it is sorted.
    middle(Bench, room, 90);
    run(Rack, room, 3, 80);
    for (int i = 0; i < 3 + int(room.area() / 30); ++i)
        corner(Crate, room, 60);
    posts(room, 1);
    corner(binModel(), room, 0);
}
void Unit::cell(const Space &room) {
    bed(room, false) || corner(Single, room, 60);
    corner(Toilet, room, 60);
    corner(Pedestal, room, 60);
}
void Unit::security(const Space &room) {
    posts(room, 4); // The screens of the cameras.
    run(Lockers, room, 3, 80);
    run(FileCabinet, room, 3, 70);
    if (room.area() > 25)
        table(room, false);
    corner(Couch2, room, 60);
    corner(WaterCooler, room, 60);
    hang(room);
    corner(ServerRack, room, 80);
    corner(Fern, room, 0);
}
void Unit::classroom(const Space &room) {
    const Axes a = axes(room);
    const int W = a.width();
    group(room, {a.at(Desk, 110, W / 20 * 10 - 60, 1), a.at(OfficeChair, 40, W / 20 * 10 - 30, 3)});
    for (int u = 280; u + 110 <= a.length() - 40; u += 170)
        for (int v = 40; v + 120 <= W - 30; v += 170)
            group(room, {a.at(Desk, u, v, 3), a.at(Chair, u + 60, v, 1), a.at(Chair, u + 60, v + 70, 1)});
    hang(room);
    corner(FileCabinet, room, 70);
    corner(Fern, room, 0);
    corner(binModel(), room, 0);
}
void Unit::firstAid(const Space &room) {
    for (int i = 0; i < 1 + int(room.area() / 16); ++i)
        bed(room, false);
    corner(Sink, room, 80, 80);
    run(Lockers, room, 1, 80);
    run(FileCabinet, room, 2, 70);
    posts(room, 1);
    run(Seats, room, 1, 60, 0, true);
    corner(CleaningCart, room, 0);
    corner(binModel(), room, 0);
}
// Transformers in a row behind a rail, and the panels on the walls.
void Unit::power(const Space &room) {
    const Axes a = axes(room);
    if (room.use == Generators) {
        for (int u = 100; u + 320 <= a.length() - 90; u += 440)
            for (int v : {a.width() / 20 * 10 - 60, 120})
                if (group(room, {a.at(Generator, u, v, 0)}))
                    break;
        run(Tank, room, 1, 60);
        run(Switchgear, room, 3, 80);
        run(Drum, room, 4, 0, 10);
    } else {
        for (int u = 60; u + 220 <= a.length() - 60; u += 300)
            group(room, {a.at(Transformer, u, 60, 0)});
        for (int u = 40; u + 200 <= a.length() - 160; u += 200)
            group(room, {a.at(SafetyRail, u, 300, 0)});
        run(Switchgear, room, 7, 90);
        run(Switchgear, room, 4, 90);
    }
    corner(Extinguisher, room, 40);
    corner(ToolChest, room, 80);
}
void Unit::water(const Space &room) {
    const Axes a = axes(room);
    for (int u = 50, n = 0; u + 200 <= a.length() - 90 && n < 4; u += 260)
        n += group(room, {a.at(Tank, u, 50, 0)});
    for (int u = 80, n = 0; u + 100 <= a.length() - 90 && n < 5; u += 200)
        n += group(room, {a.at(Pump, u, 370, 0)});
    run(Pipes, room, 2, 40);
    run(Pipes, room, 1, 40);
    run(Switchgear, room, 2, 80);
    corner(Boiler, room, 70);
    corner(Boiler, room, 70);
    corner(Bin, room, 0);
}
void Unit::workshop(const Space &room) {
    run(Bench, room, 2, 90, 10);
    run(Lockers, room, 3, 80);
    corner(ToolChest, room, 80);
    corner(ToolChest, room, 80);
    run(Rack, room, 4, 80);
    run(Rack, room, 3, 80);
    posts(room, 1);
    island(room, Bench, 3, 120, true);
    table(room, true);
    corner(Couch2, room, 60);
    for (int i = 0; i < 4; ++i)
        corner(rng.chance(50) ? Crate : Drum, room, 0);
    corner(CleaningCart, room, 0);
    corner(Extinguisher, room, 40);
}
void Unit::machines(const Space &room) {
    const Axes a = axes(room);
    for (int v : {80, 80 + 120 + 130, 80 + 2 * 250})
        for (int u = 110; u + 200 <= a.length() - 100 && v + 120 <= a.width() - 60; u += 330)
            if (rng.chance(80))
                group(room, {rng.chance(75) ? a.at(AirUnit, u, v, 0) : a.at(Pump, u, v, 0)});
    run(Tank, room, 1, 60);
    run(Pipes, room, 2, 40);
    run(Pipes, room, 1, 40);
    run(Switchgear, room, 4, 80);
    corner(Extinguisher, room, 40);
}
void Unit::furnish() {
    if (!what.uses) {
        House::furnish();
        return;
    }
    for (Space &s : here().spaces)
        switch (s.use) {
        case OpenOffice: desks(s); break;
        case Meeting: meeting(s); break;
        case Boss: boss(s, false); break;
        case Duo: boss(s, true); break;
        case Break: rest(s); break;
        case Servers: servers(s); break;
        case CopyRoom: copy(s); break;
        case Front: front(s); break;
        case Files: files(s); break;
        case Passage: // 1.5 m wide: only what leaves a way past it.
            corner(WaterCooler, s, 0);
            corner(Extinguisher, s, 0);
            for (int i = 0; i < 1 + int(s.area() / 12); ++i)
                rng.chance(60) ? corner(Fern, s, 0) : middle(Console, s, 0);
            break;
        case Men: stalls(s, true); break;
        case Women: stalls(s, false); break;
        case Janitor:
            corner(CleaningCart, s, 0);
            corner(Rack, s, 70);
            corner(Sink, s, 70, 80);
            corner(Laundry, s, 0);
            break;
        case Electrical:
            run(Switchgear, s, 3, 80);
            corner(Extinguisher, s, 0);
            break;
        case Waste:
            for (int i = 0; i < 4; ++i)
                corner(Drum, s, 0);
            corner(binModel(), s, 0);
            break;
        case Gym: gym(s); break;
        case Party: party(s); break;
        case Washers: washers(s); break;
        case Cafeteria: tables(s); break;
        case Kitchen:
            kitchen(s, false);
            run(DoubleFridge, s, 1, 90);
            run(Rack, s, 2, 80);
            corner(Crate, s, 60);
            break;
        case Hearing: hearing(s); break;
        case Tellers: tellers(s); break;
        case Lobby: lobby(s); break;
        case Shop: shop(s); break;
        case MailRoom: mail(s); break;
        case Cell: cell(s); break;
        case Security: security(s); break;
        case Classroom: classroom(s); break;
        case FirstAid: firstAid(s); break;
        case Substation: case Generators: power(s); break;
        case Pumps: water(s); break;
        case Maintenance: workshop(s); break;
        case Machines: machines(s); break;
        case Storage:
            if (s.area() > 28 && axes(s).width() >= 330)
                aisles(s, Rack, 150, 150);
            for (int i = 0; i < 2; ++i)
                run(Rack, s, 4, 80);
            for (int i = 0; i < 4 + int(s.area() / 20); ++i)
                corner(rng.chance(60) ? Crate : Drum, s, 60);
            break;
        default: break;
        }
}
bool Unit::complete() {
    why.clear();
    if (!what.uses)
        return (why = missing()).empty();
    for (const Space &s : here().spaces) {
        std::array<int, KindCount> count{};
        for (const Placed &p : placed) {
            const Ground m = world.get(p.id).center();
            if (here().at(tileOf(int(lroundf(m.x * 100)) - here().x0, 50), tileOf(int(lroundf(m.z * 100)) - here().z0, 50)) == indexOf(s))
                count[world.get(p.id).piece - 1]++;
        }
        bool fine = true;
        switch (s.use) {
        case OpenOffice: fine = count[Workstation] >= std::min(6, int(s.area() / 8)); break;
        case Meeting: fine = count[MeetingTable] && count[OfficeChair] >= 4; break;
        case Boss: fine = count[Desk] && count[OfficeChair]; break;
        case Duo: fine = count[Workstation] > 0; break;
        case Break: fine = count[Dining] || count[Couch] || count[Vending]; break;
        case Servers: fine = count[ServerRack] >= 3; break;
        case CopyRoom: fine = count[Copier] > 0; break;
        case Front: case Lobby: fine = count[Reception] > 0; break;
        case Files: fine = count[Archive] + count[FileCabinet] >= 2; break;
        case Men: case Women: fine = count[Toilet] >= 1 && count[Basin] >= 1; break;
        case Janitor: fine = count[CleaningCart] + count[Rack] > 0; break;
        case Electrical: fine = count[Switchgear] > 0; break;
        case Waste: fine = count[Drum] > 1; break;
        case Gym: fine = count[Treadmill] >= 2; break;
        case Party: fine = count[PoolTable] > 0; break;
        case Washers: fine = count[Washer] >= 3; break;
        case Cafeteria: fine = count[Dining] >= 4; break;
        case Kitchen: fine = (count[Fridge] || count[DoubleFridge]) && (count[Stove] || count[Stove6]); break;
        case Hearing: fine = count[Dais] && count[Seats] >= 4; break;
        case Tellers: fine = count[Teller] >= 3; break;
        case Shop: fine = count[Rack] >= 6; break;
        case MailRoom: fine = count[Mailboxes] >= 2; break;
        case Cell: fine = count[Single] && count[Toilet]; break;
        case Security: fine = count[Workstation] > 0; break;
        case Classroom: fine = count[Desk] >= 5; break;
        case FirstAid: fine = count[Single] > 0; break;
        case Substation: fine = count[Transformer] >= 2 && count[Switchgear] >= 4; break;
        case Generators: fine = count[Generator] > 0; break;
        case Pumps: fine = count[Tank] && count[Pump]; break;
        case Maintenance: fine = count[Bench] && count[Lockers]; break;
        case Machines: fine = count[AirUnit] >= 3; break;
        case Storage: fine = count[Rack] + count[Crate] > 1; break;
        default: break;
        }
        if (!fine)
            why += s.letter;
    }
    return why.empty();
}
} // namespace housegen
