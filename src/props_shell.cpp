#include "builder.h"

// The parts of a tall building that belong to its structure. Fractions of the piece and metres, as the walls.
namespace shapes3d {
namespace {
constexpr Face concrete{0xa3a49f, Cement}, tread{0xb2b2ac, Cement}, edge{0xd8b43a, Plain}, shaft{0x6c6c68, Cement},
    bar{0x3e4246, Metal}, hand{0x8a6a48, Grain}, brushed{0xb0b4b6, Brushed}, darkMetal{0x44494e, Brushed}, glassy{0xa8c8d8, Gloss};
constexpr float half = flightRise / 2, slab = .16f;

// One storey of a stairwell: the lane that goes up with the landing it reaches, and the one that goes down with its
// own. cut below the floor hides the way up, for a body that is going down (Room::cutHeight).
void well(const Fixture &o, const Masonry &m) {
    constexpr int steps = 8;
    constexpr float run = (1 - wellLanding) / steps;
    const float mid = wellRailCm / 2 / catalog[Well].width;
    if (o.visual & WellDown) {
        // The shaft: the sides that look at the camera.
        m.block(o, -.01f, 0, .004f, wellLanding, -half - .4f, -.005f, shaft, shaft, false);
        m.block(o, 0, -.01f, 1, .004f, -half - .4f, -.005f, shaft, shaft, false);
        m.block(o, .5f - mid, wellLanding, .5f, 1, -half - .4f, -.005f, shaft, shaft, false);
        m.block(o, 0, 0, 1, wellLanding, -half - slab, -half, concrete, tread, false);
        m.block(o, 0, wellLanding - .02f, .5f, wellLanding, -half - slab, -half - .002f, edge, edge, false);
        for (int k = 0; k < steps; k++) {
            const float v1 = 1 - k * run, v0 = v1 - run, top = -half * (k + .5f) / steps;
            m.block(o, .5f, v0, 1, v1, -half - .4f, top, concrete, tread, false);
            m.block(o, .5f, v0, 1, v0 + .01f, top, top + .004f, edge, edge, false);
        }
    }
    if (m.cut <= .02f)
        return;
    if (o.visual & WellUp) {
        for (int k = 0; k < steps; k++) {
            const float v1 = 1 - k * run, v0 = v1 - run, top = std::min(m.cut, half * (k + .5f) / steps);
            m.block(o, 0, v0, .5f, v1, 0, top, concrete, tread, false);
            m.block(o, 0, v1 - .012f, .5f, v1, top - .012f, top + .004f, edge, edge, false);
        }
        m.block(o, 0, 0, 1, wellLanding, half - slab, half, concrete, tread, false);
        // The far half of the landing is where the next flight starts: a guard over the way down.
        if (m.cut >= half) {
            m.block(o, .5f, wellLanding - .012f, 1, wellLanding, half, half + .004f, edge, edge, false);
            for (float u : {0.f, .5f})
                m.block(o, u + .02f, .008f, u + .48f, .02f, half + .86f, half + .91f, hand, hand, false);
        }
    }
}
// The railing between its lanes, and the gates of a lane that leads nowhere.
void wellRail(const Fixture &o, const Masonry &m) {
    const unsigned lanes = o.visual >> 9;
    if (o.visual >> 8 & 1) { // The whole lane is closed: the gate stands at its front.
        const float deep = o.box.front - o.box.z, wide = o.box.right - o.box.x;
        const float z = 1 - .06f / deep;
        for (int i = 0; i <= 8; ++i) {
            const float u = std::clamp(i / 8.f, .02f / wide, 1 - .02f / wide);
            m.block(o, u - .015f / wide, z, u + .015f / wide, 1 - .03f / deep, 0, .95f, bar, bar, false);
        }
        m.block(o, 0, z - .01f / deep, 1, 1 - .02f / deep, .95f, 1.f, hand, hand, false);
        return;
    }
    constexpr int posts = 7;
    const float deep = o.turn & 1 ? o.box.right - o.box.x : o.box.front - o.box.z, thin = .018f / deep;
    auto lane = [&](float u, float rise) { // rise: of the floor at the far end, v = 0.
        for (int i = 0; i <= posts; ++i) {
            const float v = std::clamp(i / float(posts), thin, 1 - thin), foot = rise * (1 - v);
            m.block(o, u - .1f, v - thin, u + .1f, v + thin, foot, foot + .9f, bar, bar, false);
        }
        for (float y : {.45f, .9f})
            m.slope(o, u - .16f, 0, u + .16f, 1, y + rise, y, y + rise + .05f, y + .05f, y > .5f ? hand : bar, y > .5f ? hand : bar);
    };
    if (lanes & WellUp && m.cut > 1.2f)
        lane(.3f, half);
    if (lanes & WellDown)
        lane(.75f, lanes & WellUp ? -half : 0);
}
void ramp(const Fixture &o, const Masonry &m) {
    const bool down = o.piece == Stairs + 1;
    const float rise = down ? -flightRise : flightRise;
    constexpr int parts = 24;
    const float wide = o.turn & 1 ? o.box.front - o.box.z : o.box.right - o.box.x, side = railCm * .01f / wide;
    for (int k = 0; k < parts; ++k) {
        const float v1 = 1 - float(k) / parts, v0 = v1 - 1.f / parts;
        const float y1 = rise * (1 - v1), y0 = rise * (1 - v0), low = down ? std::min(y0, y1) - .1f : 0;
        if (std::max(y0, y1) <= low + 1e-3f)
            continue;
        // Grooves across the way, for the wheels.
        const Face top{k % 2 ? 0x8a8c88u : 0x7e807cu, Cement};
        m.slope(o, side, v0, 1 - side, v1, low, low, y0, y1, concrete, top);
    }
    for (float u : {side, 1 - side - .012f}) // Yellow lines along the sides.
        for (int k = 0; k < parts / 2; ++k) {
            const float v1 = 1 - 2.f * k / parts, v0 = v1 - 2.f / parts, a = rise * (1 - v0), b = rise * (1 - v1);
            m.slope(o, u, v0, u + .012f, v1, a, b, a + .004f, b + .004f, edge, edge);
        }
}
void rampRail3d(const Fixture &o, const Masonry &m) { // A low concrete wall along the way.
    const bool down = (o.visual & 255) == Stairs + 1;
    const float u = o.turn & 1 ? o.box.front - o.box.z : o.box.right - o.box.x;
    const float v = o.turn & 1 ? o.box.right - o.box.x : o.box.front - o.box.z;
    if (v < u) {
        if (down)
            m.block(o, 0, 0, 1, 1, -flightRise, 0, shaft, shaft, false);
        else
            return;
    }
    constexpr int parts = 12;
    if (down)
        m.block(o, -.1f, 0, 1.1f, 1, .85f, .9f, edge, edge, false);
    for (int k = 0; k < parts; ++k) {
        const float v1 = 1 - float(k) / parts, v0 = v1 - 1.f / parts;
        if (down) { // Below the floor only as deep as the way, or its back would show past the edge of the map.
            m.slope(o, 0, v0, 1, v1, -flightRise * (1 - v0), -flightRise * (1 - v1), .85f, .85f, concrete, concrete);
            continue;
        }
        const float y1 = flightRise * (1 - v1), y0 = flightRise * (1 - v0);
        m.slope(o, 0, v0, 1, v1, 0, 0, y0 + .85f, y1 + .85f, concrete, concrete);
    }
}
// A wall of glass: from a low base to a band under the ceiling, with thin metal posts and a rolled blind.
void glazing(const Fixture &o, bool glass, const Masonry &m) {
    const float base = .12f, head = 2.5f, wallTop = ceilingCm * .01f;
    const float wide = o.turn ? o.box.front - o.box.z : o.box.right - o.box.x, post = .05f / std::max(.1f, wide);
    const int bays = std::max(1, int(lroundf(wide / 1.2f)));
    if (glass) {
        m.block(o, 0, .46f, 1, .54f, base, head, glassy, glassy, false);
        return;
    }
    const Face frame = darkMetal;
    m.block(o, 0, 0, 1, 1, 0, base, frame, frame, false);
    if (!m.light.pass.bare)
        m.block(o, 0, 0, 1, 1, head, wallTop, m.xFace.material == Wallpaint && m.zFace.material == Wallpaint ? m.xFace : frame, {cap, Section});
    for (int i = 0; i <= bays; ++i) {
        const float u = std::clamp(i / float(bays), post / 2, 1 - post / 2);
        m.block(o, u - post / 2, .3f, u + post / 2, .7f, base, head, frame, frame, false);
    }
    m.block(o, 0, .36f, 1, .64f, 1.02f, 1.06f, frame, frame, false);
    if (o.visual & bareWindow)
        return;
    // The blind, on the room side: a roll, or a sheet down to the base.
    const bool positive = !(o.visual & (o.turn ? OutdoorX : OutdoorZ)), front = o.turn ? !positive : positive;
    const float v = front ? 1.06f : -.06f;
    // A Venetian blind: slats of 5 cm that lean, or their stack under the box that holds them.
    const Face slat{0xd2cdc0, Enamel}, rim{0xb4afa2, Enamel}, cord{0x8e897c, Cloth};
    const float lean = front ? .022f : -.022f, reach = .022f / (o.turn ? o.box.right - o.box.x : o.box.front - o.box.z);
    const bool down = o.flags & Opaque;
    const int slats = down ? int((head - base - .12f) / .05f) : 7;
    for (int i = 0; i < slats; ++i) {
        const float y = head - .07f - (i + 1) * (down ? .05f : .014f), tilt = down ? lean : 0;
        m.slope(o, post, v - reach, 1 - post, v + reach, y + tilt, y - tilt, y + tilt + .008f, y - tilt + .008f, i % 2 ? rim : slat, slat);
    }
    const float foot = head - .07f - slats * (down ? .05f : .014f) - .035f;
    m.block(o, post, v - reach, 1 - post, v + reach, foot, foot + .02f, rim, rim, false);
    for (int i = 0; i <= bays; ++i) // Tapes.
        for (float side : {-.012f, .012f})
            if (const float u = std::clamp(i / float(bays), .12f / wide, 1 - .12f / wide) + side / wide; side > 0 || down)
                m.block(o, u - .004f / wide, v - reach * 1.3f, u + .004f / wide, v + reach * 1.3f, foot, head - .05f, cord, cord, false);
    m.block(o, post, v - .16f, 1 - post, v + .16f, head - .06f, head + .02f, rim, rim, false);
}
void glassLeaf(const Fixture &o, bool glass, const Masonry &m) {
    const float door = grid::doorCm * .01f, wallTop = ceilingCm * .01f, h = std::min(door, m.cut);
    const float wide = o.turn ? o.box.front - o.box.z : o.box.right - o.box.x;
    const float deep = o.turn ? o.box.right - o.box.x : o.box.front - o.box.z;
    Fixture straight = o;
    straight.turn = o.turn ? 1 : 0;
    // The leaf, closed across the opening or swung a quarter turn around its first edge.
    const bool closed = o.flags & Solid;
    const float t = .05f / wide, reach = wide / deep;
    auto part = [&](float a0, float a1, float y0, float y1, float thin, Face f, float off = 0) { // off: from the middle of the leaf.
        if (closed)
            m.block(straight, a0, .5f + (off - thin / 2) / deep, a1, .5f + (off + thin / 2) / deep, y0, std::min(y1, h), f, f, false);
        else
            m.block(straight, t / 2 + (off - thin / 2) / wide, .5f + a0 * reach, t / 2 + (off + thin / 2) / wide, .5f + a1 * reach, y0, std::min(y1, h), f, f, false);
    };
    if (glass) {
        if (h > .2f)
            part(.08f, .92f, .12f, door - .08f, .012f, glassy);
        return;
    }
    if (!m.light.pass.bare) {
        m.block(o, 0, 0, 1, 1, door, wallTop, {catalog[Wall].color, Wallpaint}, {cap, Section});
        m.block(o, 0, -.05f, 1, 1.05f, door, door + .08f, darkMetal, darkMetal, false);
    }
    if (h < .05f) {
        if (closed)
            m.block(straight, 0, .3f, 1, .7f, 0, .02f, darkMetal, darkMetal, false);
        return;
    }
    part(0, .08f, 0, door, .04f, darkMetal);
    part(.92f, 1, 0, door, .04f, darkMetal);
    part(.08f, .92f, 0, .12f, .04f, darkMetal);
    part(.08f, .92f, door - .08f, door, .04f, darkMetal);
    for (float y : {.72f, 1.42f}) // A long bar on two posts, on both faces.
        part(.845f, .875f, y, y + .03f, .13f, brushed);
    for (float side : {-.075f, .075f})
        part(.84f, .88f, .62f, 1.55f, .03f, brushed, side);
}
void liftDoor(const Fixture &o, const Masonry &m) {
    const float door = grid::doorCm * .01f, wallTop = ceilingCm * .01f, h = std::min(door, m.cut);
    const float wide = o.turn ? o.box.front - o.box.z : o.box.right - o.box.x, side = .05f / wide;
    if (!m.light.pass.bare)
        m.block(o, 0, 0, 1, 1, door + .1f, wallTop, {catalog[Wall].color, Wallpaint}, {cap, Section});
    const Face frame{0x8c9194, Brushed}, groove{0x5a5f62, Brushed};
    m.block(o, 0, -.06f, 1, 1.06f, door, door + .1f, frame, frame, false);
    for (float u : {0.f, 1 - side}) {
        m.block(o, u, -.06f, u + side, 1.06f, 0, door, frame, frame, false);
        m.block(o, u + side * .4f, -.075f, u + side * .6f, 1.075f, 0, door, groove, groove, false);
    }
    m.block(o, side, 0, 1 - side, 1, 0, .012f, brushed, brushed, false); // Threshold.
    const float reach = (.5f - side) * (1 - slideOf(o));
    if (reach > .01f)
        for (int leaf : {0, 1}) {
            const float a = leaf ? 1 - side - reach : side, b = leaf ? 1 - side : side + reach;
            m.block(o, a, .3f, b, .7f, .012f, h, brushed, brushed, false);
            for (float y : {.32f, 1.72f}) // Pressed lines and a kick plate.
                if (y < h)
                    m.block(o, a, .29f, b, .71f, y, y + .012f, groove, groove, false);
            const float seam = leaf ? a : b;
            m.block(o, seam - .006f, .28f, seam + .006f, .72f, .012f, h, darkMetal, darkMetal, false);
        }
    // Signs over it, on both faces: which way it goes.
    m.block(o, .4f, -.1f, .6f, 1.1f, door + .02f, door + .085f, {0x101214}, {0x101214}, false);
    m.block(o, .47f, -.12f, .53f, 1.12f, door + .035f, door + .07f, {0xffa030, Indicator}, {0xffa030, Indicator}, false);
}
void cabin(const Fixture &o, const Masonry &m) {
    // Its front is the door. Panels only on the far sides, seen from the camera: the near ones would hide who rides.
    m.block(o, 0, 0, 1, 1, 0, .012f, darkMetal, {0x4a4e52, Metal}, false);
    m.block(o, .08f, .08f, .92f, .92f, .012f, .016f, {0x6a4a42, Cloth}, {0x6a4a42, Cloth}, false);
    const Box &b = o.box;
    auto panel = [&](Box p, bool alongX) {
        Fixture wall = o;
        wall.box = p;
        wall.turn = 0;
        m.block(wall, 0, 0, 1, 1, .012f, 2.3f, brushed, {cap}, false);
        for (float u : {.32f, .66f})
            alongX ? m.block(wall, u, 0, u + .01f, 1.3f, .1f, 2.2f, darkMetal, darkMetal, false)
                   : m.block(wall, 0, u, 1.3f, u + .01f, .1f, 2.2f, darkMetal, darkMetal, false);
        alongX ? m.block(wall, .08f, 1, .92f, 2.4f, .88f, .93f, bar, bar, false)
               : m.block(wall, 1, .08f, 2.4f, .92f, .88f, .93f, bar, bar, false);
    };
    if ((o.turn & 3) != 2)
        panel({b.x, b.z, b.right, b.z + .03f}, true);
    if ((o.turn & 3) != 1)
        panel({b.x, b.z, b.x + .03f, b.front}, false);
}
} // namespace

bool shellPart(const Fixture &o, bool glass, const Masonry &m) {
    switch (o.piece - 1) {
    case Pane:
        if (!(o.visual & glazedPane))
            return false;
        glazing(o, glass, m);
        return true;
    case Door:
        if (!(o.visual & glassDoor))
            return false;
        glassLeaf(o, glass, m);
        return true;
    case Stairs:
    case Steps:
        if (!(o.visual & rampFlight))
            return false;
        if (!glass)
            ramp(o, m);
        return true;
    case Rail:
        if ((o.visual & 255) == Well + 1)
            wellRail(o, m);
        else if (o.visual >> 8 & rampRail)
            rampRail3d(o, m);
        else
            return false;
        return true;
    case Well:
        well(o, m);
        return true;
    case LiftDoor:
        liftDoor(o, m);
        return true;
    case Cabin:
        cabin(o, m);
        return true;
    }
    return false;
}
} // namespace shapes3d
