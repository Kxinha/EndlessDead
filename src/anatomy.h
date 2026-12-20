#pragma once
#include "health.h"
#include "regions.h"
#include "raylib.h"

// The human figure of the health screens: silhouette, skeleton and organs, seen from the front, so the
// left side of the character is on the right. Shapes are in src/shapes.cpp. It is drawn once to a
// texture; only what is wounded or pointed at is drawn again, on top.
constexpr float figureW = 226, figureH = 456; // In figure units, 446 from head to toe.

struct Figure { // Where one figure is on the screen.
    float x, y, size; // Middle of the top, and units of the canvas per figure unit.
    static Figure inside(Rectangle area); // As large as it fits.
};
struct Anatomy {
    void prepare(); // Takes the picture the first time. Call outside BeginMode2D.
    void close();
    void silhouette(const Figure &f, Color tint) const;
    void insides(const Figure &f, float alpha) const;

  private:
    RenderTexture2D picture{};
    void piece(const Figure &f, int cell, Color tint) const;
};
// Fills and outlines one place. A colour with alpha zero skips that step.
void markPlace(const Figure &f, Layer layer, int place, Color inner, Color line, float width);
int placeUnder(const Figure &f, Layer layer, Vector2 at); // -1 when none.
int layerUnder(const Figure &f, Vector2 at); // Of what is in front there, or -1.
// The same for the regions of src/regions.h. The line goes over the filling.
void markRegion(const Figure &f, int region, Color inner, Color line, float width);
int regionUnder(const Figure &f, Vector2 at); // -1 when none.
Vector2 regionMiddle(const Figure &f, int region);
Color severityColor(float severity);
