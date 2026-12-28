#pragma once
#include "build.h"
#include <cmath>

// A wall separates neighbouring tile centres. Even an open door keeps its original boundary.
struct Rooms {
    int x0 = 0, z0 = 0, width = 0, depth = 0;
    std::vector<int> labels;
    struct Lamp {
        Ground center{}, plate{};
        ObjectId jamb = 0;
        int side = 0, priority = 0;
        bool on = false, turned = false;
    };
    std::vector<Lamp> lamps;
    bool dirty = true;
    int nearby(const World &world, float x, float z) const {
        int room = at(x, z);
        if (!room)
            return 0;
        const auto &s = lamps[room];
        return s.jamb && hypotf(s.plate.x - x, s.plate.z - z) <= 1.4f &&
               world.clearReach(x, z, s.plate.x, s.plate.z, s.jamb) ? room : 0;
    }
    int at(float x, float z) const {
        int i = int(floorf(x * 2)) - x0, j = int(floorf(z * 2)) - z0;
        return i >= 0 && i < width && j >= 0 && j < depth ? labels[j * width + i] : 0;
    }
    // Room on the far side of a wall, door or window, away from the camera (-X or -Z).
    int behind(const Fixture &o) const {
        auto c = o.center();
        return at(c.x - (o.turn ? .26f : 0), c.z - (o.turn ? 0 : .26f));
    }
    // Room on the camera side of a piece (+X or +Z). Zero outdoors.
    int ahead(const Fixture &o) const {
        auto c = o.center();
        return at(c.x + (o.turn ? .26f : 0), c.z + (o.turn ? 0 : .26f));
    }
    // Walls, doors and windows on the camera side (+X or +Z) of a room.
    bool front(const Fixture &o, int room) const {
        if (!room || !(isWall(o.piece) || o.piece == Door + 1 || o.piece == Pane + 1 || o.piece == Arch + 1))
            return false;
        auto c = o.center();
        return at(c.x - (o.turn ? .26f : 0), c.z - (o.turn ? 0 : .26f)) == room;
    }
    void build(const World &world, Box bounds) {
        x0 = lroundf(bounds.x * 2);
        z0 = lroundf(bounds.z * 2);
        width = lroundf(bounds.right * 2) - x0;
        depth = lroundf(bounds.front * 2) - z0;
        lamps.clear();
        dirty = true;
        labels.assign(width * depth, 0);
        if (labels.empty())
            return;
        std::vector<unsigned char> edges(labels.size());
        auto boundary = [&](Box b, bool turned) {
            int line = lroundf(turned ? b.x + b.right : b.z + b.front) - (turned ? x0 : z0);
            if (line < 0 || line > (turned ? width : depth))
                return;
            int start = lroundf((turned ? b.z : b.x) * 2) - (turned ? z0 : x0);
            int end = lroundf((turned ? b.front : b.right) * 2) - (turned ? z0 : x0);
            for (int k = std::max(0, start); k < std::min(end, turned ? depth : width); ++k) {
                int n = turned ? k * width + line : line * width + k;
                if (line > 0)
                    edges[n - (turned ? 1 : width)] |= turned ? 2 : 8;
                if (line < (turned ? width : depth))
                    edges[n] |= turned ? 1 : 4;
            }
        };
        for (Box b : world.passages)
            if (bounds.overlaps(b))
                boundary(b, b.front - b.z > b.right - b.x);
        world.visit(bounds, [&](ObjectId, const Fixture &o) {
            if (isMasonry(o.piece) && o.piece != Arch + 1)
                boundary(o.box, o.turn);
        });
        for (int j = 0; j < depth; ++j)
            for (int i = 0; i < width; ++i)
                if (world.tileAt(i + x0, j + z0))
                    labels[j * width + i] = -1;
        int next = 0;
        std::vector<int> queue;
        for (int seed = 0; seed < width * depth; ++seed) {
            if (labels[seed] != -1)
                continue;
            queue.clear();
            queue.push_back(seed);
            labels[seed] = ++next;
            bool outside = false;
            for (size_t k = 0; k < queue.size(); ++k) {
                int n = queue[k];
                auto visit = [&](int mask, int to, bool border) {
                    if (edges[n] & mask)
                        return;
                    if (border)
                        outside = true;
                    else if (labels[to] == -1) {
                        labels[to] = next;
                        queue.push_back(to);
                    }
                };
                visit(1, n - 1, n % width == 0);
                visit(2, n + 1, n % width == width - 1);
                visit(4, n - width, n < width);
                visit(8, n + width, n >= width * (depth - 1));
            }
            if (outside)
                for (int n : queue)
                    labels[n] = 0;
        }
        lamps.resize(next + 1);
        std::vector<int> count(next + 1);
        for (int i = 0; i < width * depth; ++i) {
            int room = labels[i];
            if (room) {
                ++count[room];
                lamps[room].center.x += (x0 + i % width + .5f) * .5f;
                lamps[room].center.z += (z0 + i / width + .5f) * .5f;
            }
        }
        for (int i = 1; i <= next; ++i)
            if (count[i]) {
                lamps[i].center.x /= count[i];
                lamps[i].center.z /= count[i];
                lamps[i].on = world.showroom;
            }
        // Each side of a jamb can serve the room facing it. Prefer the main entrance.
        world.visit(bounds, [&](ObjectId id, const Fixture &o) {
            if (o.piece != Jamb + 1)
                return;
            Ground c = o.center();
            for (int side : {-1, 1}) {
                int room = at(c.x + (o.turn ? side * .26f : 0), c.z + (o.turn ? 0 : side * .26f));
                if (!room)
                    continue;
                auto &s = lamps[room];
                // The hinge side of a door that opens into this room: the open leaf would hide the plate.
                bool hinge = false;
                world.visit(o.box, [&](ObjectId, const Fixture &door) {
                    if (door.piece == Door + 1 && bool(door.visual & swingPlus) == (side > 0) && door.turn == o.turn) {
                        const float mid = o.turn ? door.center().z - c.z : door.center().x - c.x;
                        hinge |= fabsf(mid) < .6f && bool(door.visual & hingeFar) == (mid < 0);
                    }
                });
                // Anchor the entire plate to masonry, never to the trim. At a tight
                // corner the return wall can serve the same doorway.
                world.visit({c.x - .85f, c.z - .85f, c.x + .85f, c.z + .85f}, [&](ObjectId, const Fixture &wall) {
                    if (!isWall(wall.piece))
                        return;
                    bool turned = wall.turn;
                    Box b = wall.box;
                    float lo = (turned ? b.z : b.x) + .09f, hi = (turned ? b.front : b.right) - .09f;
                    if (lo > hi)
                        return;
                    bool parallel = turned == bool(o.turn);
                    float origin = turned ? c.z : c.x;
                    for (int sign : {1, -1}) {
                        if (parallel && sign != side)
                            continue;
                        float face = turned ? (sign > 0 ? b.right : b.x) : (sign > 0 ? b.front : b.z);
                        for (float d : {.22f, -.22f, .32f, -.32f, .47f, -.47f, .65f, -.65f}) {
                            float t = std::clamp(origin + d, lo, hi);
                            float normal = face + sign * .025f;
                            Ground plate = turned ? Ground{normal, t} : Ground{t, normal};
                            float distance = hypotf(plate.x - c.x, plate.z - c.z);
                            if (distance > .85f || (parallel && fabsf(t - origin) < .14f))
                                continue;
                            int score = 100 + (parallel ? 120 : 0) + ((o.visual & 3) == Facade + 1 ? 80 : 0) +
                                        (t > origin ? 5 : 0) - int(100 * fabsf(distance - .24f));
                            if (hinge)
                                score = std::max(1, score - 200);
                            if (score <= s.priority || at(plate.x, plate.z) != room)
                                continue;
                            Box space{plate.x - .085f, plate.z - .085f, plate.x + .085f, plate.z + .085f};
                            bool free = true;
                            world.visit(space, [&](ObjectId, const Fixture &other) {
                                if (&other != &wall && (other.flags & (Opaque | Glass) || other.rise > 1.f))
                                    free = false;
                            });
                            if (!free)
                                continue;
                            s.plate = plate;
                            s.turned = turned;
                            s.priority = score;
                            s.jamb = id;
                            s.side = side;
                        }
                    }
                });
            }
        });
    }
};

// Hangs the doors nobody hung: those of maps made by hand. Into the room with fewer ways in, or the smaller one: a
// corridor and the street have the most.
inline void hangDoors(World &world) {
    std::vector<ObjectId> loose;
    for (const Box &bounds : world.levels) {
        if (bounds.x >= bounds.right)
            continue;
        loose.clear();
        world.visit(bounds, [&](ObjectId id, const Fixture &o) {
            if (o.piece == Door + 1)
                loose.push_back(id);
        });
        const bool all = std::all_of(loose.begin(), loose.end(), [&](ObjectId id) { return world.get(id).visual & hungDoor; });
        Rooms rooms;
        std::vector<int> ways, size;
        if (!all) {
            rooms.build(world, bounds);
            ways.resize(rooms.lamps.size()), size.resize(rooms.lamps.size());
            for (int k : rooms.labels)
                ++size[k];
            world.visit(bounds, [&](ObjectId, const Fixture &o) {
                if (o.piece == Door + 1 || o.piece == Arch + 1 || o.piece == LiftDoor + 1)
                    ++ways[rooms.behind(o)], ++ways[rooms.ahead(o)];
            });
        }
        for (ObjectId id : loose) {
            const Fixture o = world.get(id);
            bool plus = o.visual & swingPlus;
            if (!(o.visual & hungDoor)) {
                const int minus = rooms.behind(o), far = rooms.ahead(o);
                plus = !minus || (far && (ways[far] != ways[minus] ? ways[far] < ways[minus] : size[far] < size[minus]));
            }
            hangDoor(world, id, plus);
        }
    }
}
