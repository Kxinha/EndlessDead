#include "house.h"
// Plan, walls, stairs, openings, windows, colours, yard and the scene text of a generated house.

namespace housegen {
Use House::useOf(char c) {
    switch (c) {
    case 'L': return Living;
    case 'K': return Kitchen;
    case 'D': return DiningRoom;
    case 'M': return Master;
    case 'A': case 'C': case 'E': return Bedroom;
    case 'O': return Office;
    case 'B': case 'Q': return Bath;
    case 'P': return Powder;
    case 'W': return LaundryRoom;
    case 'S': case 'X': return Closet;
    case 'T': return Storage;
    case 'R': return Workshop;
    default: return Hall;
    }
}
std::vector<int> House::sizes(const char *text) {
    std::vector<int> at{0};
    for (auto &s : split(text)) {
        int lo = std::stoi(s), hi = lo;
        if (size_t dash = s.find('-'); dash != std::string::npos)
            hi = std::stoi(s.substr(dash + 1));
        at.push_back(at.back() + rng.range(lo, hi, 50));
    }
    return at;
}
void House::lay() {
    const auto xs = sizes(plan.columns), zs = sizes(plan.rows);
    const bool mirror = rng.chance(50), turned = rng.chance(50);
    street = turned ? East : South;
    const int w = xs.back() / 50, d = zs.back() / 50, W = turned ? d : w, D = turned ? w : d;
    home = {-W / 2 * 50, -D / 2 * 50, -W / 2 * 50 + W * 50, -D / 2 * 50 + D * 50};
    auto margin = [&](Side s) { return s == street ? rng.range(400, 550, 50) : s == opposite(street) ? rng.range(300, 450, 50) : rng.range(250, 400, 50); };
    lot = {home.x0 - margin(West), home.z0 - margin(North), home.x1 + margin(East), home.z1 + margin(South)};
    int next = lot.x1 + 300;
    for (int n : {int(Street), int(Upstairs), int(Cellar)}) {
        const char *drawing = n == Street ? plan.ground : n == Upstairs ? plan.upper : basement ? plan.cellar : nullptr;
        if (!drawing)
            continue;
        const auto rows = split(drawing);
        Floor &f = floors[n];
        f.w = W, f.d = D;
        f.room.assign(W * D, -1);
        f.way.assign(W * D, Free);
        f.stack.assign(W * D, 0);
        std::string cells(W * D, '.');
        for (int j = 0, r = 0; j < d; ++j) {
            while (zs[r + 1] <= j * 50)
                ++r;
            for (int i = 0, c = 0; i < w; ++i) {
                while (xs[c + 1] <= i * 50)
                    ++c;
                char cell = rows[r][c];
                if (!basement && (cell == 'v' || cell == 'Z'))
                    cell = 'X';
                if (cell == '%' && !basement)
                    cell = '^';
                int u = mirror ? w - 1 - i : i;
                cells[turned ? u * W + j : j * W + u] = cell;
            }
        }
        // The way a flight is entered: from the street side on the storey it goes up from (the plan has the
        // street at the bottom), from the back on the one it goes down from.
        const int sx = street == East, sz = street == South;
        for (int j = 0; j < D; ++j)
            for (int i = 0; i < W; ++i) {
                char cell = cells[j * W + i];
                if (cell == '.')
                    continue;
                if (cell == '%')
                    f.stack[j * W + i] = 1;
                if (cell == '^' || cell == 'v' || cell == '%') {
                    bool climbs = cell == 'v' ? n == Cellar : n == Street;
                    int u = i, v = j;
                    while (cells[v * W + u] == cell)
                        u += climbs ? sx : -sx, v += climbs ? sz : -sz;
                    f.way[j * W + i] = Flight;
                    cell = cells[v * W + u];
                } else if (cell >= 'a')
                    f.way[j * W + i] = Through;
                char letter = cell >= 'a' ? char(cell - 32) : cell;
                size_t k = 0;
                while (k < f.spaces.size() && f.spaces[k].letter != letter)
                    ++k;
                if (k == f.spaces.size())
                    f.spaces.push_back({useOf(letter), letter});
                f.room[j * W + i] = int(k);
            }
        if (n == Street)
            f.region = lot;
        else {
            // The black around an upper floor hides the shaft of its stairs, 3 m deep: seen at 30 degrees it
            // reaches 3.7 m further along X and Z.
            const int front = n == Upstairs ? 400 : 100;
            f.region = {next, home.z0 - 100, next + 100 + home.w() + front, home.z1 + front};
            next = f.region.x1 + 300;
        }
        f.x0 = n == Street ? home.x0 : f.region.x0 + 100;
        f.z0 = home.z0;
        world.levels[n] = {f.region.x0 * .01f, f.region.z0 * .01f, f.region.x1 * .01f, f.region.z1 * .01f};
        for (size_t k = 0; k < f.spaces.size(); ++k) {
            Space &s = f.spaces[k];
            s.box = {INT32_MAX, INT32_MAX, INT32_MIN, INT32_MIN};
            for (int j = 0; j < D; ++j)
                for (int i = 0; i < W; ++i)
                    if (f.at(i, j) == int(k)) {
                        int x = f.x0 + i * 50, z = f.z0 + j * 50;
                        s.box = {std::min(s.box.x0, x), std::min(s.box.z0, z), std::max(s.box.x1, x + 50), std::max(s.box.z1, z + 50)};
                        s.tiles += f.wayAt(i, j) != Flight;
                    }
        }
    }
    // Now and then the smallest bedroom of a larger house is a study.
    Space *spare = nullptr;
    int beds = 0;
    for (Floor &f : floors)
        for (Space &s : f.spaces)
            if (s.use == Bedroom && ++beds && (!spare || s.tiles < spare->tiles))
                spare = &s;
    if (beds > 1 && rng.chance(30))
        spare->use = Office;
    if (plan.upper) // The suite of the owners is upstairs in most of them: the one downstairs is for guests.
        for (Space &s : floors[Street].spaces)
            if (s.use == Master)
                s.use = Bedroom;
}
std::vector<Frame> House::frames(int room, bool apart) const {
    const Floor &f = here();
    std::vector<Frame> list;
    for (Side side : {North, East, South, West}) {
        const bool x = alongX(side);
        const int di = side == East ? 1 : side == West ? -1 : 0, dj = side == South ? 1 : side == North ? -1 : 0;
        for (int line = 0; line < (x ? f.d : f.w); ++line)
            for (int k = 0, open = -2; k <= (x ? f.w : f.d); ++k) {
                int i = x ? k : line, j = x ? line : k, other = -2;
                if (k < (x ? f.w : f.d) && f.at(i, j) == room && f.wayAt(i, j) != Flight && f.at(i + di, j + dj) != room)
                    other = apart ? f.at(i + di, j + dj) : 0;
                int at = (x ? f.x0 : f.z0) + k * 50;
                if (open != -2 && other == open)
                    list.back().b = at + 50;
                else if (other != -2)
                    list.push_back({side, (x ? f.z0 : f.x0) + (line + (side == South || side == East)) * 50, at, at + 50, other});
                open = other;
            }
    }
    return list;
}
void House::addWalls() {
    Floor &f = here();
    const bool cellar = world.level == Cellar;
    // Walls beside the stairs, inside the room they start from: always behind the high end, often at the side.
    const bool enclosed = rng.chance(55);
    auto beside = [&](int i, int j, int di, int dj) {
        for (int flip : {0, 1}) {
            int u = flip ? i + di : i, v = flip ? j + dj : j, a = flip ? -di : di, b = flip ? -dj : dj;
            if (f.wayAt(u, v) != Flight || f.wayAt(u + a, v + b) == Flight || !climbs(u, v))
                continue;
            bool sideways = street == South ? a != 0 : b != 0, back = street == South ? b < 0 : a < 0;
            // Stacked: the basement flight is entered from behind (addCellarDoor).
            return (back && !f.stack[v * f.w + u]) || (sideways && enclosed);
        }
        return false;
    };
    for (bool x : {true, false})
        for (int line = 0; line <= (x ? f.d : f.w); ++line) {
            int from = 0, kind = 0;
            for (int k = 0; k <= (x ? f.w : f.d); ++k) {
                int now = 0;
                if (k < (x ? f.w : f.d)) {
                    int i = x ? k : line, j = x ? line : k, di = x ? 0 : -1, dj = x ? -1 : 0;
                    int a = f.at(i + di, j + dj), b = f.at(i, j);
                    if (a != b)
                        now = a < 0 || b < 0 ? 2 : 1;
                    else if (a >= 0 && beside(i, j, di, dj))
                        now = 1;
                }
                if (now == kind)
                    continue;
                if (kind) {
                    int lo = (x ? f.x0 : f.z0) + from * 50, hi = (x ? f.x0 : f.z0) + k * 50, at = (x ? f.z0 : f.x0) + line * 50;
                    int thick = cellar && kind == 2 ? 20 : 0;
                    bool facade = !cellar && kind == 2;
                    int p[4] = {x ? lo : at, x ? at : lo, x ? hi : at, x ? at : hi};
                    addWall(world, facade ? Facade : Wall, p[0], p[1], p[2], p[3], thick);
                    this->line((facade ? "facade " : "wall ") + four(p[0], p[1], p[2], p[3]) + (thick ? " 20" : ""));
                }
                kind = now;
                from = k;
            }
        }
}
bool House::climbs(int i, int j) const {
    for (auto &s : steps)
        if (s.storey == world.level && i * 50 + here().x0 >= s.cell.x0 && i * 50 + here().x0 < s.cell.x1 &&
            j * 50 + here().z0 >= s.cell.z0 && j * 50 + here().z0 < s.cell.z1)
            return s.up;
    return false;
}
void House::findSteps() {
    const auto rowsOf = [&](int n) { return n == Street ? plan.ground : n == Upstairs ? plan.upper : plan.cellar; };
    for (int n = 0; n < storeys; ++n) {
        Floor &f = floors[n];
        if (f.room.empty())
            continue;
        const bool z = street == South; // The flight runs along Z.
        const int wide = z ? 3 : 7, deep = z ? 7 : 3;
        std::vector<char> done(f.w * f.d);
        for (int j = 0; j < f.d; ++j)
            for (int i = 0; i < f.w; ++i) {
                if (f.wayAt(i, j) != Flight || done[j * f.w + i])
                    continue;
                for (int v = j; v < std::min(f.d, j + deep); ++v)
                    for (int u = i; u < std::min(f.w, i + wide); ++u)
                        done[v * f.w + u] = 1;
                Rect cell{f.x0 + i * 50, f.z0 + j * 50, f.x0 + (i + wide) * 50, f.z0 + (j + deep) * 50};
                // The room of the tiles was taken from the end it is entered at.
                bool both = std::string(rowsOf(n)).find('^') != std::string::npos && n == Street && basement;
                bool up = n == Cellar || (n == Street && !both && plan.upper);
                if (both) { // Side by side on the ground floor: the one the upper storey also has goes up.
                    const Floor &above = floors[Upstairs];
                    up = above.wayAt(i, j) == Flight && above.wayAt(i + wide - 1, j + deep - 1) == Flight;
                }
                steps.push_back({n, cell, up, f.at(i, j)});
                if (f.stack[j * f.w + i]) { // The basement flight under it, entered from the room behind.
                    steps.back().stacked = true;
                    steps.push_back({n, cell, false, z ? f.at(i, j - 1) : f.at(i - 1, j), true});
                }
            }
    }
}
void House::addSteps() {
    for (auto &s : steps) {
        if (s.storey != world.level)
            continue;
        const bool z = street == South;
        const Rect &c = s.cell;
        // 130 x 300 cm inside the 150 x 350 cell, between the wall faces.
        Rect r = z ? Rect{c.x0 + 10, c.z0 + 30, c.x0 + 140, c.z0 + 330} : Rect{c.x0 + 30, c.z0 + 10, c.x0 + 330, c.z0 + 140};
        int turn = s.up ? (z ? 0 : 3) : (z ? 2 : 1);
        Kind kind = s.up ? Steps : Stairs;
        ObjectId id = place(world, kind, r.x0, r.z0, turn, 130, 300);
        if (!id) {
            complete = false;
            return;
        }
        (s.up ? world.up : world.down)[world.level] = id;
        line("furniture " + std::string(catalog[kind].name) + " " + num(r.x0) + " " + num(r.z0) + " " + num(turn) + " 130 300");
        Rect zone = frontZone(r, turn, 120);
        here().bodies.push_back(c);
        here().clear.push_back(zone);
        here().spaces[s.host].spots.push_back({(zone.x0 + zone.x1) / 20 * 10, (zone.z0 + zone.z1) / 20 * 10});
    }
}
// A stacked basement flight starts behind the one going up. When the room behind is another one, a door leads
// from it to the top of the flight, in the wall at the high end of the flight going up.
void House::addCellarDoor() {
    for (auto &s : steps) {
        if (s.storey != world.level || !s.stacked || s.up)
            continue;
        const bool z = street == South;
        const int front = here().at((s.cell.x0 - here().x0) / 50, (s.cell.z0 - here().z0) / 50);
        if (s.host < 0) {
            complete = false;
            return;
        }
        if (s.host == front)
            continue;
        const int at = snap(z ? (s.cell.x0 + s.cell.x1) / 2 : (s.cell.z0 + s.cell.z1) / 2, 10);
        bool done = false;
        for (auto &f : frames(s.host, true))
            if (!done && f.other == front && f.side == (z ? South : East) && f.line == (z ? s.cell.z0 : s.cell.x0) &&
                f.a <= at - 60 && f.b >= at + 60 && cutDoor(f, at)) {
                Frame g = f;
                g.other = -1; // The other side is the top of the flight: nothing to keep clear there.
                open(s.host, g, at, 100, true);
                done = true;
            }
        complete = complete && done;
    }
}
Space *House::spaceOf(char letter) {
    for (auto &s : here().spaces)
        if (s.letter == letter)
            return &s;
    return nullptr;
}
void House::open(int room, const Frame &f, int at, int width, bool leaf) {
    for (int k : {room, f.other}) {
        if (k < 0)
            continue;
        Space &s = here().spaces[k];
        Side side = k == room ? f.side : opposite(f.side);
        s.openings.push_back({side, f.line, at, width, true});
        int depth = leaf ? doorDepth(s) : 80;
        here().clear.push_back(Frame{side, f.line, 0, 0}.map(at - width / 2 - 10, 0, at + width / 2 + 10, depth));
    }
}
bool House::apart(int room, const Frame &f, int at, int width) {
    for (auto &o : here().spaces[room].openings)
        if (o.side == f.side && o.line == f.line && abs(o.at - at) < (o.width + width) / 2 + 30)
            return false;
    return true;
}
void House::link(char a, char b, char type) {
    Space *first = spaceOf(a), *second = spaceOf(b);
    if (!first || !second)
        return;
    int room = int(first - here().spaces.data()), other = int(second - here().spaces.data());
    std::vector<Frame> shared;
    for (auto &f : frames(room, true))
        if (f.other == other)
            shared.push_back(f);
    std::sort(shared.begin(), shared.end(), [](const Frame &p, const Frame &q) { return p.b - p.a > q.b - q.a; });
    if (type == '*')
        type = rng.chance(65) ? '=' : '-';
    if (type == '=' && !shared.empty() && shared[0].b - shared[0].a >= 350) {
        const Frame &f = shared[0];
        int most = std::min(500, f.b - f.a - 40) / 20 * 20, width = std::min(most, rng.range(300, 500, 20));
        int slack = (f.b - f.a - 40 - width) / 2, at = (f.a + f.b) / 2 + rng.range(-slack, slack, 10);
        at = snap(at, 10);
        if (f.a + 20 <= at - width / 2 && at + width / 2 <= f.b - 20 && apart(room, f, at, width) && addDoorway(world, f.side == North || f.side == South ? at : f.line,
                                                    f.side == North || f.side == South ? f.line : at, width)) {
            openings.push_back("doorway " + point(f, at) + " " + num(width));
            open(room, f, at, width, false);
            return;
        }
    }
    // A door: near an end of the wall, and onto the way through when there is one.
    struct Spot {
        const Frame *f;
        int at, cost;
    };
    std::vector<Spot> spots;
    for (auto &f : shared)
        for (int at = f.a + 70; at <= f.b - 70; at += 10) {
            int cost = std::min(at - f.a, f.b - at) + rng.below(25);
            bool through = false;
            for (int side : {-20, 20}) {
                int x = alongX(f.side) ? at : f.line + side, z = alongX(f.side) ? f.line + side : at;
                through |= here().wayAt(tile(x - here().x0), tile(z - here().z0)) == Through;
            }
            spots.push_back({&f, at, cost + (through ? 0 : 300)});
        }
    std::stable_sort(spots.begin(), spots.end(), [](const Spot &p, const Spot &q) { return p.cost < q.cost; });
    for (auto &s : spots)
        if (apart(room, *s.f, s.at, 100) && apart(other, *s.f, s.at, 100) && !blocked(*s.f, s.at) && cutDoor(*s.f, s.at, opensInto(*first, *second))) {
            open(room, *s.f, s.at, 100, true);
            return;
        }
    complete = false;
}
bool House::opensInto(const Space &a, const Space &b) {
    auto privacy = [](const Space &s) {
        switch (s.use) {
        case Hall: case Passage: case Lobby: case Front: return 0;
        case OpenOffice: case Living: return 1;
        case DiningRoom: case Cafeteria: case Shop: case Tellers: return 2;
        case Kitchen: case Break: return 3;
        case Bath: case Powder: case Closet: case Men: case Women: case Janitor: case Electrical: return 5;
        default: return 4;
        }
    };
    const int p = privacy(a), q = privacy(b);
    return p != q ? p > q : a.tiles <= b.tiles;
}
bool House::cutDoor(const Frame &f, int at, bool here) {
    const ObjectId id = addDoor(world, alongX(f.side) ? at : f.line, alongX(f.side) ? f.line : at, glassy);
    if (!id)
        return false;
    const Side to = here ? opposite(f.side) : f.side;
    hangDoor(world, id, to == South || to == East);
    openings.push_back((glassy ? "glass_door " : "door ") + point(f, at) + " " + letterOf(to));
    return true;
}
bool House::blocked(const Frame &f, int at) {
    for (Side side : {f.side, opposite(f.side)})
        for (auto &s : steps)
            if (s.storey == world.level && s.cell.overlaps(Frame{side, f.line, 0, 0}.map(at - 50, 0, at + 50, 90)))
                return true;
    return false;
}
void House::outsideDoor(char letter, bool front) {
    Space *s = spaceOf(letter);
    if (!s)
        return;
    int room = int(s - here().spaces.data());
    std::vector<std::pair<Frame, int>> spots;
    for (auto &f : frames(room, true)) {
        if (f.other >= 0 || (f.side == street) != front)
            continue;
        for (int at = f.a + 70; at <= f.b - 70; at += 10) {
            // Nothing of the house in front of it, up to the end of the lot.
            Rect ahead = Frame{opposite(f.side), f.line, 0, 0}.map(at - 60, 10, at + 60, 3000);
            bool free = true;
            for (int j = 0; j < here().d && free; ++j)
                for (int i = 0; i < here().w && free; ++i)
                    free = here().at(i, j) < 0 || !ahead.overlaps({here().x0 + i * 50, here().z0 + j * 50, here().x0 + i * 50 + 50, here().z0 + j * 50 + 50});
            if (free && !blocked(f, at))
                spots.push_back({f, at});
        }
    }
    std::shuffle(spots.begin(), spots.end(), std::default_random_engine(rng.next()));
    // Out of the way of the sofa and the counters: near an end of the wall.
    std::stable_sort(spots.begin(), spots.end(), [](const std::pair<Frame, int> &p, const std::pair<Frame, int> &q) {
        auto edge = [](const std::pair<Frame, int> &s) { return std::min(s.second - s.first.a, s.first.b - s.second) / 60; };
        return edge(p) < edge(q);
    });
    for (auto &[f, at] : spots)
        if (apart(room, f, at, 100) && cutDoor(f, at)) {
            open(room, f, at, 100, true);
            if (front) {
                frontDoor = {f.side, f.line, at, 100, true};
                entrance = true;
            }
            return;
        }
}
void House::addLinks(const char *links) {
    for (auto &l : split(links))
        if (l[1] == '>')
            outsideDoor(l[0], true);
        else if (l[1] == '<') {
            Space *s = spaceOf(l[0]);
            if (rng.chance(60) && s && s->area() >= 13) // A small kitchen needs its walls for the cabinets.
                outsideDoor(l[0], false);
        } else
            link(l[0], l[2], l[1]);
}
int House::windowBudget(const Space &s) const {
    const float area = s.area();
    switch (s.use) {
    case Closet: case Workshop: case Storage: return 0;
    case Bath: case Powder: case LaundryRoom: return 1;
    case Hall: return rng.s & 64 ? 1 : 0;
    case Living: return area >= 34 ? 4 : area >= 20 ? 3 : 2;
    case Kitchen: return area >= 15 ? 2 : 1;
    default: return area >= 14 ? 2 : 1;
    }
}
bool House::windowFits(const Frame &f, int at, int width) const {
    for (const auto &s : here().spaces)
        for (const auto &o : s.openings)
            if (!o.passage && o.side == f.side && o.line == f.line && abs(o.at - at) < (o.width + width) / 2 + 80)
                return false;
    return true;
}
void House::addWindows() {
    if (world.level == Cellar)
        return;
    for (size_t k = 0; k < here().spaces.size(); ++k) {
        Space &s = here().spaces[k];
        int left = windowBudget(s);
        const bool sash = rng.chance(35), small = s.use == Bath || s.use == Powder || s.use == LaundryRoom;
        // Nobody hangs curtains among machines, and cells have bars.
        const bool bare = working && (s.use == Storage || s.use == Files || s.use == Janitor || s.use >= Substation);
        const unsigned look = s.use == Cell ? barredWindow : bare ? bareWindow : sash ? sashWindow : 0;
        const char *word = s.use == Cell ? "barred_window " : bare ? "bare_window " : sash ? "sash " : "window ";
        std::vector<Frame> outer;
        for (auto &f : frames(int(k), true))
            if (f.other < 0 && f.b - f.a >= 150 && !blind[f.side])
                outer.push_back(f);
        std::shuffle(outer.begin(), outer.end(), std::default_random_engine(rng.next()));
        std::stable_sort(outer.begin(), outer.end(), [](const Frame &p, const Frame &q) { return (p.b - p.a) / 150 > (q.b - q.a) / 150; });
        for (int round = 0; round < 2; ++round)
            for (auto &f : outer) {
                if (left <= 0)
                    break;
                const int length = f.b - f.a;
                if (round && length < 450)
                    continue; // Two on the same wall only when it is long.
                int width = small ? rng.pick({60, 80}) : s.use == Living ? rng.pick({150, 180, 240}) : s.use == Kitchen || s.area() < 11 ? rng.pick({100, 120}) : rng.pick({120, 150, 180});
                if (s.use == Hall)
                    width = 80;
                if (sash)
                    width = std::clamp(width - 30, 60, 100);
                width = std::min(width, (length - 60) / 20 * 20);
                // The middle of the wall, or of the half still free.
                std::vector<int> spots;
                for (int at = f.a + 30 + width / 2; at <= f.b - 30 - width / 2; at += 10)
                    spots.push_back(at);
                int middle = length >= 450 ? (rng.chance(50) ? f.a + length / 4 : f.b - length / 4) : (f.a + f.b) / 2;
                std::stable_sort(spots.begin(), spots.end(), [&](int p, int q) { return abs(p - middle) < abs(q - middle); });
                for (int at : spots) {
                    at = snap(at, 10);
                    if (!apart(int(k), f, at, width) || !windowFits(f, at, width) ||
                        at - width / 2 < f.a + 20 || at + width / 2 > f.b - 20)
                        continue;
                    ObjectId pane = addWindow(world, alongX(f.side) ? at : f.line, alongX(f.side) ? f.line : at, width, look);
                    if (!pane)
                        continue;
                    openings.push_back(word + point(f, at) + " " + num(width));
                    s.openings.push_back({f.side, f.line, at, width, false, look & (bareWindow | barredWindow) ? 0 : pane}); // Nothing to close.
                    --left;
                    break;
                }
            }
    }
}
void House::build(int n) {
    enter(n);
    addWalls();
    openings.clear();
    addLinks(n == Street ? plan.links : n == Upstairs ? plan.upperLinks : plan.cellarLinks);
    addCellarDoor();
    addWindows();
    for (auto &o : openings)
        line(o);
    addSteps();
}
std::vector<Rect> House::pieces(int room) const {
    const Floor &f = here();
    std::vector<Rect> done, open;
    for (int j = 0; j <= f.d; ++j) {
        std::vector<Rect> row;
        for (int i = 0; j < f.d && i < f.w; ++i)
            if (f.at(i, j) == room) {
                int x = f.x0 + i * 50, z = f.z0 + j * 50;
                if (!row.empty() && row.back().x1 == x)
                    row.back().x1 += 50;
                else
                    row.push_back({x, z, x + 50, z + 50});
            }
        std::vector<Rect> next;
        for (auto &r : row) {
            auto same = std::find_if(open.begin(), open.end(), [&](const Rect &o) { return o.x0 == r.x0 && o.x1 == r.x1; });
            if (same != open.end())
                r.z0 = same->z0, open.erase(same);
            next.push_back(r);
        }
        done.insert(done.end(), open.begin(), open.end());
        open = next;
    }
    return done;
}
void House::colours() {
    static const char *livingFloors[] = {"wood", "parquet", "walnut", "rustic", "wood", "carpet",
                                         "fitted_carpet", "fitted_carpet", "fitted_carpet"};
    static const char *kitchenFloors[] = {"slate", "tile", "white_tile", "dark_tile", "wood"};
    static const char *bedFloors[] = {"wood", "parquet", "walnut", "carpet", "rustic",
                                      "fitted_carpet", "fitted_carpet", "fitted_carpet"};
    static const char *bathFloors[] = {"tile", "white_tile", "dark_tile", "slate"};
    static const char *livingPaints[] = {"white", "cream", "sand", "sage", "sky", "blush", "grey", "butter", "olive", "terracotta"};
    static const char *bedPaints[] = {"white", "cream", "sky", "blush", "lilac", "mint", "sage", "grey", "navy", "butter"};
    static const char *kitchenPaints[] = {"white", "cream", "butter", "tiles", "green_tiles", "blue_tiles", "mint"};
    static const char *bathPaints[] = {"tiles", "blue_tiles", "green_tiles", "tiles", "blue_tiles"};
    const char *social = rng.pick(livingFloors), *socialPaint = rng.pick(livingPaints);
    const char *cellarPaint = rng.chance(60) ? "concrete" : rng.chance(50) ? "brick" : "grey";
    for (int n = 0; n < storeys; ++n) {
        enter(n);
        for (size_t k = 0; k < here().spaces.size(); ++k) {
            const char *f = social, *p = socialPaint;
            switch (here().spaces[k].use) {
            case Kitchen: f = rng.pick(kitchenFloors), p = rng.pick(kitchenPaints); break;
            case Bedroom: case Master: case Office: f = rng.pick(bedFloors), p = rng.pick(bedPaints); break;
            case Bath: case Powder: f = rng.pick(bathFloors), p = rng.pick(bathPaints); break;
            case LaundryRoom: f = rng.chance(50) ? "white_tile" : "concrete", p = rng.chance(50) ? "tiles" : "grey"; break;
            case Workshop: case Storage: f = "concrete", p = cellarPaint; break;
            default: break;
            }
            for (auto &r : pieces(int(k))) {
                floor(r, f);
                line("paint " + four(r.x0, r.z0, r.w(), r.d()) + " " + p);
            }
        }
    }
    enter(Street);
}
void House::yard() {
    enter(Street);
    floor(lot, "grass");
    // Garden path from the front door to the street, a doormat, hedges with a gap for the path.
    int a = tile(frontDoor.at - 50) * 50, b = tile(frontDoor.at + 99) * 50, end = (street == South ? lot.z1 : lot.x1) - frontDoor.line;
    floor(towards(a, 0, b, end), rng.chance(60) ? "stone" : "gravel");
    floor(towards(a, 0, b, 50), "mat");
    for (auto &s : here().spaces) // A slab at the back door.
        for (auto &o : s.openings)
            if (o.passage && !(o.side == street && o.line == frontDoor.line)) {
                Rect out = Frame{opposite(o.side), o.line, 0, 0}.map(o.at, 40, o.at, 40);
                if (here().at(tile(out.x0 - here().x0), tile(out.z0 - here().z0)) >= 0)
                    continue;
                int c = tile(o.at - 50) * 50, d = tile(o.at + 99) * 50;
                bool patio = rng.chance(50);
                int depth = patio ? 200 : 100;
                if (patio)
                    c -= 100, d += 50;
                Rect r = alongX(o.side) ? (o.side == North ? Rect{c, o.line - depth, d, o.line} : Rect{c, o.line, d, o.line + depth})
                                        : (o.side == West ? Rect{o.line - depth, c, o.line, d} : Rect{o.line, c, o.line + depth, d});
                bool outside = true;
                for (int j = 0; j < here().d; ++j)
                    for (int i = 0; i < here().w; ++i)
                        outside &= here().at(i, j) < 0 || !r.overlaps({here().x0 + i * 50, here().z0 + j * 50, here().x0 + i * 50 + 50, here().z0 + j * 50 + 50});
                if (outside)
                    floor(r, "stone");
            }
}
void House::yardProps() {
    enter(Street);
    auto hedge = [&](int x, int z, int turn, int length) {
        if (length >= 50 && place(world, Hedge, x, z, turn, length, 50))
            line("furniture hedge " + four(x, z, turn, length) + " 50");
    };
    const int gap0 = frontDoor.at - 100, gap1 = frontDoor.at + 100;
    const bool south = street == South;
    hedge(lot.x0, lot.z0, 0, lot.w());
    hedge(lot.x0, lot.z0 + 50, 1, lot.d() - 100);
    if (south) {
        hedge(lot.x0, lot.z1 - 50, 0, gap0 - lot.x0);
        hedge(gap1, lot.z1 - 50, 0, lot.x1 - gap1);
        hedge(lot.x1 - 50, lot.z0 + 50, 1, lot.d() - 100);
    } else {
        hedge(lot.x0, lot.z1 - 50, 0, lot.w());
        hedge(lot.x1 - 50, lot.z0 + 50, 1, gap0 - lot.z0 - 50);
        hedge(lot.x1 - 50, gap1, 1, lot.z1 - 50 - gap1);
    }
    // Flowerbeds under the windows that face the street.
    for (auto &s : here().spaces)
        for (auto &o : s.openings)
            if (!o.passage && o.side == street && rng.chance(70)) {
                int w = (o.width + 40) / 10 * 10, t = snap(o.at - w / 2, grid::cm);
                if (o.line == frontDoor.line && abs(o.at - frontDoor.at) < w / 2 + 120)
                    continue;
                Rect r = south ? Rect{t, o.line + 20, t + w, o.line + 70} : Rect{o.line + 20, t, o.line + 70, t + w};
                if (r.overlaps(towards(frontDoor.at - 60, 0, frontDoor.at + 60, 2000)))
                    continue;
                if (place(world, Flowers, r.x0, r.z0, south ? 0 : 1, w, 50))
                    line("furniture flowerbed " + four(r.x0, r.z0, south ? 0 : 1, w) + " 50");
            }
    // A few things in the back yard, a body away from the walls.
    for (int i = rng.range(1, 3, 1); i > 0; i--) {
        Kind k = rng.chance(40) ? Crate : rng.chance(50) ? binModel() : Fern;
        const int w = catalog[k].width, d = catalog[k].depth;
        int x = south ? rng.range(lot.x0 + 130, lot.x1 - 130 - w, 10) : rng.range(lot.x0 + 130, home.x0 - 90 - w, 10);
        int z = south ? rng.range(lot.z0 + 130, home.z0 - 90 - d, 10) : rng.range(lot.z0 + 130, lot.z1 - 130 - d, 10);
        if ((south ? z + d > home.z0 - 90 : x + w > home.x0 - 90) || any(here().clear, {x, z, x + w, z + d}))
            continue;
        if (ObjectId id = place(world, k, x, z)) {
            line("furniture " + std::string(catalog[k].name) + " " + num(x) + " " + num(z));
            if (k != Fern) {
                placed.push_back({id, Street, here().text.size() - 1, here().bodies.size(), here().clear.size(), true});
                fill(k, Storage);
            }
        }
    }
}
std::string House::text() const {
    std::string t = "# Random house, plan " + std::string(plan.name) + ". Made by src/housegen.cpp: the same seed gives the same house.\n";
    t += "room " + four(lot.x0, lot.z0, lot.x1, lot.z1) + "\n";
    const bool south = street == South;
    const int out = frontDoor.line + 160;
    t += "start " + num(south ? frontDoor.at : out) + " " + num(south ? out : frontDoor.at) + (south ? " 180\n" : " 270\n");
    for (auto &l : floors[Street].text)
        t += l + "\n";
    t += "wear tshirt\nwear pants\nwear boots\nwear belt\n";
    for (int n : {int(Upstairs), int(Cellar)}) {
        const Floor &f = floors[n];
        if (f.room.empty())
            continue;
        t += (n == Cellar ? "basement " : "upper ") + four(f.region.x0, f.region.z0, f.region.x1, f.region.z1) + "\n";
        t += "floor " + four(f.region.x0, f.region.z0, f.region.w(), f.region.d()) + " 0\n"; // Nothing around the rooms.
        for (auto &l : f.text)
            t += l + "\n";
    }
    return t;
}
bool House::make() {
    lay();
    findSteps();
    for (int n = 0; n < storeys; ++n)
        if (!floors[n].room.empty())
            build(n);
    if (!entrance || !complete)
        return false;
    // Floors and paint go before the walls in the text: walls and furniture never change them.
    yard();
    colours();
    yardProps();
    for (int n = 0; n < storeys; ++n) {
        enter(n);
        if (!floors[n].room.empty() && !reachable())
            return false;
    }
    furnish();
    if (!missing().empty())
        return false;
    decorate();
    yardThings();
    return true;
}
// Every room needs its switch within reach (Rooms::nearby), also with the furniture in place.
bool lit(const World &loaded) {
    World world = loaded;
    for (int n = 0; n < storeys; ++n) {
        if (!world.has(n))
            continue;
        world.selectLevel(n);
        Rooms rooms;
        rooms.build(world, world.levels[n]);
        for (size_t k = 1; k < rooms.lamps.size(); ++k) {
            const auto &lamp = rooms.lamps[k];
            if (std::find(rooms.labels.begin(), rooms.labels.end(), int(k)) == rooms.labels.end())
                continue;
            bool found = false;
            for (int j = -12; j <= 12 && !found && lamp.jamb; ++j)
                for (int i = -12; i <= 12 && !found; ++i) {
                    float x = roundf(lamp.plate.x * 10 + i) * .1f, z = roundf(lamp.plate.z * 10 + j) * .1f;
                    found = rooms.nearby(world, x, z) == int(k) && world.fits(x, z, stanceTable[Standing].radius, world.levels[n]);
                }
            if (!found)
                return false;
        }
    }
    return true;
}
} // namespace housegen
using namespace housegen;

int housePlans() { return int(sizeof(plans) / sizeof(*plans)); }
bool planHasBasement(int plan) { return plans[plan].cellar; }
bool planHasUpper(int plan) { return plans[plan].upper; }

std::string generateHouse(unsigned seed, HouseInfo *info, int chosen, int basement) {
    for (unsigned attempt = 0; attempt < 60; attempt++) {
        // The kind of house comes from the seed alone: a plan that is harder to furnish is as common as the rest.
        Rng choice(seed + attempt / 12 * 104729u);
        bool under = basement < 0 ? choice.chance(35) : basement, tall = choice.chance(50);
        int plan = chosen;
        if (plan < 0) {
            std::vector<int> options;
            for (int i = 0; i < housePlans(); ++i)
                if (planHasUpper(i) == tall && (!under || planHasBasement(i)))
                    options.push_back(i);
            plan = options[choice.below(int(options.size()))];
        }
        House h(seed + attempt * 7919u, plans[plan], under);
        if (!h.make())
            continue;
        std::string text = h.text();
        World world;
        Start start;
        Items items;
        if (!readScene(text, world, start, &items).empty() || !lit(world))
            continue;
        if (info) {
            *info = {plans[plan].name, {}, {}};
            for (int n = 0; n < storeys; ++n)
                for (auto &s : h.floors[n].spaces) {
                    int windows = 0, passages = 0;
                    for (auto &o : s.openings)
                        (o.passage ? passages : windows)++;
                    info->rooms.push_back({s.letter, n, s.area(), windows, passages});
                }
            for (int n = 0; n < storeys; ++n)
                for (size_t i = 0; i < h.floors[n].way.size(); ++i)
                    if (h.floors[n].way[i] == Through) {
                        const Floor &f = h.floors[n];
                        info->ways.push_back({(f.x0 + int(i) % f.w * 50 + 25) * .01f, (f.z0 + int(i) / f.w * 50 + 25) * .01f, n,
                                             f.room[i] >= 0 && f.spaces[f.room[i]].use == Hall});
                    }
        }
        return text;
    }
    return {}; // Report a failed layout instead of starting the player in an empty room.
}
bool randomScene(const std::string &name, unsigned &seed) {
    if (name.rfind("random", 0) != 0)
        return false;
    if (name.size() > 7 && name[6] == ':') {
        auto end = name.data() + name.size();
        auto result = std::from_chars(name.data() + 7, end, seed);
        return result.ec == std::errc{} && result.ptr == end;
    }
    if (name == "random")
        seed = unsigned(std::chrono::steady_clock::now().time_since_epoch().count() % 1000000007u);
    else
        return false;
    return true;
}
