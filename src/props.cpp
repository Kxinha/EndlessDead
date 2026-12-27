#include "forms.h"
#include "raylib.h"

using namespace shapes3d;
namespace {
struct Palette {
    Kind kind;
    Variant variants[8];
    int count;
};
constexpr unsigned oak = 0xa98058, light = 0xc9a77a, walnut = 0x6b4a33, cherry = 0x8e5238, pine = 0xc49a62,
                   ebony = 0x3a302a, whitePaint = 0xe4e0d8, greyPaint = 0x8c908e, sagePaint = 0x9aa58c,
                   navyPaint = 0x3e4c62;
// Woods and paints of cabinets, tables and drawers: second is the handle, third the top.
#define CASES {oak, brass}, {walnut, brass}, {light, steel}, {whitePaint, steel}, {ebony, steel}, \
              {greyPaint, steel}, {cherry, brass}, {sagePaint, brass}
const Palette palettes[] = {
    {Table, {{oak, oak}, {walnut, walnut}, {light, whitePaint}, {whitePaint, light}, {ebony, ebony}, {pine, pine},
             {cherry, cherry}}, 7},
    {Dining, {{oak, oak}, {walnut, walnut}, {light, whitePaint}, {whitePaint, light}, {ebony, ebony}, {pine, pine},
              {cherry, cherry}}, 7},
    {Cabinet, {CASES}, 8},
    {Couch, {{0x4a5a6c, 0x56687c, ebony}, {0x6a6e48, 0x787c54, oak}, {0xb8a88a, 0xc8b89a, walnut},
             {0x4a4a4e, 0x58585c, ebony}, {0x6e2e34, 0x7c383e, walnut}, {0x2e6468, 0x387478, oak},
             {0x7a4a2e, 0x86543a, ebony}, {0xa8a8a4, 0xb6b6b2, light}}, 8},
    {Armchair, {{0x7c5d4e, 0x886858, walnut}, {0xc0963a, 0xcca448, ebony}, {0x4a5a6c, 0x56687c, oak},
                {0x6a6e48, 0x787c54, walnut}, {0xa0583a, 0xac6444, ebony}, {0xd0c6b0, 0xdcd2bc, light}}, 6},
    {Coffee, {{walnut, ebony}, {oak, oak}, {light, whitePaint}, {ebony, steel}, {whitePaint, light}}, 5},
    {Shelf, {{oak}, {walnut}, {whitePaint}, {ebony}, {pine}, {greyPaint}}, 6},
    {Fern, {{0xb4643c, 0x4f7a43}, {0xe8e4dc, 0x5a8a4a}, {0x2e2e30, 0x3e6a3a}, {0x5a7896, 0x6a9a52},
            {0xc8b89a, 0x4a7040}}, 5},
    {Bed, {{oak, 0x5a7896, 0xeeeeea}, {walnut, 0xd8d4c8, 0xeeeeea}, {0x8a8a8e, 0x8a4a4a, 0xe8e4dc},
           {whitePaint, 0x6a8a6a, 0xf0eee8}, {ebony, 0xc8b89a, 0xeeeeea}, {0x4a5a6c, 0xe0d6c0, 0xf4f2ec},
           {pine, 0xd8c070, 0xeeeeea}, {cherry, 0x9a9a9c, 0xeeeeea}}, 8},
    {Single, {{pine, 0x8a4a4a, 0xeeeeea}, {whitePaint, 0x5a7896, 0xeeeeea}, {oak, 0x6a8a6a, 0xeeeeea},
              {0x5a7896, 0xd8c070, 0xeeeeea}, {walnut, 0xc89a92, 0xf0eee8}, {greyPaint, 0x4a5a6c, 0xeeeeea}}, 6},
    {Wardrobe, {CASES}, 8},
    {Nightstand, {{oak, brass, 0xe8dcb8}, {walnut, brass, 0xf0eadc}, {whitePaint, steel, 0xd8c8a8},
                  {ebony, steel, 0xe8dcb8}, {light, brass, 0xc0963a}, {cherry, brass, 0xf0eadc}}, 6},
    {Desk, {CASES}, 8},
    {Chair, {{oak, oak}, {walnut, 0x6e2e34}, {ebony, 0x4a4a4e}, {whitePaint, light}, {pine, 0x5a7896},
             {0x9a3a30, 0x9a3a30}}, 6},
    // Kitchen and bathroom cabinets: fronts, handle, worktop.
    {Sink, {{0xe8e6e0, steel, 0xd8d6d0}, {0x5a6a5a, brass, 0x2c2c2e}, {oak, steel, 0xd8d6d0}, {0x3e4c62, brass, 0xe4e2dc},
            {0x8c908e, steel, 0xa07850}, {walnut, steel, 0x2c2c2e}, {0xd8d0c0, brass, 0x8a8a86}}, 7},
    {Counter, {{0xe8e6e0, steel, 0xd8d6d0}, {0x5a6a5a, brass, 0x2c2c2e}, {oak, steel, 0xd8d6d0}, {0x3e4c62, brass, 0xe4e2dc},
               {0x8c908e, steel, 0xa07850}, {walnut, steel, 0x2c2c2e}, {0xd8d0c0, brass, 0x8a8a86}}, 7},
    {Island, {{0xe8e6e0, steel, 0xd8d6d0}, {0x5a6a5a, brass, 0x2c2c2e}, {oak, steel, 0xd8d6d0}, {0x3e4c62, brass, 0xe4e2dc},
              {0x8c908e, steel, 0xa07850}, {walnut, steel, 0x2c2c2e}, {0xd8d0c0, brass, 0x8a8a86}}, 7},
    {Tub, {{0xfafaf8}}, 1},
    {Toilet, {{0xfafaf8, 0xf3f4f3}}, 1},
    {Basin, {{oak, steel}, {whitePaint, steel}, {walnut, brass}, {0x3e4c62, brass}, {greyPaint, steel}}, 5},
    {Bench, {{oak, 0x5a5e60}, {pine, 0x3a4a5a}, {0x9a7a52, 0x6a2e2a}}, 3},
    {Rack, {{0x6a7072}, {0x2e3032}, {0x3a5a7a}, {0xa8aca8}}, 4},
    {Crate, {{0x9a7a52}, {0xb89a68}, {0x7a6040}}, 3},
    {Hedge, {{0x3f6a36}, {0x4a7a3a}, {0x35602e}}, 3},
    {Flowers, {{0x6a4a34, 0x5f7f45, 0xc84a4a}, {0x6a4a34, 0x5a7a40, 0xd8c070}, {0x8a8a86, 0x5f7f45, 0xb87ab8},
               {0x6a4a34, 0x4f7040, 0xe8e8e0}, {0xa86d52, 0x5f7f45, 0xe08a4a}}, 5},
    {FloorLamp, {{0x2e2c2a, 0xe8dcb8}, {brass, 0xf0eadc}, {0xe0e0dc, 0xd8c8a8}, {0x2e2c2a, 0x3a3836},
                 {0x8a8f8c, 0xc0963a}}, 5},
    {Console, {CASES}, 8},
    {Stool, {{oak, 0x2e2c2a}, {0x2e2c2a, 0x8a8f8c}, {0x9a3a30, steel}, {whitePaint, light}}, 4},
    {SideTable, {{walnut, walnut}, {oak, oak}, {whitePaint, light}, {ebony, brass}, {light, light}}, 5},
    {Laundry, {{0xb8a078}, {0xa8a8a4}, {0xe8e4dc}, {0x5a7896}}, 4},
    {Dresser, {CASES}, 8},
    {ToolChest, {{0xa83a32, steel}, {0x2e4a7a, steel}, {0x2e3032, steel}}, 3},
};
#undef CASES
const Palette *paletteOf(int kind) {
    switch (kind) {
    case Wardrobe4: case Wardrobe6: kind = Wardrobe; break;
    case Couch2: case Couch4: kind = Couch; break;
    case UpperSink: kind = Sink; break;
    case CounterCorner: case UpperCorner: case UpperCounter: kind = Counter; break;
    case DoubleBasin: case BathCounter: case UpperBasin: kind = Basin; break;
    case Shelves: kind = Shelf; break;
    case OvalCoffee: kind = Coffee; break;
    case SquareSide: kind = SideTable; break;
    }
    for (const Palette &p : palettes)
        if (p.kind == kind)
            return &p;
    return nullptr;
}
// One function draws every kind of furniture. Real measures in centimetres, see the catalog in build.h.
void model(Builder &b, int kind) {
    if (kind == Column)
        b.box(0, 0, b.W, b.D, 0, catalog[Column].height, 0x6b7577, Cement);
    else if (!homeModel(b, kind) && !kitchenModel(b, kind) && !cityModel(b, kind) && !decorModel(b, kind)) {
        // Anything without a model: a block of its colour with a darker top.
        const unsigned c = catalog[kind].color, top = ((c >> 1) & 0x7f7f7f) + ((c >> 2) & 0x3f3f3f) + 0x101010;
        b.box(0, 0, b.W, b.D, 0, catalog[kind].height, c, Plain, top);
    }
}
} // namespace

int eyeSide(const Fixture &o, Pass pass) {
    const int kind = o.piece - 1;
    const bool lit = o.flags & Opaque || isWall(o.piece) || kind == Jamb || kind == Door || kind == Pane || kind == Arch || kind == LiftDoor || kind == Column;
    return lit ? sideOf(o, pass.eyeX, pass.eyeZ) : 0; // Low pieces look at the floor under them.
}
float modelHeightOf(const Fixture &o, float height) {
    // Measured once per kind: lamps on nightstands, pipes on boilers and mirrors rise above the catalog.
    static const auto tops = [] {
        std::array<float, KindCount> result{};
        for (int kind = Steps + 1; kind < Rail; ++kind) {
            Fixture probe = makePiece(Kind(kind), 0, 0);
            const Piece &p = catalog[kind];
            Builder b{probe, {&probe, false, {}}, {}, float(p.width), float(p.depth),
                      float(p.width), float(p.depth), 1e6f, true};
            model(b, kind);
            result[kind] = std::max(1.f, b.top / p.height);
        }
        return result;
    }();
    int kind = o.piece - 1;
    return kind > Steps && kind < Rail ? height * tops[kind] : height;
}

// Present the controls towards the isometric camera even on a lowered wall.
void drawSwitch(Ground center, bool turned, bool on, Pass pass) {
    float x = turned ? .025f : .07f, z = turned ? .07f : .025f;
    Fixture plate{{center.x - x, center.z - z, center.x + x, center.z + z}, 1.25f, 0};
    plate.turn = turned ? 3 : 0;
    Builder b{plate, {&plate, false, pass, &center}, {}, 14, 5, 14, 5, 125};
    // Porcelain-coloured rim, inset bezel and a two-position ivory rocker.
    b.box(0, 0, 14, 1.5f, 105, 124, 0xa39e92);
    b.box(.4f, 1.5f, 13.6f, 2, 105.4f, 123.6f, 0xf8f3e5);
    b.box(2, 2, 12, 2.4f, 108, 121, 0x3e3932);
    b.box(2.6f, 2.4f, 11.4f, 3, 108.6f, 120.4f, 0xd4cfc1);
    b.box(2.6f, 3, 11.4f, 4, on ? 108.6f : 114.5f, on ? 114.5f : 120.4f, 0xfff9e9);
    b.box(4, 2, 10, 2.3f, 121.5f, 123, 0x514438);
    b.box(4.5f, 2.3f, 9.5f, 2.6f, 121.75f, 122.75f, on ? 0xb35620 : 0xff7b13, Indicator);
}
void drawBlock(Box b, float y0, float y1, unsigned color, Pass pass, bool solid) {
    Fixture o{b, y1, Opaque};
    Ground ring[4] = {{b.x, b.z}, {b.right, b.z}, {b.right, b.front}, {b.x, b.front}};
    float lo[4] = {y0, y0, y0, y0}, hi[4] = {y1, y1, y1, y1};
    prism(ring, 4, lo, hi, {color}, {color}, {&o, solid, pass});
}
void drawFixture(const Fixture &o, float cut, bool glass, Pass pass) {
    if (!o.piece)
        return;
    const int kind = o.piece - 1;
    const Piece &p = catalog[kind];
    const float wallTop = ceilingCm * .01f;
    // Walls and the frames of their openings: brick outside a facade, the paint of the room inside.
    const int wall = (o.visual & 3) ? (o.visual & 3) - 1 : kind;
    const bool masonry = isMasonry(o.piece);
    const Face trim{pass.timber.trim, Grain};
    const Face plaster{catalog[Wall].color, Wallpaint};
    const Paint &outside = claddings[pass.cladding];
    const Face brick{outside.color, outside.material};
    // The narrow end of an indoor wall only shows where the cutaway sliced it.
    const Face end{cap, Section};
    const Face xFace = wall == Facade && o.visual & OutdoorX ? brick : o.turn ? plaster : end;
    const Face zFace = wall == Facade && o.visual & OutdoorZ ? brick : o.turn ? end : plaster;
    if (kind > Steps && kind < Rail && (o.visual >> 8))
        pass.timber = houseTimber((o.visual >> 8) - 1);
    const Light light{&o, bool(o.flags & Opaque) || masonry || kind == Column, pass};
    const Masonry build{cut, light, xFace, zFace};
    if (shellPart(o, glass, build))
        return;
    auto block = [&](const Fixture &f, float u0, float v0, float u1, float v1, float y0, float y1, Face side, Face top,
                     bool walls = true) { build.block(f, u0, v0, u1, v1, y0, y1, side, top, walls); };
    // The skirting continues below the sill on the visible indoor face.
    if (!glass && (isWall(o.piece) || kind == Pane) && !(o.visual & (o.turn ? OutdoorX : OutdoorZ))) {
        float v = o.turn ? -.09f : 1.f;
        block(o, 0, v, 1, v + .09f, 0, .09f, trim, trim, false);
    }
    if (kind == Pane) { // Sill, frame, glass and lintel, as thick as the wall.
        const float sill = grid::sillCm * .01f, head = grid::windowTopCm * .01f;
        const float wide = o.turn ? o.box.front - o.box.z : o.box.right - o.box.x, post = .05f / std::max(.1f, wide);
        if (glass) {
            block(o, 0, .46f, 1, .54f, sill, head, {0xa8c8d8}, {0xa8c8d8}, false);
            return;
        }
        if (!pass.bare)
            block(o, 0, 0, 1, 1, 0, sill - .045f, plaster, {cap, Section});
        const Face stone{pass.stone, Stone};
        // The ledge projects 4 cm into the room, behind the folds.
        float thickness = o.turn ? o.box.right - o.box.x : o.box.front - o.box.z;
        float lip = .04f / thickness;
        // Omit the overhang when closed so it cannot peek around the fabric at oblique angles.
        float edge = o.flags & Opaque ? 0.f : .02f / wide;
        float extension = o.flags & Opaque ? 0.f : lip;
        block(o, -edge, -extension, 1 + edge, 1 + extension, sill - .045f, sill, stone, stone, false);
        if (!pass.bare)
            block(o, 0, 0, 1, 1, head, wallTop, plaster, {cap, Section});
        const Face frame = trim;
        block(o, 0, .36f, post, .64f, sill, head, frame, frame, false);
        block(o, 1 - post, .36f, 1, .64f, sill, head, frame, frame, false);
        block(o, 0, .36f, 1, .64f, sill, sill + .05f, frame, frame, false);
        block(o, 0, .36f, 1, .64f, head - .05f, head, frame, frame, false);
        if (o.visual & sashWindow) {
            float middle = (sill + head) * .5f;
            block(o, post, .27f, 1 - post, .73f, middle - .045f, middle + .045f, frame, frame, false);
            for (float u : {post, 1 - 1.5f * post})
                block(o, u, .29f, u + post * .5f, .71f, sill + .05f, middle, frame, frame, false);
            block(o, .5f - post, .2f, .5f + post, .8f, middle, middle + .035f, {brass, Metal}, {brass, Metal}, false);
        } else if (o.visual & barredWindow) {
            const int bars = std::max(2, int(lroundf(wide / .13f)));
            for (int i = 1; i < bars; ++i)
                block(o, float(i) / bars - .011f / wide, .1f, float(i) / bars + .011f / wide, .2f, sill, head, {0x4a4e52, Metal}, {0x4a4e52, Metal}, false);
        } else if (wide > 1.f)
            block(o, .5f - post / 2, .4f, .5f + post / 2, .6f, sill, head, frame, frame, false);
        if (o.visual & (bareWindow | barredWindow))
            return;
        // Place the rail and the two fabric panels on the room side of the glass.
        bool positive = !(o.visual & (o.turn ? OutdoorX : OutdoorZ));
        bool front = o.turn ? !positive : positive;
        float v = front ? 1.14f + lip : -.14f - lip;
        float overhang = std::min(.15f, .08f / wide);
        block(o, -overhang, v - .08f, 1 + overhang, v + .08f, head + .07f, head + .10f, trim, trim, false);
        if (cut > sill - .15f)
            curtains(o, light, cut, wide, overhang, v, sill - .15f, head + .07f);
        return;
    }
    if (glass && kind == Shower && cut > .12f) {
        Face pane{0xa8c8d8};
        for (float t : {.025f, .97f}) {
            block(o, t, .04f, t + .005f, .96f, .12f, 2.07f, pane, pane, false);
            block(o, .04f, t, .96f, t + .005f, .12f, 2.07f, pane, pane, false);
        }
    }
    if (glass)
        return;
    if (kind == Door) {
        // The lintel stays. Open, the leaf swings a quarter turn around its first edge. Cut down while closed,
        // a threshold keeps the doorway from reading as open floor.
        Fixture straight = o;
        straight.turn = o.turn ? 1 : 0;
        float wide = o.turn ? o.box.front - o.box.z : o.box.right - o.box.x;
        float deep = o.turn ? o.box.right - o.box.x : o.box.front - o.box.z;
        const Face wood{pass.timber.body, Grain}, knob{brass, Metal};
        if (!pass.bare) { // See-through, only the leaf: the trim would float without its wall.
            block(o, 0, -.12f, 1, 1.12f, grid::doorCm * .01f, grid::doorCm * .01f + .1f, trim, trim, false);
            block(o, 0, 0, 1, 1, grid::doorCm * .01f, wallTop, plaster, {cap, Section});
        }
        const float h = std::min(grid::doorCm * .01f, cut);
        if (o.flags & Solid) {
            if (h < .05f) {
                block(straight, 0, 0, 1, 1, 0, .02f, wood, wood, false);
                return;
            }
            block(straight, 0, .15f, 1, .85f, 0, h, wood, wood, false);
            // Raised panels and a handle on both faces.
            for (float v : {.11f, .85f})
                for (float y : {.12f, 1.12f})
                    if (y + .85f < h)
                        block(straight, .14f, v, .86f, v + .04f, y, y + .85f, wood, wood, false);
            if (1.08f < h)
                block(straight, .82f, .06f, .88f, .94f, 1.0f, 1.06f, knob, knob, false);
        } else {
            float t = .04f / wide, reach = wide / deep;
            block(straight, 0, .5f, t, .5f + reach, 0, h, wood, wood, false);
        }
        return;
    }
    // Stairs: the flight between the railings. Each tread is as high as the body is in its middle
    // (Simulation::climb), so the feet stay on them.
    const float wide = o.turn & 1 ? o.box.front - o.box.z : o.box.right - o.box.x;
    const float side = railCm * .01f / std::max(wide, .01f);
    constexpr int treadCount = 16;
    const Face tread{pass.timber.body, Grain}, riser = trim, nosing{shade(pass.timber.body, 1.12f), Grain};
    if (kind == Stairs) {
        // Going down into the floor from the entry. The floor writes depth and has a hole here, so only the
        // opening shows the treads (Room::frame).
        for (int k = 0; k < treadCount; k++) {
            float v1 = 1 - float(k) / treadCount, v0 = v1 - 1.f / treadCount;
            float top = -flightRise * (k + .5f) / treadCount;
            block(o, side, v0, 1 - side, v1, -flightRise, top, riser, tread, false);
            block(o, side, v0, 1 - side, v0 + .012f, top, top + .006f, nosing, nosing, false);
        }
        return;
    }
    if (kind == Steps) { // The same flight seen from the basement, going up towards the back.
        for (int k = 0; k < treadCount; k++) {
            // Cut above the climbing body (Room::cutHeight), the treads ahead read as a landing.
            float v1 = 1 - float(k) / treadCount, v0 = v1 - 1.f / treadCount;
            float top = std::min(cut, flightRise * (k + .5f) / treadCount);
            // Over a stacked basement flight the treads float, so the way down under them stays open.
            float bottom = stacked(o) ? std::max(0.f, flightRise * (k + .5f) / treadCount - .25f) : 0.f;
            if (top <= bottom)
                continue;
            block(o, 0, v0, 1, v1, bottom, top, riser, tread, false);
            block(o, side, v1 - .012f, 1 - side, v1, top - .02f, top + .006f, nosing, nosing, false);
        }
        return;
    }
    if (kind == Rail) {
        // Railings of a flight: visual is the flight piece. Around the opening upstairs they stand on the floor
        // above the walls of the stairwell. Along the basement flight they follow the treads.
        const bool down = (o.visual & 255) == Stairs + 1;
        const float u = o.turn & 1 ? o.box.front - o.box.z : o.box.right - o.box.x;
        const float v = o.turn & 1 ? o.box.right - o.box.x : o.box.front - o.box.z;
        const bool along = v > u; // Side railings run along the flight, the back one across it.
        const Face post = trim, hand{pass.timber.body, Grain}, shaft{0x5e5850, Plaster};
        if (down)
            block(o, 0, 0, 1, 1, -flightRise, 0, shaft, shaft, false);
        if (down && o.visual >> 8 & 1)
            return; // Under a stacked flight going up: its own railings stand above (stackFlights).
        if (!along) {
            if (!down)
                return; // The top of the basement flight meets the floor above.
            int n = std::max(2, int(lroundf(u / .25f)));
            for (int i = 0; i <= n; i++) {
                float a = std::clamp(i / float(n), .03f / u, 1 - .03f / u);
                block(o, a - .02f / u, .3f, a + .02f / u, .7f, 0, .9f, post, post, false);
            }
            block(o, 0, .2f, 1, .8f, .9f, .96f, hand, hand, false);
            return;
        }
        if (down) {
            int n = std::max(2, int(lroundf(v / .3f)));
            for (int i = 0; i <= n; i++) {
                float a = std::clamp(i / float(n), .03f / v, 1 - .03f / v);
                block(o, .3f, a - .02f / v, .7f, a + .02f / v, 0, .9f, post, post, false);
            }
            block(o, .2f, 0, .8f, 1, .9f, .96f, hand, hand, false);
            return;
        }
        for (int k = 0; k < treadCount; k += 3) { // Fractions of the railing match those of its flight.
            float v1 = 1 - float(k) / treadCount, v0 = v1 - 1.f / treadCount;
            float top = flightRise * (k + .5f) / treadCount;
            block(o, .3f, (v0 + v1) / 2 - .02f / v, .7f, (v0 + v1) / 2 + .02f / v, top, top + .9f, post, post, false);
        }
        // One sloped handrail, 90 cm above the line of the treads.
        Ground ring[4] = {toGround(o, .2f, 0), toGround(o, .8f, 0), toGround(o, .8f, 1), toGround(o, .2f, 1)};
        float lo[4], hi[4];
        for (int i = 0; i < 4; i++) {
            float along = i < 2 ? 0.f : 1.f; // v of the corner: the back is the top of the flight.
            lo[i] = std::min(cut, flightRise * (1 - along) + .86f);
            hi[i] = std::min(cut, lo[i] + .06f);
        }
        order(ring, lo, hi, 4);
        prism(ring, 4, lo, hi, hand, hand, light);
        return;
    }
    if (kind == Arch) { // The lintel of an opening without a leaf, trimmed like the one of a door.
        const float head = grid::doorCm * .01f;
        if (cut <= head || pass.bare)
            return;
        block(o, 0, -.12f, 1, 1.12f, head, head + .1f, trim, trim, false);
        block(o, 0, 0, 1, 1, head + .1f, wallTop, plaster, {cap, Section});
        return;
    }
    if (kind == Jamb) {
        block(o, 0, 0, 1, 1, 2.2f, wallTop, plaster, {cap, Section});
        block(o, 0, -.12f, 1, 1.12f, 0, 2.2f, trim, trim, false);
        return;
    }
    if (isWall(o.piece)) {
        block(o, 0, 0, 1, 1, 0, p.height * .01f, plaster, {cap, Section});
        return;
    }
    const Palette *palette = paletteOf(kind);
    Variant colors{p.color};
    if (applianceFinish(kind))
        colors = {applianceColors[(o.visual & 255) % 5], steel};
    else if (palette)
        colors = palette->variants[(o.visual & 255) % palette->count];
    else if (kind > Helipad)
        colors = decorColors(kind, o.visual & 255);
    else if (kind >= Workstation)
        colors = cityColors(kind, o.visual & 255);
    float realW = (o.turned() ? 2 * o.halfW : o.turn & 1 ? o.box.front - o.box.z : o.box.right - o.box.x) * 100;
    float realD = (o.turned() ? 2 * o.halfD : o.turn & 1 ? o.box.right - o.box.x : o.box.front - o.box.z) * 100;
    Builder b{o, light, colors, float(p.width), float(p.depth), realW, realD, cut * 100};
    // Both faces of an L meet other modules. Sample the open aisle diagonally past their fronts.
    Ground aisle{};
    if (kind == UpperCorner || kind == CounterCorner) {
        aisle = cornerAisle(o);
        b.light.fixed = &aisle;
    }
    if (hangsOnWall(o.piece) || p.above) { // Lit by the open floor in front, not by the strip against the wall.
        aisle = toGround(o, .5f, 1 + (p.above == 90 ? 30.f : 15.f) / p.depth);
        b.light.fixed = &aisle;
    }
    b.seed = hash(unsigned(lroundf(o.box.x * 100)) * 73856093u ^ unsigned(lroundf(o.box.z * 100)) * 19349663u ^ kind);
    model(b, kind);
}
