#pragma once
#include "build.h"

// A wall separates neighbouring tile centres. Even an open door keeps its original boundary.
struct Rooms {
    int x0 = 0, z0 = 0, width = 0, depth = 0;
    std::vector<int> labels;
    int at(float x, float z) const {
        int i = int(floorf(x * 2)) - x0, j = int(floorf(z * 2)) - z0;
        return i >= 0 && i < width && j >= 0 && j < depth ? labels[j * width + i] : 0;
    }
    bool front(const Fixture &o, int room) const {
        if (!room || !isWall(o.piece))
            return false;
        auto c = o.center();
        return at(c.x - (o.turn ? .26f : 0), c.z - (o.turn ? 0 : .26f)) == room;
    }
    void build(const World &world, Box bounds) {
        x0 = lroundf(bounds.x * 2);
        z0 = lroundf(bounds.z * 2);
        width = lroundf(bounds.right * 2) - x0;
        depth = lroundf(bounds.front * 2) - z0;
        labels.assign(width * depth, 0);
        if (labels.empty())
            return;
        std::vector<unsigned char> edges(labels.size());
        world.visit(bounds, [&](ObjectId, const Fixture &o) {
            if (o.piece < Wall + 1 || o.piece > Pane + 1)
                return;
            const auto &b = o.box;
            auto c = o.center();
            int line = lroundf((o.turn ? c.x : c.z) * 2) - (o.turn ? x0 : z0);
            if (line < 0 || line > (o.turn ? width : depth))
                return;
            int start = lroundf((o.turn ? b.z : b.x) * 2) - (o.turn ? z0 : x0);
            int end = lroundf((o.turn ? b.front : b.right) * 2) - (o.turn ? z0 : x0);
            for (int k = std::max(0, start); k < std::min(end, o.turn ? depth : width); ++k) {
                int n = o.turn ? k * width + line : line * width + k;
                if (line > 0)
                    edges[n - (o.turn ? 1 : width)] |= o.turn ? 2 : 8;
                if (line < (o.turn ? width : depth))
                    edges[n] |= o.turn ? 1 : 4;
            }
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
    }
};
