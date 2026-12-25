#include "unit.h"
// Flats, offices and lobbies: the plan inside its rectangle, walls, doors and windows. Furniture in unit_rooms.cpp.

namespace housegen {
Unit::Unit(const UnitPlan &p, Rect place, Side toCorridor, int from, int to, std::array<bool, 4> facade, bool glass, int colours,
           unsigned layout)
    : House(layout, p.plan, false), what(p), at(place), doorFrom(from), doorTo(to), glazed(glass), taste(colours) {
    street = toCorridor;
    working = p.uses != nullptr;
    for (int i = 0; i < 4; ++i)
        blind[i] = !facade[i];
}
Use Unit::useOf(char letter) const {
    if (!what.uses)
        return House::useOf(letter);
    static constexpr std::pair<const char *, Use> names[] = {
        {"open", OpenOffice}, {"meeting", Meeting}, {"boss", Boss}, {"duo", Duo}, {"break", Break}, {"servers", Servers},
        {"copy", CopyRoom}, {"front", Front}, {"files", Files}, {"passage", Passage}, {"men", Men}, {"women", Women},
        {"janitor", Janitor}, {"electrical", Electrical}, {"waste", Waste}, {"gym", Gym}, {"party", Party}, {"washers", Washers},
        {"cafeteria", Cafeteria}, {"kitchen", Kitchen}, {"hearing", Hearing}, {"tellers", Tellers}, {"lobby", Lobby}, {"shop", Shop},
        {"mail", MailRoom}, {"cell", Cell}, {"security", Security}, {"classroom", Classroom}, {"firstaid", FirstAid}, {"storage", Storage},
        {"substation", Substation}, {"generators", Generators}, {"pumps", Pumps}, {"maintenance", Maintenance}, {"machines", Machines}};
    Use now = Passage;
    for (auto &word : split(what.uses)) {
        if (word.size() == 1 && word[0] == letter)
            return now;
        for (auto &[name, use] : names)
            if (word == name)
                now = use;
    }
    return Passage;
}
// The sizes of a drawing, chosen inside their ranges to add up to a total. Empty when they cannot.
std::vector<int> Unit::fit(const char *text, int total) {
    std::vector<int> size, most;
    for (auto &s : split(text)) {
        size.push_back(std::stoi(s));
        size_t dash = s.find('-');
        most.push_back(dash == std::string::npos ? size.back() : std::stoi(s.substr(dash + 1)));
    }
    int left = total;
    for (int s : size)
        left -= s;
    while (left > 0) {
        std::vector<int> open;
        for (size_t i = 0; i < size.size(); ++i)
            if (size[i] < most[i])
                open.push_back(int(i));
        if (open.empty())
            return {};
        size[open[rng.below(int(open.size()))]] += 50;
        left -= 50;
    }
    if (left)
        return {};
    std::vector<int> edges{0};
    for (int s : size)
        edges.push_back(edges.back() + s);
    return edges;
}
void Unit::lay(bool mirror) {
    const bool x = alongX(street);
    const auto xs = fit(plan.columns, x ? at.w() : at.d()), zs = fit(plan.rows, x ? at.d() : at.w());
    if (!(House::complete = !xs.empty() && !zs.empty())) {
        why = "sizes";
        return;
    }
    home = lot = at;
    Floor &f = floors[Street];
    f.w = at.w() / 50, f.d = at.d() / 50;
    f.x0 = at.x0, f.z0 = at.z0;
    f.region = at;
    f.room.assign(f.w * f.d, -1);
    f.way.assign(f.w * f.d, Free);
    f.stack.assign(f.w * f.d, 0);
    world.levels[Street] = {at.x0 * .01f, at.z0 * .01f, at.x1 * .01f, at.z1 * .01f};
    world.selectLevel(Street);
    world.house = true;
    const auto rows = split(plan.ground);
    const int w = xs.back() / 50, d = zs.back() / 50;
    for (int j = 0, r = 0; j < d; ++j) {
        while (zs[r + 1] <= j * 50)
            ++r;
        for (int i = 0, c = 0; i < w; ++i) {
            while (xs[c + 1] <= i * 50)
                ++c;
            const char cell = rows[r][c], letter = cell >= 'a' ? char(cell - 32) : cell;
            // The last row of the drawing goes to the corridor.
            const int along = mirror ? w - 1 - i : i, away = street == South || street == East ? j : d - 1 - j;
            const int n = x ? away * f.w + along : along * f.w + away;
            size_t k = 0;
            while (k < f.spaces.size() && f.spaces[k].letter != letter)
                ++k;
            if (k == f.spaces.size())
                f.spaces.push_back({useOf(letter), letter});
            f.room[n] = int(k);
            if (cell >= 'a')
                f.way[n] = Through;
        }
    }
    for (size_t k = 0; k < f.spaces.size(); ++k) {
        Space &s = f.spaces[k];
        s.box = {INT32_MAX, INT32_MAX, INT32_MIN, INT32_MIN};
        for (int j = 0; j < f.d; ++j)
            for (int i = 0; i < f.w; ++i)
                if (f.at(i, j) == int(k)) {
                    const int px = f.x0 + i * 50, pz = f.z0 + j * 50;
                    s.box = {std::min(s.box.x0, px), std::min(s.box.z0, pz), std::max(s.box.x1, px + 50), std::max(s.box.z1, pz + 50)};
                    ++s.tiles;
                }
    }
}
void Unit::addWalls() {
    Floor &f = here();
    // The ones around it belong to the storey: here only to furnish against them.
    for (Side side : {North, East, South, West}) {
        const Rect &r = at;
        const Rect p = side == North ? Rect{r.x0, r.z0, r.x1, r.z0} : side == South ? Rect{r.x0, r.z1, r.x1, r.z1}
                     : side == West  ? Rect{r.x0, r.z0, r.x0, r.z1} : Rect{r.x1, r.z0, r.x1, r.z1};
        addWall(world, blind[side] ? Wall : Facade, p.x0, p.z0, p.x1, p.z1);
    }
    for (bool x : {true, false})
        for (int line = 1; line < (x ? f.d : f.w); ++line) {
            int from = -1;
            for (int k = 0; k <= (x ? f.w : f.d); ++k) {
                const bool wall = k < (x ? f.w : f.d) && f.at(x ? k : line, x ? line : k) != f.at(x ? k : line - 1, x ? line - 1 : k);
                if (wall && from < 0)
                    from = k;
                if (wall || from < 0)
                    continue;
                const int lo = (x ? f.x0 : f.z0) + from * 50, hi = (x ? f.x0 : f.z0) + k * 50, on = (x ? f.z0 : f.x0) + line * 50;
                const int p[4] = {x ? lo : on, x ? on : lo, x ? hi : on, x ? on : hi};
                addWall(world, Wall, p[0], p[1], p[2], p[3]);
                this->line("wall " + four(p[0], p[1], p[2], p[3]));
                from = -1;
            }
        }
}
// From the corridor or from the street, straight into a room.
void Unit::entry(char letter, char type) {
    Space *s = spaceOf(letter);
    if (!s) {
        House::complete = false;
        return;
    }
    const int room = int(s - here().spaces.data());
    const bool outside = type == '<' || type == '{';
    const int width = type == ']' ? std::min(500, (alongX(street) ? s->box.w() : s->box.d()) / 20 * 20 - 200) : type == '{' ? 260 : 100;
    struct Spot {
        Frame f;
        int at, cost;
    };
    std::vector<Spot> spots;
    auto gate = [&](const Frame &f, int t) {
        const Rect p = Frame{f.side, f.line, 0, 0}.map(t, 40, t, 40);
        gates.push_back({p.x0, p.z0});
    };
    for (auto &f : frames(room, true)) {
        if (f.other >= 0 || f.side != (outside ? opposite(street) : street))
            continue;
        const int lo = std::max(f.a, outside ? f.a : doorFrom) + 20 + width / 2, hi = std::min(f.b, outside ? f.b : doorTo) - 20 - width / 2;
        for (int t = lo; t <= hi; t += 10) {
            const Rect behind = Frame{f.side, f.line, 0, 0}.map(t, 20, t, 20);
            const bool through = here().wayAt(tile(behind.x0 - here().x0), tile(behind.z0 - here().z0)) == Through;
            const int middle = abs(2 * t - f.a - f.b) / 2, end = std::min(t - f.a, f.b - t);
            spots.push_back({f, t, (type == ']' || type == '{' ? middle : end + rng.below(25)) + (through ? 0 : 300)});
        }
    }
    std::stable_sort(spots.begin(), spots.end(), [](const Spot &p, const Spot &q) { return p.cost < q.cost; });
    for (auto &p : spots) {
        if (!apart(room, p.f, p.at, width))
            continue;
        if (type == ']') {
            if (!addDoorway(world, alongX(street) ? p.at : p.f.line, alongX(street) ? p.f.line : p.at, width))
                continue;
            openings.push_back("doorway " + point(p.f, p.at) + " " + num(width));
            open(room, p.f, p.at, width, false);
            gate(p.f, p.at);
            return;
        }
        const bool was = glassy;
        glassy = outside || (glassy && s->use != Men && s->use != Women);
        bool done = false;
        if (type == '{') {
            done = cutDoor(p.f, p.at - 70) && cutDoor(p.f, p.at + 70);
            if (done)
                open(room, p.f, p.at - 70, 100, true), open(room, p.f, p.at + 70, 100, true);
            frontDoor = {p.f.side, p.f.line, p.at, 260, true};
        } else if ((done = cutDoor(p.f, p.at)))
            open(room, p.f, p.at, 100, true);
        glassy = was;
        if (done) {
            gate(p.f, p.at);
            return;
        }
    }
    House::complete = false;
    why = std::string("entry ") + letter + type;
}
void Unit::addLinks() {
    for (auto &l : split(plan.links))
        if (l.size() == 2)
            entry(l[0], l[1]);
    for (auto &l : split(plan.links))
        if (l.size() == 3) {
            // Meeting rooms and the offices of bosses have glass doors where the walls are glass.
            const Space *a = spaceOf(l[0]);
            const bool was = glassy;
            glassy = glazed && a && (a->use == Meeting || a->use == Boss || a->use == Lobby || a->use == Break);
            link(l[0], l[2], l[1]);
            glassy = was;
            if (!House::complete && why.empty())
                why = "link " + l;
        }
}
// Windows from wall to wall, and partitions of glass around meeting rooms and offices.
void Unit::addGlass() {
    auto fill = [&](int k, const Frame &f, bool mine, int least) {
        Space &s = here().spaces[k];
        // What is free between the doors of this wall.
        std::vector<std::pair<int, int>> free{{f.a + 20, f.b - 20}};
        for (const auto &o : s.openings)
            if (o.side == f.side && o.line == f.line) {
                std::vector<std::pair<int, int>> next;
                for (auto [a, b] : free) {
                    const int lo = o.at - o.width / 2 - 20, hi = o.at + o.width / 2 + 20;
                    if (hi <= a || lo >= b)
                        next.push_back({a, b});
                    else {
                        next.push_back({a, lo});
                        next.push_back({hi, b});
                    }
                }
                free = next;
            }
        for (auto [a, b] : free) {
            if (b - a < least)
                continue;
            const int panes = (b - a + 20 + 319) / 320, width = ((b - a - 20 * (panes - 1)) / panes) / 20 * 20;
            const int spare = b - a - panes * width - 20 * (panes - 1);
            for (int i = 0; i < panes; ++i) {
                const int t = snap(a + spare / 2 + i * (width + 20) + width / 2, 10);
                ObjectId pane = addWindow(world, alongX(f.side) ? t : f.line, alongX(f.side) ? f.line : t, width, glazedPane);
                if (!pane)
                    continue;
                openings.push_back("glazing " + point(f, t) + " " + num(width));
                if (mine)
                    s.openings.push_back({f.side, f.line, t, width, false, pane});
            }
        }
    };
    for (size_t k = 0; k < here().spaces.size(); ++k) {
        const Use use = here().spaces[k].use;
        for (auto &f : frames(int(k), true)) {
            if (f.other < 0) {
                if (!blind[f.side])
                    fill(int(k), f, true, 80);
                else if (f.side == street && (use == Front || use == Lobby || use == Gym || use == Cafeteria)) { // Shop windows to the corridor.
                    Frame part = f;
                    part.a = std::max(f.a, doorFrom), part.b = std::min(f.b, doorTo);
                    if (part.b - part.a >= 200 && glazed)
                        fill(int(k), part, true, 100);
                }
            } else if (glazed && (use == Meeting || use == Boss) &&
                       (here().spaces[f.other].use == OpenOffice || here().spaces[f.other].use == Passage))
                fill(int(k), f, true, 100);
        }
    }
}
bool Unit::shape(bool mirror) {
    lay(mirror);
    if (!House::complete)
        return false;
    addWalls();
    addLinks();
    if (!House::complete)
        return false;
    if (glazed)
        addGlass();
    else
        addWindows();
    for (auto &o : openings)
        line(o);
    if (reachable())
        return true;
    why = "reach";
    return false;
}
void Unit::colours() {
    static const char *livingFloors[] = {"wood", "parquet", "walnut", "rustic", "fitted_carpet", "fitted_carpet"};
    static const char *kitchenFloors[] = {"slate", "tile", "white_tile", "dark_tile"};
    static const char *bathFloors[] = {"tile", "white_tile", "dark_tile"};
    static const char *livingPaints[] = {"white", "cream", "sand", "sage", "sky", "blush", "grey", "butter", "olive"};
    static const char *bedPaints[] = {"white", "cream", "sky", "blush", "lilac", "mint", "sage", "grey", "navy", "butter"};
    static const char *bathPaints[] = {"tiles", "blue_tiles", "green_tiles", "tiles"};
    static const char *workPaints[] = {"white", "grey", "white", "sky", "sage", "cream"};
    static const char *accents[] = {"navy", "olive", "terracotta", "sage", "sky"};
    const char *social = rng.pick(livingFloors), *socialPaint = rng.pick(livingPaints);
    const char *work = workPaints[taste % 6], *accent = rng.pick(accents);
    for (size_t k = 0; k < here().spaces.size(); ++k) {
        const char *f = "office_carpet", *p = work;
        switch (here().spaces[k].use) {
        case Living: case Hall: case DiningRoom: case Closet: f = social, p = socialPaint; break;
        case Kitchen: f = rng.pick(kitchenFloors), p = rng.chance(60) ? "tiles" : "white"; break;
        case Bedroom: case Master: case Office: f = rng.pick(livingFloors), p = rng.pick(bedPaints); break;
        case Bath: case Powder: f = rng.pick(bathFloors), p = rng.pick(bathPaints); break;
        case LaundryRoom: case Washers: f = "white_tile", p = "tiles"; break;
        case Men: f = "dark_tile", p = "tiles"; break;
        case Women: f = "white_tile", p = "tiles"; break;
        case Janitor: case Electrical: case Waste: case Storage: case Workshop: f = "concrete", p = "grey"; break;
        case Meeting: case Boss: p = accent; if (taste % 3 == 0) f = "wood"; break;
        case Break: case FirstAid: f = "white_tile", p = "mint"; break;
        case Servers: f = "epoxy", p = "white"; break;
        case Substation: case Generators: f = "steel_plate", p = "concrete"; break;
        case Pumps: case Machines: f = "epoxy", p = "concrete"; break;
        case Maintenance: f = "concrete", p = "brick"; break;
        case Gym: f = "epoxy", p = accent; break;
        case Party: f = "walnut", p = accent; break;
        case Cafeteria: f = "terrazzo", p = "cream"; break;
        case Lobby: f = "marble", p = "cream"; break;
        case Tellers: f = "marble", p = "white"; break;
        case Shop: f = "white_tile", p = "white"; break;
        case Hearing: f = "walnut", p = "cream"; break;
        case Cell: f = "concrete", p = "concrete"; break;
        case Files: case MailRoom: case Security: case CopyRoom: f = taste % 2 ? "terrazzo" : "office_carpet", p = "grey"; break;
        default: break;
        }
        for (auto &r : pieces(int(k))) {
            floor(r, f);
            line("paint " + four(r.x0, r.z0, r.w(), r.d()) + " " + p);
        }
    }
}
bool Unit::settle(unsigned seed) {
    rng = Rng(seed);
    wide = rng.chance(35);
    // What a company buys, it buys the same for everybody.
    if (what.uses) {
        const int set = taste + what.plan.name[0];
        for (int kind = Workstation; kind <= Helipad; ++kind)
            tones[kind] = int16_t((set + kind * 7) % 24);
        tones[Chair] = -1;
        for (Kind k : {Vending, Seats, Car, Motorcycle, Drum})
            tones[k] = -1;
    }
    colours();
    furnish();
    if (!complete())
        return false;
    decorate();
    return true;
}
Unit::Axes Unit::axes(const Space &room) {
    const Rect in = room.box.grow(-10);
    return {in, in.w() >= in.d()};
}
Unit::Piece Unit::Axes::at(Kind kind, int u, int v, int facing, int along, int across) const {
    const int w = along ? along : facing & 1 ? catalog[kind].depth : catalog[kind].width;
    const int d = across ? across : facing & 1 ? catalog[kind].width : catalog[kind].depth;
    // Facing +v, -u, -v and +u, as quarter turns of the world.
    static constexpr int turnsX[] = {0, 1, 2, 3}, turnsZ[] = {3, 2, 1, 0};
    const int turn = (x ? turnsX : turnsZ)[facing & 3];
    const int size = turn & 1;
    const int px = in.x0 + (x ? u : v), pz = in.z0 + (x ? v : u), sx = x ? w : d, sz = x ? d : w;
    return {kind, px, pz, turn, size ? sz : sx, size ? sx : sz};
}
bool Unit::group(const Space &room, const std::vector<Piece> &pieces) {
    const size_t mark = placed.size(), zones = here().clear.size();
    for (const Piece &p : pieces) {
        const bool same = p.width == catalog[p.kind].width && p.depth == catalog[p.kind].depth;
        if (!putAt(p.kind, room, p.x, p.z, p.turn, 0, same ? 0 : p.width, same ? 0 : p.depth)) {
            while (placed.size() > mark)
                undo();
            here().clear.resize(zones);
            return false;
        }
    }
    return keep(mark);
}
int Unit::run(Kind kind, const Space &room, int most, int clearance, int gap, bool windows) {
    const int w = catalog[kind].width, d = catalog[kind].depth;
    for (int count = most; count > 0; --count) {
        const int length = count * w + (count - 1) * gap;
        int tries = 0;
        for (auto &s : spotsFor(room, length, d, [&](const Frame &f, int t, const Rect &r) {
                 if (!windows && atWindow(room, r))
                     return -1;
                 return edge(f, t, length) + std::max(0, 90 - doorGap(room, r));
             })) {
            const size_t mark = placed.size();
            bool all = true;
            for (int i = 0; i < count && all; ++i)
                all = put(kind, room, s.f, s.t + i * (w + gap), 0, 0, clearance) != 0;
            if (all && keep(mark))
                return count;
            while (placed.size() > mark)
                undo();
            if (++tries > 60)
                break;
        }
    }
    return 0;
}
void Unit::aisles(const Space &room, Kind kind, int from, int aisle) {
    const Axes a = axes(room);
    const int w = catalog[kind].width, d = catalog[kind].depth;
    for (int u = from; u + 2 * d <= a.length() - 100; u += 2 * d + aisle) // Across, so the light runs down the aisles.
        for (int count = (a.width() - 180) / w; count > 0; --count) {
            std::vector<Piece> set;
            const int v = (a.width() - count * w) / 20 * 10;
            for (int i = 0; i < count; ++i) {
                set.push_back(a.at(kind, u, v + i * w, 1));
                set.push_back(a.at(kind, u + d, v + i * w, 3));
            }
            if (group(room, set))
                break;
        }
}
int Unit::posts(const Space &room, int most) {
    const int w = catalog[Workstation].width, d = catalog[Workstation].depth;
    for (int count = most; count > 0; --count)
        for (auto &s : spotsFor(room, count * w, d + 60, [&](const Frame &f, int t, const Rect &r) {
                 return edge(f, t, count * w) + (atWindow(room, r) ? 40 : 0) + std::max(0, 160 - doorGap(room, r));
             })) {
            const size_t mark = placed.size(), zones = here().clear.size();
            bool all = true;
            for (int i = 0; i < count && all; ++i)
                all = put(Workstation, room, s.f, s.t + i * w, 0, 0, 0) && put(OfficeChair, room, s.f, s.t + i * w + 40, d, 2, 0);
            if (all && keep(mark))
                return count;
            while (placed.size() > mark)
                undo();
            here().clear.resize(zones);
        }
    return 0;
}
void Unit::island(const Space &room, Kind kind, int most, int gap, bool pairs) {
    const Axes a = axes(room);
    const int w = catalog[kind].width, d = catalog[kind].depth, deep = pairs ? 2 * d : d;
    for (int count = std::min(most, (a.length() - 200 + gap) / (w + gap)); count > 0; --count) {
        const int start = (a.length() - count * w - (count - 1) * gap) / 20 * 10, v = (a.width() - deep) / 20 * 10;
        int done = 0;
        for (int i = 0; i < count; ++i) {
            const int u = start + i * (w + gap);
            done += pairs ? group(room, {a.at(kind, u, v, 2), a.at(kind, u, v + d, 0)}) : group(room, {a.at(kind, u, v, 0)});
        }
        if (done)
            return;
    }
}
void Unit::hang(const Space &room) {
    best(Whiteboard, room, 0, [&](const Frame &f, int t, const Rect &r) { return atWindow(room, r) ? -1 : off(f, t, 180) + std::max(0, 60 - doorGap(room, r)); });
}
} // namespace housegen
