#include "anatomy.h"
#include "canvas.h"
#include "shapes.h"

namespace {
constexpr float detail = 1.8f; // Pixels of the picture per figure unit.
constexpr int cellW = int(figureW * detail), cellH = int(figureH * detail), cells = 3;
constexpr float topGap = 5; // Figure units above the head.

Vector2 at(const Figure &f, Vector2 p) { return {f.x + p.x * f.size, f.y + (p.y + topGap) * f.size}; }
// Thick line with round joints. "grow" adds to the width, in figure units.
void stroke(const Figure &f, const Shape &s, float width, Color color) {
    const size_t n = s.points.size();
    for (size_t i = 0; i < n; i++) {
        Vector2 a = at(f, s.points[i]);
        if (width > 1.5f)
            DrawCircleSector(a, width / 2, 0, 360, 8, color);
        if (!s.width || i + 1 < n)
            DrawLineEx(a, at(f, s.points[(i + 1) % n]), width, color);
    }
}
void paint(const Figure &f, const Shape &s, Color color) {
    if (s.width)
        return stroke(f, s, s.width * f.size, color);
    for (size_t i = 0; i + 2 < s.triangles.size(); i += 3)
        DrawTriangle(at(f, s.points[s.triangles[i]]), at(f, s.points[s.triangles[i + 1]]), at(f, s.points[s.triangles[i + 2]]), color);
}
// A line around the shape, drawn before its filling.
void border(const Figure &f, const Shape &s, float units, Color color) { stroke(f, s, (s.width + 2 * units) * f.size, color); }
bool contains(const Shape &s, Vector2 p) {
    if (!CheckCollisionPointRec(p, s.box))
        return false;
    const size_t n = s.points.size();
    if (!s.width)
        return CheckCollisionPointPoly(p, s.points.data(), int(n));
    for (size_t i = 0; i + 1 < n; i++)
        if (CheckCollisionPointLine(p, s.points[i], s.points[i + 1], std::max(1, int(s.width / 2))))
            return true;
    return false;
}
} // namespace

Figure Figure::inside(Rectangle a) {
    float size = std::min(a.width / figureW, a.height / figureH);
    return {a.x + a.width / 2, a.y + (a.height - figureH * size) / 2, size};
}
void Anatomy::prepare() {
    if (picture.id)
        return;
    picture = LoadRenderTexture(cellW * cells, cellH);
    BeginTextureMode(picture);
    ClearBackground({200, 200, 200, 0});
    auto place = [](int cell) { return Figure{cellW * (cell + .5f), 0, detail}; };
    // The silhouette is outlined as a whole: every border first, then every filling.
    for (const Shape &s : shapes())
        if (!s.cell)
            border(place(0), s, 1.3f, {214, 218, 222, 255});
    for (const Shape &s : shapes())
        if (!s.cell)
            paint(place(0), s, s.color);
    for (const Shape &s : shapes())
        if (s.cell) {
            if (!s.detail)
                border(place(s.cell), s, .75f, s.layer == BoneLayer ? Color{46, 46, 50, 255} : Color{62, 28, 30, 255});
            paint(place(s.cell), s, s.color);
        }
    EndTextureMode();
    GenTextureMipmaps(&picture.texture);
    SetTextureFilter(picture.texture, TEXTURE_FILTER_TRILINEAR);
}
void Anatomy::close() {
    if (picture.id)
        UnloadRenderTexture(picture);
    picture = {};
}
void Anatomy::piece(const Figure &f, int cell, Color tint) const {
    if (picture.id)
        DrawTexturePro(picture.texture, {float(cellW * cell), 0, cellW, -cellH},
                       {f.x - figureW / 2 * f.size, f.y, figureW * f.size, figureH * f.size}, {0, 0}, 0, tint);
}
void Anatomy::silhouette(const Figure &f, Color tint) const { piece(f, 0, tint); }
void Anatomy::insides(const Figure &f, float alpha) const {
    piece(f, 1, Fade(WHITE, alpha));
    piece(f, 2, Fade(WHITE, alpha * .88f)); // The organs show a little through the bones.
}
void markPlace(const Figure &f, Layer layer, int place, Color inner, Color line, float width) {
    auto each = [&](auto action) {
        for (const Shape &s : shapes())
            if (s.layer == layer && s.place == place && !s.detail)
                action(s);
    };
    if (line.a)
        each([&](const Shape &s) { stroke(f, s, s.width * f.size + 2 * width, line); });
    each([&](const Shape &s) {
        if (inner.a)
            paint(f, s, inner);
        else if (s.width) // The middle of a tube stays as it was.
            paint(f, s, s.color);
    });
}
static Vector2 unitsAt(const Figure &f, Vector2 point) { return {(point.x - f.x) / f.size, (point.y - f.y) / f.size - topGap}; }
int layerUnder(const Figure &f, Vector2 point) {
    const Vector2 p = unitsAt(f, point);
    int found = -1;
    for (const Shape &s : shapes())
        if (!s.detail && contains(s, p))
            found = s.layer;
    return found;
}
int placeUnder(const Figure &f, Layer layer, Vector2 point) {
    const Vector2 p = unitsAt(f, point);
    int found = -1; // The last one painted is on top.
    for (const Shape &s : shapes())
        if (s.layer == layer && !s.detail && contains(s, p))
            found = s.place;
    return found;
}
void markRegion(const Figure &f, int region, Color inner, Color line, float width) {
    for (const Shape &s : regionShapes()) {
        if (s.place != region)
            continue;
        if (inner.a)
            paint(f, s, inner);
        const size_t n = s.points.size();
        for (size_t i = 0; line.a && i < n; i++) {
            const Vector2 p = s.points[i], q = s.points[(i + 1) % n];
            bool seam = false;
            for (float y : {ribsY, hipsY, elbowY, kneeY})
                seam |= fabsf(p.y - y) < .01f && fabsf(q.y - y) < .01f;
            if (!seam)
                DrawLineEx(at(f, p), at(f, q), width, line);
        }
    }
}
int regionUnder(const Figure &f, Vector2 point) {
    const Vector2 p = unitsAt(f, point);
    for (const Shape &s : regionShapes())
        if (contains(s, p))
            return s.place;
    return -1;
}
Vector2 regionMiddle(const Figure &f, int region) {
    Vector2 low{1e6f, 1e6f}, high{-1e6f, -1e6f};
    for (const Shape &s : regionShapes())
        if (s.place == region)
            low = {std::min(low.x, s.box.x), std::min(low.y, s.box.y)},
            high = {std::max(high.x, s.box.x + s.box.width), std::max(high.y, s.box.y + s.box.height)};
    return at(f, {(low.x + high.x) / 2, (low.y + high.y) / 2});
}
Color severityColor(float s) {
    constexpr Color low{232, 196, 92, 255}, high{226, 48, 44, 255};
    return s < .5f ? ColorLerp(low, orange, s * 2) : ColorLerp(orange, high, s * 2 - 1);
}
