#include "tower.h"
// Tall buildings: the street, the garages with their ramps, the technical storey and the roof.

namespace housegen {
namespace {
constexpr int rampWide = 400, rampLong = 1200;
// Down from the street on the east side, and from the first garage to the second one on the west side.
Rect firstRamp(const Plate &p) { return {p.W + 150, p.D - 200 - rampLong, p.W + 150 + rampWide, p.D - 200}; }
// The second one stays away from the edge of the map: its deep end would show past it.
Rect secondRamp(const Plate &p) {
    const int z = (p.D - rampLong) / 20 * 10;
    return {-550, z, -550 + rampWide, z + rampLong};
}
} // namespace

Sheet Tower::street() {
    const Plate &p = plate;
    Sheet s(seedOf(0, 1), 0, lot(), "Lobby");
    const Rect lot = this->lot(), drive = firstRamp(p);
    Rng &r = s.rng;
    // The street, its sidewalk, and the square in front of the entrance.
    s.floor(lot, "grass");
    s.floor({lot.x0, p.D + 700, lot.x1, lot.z1}, "asphalt");
    s.floor({lot.x0, p.D + 450, lot.x1, p.D + 700}, "stone");
    const int plaza = p.W / 2 / 50 * 50;
    s.floor({kind == Government ? 0 : plaza - 900, p.D, kind == Government ? p.W : plaza + 900, p.D + 450}, "stone");
    s.floor({drive.x0 - 50, p.D - 200, drive.x1 + 50, lot.z1}, "asphalt");
    s.floor({-150, -200, p.W + 150, 0}, "gravel");
    s.floor({-150, 0, 0, p.D}, "gravel");
    s.floor({p.W, 0, p.W + 100, p.D}, "gravel");
    const std::vector<Slot> list = slots(true, true);
    addShell(s, list);
    addCorridor(s, kind == Government ? "terrazzo" : "marble", kind == Residential ? "cream" : "white");
    addCore(s, WellUp | WellDown, true, plansFor(restrooms, Service));
    for (size_t i = 0; i < list.size(); ++i) {
        const Slot &u = list[i];
        const auto front = kind == Commercial ? plansFor(workLobbies, Strip) : kind == Residential ? plansFor(homeLobbies, Strip) : plansFor(stateLobbies, Strip);
        fill(s, u, u.where == Flank ? (kind == Government ? plansFor(bureaus, Flank) : plansFor(offices, Flank)) : u.door == North ? front : plansFor(groundOffices, Strip),
             kind != Government, taste, seedOf(0, 10 + int(i)));
    }
    // The way down to the garage.
    s.ramp(true, drive.x0, drive.z0, 0, rampWide, rampLong);
    s.put(Barrier, drive.x0 + 40, p.D - 60, 0);
    for (int x : {drive.x0 - 40, drive.x1 + 20})
        for (int z : {p.D - 150, p.D + 50, p.D + 250})
            s.put(Bollard, x, z);
    // Nothing stands on the way from the start to the doors.
    s.clear.push_back({plaza - 250, p.D, plaza + 250, p.D + 700});
    for (int x = lot.x0 + 150; x + 100 < lot.x1; x += 600)
        s.put(FloorLamp, x, p.D + 640);
    // Cars along the sidewalk, some left as they were.
    for (int x = lot.x0 + 60; x + 460 < drive.x0 - 100; x += 560)
        if (r.chance(55))
            s.put(Car, x, p.D + 720, r.chance(50) ? 1 : 3, 0, 0, r.below(8));
    for (int side : {-1, 1}) {
        const int x = side < 0 ? plaza - 880 : plaza + 680;
        for (int i = 0; i < 2; ++i)
            s.put(Seats, x, p.D + 90 + i * 190, side < 0 ? 3 : 1, 200, 60, r.below(4));
        for (int i = 0; i < 4; ++i)
            s.put(Flowers, plaza + side * (380 + i * 110) - (side < 0 ? 100 : 0), p.D + 30, 0);
        s.put(BikeRack, side < 0 ? plaza - 640 : plaza + 460, p.D + 330, 0);
        s.put(Bin, plaza + side * 300, p.D + 400);
    }
    if (kind == Government)
        for (int i = 0; i < 3; ++i)
            s.put(Flag, plaza - 520 + i * 80, p.D + 300, 0, 0, 0, i);
    for (int x = plaza - 850; x <= plaza + 850; x += 170)
        if (abs(x - plaza) > 260)
            s.put(Bollard, x, p.D + 670);
    // Hedges around the garden, and the yard of the service doors behind the building.
    for (int x = lot.x0; x + 200 <= lot.x1; x += 200)
        s.put(Hedge, x, lot.z0, 0, 200, 50);
    for (int z = lot.z0 + 50; z + 200 <= p.D + 400; z += 200) {
        s.put(Hedge, lot.x0, z, 1, 200, 50);
        s.put(Hedge, lot.x1 - 50, z, 1, 200, 50);
    }
    for (int i = 0; i < 6; ++i)
        s.put(r.chance(50) ? Drum : Crate, r.range(100, p.W - 300, 10), -180, 0);
    for (int i = 0; i < 3; ++i)
        s.put(AirUnit, 300 + i * 320, -180 - 130, 0);
    for (int i = 0; i < 10; ++i) {
        const int x = r.range(lot.x0 + 80, lot.x1 - 150, 10), z = r.range(lot.z0 + 80, p.D + 380, 10);
        if (!Rect{x, z, x + 60, z + 60}.overlaps({-160, -220, p.W + 700, p.D + 20}) && !Rect{x, z, x + 60, z + 60}.overlaps({plaza - 920, p.D, plaza + 920, p.D + 450}))
            s.put(Fern, x, z);
    }
    s.tidy(plaza, p.D + 500);
    return s;
}
Sheet Tower::garage(int height) {
    const Plate &p = plate;
    const bool upper = height == -1;
    Sheet s(seedOf(height, 1), height, {-700, -100, p.W + 700, p.D + 100}, upper ? "Garage 1" : "Garage 2");
    Rng &r = s.rng;
    const int x0 = -600, x1 = p.W + 600;
    const Rect all{x0, 0, x1, p.D}, c = p.core;
    s.floor(all, "epoxy");
    s.paint(s.region, "concrete");
    for (auto [a, b, e, f] : {std::array<int, 4>{x0, 0, x1, 0}, {x0, p.D, x1, p.D}, {x0, 0, x0, p.D}, {x1, 0, x1, p.D}})
        s.wall(Wall, a, b, e, f, 20);
    // Lanes for the cars around the core, in asphalt grey.
    const int stall = 500;
    addCore(s, WellUp | WellDown, true, plansFor(homeServices, Service));
    const Rect up = firstRamp(p), down = secondRamp(p);
    if (upper) {
        s.ramp(false, up.x0, up.z0, 2, rampWide, rampLong);
        s.ramp(true, down.x0, down.z0, 2, rampWide, rampLong);
    } else
        s.ramp(false, down.x0, down.z0, 0, rampWide, rampLong);
    s.clear.push_back({c.x0, c.z1, c.x1, c.z1 + 200}); // In front of the lifts.
    s.clear.push_back({x0 + 20, stall + 20, x1 - 20, c.z0 - 20});
    s.clear.push_back({x0 + 20, c.z1 + 150, x1 - 20, p.D - stall - 20});
    s.clear.push_back({x0 + 60, stall, x0 + 560, p.D - 40});
    s.clear.push_back({x1 - 560, stall, x1 - 60, p.D - 40});
    // Stalls of 2.5 x 5 m between columns, along the long walls. The south ones leave the ends of the ramps free.
    for (bool north : {true, false}) {
        const int from = north ? x0 + 50 : 100, to = north ? x1 - 50 : p.W - 100, count = (to - from) / 250;
        for (int i = 0; i <= count; ++i) {
            const int x = from + i * 250;
            s.put(Stripe, x - 5, north ? 20 : p.D - 20 - 450, 0, 10, 450, kind == Government ? 2 : 0);
            if (i % 2 == 0 && i > 0 && i < count)
                s.put(Column, x - 20, north ? stall - 40 : p.D - stall, 0, 40, 40);
            if (i == count)
                break;
            if (r.chance(8)) {
                for (int k = 0; k < 2; ++k)
                    s.put(Motorcycle, x + 30 + k * 110, north ? 40 : p.D - 40 - 210, north ? 0 : 2, 0, 0, r.below(4));
            } else if (r.chance(62))
                s.put(Car, x + 40 - 5, north ? r.range(30, 60, 10) : p.D - 440 - r.range(30, 60, 10), r.chance(50) ? 0 : 2, 0, 0, r.below(8));
            else if (r.chance(12))
                s.put(Cone, x + 100, north ? 200 : p.D - 240);
        }
    }
    // A few places for bicycles and for visitors beside the core.
    for (int x : {c.x0 - 220, c.x1 + 150})
        s.put(BikeRack, x, c.z0 + 60, 1);
    for (int x : {c.x0 - 60, c.x1 + 40})
        for (int z : {c.z0 + 280, c.z0 + 400})
            s.put(Bollard, x, z);
    for (int x = c.x0 + 20; x < c.x1; x += 330)
        s.put(Bollard, x, c.z1 + 215);
    for (int i = 0; i < 6; ++i) {
        const int x = r.range(100, p.W - 300, 10);
        s.put(Pipes, x, 10, 0);
    }
    s.put(Extinguisher, x0 + 20, c.z0, 3);
    s.put(Extinguisher, x1 - 40, c.z0, 1);
    for (int i = 0; i < 3; ++i)
        s.put(Drum, x1 - 80 - i * 70, p.D - 80);
    s.tidy(c.x0 + 700, c.z1 + 100);
    return s;
}
Sheet Tower::technical() {
    const Plate &p = plate;
    const int height = -3;
    Sheet s(seedOf(height, 1), height, {-100, -100, p.W + 100, p.D + 100}, "Technical");
    auto list = slots(true, true);
    for (Slot &u : list)
        u.facade = {};
    for (auto [a, b, e, f] : {std::array<int, 4>{0, 0, p.W, 0}, {0, p.D, p.W, p.D}, {0, 0, 0, p.D}, {p.W, 0, p.W, p.D}})
        s.wall(Wall, a, b, e, f, 20);
    for (const Slot &u : list) { // Only the inner ones: the outer walls are thicker.
        const Rect &r = u.at;
        for (int z : {r.z0, r.z1})
            if (z > 0 && z < p.D)
                s.edge(r.x0, z, r.x1, z);
        for (int x : {r.x0, r.x1})
            if (x > 0 && x < p.W)
                s.edge(x, r.z0, x, r.z1);
    }
    s.paint(s.region, "concrete");
    addCorridor(s, "epoxy", "concrete");
    addCore(s, WellUp, true, plansFor(homeServices, Service));
    for (size_t i = 0; i < list.size(); ++i)
        fill(s, list[i], list[i].where == Flank ? plansFor(technicalFlank, Flank) : list[i].door == South ? plansFor(technicalNorth, Strip) : plansFor(technicalSouth, Strip),
             false, taste, seedOf(height, 10 + int(i)));
    for (int x : {p.ring.x0 + 10, p.ring.x1 - 30})
        s.put(Extinguisher, x, p.hall() + 200, 0);
    return s;
}
Sheet Tower::roof() {
    const Plate &p = plate;
    Sheet s(seedOf(storeys, 1), storeys, {-100, -100, p.W + 100, p.D + 100}, "Roof");
    Rng &r = s.rng;
    const Rect c = p.core;
    s.floor({0, 0, p.W, p.D}, "roofing");
    // The house of the stairs and of the machines of the lifts.
    for (auto [a, b, e, f] : {std::array<int, 4>{c.x0, c.z0, c.x1, c.z0}, {c.x0, c.z1, c.x1, c.z1}, {c.x0, c.z0, c.x0, c.z1}, {c.x1, c.z0, c.x1, c.z1}})
        s.wall(Facade, a, b, e, f);
    const int x0 = c.x0 + 300, x1 = c.x1 - 300;
    s.wall(Wall, x0, c.z0, x0, c.z1);
    s.wall(Wall, x1, c.z0, x1, c.z1);
    for (int x : {c.x0, x1}) {
        const Rect room{x, c.z0, x + 300, c.z1};
        s.floor(room, "concrete");
        s.paint(room, "concrete");
        s.well(x + 10, c.z0 + 10, WellDown);
        s.door(x + 150, c.z1, North);
    }
    const Rect engine{x0, c.z0, x1, c.z1};
    s.floor(engine, "steel_plate");
    s.paint(engine, "concrete");
    s.door((x0 + x1) / 20 * 10, c.z1, North);
    for (int k = 0; k < liftCount; ++k)
        s.put(Pump, plate.lift(k) - 50, c.z0 + 150, 0);
    for (int k = 0; k < 4; ++k)
        s.put(Switchgear, x0 + 60 + k * 90, c.z0 + 10, 0);
    s.put(ToolChest, x1 - 100, c.z0 + 20, 0);
    s.put(Extinguisher, x0 + 20, c.z1 - 30, 2);
    addSigns(s);
    // Around the edge.
    for (int x = 0; x < p.W; x += 200)
        for (int z : {0, p.D - 20})
            s.put(Parapet, x, z, 0, std::min(200, p.W - x), 20);
    for (int z = 20; z < p.D - 20; z += 200)
        for (int x : {0, p.W - 20})
            s.put(Parapet, x, z, 1, std::min(200, p.D - 20 - z), 20);
    s.clear.push_back({c.x0 - 60, c.z1, c.x1 + 60, c.z1 + 150});
    const bool deck = kind == Residential;
    const int pad = p.D - 670; // Down in the corner of the street, away from the aerials.
    if (!deck && r.chance(70)) {
        s.put(Helipad, 100, pad, 0);
        s.clear.push_back({80, pad - 20, 720, pad + 620});
    }
    if (deck) { // Pool and sun deck to the street.
        const int z = p.D - 480;
        s.floor({c.x0 / 50 * 50, c.z1 + 150, c.x1, p.D - 50}, "walnut");
        s.put(Pool, (c.x0 + c.x1) / 20 * 10 - 250, z, 0);
        for (int i = 0; i < 5; ++i) {
            s.put(Lounger, c.x0 + 40 + i * 90, z + 40, 0, 0, 0, i % 3);
            s.put(Lounger, c.x1 - 110 - i * 90, z + 40, 0, 0, 0, i % 3);
        }
        s.put(Grill, c.x0 + 60, c.z1 + 190, 0);
        s.put(Table, c.x0 + 300, c.z1 + 180, 0);
        s.put(Fern, c.x0 + 10, p.D - 120);
        s.put(Fern, c.x1 - 60, p.D - 120);
    } else
        for (int j = 0; j < 2; ++j)
            for (int i = 0; i < 5; ++i)
                s.put(SolarPanel, c.x0 + 40 + i * 260, c.z1 + 240 + j * 200, 0);
    // Air conditioning on the north side, tanks and aerials at the ends.
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < (p.W - 400) / 420; ++i)
            if (r.chance(82))
                s.put(AirUnit, 200 + i * 420, 110 + j * 260, r.chance(50) ? 0 : 2);
    for (int z : {c.z0 + 40, c.z0 + 290})
        s.put(Tank, p.flank / 20 * 10 - 100, z, 0);
    s.put(Mast, p.W - p.flank / 20 * 10 - 80, c.z0 + 40, 0);
    s.put(Dish, p.W - p.flank / 20 * 10 - 280, c.z0 + 300, 0);
    s.put(Dish, p.W - p.flank / 20 * 10 + 120, c.z0 + 300, 0);
    for (int i = 0; i < 4; ++i)
        s.put(Pipes, 150 + i * 700, c.z0 - 90, 0);
    for (int i = 0; i < 6; ++i)
        s.put(r.chance(50) ? Crate : Drum, r.range(60, p.W - 160, 10), r.range(60, p.D - 140, 10));
    s.tidy(c.x0 + 700, c.z1 + 100);
    return s;
}
} // namespace housegen
