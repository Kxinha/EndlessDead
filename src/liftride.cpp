// What is seen from inside a lift. The storey goes dark with the doors, only the cabin stays lit, and the storeys it
// passes run over its walls as light. The change of storey happens in that dark, so it is never seen.
#include "room.h"

#include "rlgl.h"
#include <array>
#include <cmath>

namespace {
constexpr float tall = 2.3f; // Height of the cabin (props_shell.cpp).
constexpr float fastest = 2.5f; // Lights in a second. More than this would be a strobe.
}

// How dark the storey is, from 0 to 1. It follows the leaves, both ways.
float Room::liftDark() const {
    if (lifts.inside < 0)
        return 0;
    const Lifts::Lift &l = lifts.all[lifts.inside];
    switch (l.state) {
    case Lifts::Open:
        return 0;
    case Lifts::Opening:
        return 1 - Lifts::smooth((l.clock - Lifts::settle) / Lifts::slide);
    case Lifts::Closing:
        return Lifts::smooth(l.clock / Lifts::slide);
    default:
        return 1;
    }
}

// Metres the camera leaves its place: the cabin seems to pull on starting, to give on braking, and shakes a little.
float Room::liftSway() const {
    if (lifts.inside < 0)
        return 0;
    const Lifts::Lift &l = lifts.all[lifts.inside];
    if (l.state != Lifts::Moving || l.total <= 0)
        return 0;
    const float a = std::min(Lifts::gather, l.total / 2), left = l.total - l.clock;
    auto push = [a](float t) { const float u = std::clamp(t / a, 0.f, 1.f); return 16 * u * u * (1 - u) * (1 - u); };
    const float way = l.to > l.at ? 1.f : -1.f;
    return way * .07f * (push(left) - push(l.clock)) + .004f * l.speed() * sinf(l.clock * 47) * sinf(l.clock * 13);
}

// The light of each storey, sliding over the far walls. Inside BeginMode3D, over everything solid.
void Room::drawLiftLight() const {
    if (lifts.inside < 0)
        return;
    const Lifts::Lift &l = lifts.all[lifts.inside];
    const float speed = l.speed();
    if (speed <= 0)
        return;
    const Fixture &o = world.get(world.stops[world.level][lifts.inside].cabin);
    const float full = std::abs(l.to - l.at) / (l.total - std::min(Lifts::gather, l.total / 2)); // Storeys in a second.
    const float each = std::ceil(full / fastest);
    const float gone = std::fabs(l.height() - l.at) / each;
    const float off = gone - std::floor(gone) - .5f; // From one storey to the next, dark in the middle of both.
    const float middle = tall / 2 + (l.to > l.at ? -1 : 1) * off * (tall + 2.4f), half = .55f;
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    BeginBlendMode(BLEND_ADDITIVE);
    const Box &b = o.box;
    const Color lit = {255, 226, 176, uint8_t(95 * speed)}, none = {255, 226, 176, 0};
    auto strip = [&](Ground from, Ground to) {
        auto part = [&](float y0, Color c0, float y1, Color c1) {
            const float a = std::clamp(y0, .02f, tall), z = std::clamp(y1, .02f, tall);
            if (z <= a)
                return;
            auto at = [&](float y) {
                const float t = (y - y0) / (y1 - y0);
                return uint8_t(c0.a + (c1.a - c0.a) * t);
            };
            rlColor4ub(lit.r, lit.g, lit.b, at(a));
            rlVertex3f(from.x, a, from.z);
            rlVertex3f(to.x, a, to.z);
            rlColor4ub(lit.r, lit.g, lit.b, at(z));
            rlVertex3f(to.x, z, to.z);
            rlVertex3f(from.x, z, from.z);
        };
        part(middle - half, none, middle, lit);
        part(middle, lit, middle + half, none);
    };
    rlBegin(RL_QUADS);
    if ((o.turn & 3) != 2)
        strip({b.x + .05f, b.z + .05f}, {b.right, b.z + .05f});
    if ((o.turn & 3) != 1)
        strip({b.x + .05f, b.z + .05f}, {b.x + .05f, b.front});
    rlEnd();
    EndBlendMode();
    rlEnableDepthMask();
}

// The shaft: everything on the screen but the cabin and its door, painted black. After EndMode3D.
void Room::drawLiftShaft(float w, float h) const {
    const float dark = liftDark();
    if (dark <= 0)
        return;
    const World::Stop &s = world.stops[world.level][lifts.inside];
    Box b = world.get(s.cabin).box;
    const Box &door = world.get(s.door).box;
    b = {std::min(b.x, door.x), std::min(b.z, door.z), std::max(b.right, door.right), std::max(b.front, door.front)};
    // Seen from the corner at +X +Z, a box is always these six corners, in this order.
    const std::array<Vector3, 6> corners = {{{b.right, 0, b.front}, {b.right, 0, b.z}, {b.right, tall, b.z},
                                             {b.x, tall, b.z}, {b.x, tall, b.front}, {b.x, 0, b.front}}};
    std::array<Vector2, 6> edge;
    Vector2 centre{};
    for (size_t i = 0; i < 6; ++i) {
        edge[i] = GetWorldToScreenEx(corners[i], view, int(w), int(h));
        centre.x += edge[i].x / 6, centre.y += edge[i].y / 6;
    }
    const float reach = 4 * (w + h);
    const uint8_t black = uint8_t(std::lround(255 * dark));
    auto away = [&](Vector2 p, float times) {
        return Vector2{centre.x + (p.x - centre.x) * times, centre.y + (p.y - centre.y) * times};
    };
    rlDisableBackfaceCulling();
    rlBegin(RL_QUADS);
    auto ring = [&](Vector2 a, Vector2 z, float in, float out, uint8_t inner, uint8_t outer) {
        const Vector2 p = away(a, in), q = away(z, in), r = away(z, out), t = away(a, out);
        rlColor4ub(0, 0, 0, inner);
        rlVertex2f(p.x, p.y);
        rlVertex2f(q.x, q.y);
        rlColor4ub(0, 0, 0, outer);
        rlVertex2f(r.x, r.y);
        rlVertex2f(t.x, t.y);
    };
    for (size_t i = 0; i < 6; ++i) {
        const Vector2 a = edge[i], z = edge[(i + 1) % 6];
        const float far = reach / std::max(1.f, std::min(hypotf(a.x - centre.x, a.y - centre.y),
                                                         hypotf(z.x - centre.x, z.y - centre.y)));
        ring(a, z, .97f, 1.03f, 0, black);
        ring(a, z, 1.03f, 1.03f + far, black, black);
    }
    rlEnd();
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}
