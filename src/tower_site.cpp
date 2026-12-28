#include "tower.h"
// A building under construction. The higher, the less is done: at the bottom the walls are up and the materials
// for the finishes wait on pallets, in the middle there is brickwork and scaffolding between the columns, and at the
// top only the slab, the forms and the bars of the next columns. The lifts are not there yet: a hoist climbs the
// side of the street.

namespace housegen {
Sheet Tower::site(int height) {
    const Plate &p = plate;
    const bool street = height == 0, below = height < 0, top = height == storeys;
    const Rect where = street ? lot() : Rect{-100, -100, p.W + 100, p.D + 400};
    // From 0 at the street to 1 at the top.
    const float done = below ? 0.f : float(height) / storeys;
    const int stage = below ? 1 : top ? 4 : done < .3f ? 1 : done < .6f ? 2 : done < .88f ? 3 : 4;
    static const char *titles[] = {"", "Partitions", "Brickwork", "Structure", "Formwork"};
    Sheet s(seedOf(height, 1), height, where, below ? "Basement" : top ? "Top slab" : titles[stage]);
    Rng &r = s.rng;
    const Rect c = p.core;
    if (street) {
        s.floor(where, "dirt");
        s.floor({where.x0, p.D + 700, where.x1, where.z1}, "asphalt");
        s.floor({where.x0, p.D + 550, where.x1, p.D + 700}, "stone");
    }
    const Rect slab{0, 0, p.W, p.D};
    s.floor(slab, "concrete");
    s.paint(slab, stage == 1 ? "plaster" : "concrete");
    // The facade, bay by bay: closed with windows, only bricks, or open with a rail at the edge.
    const int hoist = snap(p.W / 8 / 50 * 50 * 9 / 2, 10); // The middle of a bay.
    const unsigned look = stage == 1 ? glazedPane | bareWindow : bareWindow;
    for (int side = 0; side < 4; ++side) {
        const bool x = side < 2;
        const int line = side % 2 ? (x ? p.D : p.W) : 0, end = x ? p.W : p.D, count = x ? 8 : 5, wide = end / count / 50 * 50;
        // Rails from one wall to the next one, a hand away from them and from the other rail at a corner.
        auto rails = [&](int from, int to) {
            for (int at = from + 20; at < to - 20 && !street; at += 200) {
                const int length = std::min(200, to - 20 - at), inside = line ? line - 10 : 0;
                x ? s.put(SafetyRail, at, inside, 0, length, 10) : s.put(SafetyRail, inside, at, 1, length, 10);
            }
        };
        int open = 0; // Where the last wall ended.
        for (int k = 0; k < count; ++k) {
            const int from = k * wide, to = k == count - 1 ? end : from + wide, middle = (from + to) / 20 * 10;
            const bool hoisted = side == 1 && from <= hoist && hoist < to;
            if (!(hoisted || below || stage == 1 || (stage == 2 && r.chance(55))))
                continue;
            if (from > open)
                rails(open, from);
            open = to;
            x ? s.wall(below ? Wall : Facade, from, line, to, line, below ? 20 : 0) : s.wall(below ? Wall : Facade, line, from, line, to, below ? 20 : 0);
            if (street && x && k == (side ? 2 : 5)) // The ways in, still without doors.
                s.doorway(middle, line, 200), s.clear.push_back({middle - 100, line - 150, middle + 100, line + 150});
            else if (!hoisted && !below && r.chance(street ? 35 : 75) && to - from >= 300)
                x ? s.window(middle, line, 200, look) : s.window(line, middle, 200, look);
        }
        if (open < end)
            rails(open, end);
    }
    const int bayX = p.W / 8 / 50 * 50, bayZ = p.D / 5 / 50 * 50;
    // The core is the first thing that goes up. The shafts of the lifts are boarded.
    const int x0 = c.x0 + 300, x1 = c.x1 - 300, shaft = c.z1 - 200;
    if (!top) {
        for (auto [a, b, e, f] : {std::array<int, 4>{c.x0, c.z0, c.x1, c.z0}, {c.x0, c.z1, c.x1, c.z1}, {c.x0, c.z0, c.x0, c.z1}, {c.x1, c.z0, c.x1, c.z1},
                                  {x0, c.z0, x0, c.z1}, {x1, c.z0, x1, c.z1}, {x0, shaft, x1, shaft}})
            s.wall(Wall, a, b, e, f);
        s.doorway((x0 + x1) / 20 * 10, c.z0, 200);
    } else
        for (int x : {c.x0, x1}) { // The walls of the stairs are the last ones poured.
            s.wall(Wall, x, c.z0, x + 300, c.z0);
            s.wall(Wall, x, c.z0, x, c.z1);
            s.wall(Wall, x + 300, c.z0, x + 300, c.z1);
            s.wall(Wall, x, c.z1, x + 300, c.z1);
        }
    s.paint({c.x0, c.z0, c.x1, c.z1}, "concrete");
    const int lowest = -3;
    for (int x : {c.x0, x1}) {
        s.well(x + 10, c.z0 + 10, height == lowest ? WellUp : top ? WellDown : WellUp | WellDown);
        s.doorway(x + 150, c.z1, 100);
    }
    addSigns(s);
    if (!below) // Its cage hangs outside, over the street.
        s.lift(hoist, p.D, 's');
    s.clear.push_back({c.x0 - 60, c.z1, c.x1 + 60, c.z1 + 160});
    s.clear.push_back({hoist - 100, p.D - 250, hoist + 100, p.D});
    s.clear.push_back({hoist - 60, c.z1, hoist + 60, p.D});
    if (street)
        s.clear.push_back({hoist - 150, p.D, hoist + 150, p.D + 260}), s.clear.push_back({p.W / 2 - 100, p.D, p.W / 2 + 100, p.D + 700});
    // What is being built inside.
    const Rect wide{40, 40, p.W - 40, p.D - 40};
    auto somewhere = [&](Kind k, int count, int style = -1, int margin = 0) {
        const int w = catalog[k].width, d = catalog[k].depth;
        for (int i = 0, tries = 0; i < count && tries < 60; ++tries) {
            const int turn = r.below(4), tw = turn & 1 ? d : w, td = turn & 1 ? w : d;
            const int x = r.range(wide.x0 + margin, wide.x1 - margin - tw, 10), z = r.range(wide.z0 + margin, wide.z1 - margin - td, 10);
            if (Rect{x, z, x + tw, z + td}.overlaps(c.grow(20)))
                continue;
            i += s.put(k, x, z, turn, 0, 0, style, Workshop);
        }
    };
    if (stage <= 2 && !street && !below) // Partitions of the rooms to come, with their openings.
        for (int k = 1; k < 8; ++k)
            for (bool north : {true, false}) {
                if (k * bayX == c.x0 || r.chance(stage == 1 ? 15 : 45) || (hoist > k * bayX - 80 && hoist < k * bayX + 80))
                    continue;
                const int a = north ? 0 : p.ring.z1, b = north ? p.north : p.D;
                s.wall(Wall, k * bayX, a, k * bayX, b);
                s.doorway(k * bayX, (a + b) / 20 * 10 + (north ? 100 : -100), 100);
            }
    if (stage <= 2 && !street && !below)
        for (bool north : {true, false})
            for (int k = 0; k < 8; ++k) {
                const int z = north ? p.north : p.ring.z1, a = k * bayX, b = k == 7 ? p.W : (k + 1) * bayX;
                if (r.chance(stage == 1 ? 20 : 60) || (hoist > a - 80 && hoist < b + 80))
                    continue;
                s.wall(Wall, a, z, b, z);
                s.doorway((a + b) / 20 * 10, z, r.chance(50) ? 100 : 160);
            }
    // Columns every bay, away from the core.
    for (int k = 1; k < 8; ++k)
        for (int j = 1; j < 5; ++j) {
            const int x = k * bayX - 30, z = j * bayZ - 30;
            if (Rect{x, z, x + 60, z + 60}.overlaps({c.x0 - 40, c.z0 - 40, c.x1 + 40, c.z1 + 180}))
                continue;
            s.put(stage == 4 ? RebarColumn : Column, x, z, 0, 60, 60);
        }
    switch (stage) {
    case 1:
        somewhere(Plywood, 4), somewhere(CementBags, 4), somewhere(Bricks, 3), somewhere(PipeStack, 2), somewhere(Drum, 5), somewhere(Barrow, 2);
        somewhere(Scaffold, 2), somewhere(Bench, 2), somewhere(ToolChest, 2), somewhere(Crate, 6), somewhere(CleaningCart, 1);
        break;
    case 2:
        somewhere(Bricks, 8), somewhere(CementBags, 5), somewhere(Mixer, 2), somewhere(Barrow, 4), somewhere(Scaffold, 5), somewhere(SandPile, 2);
        somewhere(PipeStack, 2), somewhere(Drum, 4), somewhere(ToolChest, 1), somewhere(Crate, 4), somewhere(Prop, 8);
        break;
    case 3:
        somewhere(Prop, 26), somewhere(Rebar, 3), somewhere(Plywood, 4), somewhere(Scaffold, 3), somewhere(Bricks, 3), somewhere(Barrow, 2);
        somewhere(Drum, 3), somewhere(Crate, 3), somewhere(Cone, 4), somewhere(ToolChest, 1);
        break;
    default:
        somewhere(Rebar, 6), somewhere(Plywood, 6), somewhere(Mixer, 1), somewhere(Prop, 14), somewhere(Barrow, 2), somewhere(Cone, 5);
        somewhere(Drum, 2), somewhere(Crate, 3), somewhere(ToolChest, 1);
        if (top) // The crane stands over everything.
            s.put(Mast, p.W - 400, 300, 0);
    }
    if (!below && !street)
        somewhere(PortableToilet, height % 4 == 0);
    somewhere(Extinguisher, 2);
    if (street) {
        // The yard: a fence, the offices of the works, the materials and the machines.
        const int plaza = p.W / 2;
        for (int x = where.x0; x + 200 <= where.x1; x += 200) {
            s.put(SafetyRail, x, where.z0, 0, 200, 10);
            if (abs(x + 100 - plaza) > 350 && abs(x + 100 - (p.W + 400)) > 300)
                s.put(SafetyRail, x, p.D + 530, 0, 200, 10);
        }
        for (int z = where.z0 + 10; z + 200 <= p.D + 530; z += 200) {
            s.put(SafetyRail, where.x0, z, 1, 200, 10);
            s.put(SafetyRail, where.x1 - 10, z, 1, 200, 10);
        }
        for (int k = 0; k < 2; ++k) { // Containers with a desk inside.
            const int x = -550, z = 100 + k * 700;
            const Rect box{x, z, x + 300, z + 600};
            s.floor(box, "wood");
            s.paint(box, "white");
            for (auto [a, b, e, f] : {std::array<int, 4>{box.x0, box.z0, box.x1, box.z0}, {box.x0, box.z1, box.x1, box.z1}, {box.x0, box.z0, box.x0, box.z1}, {box.x1, box.z0, box.x1, box.z1}})
                s.wall(Facade, a, b, e, f);
            s.door(box.x1, z + 150, West);
            s.window(box.x1, z + 420, 160);
            s.put(k ? Lockers : Workstation, x + 20, z + 20, 0);
            if (!k)
                s.put(OfficeChair, x + 60, z + 90, 2), s.put(Whiteboard, x + 20, z + 580, 2);
            s.put(k ? Table : Fridge, x + 20, z + 420, 3, 0, 0, -1, Kitchen);
            s.put(FileCabinet, x + 20, z + 260, 3);
        }
        for (int k = 0; k < 3; ++k)
            s.put(PortableToilet, p.W + 200 + k * 130, -420, 0);
        s.put(SandPile, p.W + 200, 200, 0, 0, 0);
        s.put(SandPile, p.W + 430, 230, 0, 0, 0);
        s.put(Mixer, p.W + 250, 480, 0);
        s.put(Mast, p.W + 520, 700, 0);
        for (int k = 0; k < 4; ++k)
            s.put(Bricks, p.W + 180 + k % 2 * 150, 950 + k / 2 * 150, 0), s.put(Rebar, 200 + k * 500, -400, 0), s.put(PipeStack, 300 + k * 480, -300, 0);
        for (int k = 0; k < 3; ++k)
            s.put(CementBags, p.W + 520, 950 + k * 110, 0), s.put(Plywood, p.W + 200, 1300 + k * 160, 0);
        s.put(Barrow, p.W + 400, 520, 1);
        s.put(Generator, -560, p.D - 500, 1);
        for (int x : {-300, 500, 1400})
            if (r.chance(70))
                s.put(Car, x, p.D + 720, r.chance(50) ? 1 : 3, 0, 0, r.below(8));
        for (int k = 0; k < 8; ++k)
            s.put(Cone, plaza - 340 + k % 2 * 640, p.D + 240 + k / 2 * 80);
    }
    if (street)
        s.tidy(p.W / 2, p.D + 500);
    else
        s.tidy(c.x0 + 700, c.z1 + 100);
    return s;
}
} // namespace housegen
