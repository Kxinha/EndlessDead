// Prints the built-in body: one "v" line per vertex, then one "f" line per triangle.
#include "body.h"
#include <cstdio>
int main() {
    Body body;
    auto faces = body.geometry();
    for (auto &v : body.points)
        printf("v %.6f %.6f %.6f %d %d %.4f %d\n", v.rest.x, v.rest.y, v.rest.z, v.a, v.b, v.blend, v.tint);
    for (size_t i = 0; i < faces.size(); i += 3)
        printf("f %d %d %d\n", faces[i], faces[i + 1], faces[i + 2]);
}
