#pragma once
#include "raymath.h"
#include "weapons.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

// Tools that make the models of the items (weapons.cpp, goods.cpp): closed pieces over strips of one texture.
using V = Vector3;
// Round and Box close around the path. Blade and Sheet are flat, with points along the wide side: Blade is wide across
// the path in the plane that hits, Sheet is wide to the sides. The swords have an edge: one or two.
enum Section { Round, Box, Blade, Sheet, OneEdge, TwoEdges };
struct Ring {
    V at;
    float side, tall;  // Half sizes: to the sides, and across in the plane that hits.
    float u;           // Along the strip.
    float curve = 0;   // Moves the ends of the wide side along the path: a curved edge.
    float bow = 0;     // Moves them out of the plane: the dish of a shovel.
};
struct Look {
    int skin; // Strip of the texture.
    Section section = Round;
    int sides = 10;     // Of a round one.
    float corner = .3f; // Of a box: how much the bevel takes.
    int cap = -1;        // Of both ends. By default the same strip.
    V lateral{1, 0, 0};
    float rough = 0; // Metres that each point may leave its place.
    int turns = 1;   // Times that the strip goes around a round one. The sides must divide by it.
    bool words = false; // A flat one with letters: the other face reads the strip backwards, and the rims take its border.
};
struct Builder {
    struct Corner {
        V at;
        Vector2 uv;
    };
    std::vector<Corner> corners; // Three a face.
    int columns = 3, rows = 16;  // Of strips in the texture: weapons.png, or goods.png with 4 and 20.

    Vector2 spot(int skin, float u, float v) const {
        // Four pixels at each side of a strip belong to the wrap (scripts/armas.py).
        u = std::clamp(u, .003f, .997f), v = std::clamp(v, 0.f, 1.f);
        return {(skin / rows + u) / columns, (skin % rows * 64 + 4 + v * 56) / (rows * 64)};
    }
    void face(Corner a, Corner b, Corner c) {
        if (Vector3Length(Vector3CrossProduct(b.at - a.at, c.at - a.at)) > 1e-9f)
            corners.insert(corners.end(), {a, b, c});
    }
    void loft(const Look &look, const std::vector<Ring> &rings) {
        // Around the path: to the side, across, and place on the strip. Closed, so the first one comes again.
        std::vector<V> around;
        const bool flat = look.section == Blade || look.section == Sheet;
        if (look.section == Round)
            for (int k = 0; k <= look.sides; k++) {
                const float a = (float(k) / look.sides - .25f) * 2 * PI;
                const int part = look.sides / look.turns, at = k % part;
                if (!at && k) // Where the strip ends, and where it starts again.
                    around.push_back({cosf(a), sinf(a), 1});
                if (at || k < look.sides)
                    around.push_back({cosf(a), sinf(a), float(at) / part});
            }
        else if (look.section == Box) {
            const float c = 1 - look.corner;
            const V at[] = {{1, -c, 0}, {1, c, 0}, {c, 1, 0}, {-c, 1, 0}, {-1, c, 0}, {-1, -c, 0}, {-c, -1, 0}, {c, -1, 0}, {1, -c, 0}};
            float length = 0;
            for (int k = 0; k < 9; k++) {
                length += k ? Vector3Distance(at[k], at[k - 1]) : 0;
                around.push_back({at[k].x, at[k].y, length});
            }
            for (V &p : around)
                p.z /= length;
        } else if (look.section == OneEdge || look.section == TwoEdges) {
            const float ridge = look.section == OneEdge ? -.25f : 0, back = look.section == OneEdge ? .75f : 0;
            for (V p : {V{back, -1}, V{1, ridge}, V{0, 1}, V{-1, ridge}, V{-back, -1}, V{back, -1}})
                around.push_back({p.x, p.y, (p.y + 1) / 2});
        } else {
            constexpr int wide = 6;
            for (int k = 0; k <= wide; k++)
                around.push_back({1, 2.f * k / wide - 1, float(k) / wide});
            if (look.words)
                around.push_back({1, 1, .02f}), around.push_back({-1, 1, .14f});
            for (int k = wide; k >= 0; k--)
                around.push_back({-1, 2.f * k / wide - 1, float(look.words ? wide - k : k) / wide});
            if (look.words)
                around.push_back({-1, -1, .02f}), around.push_back({1, -1, .14f});
            else
                around.push_back(around[0]);
        }
        std::vector<std::vector<Corner>> grid;
        for (size_t i = 0; i < rings.size(); i++) {
            const Ring &r = rings[i];
            const V along = Vector3Normalize(rings[std::min(i + 1, rings.size() - 1)].at - rings[i ? i - 1 : 0].at);
            const V side = Vector3Normalize(look.lateral - along * Vector3DotProduct(look.lateral, along));
            const V across = Vector3CrossProduct(side, along);
            grid.emplace_back();
            for (size_t k = 0; k < around.size(); k++) {
                const V p = around[k];
                const float wide = p.y;
                V at = look.section == Sheet
                           ? r.at + side * (p.y * r.side) + across * (-p.x * r.tall + r.bow * wide * wide) + along * (r.curve * wide * wide)
                           : r.at + side * (p.x * r.side + r.bow * wide * wide) + across * (p.y * r.tall) + along * (flat ? r.curve * wide * wide : 0);
                if (look.rough > 0) {
                    const int n = int(lroundf((atan2f(p.y, p.x) / (2 * PI) + 1.25f) * look.sides)) % look.sides; // A seam moves as one.
                    auto dice = [&](float s) { const float a = sinf(float(i) * 12.99f + float(n) * 78.23f + s) * 43758.5f; return a - floorf(a) - .5f; };
                    at = at + side * (dice(1) * look.rough) + across * (dice(2) * look.rough) + along * (dice(3) * look.rough);
                }
                grid.back().push_back({at, spot(look.skin, r.u, p.z)});
            }
        }
        for (size_t i = 0; i + 1 < grid.size(); i++)
            for (size_t k = 0; k + 1 < around.size(); k++) {
                face(grid[i][k], grid[i + 1][k], grid[i + 1][k + 1]);
                face(grid[i][k], grid[i + 1][k + 1], grid[i][k + 1]);
            }
        const int cap = look.cap < 0 ? look.skin : look.cap;
        for (int end : {0, 1}) {
            const auto &edge = end ? grid.back() : grid.front();
            const float u = look.cap < 0 ? std::clamp(rings[end ? rings.size() - 1 : 0].u, .03f, .97f) : .5f;
            V middle{};
            for (size_t k = 0; k + 1 < edge.size(); k++)
                middle = middle + edge[k].at * (1.f / (edge.size() - 1));
            auto cover = [&](size_t k) {
                return Corner{edge[k].at, spot(cap, u + .06f * around[k].x * (look.cap < 0 ? .4f : 1), .5f + .42f * around[k].y)};
            };
            const Corner centre{middle, spot(cap, u, .5f)};
            for (size_t k = 0; k + 1 < edge.size(); k++)
                end ? face(centre, cover(k + 1), cover(k)) : face(centre, cover(k), cover(k + 1));
        }
    }
    // Along the handle: distance from the butt, half sizes and how far it leaves the axis towards the edge.
    struct Station {
        float y, side, tall, z = 0, x = 0;
    };
    void shaft(const Look &look, std::vector<Station> stations, float from, float to) {
        std::vector<Ring> rings;
        for (auto &s : stations)
            rings.push_back({{s.x, s.y, s.z}, s.side, s.tall, (s.y - from) / (to - from)});
        loft(look, rings);
    }
    // Smooth across gentle angles and sharp at the others. Equal corners are shared.
    WeaponShape finish() const {
        using Key = std::tuple<int, int, int>;
        auto key = [](V p) { return Key{int(lroundf(p.x * 20000)), int(lroundf(p.y * 20000)), int(lroundf(p.z * 20000))}; };
        std::map<Key, std::vector<V>> around;
        std::vector<V> flat;
        for (size_t i = 0; i < corners.size(); i += 3) {
            const V n = Vector3CrossProduct(corners[i + 1].at - corners[i].at, corners[i + 2].at - corners[i].at);
            flat.push_back(n);
            for (int k = 0; k < 3; k++)
                around[key(corners[i + k].at)].push_back(n);
        }
        WeaponShape out;
        std::map<std::tuple<Key, Key, int, int>, unsigned short> shared;
        for (size_t i = 0; i < corners.size(); i++) {
            const V own = Vector3Normalize(flat[i / 3]);
            V sum{};
            for (V n : around[key(corners[i].at)])
                if (Vector3DotProduct(own, Vector3Normalize(n)) > .76f)
                    sum = sum + n;
            const V n = Vector3Normalize(sum);
            const Corner &c = corners[i];
            const auto id = std::make_tuple(key(c.at), key(n * .02f), int(c.uv.x * 8192), int(c.uv.y * 8192));
            auto [at, fresh] = shared.try_emplace(id, (unsigned short)(out.points.size() / 3));
            if (fresh) {
                out.points.insert(out.points.end(), {c.at.x, c.at.y, c.at.z});
                out.normals.insert(out.normals.end(), {n.x, n.y, n.z});
                out.uvs.insert(out.uvs.end(), {c.uv.x, c.uv.y});
            }
            out.faces.push_back(at->second);
        }
        return out;
    }
};
