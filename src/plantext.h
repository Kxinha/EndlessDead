#pragma once
#include "build.h"
#include <string>

// Top view of every storey as text, one character per 50 cm tile, for AIs and people that check a layout
// without a screenshot, or of the only one asked for. Walls #, doors D, windows W, arches A, stairs =, start @, indoor floor ., outdoor
// floor , and furniture as letters listed below each storey. Rows grow towards +Z, columns towards +X.
inline std::string planText(World world, float startX, float startZ, bool all = true) {
    std::string out;
    const int first = world.level;
    for (int n = 0; n < world.storeys(); ++n) {
        if (!world.has(n) || (!all && n != first))
            continue;
        world.selectLevel(n);
        const Box b = world.limits;
        const float t = World::tile;
        const int x0 = int(floorf(b.x / t)), z0 = int(floorf(b.z / t));
        const int w = int(ceilf(b.right / t)) - x0, d = int(ceilf(b.front / t)) - z0;
        std::string grid(size_t(w * d), ' ');
        for (int j = 0; j < d; ++j)
            for (int i = 0; i < w; ++i)
                if (int tone = world.tileAt(x0 + i, z0 + j))
                    grid[size_t(j * w + i)] = outdoors(tone) ? ',' : '.';
        char letters[KindCount] = {};
        std::string legend;
        int used = 0;
        auto mark = [&](const Box &box, char c, bool over) {
            for (int j = std::max(0, int(floorf(box.z / t)) - z0); j < d && (z0 + j) * t < box.front - .01f; ++j)
                for (int i = std::max(0, int(floorf(box.x / t)) - x0); i < w && (x0 + i) * t < box.right - .01f; ++i) {
                    char &cell = grid[size_t(j * w + i)];
                    if (over || cell == ' ' || cell == '.' || cell == ',')
                        cell = c;
                }
        };
        // Furniture first, then the building on top, so a wall is never hidden by a cabinet against it.
        for (int pass = 0; pass < 2; ++pass)
            world.visit(b, [&](ObjectId, const Fixture &o) {
                const int k = o.piece - 1;
                const bool building = k == Wall || k == Facade || k == Jamb || k == Door || k == Pane ||
                                      k == Arch || isStairs(o.piece) || k >= Rail || k < 0;
                if (building != (pass == 1))
                    return;
                if (!building) {
                    if (!letters[k]) {
                        const char *pool = "abcdefghijklmnopqrstuvwxyzBCEFGHIJKLMNOPQRSTUVXYZ0123456789";
                        letters[k] = used < 59 ? pool[used] : '?';
                        used++;
                        legend += std::string(" ") + letters[k] + "=" + catalog[k].name;
                    }
                    return mark(o.box, letters[k], false);
                }
                char c = k == Door ? 'D' : k == LiftDoor ? 'E' : k == Cabin ? 'e' : k == Well ? '=' : k == Arch ? 'A' : isStairs(o.piece) ? '=' : o.flags & Glass ? 'W' : '#';
                if (k == Arch && (o.flags & Solid))
                    c = '#';
                mark(o.box, c, c != '#' || k != Jamb);
            });
        if (n == first) {
            int i = int(floorf(startX / t)) - x0, j = int(floorf(startZ / t)) - z0;
            if (i >= 0 && j >= 0 && i < w && j < d)
                grid[size_t(j * w + i)] = '@';
        }
        char head[160];
        snprintf(head, sizeof head, "storey %d %s  x %.1f..%.1f m  z %.1f..%.1f m  (1 char = 50 cm, +x right, +z down)\n",
                 world.heights[n], world.titles[n].c_str(), x0 * t, (x0 + w) * t, z0 * t, (z0 + d) * t);
        out += head;
        for (int j = 0; j < d; ++j) {
            std::string row = grid.substr(size_t(j * w), size_t(w));
            row.erase(row.find_last_not_of(' ') + 1);
            out += row + "\n";
        }
        out += "furniture:" + legend + "\n\n";
    }
    return out;
}
