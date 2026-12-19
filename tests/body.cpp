#undef NDEBUG
#include "body.h"
#include <cstddef>
#include <cassert>
#include <map>
#include <set>
#include <utility>
#include <vector>
int main() {
    Body body;
    auto faces = body.geometry();
    assert(faces.size() <= 4500 && !faces.empty());
    for (const auto &v : body.points) {
        if ((v.a == Thigh || v.a == Thigh + 5) && v.blend > 0)
            assert(v.b == Pelvis);
        if ((v.a == Arm || v.a == Arm + 5) && v.blend > 0)
            assert(v.b == Spine);
    }
    std::map<std::pair<int, int>, int> edges;
    std::vector<std::set<int>> neighbours(body.points.size());
    for (std::size_t i = 0; i < faces.size(); ++i) {
        int a = faces[i], b = faces[i - i % 3 + (i + 1) % 3];
        assert(a != b && a < int(neighbours.size()) && b < int(neighbours.size()));
        neighbours[a].insert(b);
        edges[{a, b}]++;
    }
    for (auto e : edges)
        assert(e.second == 1 && edges.count({e.first.second, e.first.first}));
    std::set<int> visited{0};
    std::vector<int> queue{0};
    for (std::size_t i = 0; i < queue.size(); i++)
        for (int j : neighbours[queue[i]])
            if (visited.insert(j).second)
                queue.push_back(j);
    assert(visited.size() == body.points.size());
    assert(body.points.size() + faces.size() / 3 == edges.size() / 2 + 2);
}
