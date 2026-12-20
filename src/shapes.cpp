#include "shapes.h"
#include "regions.h"
#include <algorithm>
#include <cmath>

// Measures: 446 units from head to toe, X from the middle of the body, Y from the top of the head. Joints follow
// average proportions of height (Drillis and Contini) and organs their levels on the spine. See the README.
namespace {
using Line = std::vector<Vector2>;
constexpr Color skin{58, 62, 68, 255}, ivory{232, 230, 220, 255}, shade{168, 167, 160, 255}, hollow{38, 38, 42, 255};

// Smooth curve through the points.
Line curve(const Line &p, bool closed) {
    const int n = int(p.size()), parts = closed ? n : n - 1;
    auto at = [&](int i) { return p[closed ? (i + n) % n : std::clamp(i, 0, n - 1)]; };
    Line out;
    for (int i = 0; i < parts; i++) {
        Vector2 a = at(i - 1), b = at(i), c = at(i + 1), d = at(i + 2);
        for (int k = 0; k < 5; k++) {
            float t = k / 5.f, u = t * t, v = u * t;
            auto mix = [&](float q, float r, float s, float w) {
                return .5f * (2 * r + (s - q) * t + (2 * q - 5 * r + 4 * s - w) * u + (3 * r - q - 3 * s + w) * v);
            };
            out.push_back({mix(a.x, b.x, c.x, d.x), mix(a.y, b.y, c.y, d.y)});
        }
    }
    if (!closed)
        out.push_back(p.back());
    return out;
}
float cross(Vector2 a, Vector2 b, Vector2 c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); }
// Cuts one corner at a time. The outline must turn counter-clockwise on the screen, as Raylib asks.
std::vector<uint16_t> triangulate(const Line &p) {
    std::vector<uint16_t> left, out;
    for (size_t i = 0; i < p.size(); i++)
        left.push_back(uint16_t(i));
    while (left.size() > 2) {
        const size_t n = left.size();
        size_t cut = n;
        for (size_t i = 0; i < n && cut == n; i++) {
            uint16_t a = left[(i + n - 1) % n], b = left[i], c = left[(i + 1) % n];
            if (cross(p[a], p[b], p[c]) >= 0)
                continue;
            bool clean = true;
            for (uint16_t k : left)
                clean = clean && (k == a || k == b || k == c || cross(p[a], p[b], p[k]) >= 0 || cross(p[b], p[c], p[k]) >= 0 ||
                                  cross(p[c], p[a], p[k]) >= 0);
            if (clean)
                cut = i;
        }
        if (cut == n) // Only points in a straight line remain.
            break;
        for (size_t i : {cut + n - 1, cut, cut + 1})
            out.push_back(left[i % n]);
        left.erase(left.begin() + long(cut));
    }
    return out;
}
struct Builder {
    std::vector<Shape> all;
    Layer layer = SkinLayer;
    uint8_t cell = 0;

    void add(int place, Line p, Color color, float width = 0, bool detail = false) {
        addExact(place, curve(p, !width), color, width, detail);
    }
    void addExact(int place, Line p, Color color, float width, bool detail) {
        Shape s{layer, uint8_t(place), cell, detail, width, color, {}, {}, {}};
        if (!width) {
            float area = 0;
            for (size_t i = 0; i < p.size(); i++)
                area += cross({0, 0}, p[i], p[(i + 1) % p.size()]);
            if (area > 0)
                std::reverse(p.begin(), p.end());
            s.triangles = triangulate(p);
        }
        Vector2 low = p[0], high = p[0];
        for (Vector2 v : p)
            low = {std::min(low.x, v.x), std::min(low.y, v.y)}, high = {std::max(high.x, v.x), std::max(high.y, v.y)};
        s.box = {low.x - width, low.y - width, high.x - low.x + 2 * width, high.y - low.y + 2 * width};
        s.points = std::move(p);
        all.push_back(std::move(s));
    }
    // Drawn on the left side of the character. The right one is its mirror and comes first in the names.
    void pair(int place, const Line &p, Color color, float width = 0, bool detail = false, bool single = false) {
        Line other = p;
        for (Vector2 &v : other)
            v.x = -v.x;
        add(place, other, color, width, detail);
        add(place + !single, p, color, width, detail);
    }
    // Half of something symmetric, from top to bottom, both ends in the middle.
    void half(int place, Line p, Color color, bool detail = false) {
        for (int i = int(p.size()) - 1; i >= 0; i--)
            if (p[i].x > 0)
                p.push_back({-p[i].x, p[i].y});
        add(place, p, color, 0, detail);
    }
    // Three small bones in a row: fingers and toes.
    void ray(int place, Vector2 a, Vector2 b, float width) {
        constexpr float cuts[][2] = {{0, .44f}, {.54f, .75f}, {.85f, 1}};
        for (auto &c : cuts)
            pair(place, {{a.x + (b.x - a.x) * c[0], a.y + (b.y - a.y) * c[0]}, {a.x + (b.x - a.x) * c[1], a.y + (b.y - a.y) * c[1]}}, ivory, width);
    }
    void spine(int place, int count, float top, float bottom, float wide, float tall) {
        for (int i = 0; i < count; i++) {
            float y = top + (bottom - top) * i / (count - 1);
            add(place, {{-wide, y}, {wide, y}}, shade, tall);
        }
    }
};
void body(Builder &b) {
    b.half(part::Neck, {{0, 48}, {11, 48}, {11, 62}, {15, 71}, {27, 76}, {0, 84}}, skin);
    b.half(part::Head, {{0, 0}, {12, 2}, {20, 10}, {22, 24}, {25, 27}, {24.5f, 34}, {21, 38}, {17, 48}, {9, 56}, {0, 58.5f}}, skin);
    b.pair(part::UpperArm, {{42, 79}, {53, 82}, {60, 92}, {65, 112}, {71, 136}, {76.5f, 156}, {77.5f, 168}, {62.5f, 171}, {57, 158}, {52, 138}, {46, 112}, {41, 98}}, skin);
    b.pair(part::Hand, {{81, 228}, {92, 225}, {99, 231}, {108, 242}, {111, 251}, {107, 254}, {101, 248}, {104, 262}, {103, 273}, {97, 279}, {89, 276}, {84, 264}, {80, 246}}, skin);
    b.pair(part::Forearm, {{62, 166}, {77.5f, 163}, {84, 178}, {88, 196}, {90, 214}, {92.5f, 229}, {81, 232}, {76, 216}, {69, 198}, {63, 180}}, skin);
    b.pair(part::Foot, {{18.5f, 415}, {30.5f, 415}, {34, 426}, {41, 436}, {42, 443}, {34, 446}, {24, 446}, {18, 441}, {16.5f, 428}}, skin);
    b.pair(part::Thigh, {{40, 204}, {44, 220}, {43, 244}, {39, 272}, {35.5f, 298}, {35, 315}, {12, 317}, {11, 298}, {6, 268}, {2.5f, 244}, {1.5f, 230}, {20, 214}}, skin);
    b.pair(part::Shin, {{11.5f, 312}, {35, 311}, {37.5f, 330}, {37, 350}, {33, 376}, {30, 400}, {30.5f, 420}, {18.5f, 420}, {18, 398}, {13, 372}, {9.5f, 346}, {10.5f, 326}}, skin);
    b.half(part::Hips, {{0, 174}, {36, 173}, {41, 190}, {43, 206}, {34, 220}, {16, 228}, {3, 233}, {0, 233}}, skin);
    b.half(part::Belly, {{0, 128}, {38.5f, 128}, {35, 148}, {34, 162}, {37, 179}, {0, 182}}, skin);
    b.half(part::Chest, {{0, 74}, {14, 71}, {30, 76}, {43, 79}, {48, 90}, {45, 106}, {40, 122}, {38, 134}, {0, 136}}, skin);
}
// Where each rib leaves the spine, turns at the side and ends, from the first to the twelfth.
void ribs(Builder &b, bool front) {
    constexpr float wide[] = {15, 22, 27, 30.5f, 33, 34.5f, 35.5f, 36, 35.5f, 34, 30, 21},
                    drop[] = {3, 6, 9, 12, 14, 16, 18, 20, 21, 21, 15, 8},
                    sag[] = {2, 3, 4, 5, 6, 7.5f, 9}, join[] = {87, 92, 98, 104, 109.5f, 115, 120};
    constexpr Vector2 low[][2] = {{{25, 146}, {10, 130}}, {{28, 152.5f}, {17, 140}}, {{29, 157}, {23, 149}}};
    for (int i = 0; i < 12; i++) {
        const float top = 77 + 5.7f * i, side = top + drop[i], w = wide[i];
        const int place = bone::Rib + 2 * i;
        if (!front)
            b.pair(place, {{5, top}, {w * .6f, top - .5f}, {w, side}}, shade, 2);
        else if (i < 7)
            b.pair(place, {{w, side}, {w * .74f, side + sag[i]}, {5, join[i]}}, ivory, 2.7f);
        else if (i < 10)
            b.pair(place, {{w, side}, low[i - 7][0], low[i - 7][1]}, ivory, 2.7f);
        else
            b.pair(place, {{w, side}, {w - 2.5f, side + 3}}, ivory, 2.7f);
    }
}
void behind(Builder &b) {
    b.layer = BoneLayer;
    b.pair(bone::Scapula, {{43, 84}, {47, 92}, {37, 104}, {28, 125}, {22, 120}, {20, 96}, {25, 86}}, shade);
    ribs(b, false);
    b.spine(bone::Cervical, 7, 49, 72, 4, 2.4f);
    b.spine(bone::Thoracic, 12, 77, 140, 4.5f, 4.2f);
    b.spine(bone::Lumbar, 5, 146.5f, 175, 6.5f, 5.4f);
    b.pair(bone::Pelvis, {{7, 182}, {14, 175}, {26, 171}, {35, 175}, {37, 183}, {32, 194}, {32, 204}, {29, 212}, {24, 221}, {18, 225}, {13, 220}, {8, 216}, {1, 218}, {1, 210}, {9, 207}, {16, 202}, {13, 194}, {8, 190}}, ivory, 0, false, true);
    b.pair(bone::Pelvis, {{18, 208.5f}, {22, 212}, {19, 218.5f}, {14, 214}}, hollow, 0, true, true);
    b.half(bone::Pelvis, {{0, 179}, {9, 180}, {7, 192}, {3, 203}, {0, 207}}, shade);

    b.layer = OrganLayer;
    constexpr Color kidney{150, 66, 60, 255}, bowel{220, 156, 136, 255}, colon{190, 118, 94, 255}, lung{206, 130, 130, 255}, blood{180, 44, 52, 255};
    const Line left = {{15, 139}, {22, 140}, {25, 149}, {22, 160}, {15, 162}, {13, 156}, {16, 150}, {12.5f, 145}};
    Line right = left; // Pushed down by the liver.
    for (Vector2 &v : right)
        v = {-v.x, v.y + 5};
    b.add(organ::Kidney, right, kidney);
    b.add(organ::Kidney + 1, left, kidney);
    b.add(organ::Spleen, {{29, 130}, {34, 134}, {36, 145}, {32, 153}, {27, 146}}, {126, 52, 84, 255});
    b.add(organ::Stomach, {{8, 128}, {13, 126}, {21, 122}, {28, 127}, {28, 140}, {22, 151}, {11, 156}, {-1, 153}, {-6, 149}, {-4, 144}, {3, 146}, {10, 143}, {12, 135}}, {212, 146, 116, 255});
    b.add(organ::Liver, {{-34, 132}, {-27, 126}, {-14, 122}, {2, 122}, {13, 125}, {17, 129}, {10, 134}, {0, 139}, {-10, 147}, {-22, 154}, {-31, 157}, {-35, 146}}, {138, 62, 50, 255});
    b.add(organ::SmallBowel, {{-15, 173}, {0, 175}, {15, 173}, {19, 176.5f}, {15, 180}, {0, 181.5f}, {-15, 179.5f}, {-19, 183}, {-15, 186.5f}, {0, 188}, {14, 186.5f}, {17, 190}, {13, 193}, {0, 195}, {-12, 193}}, bowel, 5.6f);
    b.add(organ::LargeBowel, {{-23, 193}, {-28, 182}, {-28, 168}, {-24, 160}, {-12, 164}, {2, 166.5f}, {16, 163}, {28, 155}, {31, 165}, {30, 180}, {25, 191}, {15, 199}, {6, 199}, {1, 206}}, colon, 7);
    b.half(organ::Bladder, {{0, 203}, {7, 204.5f}, {9, 210}, {5, 215}, {0, 216}}, {220, 186, 112, 255});
    b.add(organ::Trachea, {{0, 62}, {0, 78}, {0, 94}}, {176, 196, 204, 255}, 5);
    b.pair(organ::Trachea, {{0, 93}, {5, 98}, {11, 101}}, {176, 196, 204, 255}, 3.6f, false, true);
    b.add(organ::Lung, {{-8, 82}, {-13, 73}, {-19, 75}, {-27, 90}, {-31, 107}, {-33, 124}, {-31, 133}, {-20, 126}, {-9, 123}, {-7, 110}, {-6, 94}}, lung);
    b.add(organ::Lung + 1, {{8, 82}, {13, 73}, {19, 75}, {27, 90}, {31, 107}, {33, 126}, {31, 136}, {22, 130}, {16, 125}, {20, 116}, {15, 107}, {9, 102}, {6, 94}}, lung);
    b.add(organ::Heart, {{1, 102}, {0, 93}, {5, 89}, {9, 93}, {9, 100}}, {204, 78, 74, 255}, 4);
    b.add(organ::Heart, {{-9, 102}, {-2, 98}, {7, 98}, {14, 103}, {20, 113}, {21, 122}, {14, 125}, {3, 121}, {-7, 116}, {-10, 109}}, blood);
}
void ahead(Builder &b) {
    b.layer = BoneLayer;
    b.half(bone::Skull, {{0, 2.5f}, {11, 4.5f}, {18, 12}, {19, 23}, {17, 31}, {18, 37}, {13, 41}, {9, 47}, {0, 48}}, ivory);
    b.pair(bone::Skull, {{4, 28}, {9, 26}, {14, 29}, {12, 35}, {6, 35}}, hollow, 0, true, true);
    b.half(bone::Skull, {{0, 33}, {3, 39.5f}, {0, 40}}, hollow, true);
    b.half(bone::Jaw, {{0, 50}, {8, 49}, {13, 41}, {16.5f, 38}, {15, 49}, {8, 55.5f}, {0, 57}}, ivory);
    b.layer = OrganLayer;
    b.half(organ::Brain, {{0, 5.5f}, {10, 7.5f}, {15.5f, 14}, {14, 21}, {7, 23.5f}, {0, 23}}, {224, 160, 164, 255});
    b.add(organ::Brain, {{0, 7}, {0, 22}}, {150, 92, 98, 255}, .9f, true);
    b.pair(organ::Brain, {{4, 9}, {7, 12}, {4, 15}, {8, 19}}, {170, 106, 112, 255}, .9f, true, true);
    b.pair(organ::Brain, {{10, 10}, {11, 14}, {13, 18}}, {170, 106, 112, 255}, .9f, true, true);
    b.layer = BoneLayer;
    ribs(b, true);
    b.half(bone::Sternum, {{0, 82}, {7, 83}, {8, 89}, {4.5f, 95}, {5.5f, 108}, {6, 119}, {3, 125}, {1.5f, 132}, {0, 133}}, ivory);
    b.pair(bone::Humerus, {{41, 84}, {48, 83}, {52.5f, 89}, {51, 98}, {57, 120}, {64.5f, 146}, {69, 158}, {74.5f, 165}, {71, 169}, {62, 169.5f}, {60.5f, 164}, {60, 148}, {52, 122}, {45.5f, 100}, {39.5f, 93}}, ivory);
    b.pair(bone::Clavicle, {{7, 84}, {17, 82.5f}, {29, 79.5f}, {43, 81}}, ivory, 3.6f);
    b.pair(bone::Ulna, {{62, 171.5f}, {67.5f, 171}, {68, 179}, {71, 194}, {77, 214}, {81, 227}, {78, 229}, {73.5f, 216}, {66.5f, 195}, {63, 180}}, ivory);
    b.pair(bone::Radius, {{69.5f, 171.5f}, {75, 170.5f}, {75.5f, 175}, {77.5f, 190}, {84, 211}, {89.5f, 224.5f}, {83, 227}, {79.5f, 216}, {73, 193}, {71, 178}}, ivory);
    b.pair(bone::Hand, {{79.5f, 231.5f}, {90, 228}, {92, 234}, {82, 238}}, ivory);
    b.ray(bone::Hand, {82.5f, 240}, {86, 266}, 2.1f);
    b.ray(bone::Hand, {85.5f, 239.5f}, {91, 273}, 2.1f);
    b.ray(bone::Hand, {88.5f, 238.5f}, {96, 275}, 2.1f);
    b.ray(bone::Hand, {91.5f, 237}, {100, 270}, 2.1f);
    b.ray(bone::Hand, {93.5f, 233}, {107.5f, 251}, 2.1f);
    b.pair(bone::Femur, {{23, 200.5f}, {28, 203}, {33, 208}, {38, 206}, {40, 213}, {37, 224}, {34, 245}, {31, 275}, {31, 297}, {34, 307}, {32, 314.5f}, {24, 313}, {15, 315}, {13.5f, 307}, {19, 297}, {24, 272}, {28, 240}, {30, 222}, {26, 214}, {20, 209}, {19.5f, 203}}, ivory);
    b.pair(bone::Fibula, {{33, 325}, {32.5f, 360}, {30, 395}, {29.5f, 419}}, ivory, 3);
    b.pair(bone::Tibia, {{14, 319}, {24, 317.5f}, {32.5f, 319}, {30, 327}, {26, 338}, {25, 360}, {25, 395}, {26.5f, 412}, {25, 419}, {17.5f, 421}, {18.5f, 410}, {19, 385}, {17, 350}, {15.5f, 330}}, ivory);
    b.pair(bone::Patella, {{23.5f, 302.5f}, {28.5f, 307}, {26, 312.5f}, {23.5f, 314}, {21, 312.5f}, {18.5f, 307}}, ivory);
    b.pair(bone::Foot, {{19, 423.5f}, {28.5f, 422}, {32, 428}, {26, 431}, {20, 431}}, ivory);
    for (int i = 0; i < 5; i++)
        b.ray(bone::Foot, {21 + i * 2.8f, 433.f - i * .5f}, {22 + i * 4.2f, 444.f - i * .9f}, 2);
}
// Keeps what is at the left of the line from a to b, seen on the screen with Y down: above it when it goes to the left.
Line cut(const Line &p, Vector2 a, Vector2 b) {
    Line out;
    auto push = [&](Vector2 v) {
        if (out.empty() || fabsf(v.x - out.back().x) + fabsf(v.y - out.back().y) > .02f)
            out.push_back(v);
    };
    for (size_t i = 0; i < p.size(); i++) {
        const Vector2 v = p[i], w = p[(i + 1) % p.size()];
        const float d = cross(a, b, v), e = cross(a, b, w);
        if (d >= 0)
            push(v);
        if ((d > 0 && e < 0) || (d < 0 && e > 0))
            push({v.x + (w.x - v.x) * d / (d - e), v.y + (w.y - v.y) * d / (d - e)});
    }
    while (out.size() > 1 && fabsf(out[0].x - out.back().x) + fabsf(out[0].y - out.back().y) <= .02f)
        out.pop_back();
    return out;
}
void regions(Builder &b, const std::vector<Shape> &all) {
    constexpr float armX = 43.5f;                      // Between the chest and the arms.
    constexpr Vector2 hip{46, 209}, crotch{0, 233.5f}; // Fold between the groin and the thigh.
    auto take = [&](int place, int from, float top, float bottom) {
        for (const Shape &s : all) {
            const bool pair = from >= part::UpperArm;
            if (s.cell || (s.place != from && !(pair && s.place == from + 1)))
                continue;
            Line p = cut(cut(s.points, {0, top}, {1, top}), {1, bottom}, {0, bottom});
            const float side = p[0].x < 0 ? -1 : 1;
            if (from == part::Chest)
                p = cut(cut(p, {armX, 0}, {armX, 1}), {-armX, 1}, {-armX, 0});
            else if (from == part::UpperArm)
                p = side > 0 ? cut(p, {armX, 1}, {armX, 0}) : cut(p, {-armX, 0}, {-armX, 1});
            else if (from == part::Hips)
                p = cut(cut(p, hip, crotch), crotch, {-hip.x, hip.y});
            else if (from == part::Thigh)
                p = side > 0 ? cut(p, crotch, hip) : cut(p, {-hip.x, hip.y}, crotch);
            b.addExact(place + (pair ? s.place - from : 0), p, skin, 0, false);
        }
    };
    constexpr float face = 25, chin = 57, collar = 75, waist = 141, belt = 205, armpit = 106, wrist = 229, ankle = 418;
    take(region::Head, part::Head, -9, face);
    take(region::Face, part::Head, face, chin);
    take(region::Neck, part::Neck, chin, collar);
    take(region::Chest, part::Chest, collar, ribsY);
    take(region::Chest, part::Belly, ribsY, waist);
    take(region::Belly, part::Belly, waist, hipsY);
    take(region::Belly, part::Hips, hipsY, belt);
    take(region::Groin, part::Hips, belt, 999);
    take(region::Shoulder, part::UpperArm, 0, armpit);
    take(region::UpperArm, part::UpperArm, armpit, elbowY - 15);
    take(region::Elbow, part::UpperArm, elbowY - 15, elbowY);
    take(region::Elbow, part::Forearm, elbowY, elbowY + 15);
    take(region::Forearm, part::Forearm, elbowY + 15, wrist);
    take(region::Hand, part::Hand, wrist, 999);
    take(region::Thigh, part::Thigh, 0, kneeY - 16);
    take(region::Knee, part::Thigh, kneeY - 16, kneeY);
    take(region::Knee, part::Shin, kneeY, kneeY + 16);
    take(region::Shin, part::Shin, kneeY + 16, ankle);
    take(region::Foot, part::Foot, ankle, 999);
}
} // namespace

const std::vector<Shape> &regionShapes() {
    static const std::vector<Shape> all = [] {
        Builder b;
        regions(b, shapes());
        return std::move(b.all);
    }();
    return all;
}
const std::vector<Shape> &shapes() {
    static const std::vector<Shape> all = [] {
        Builder b;
        body(b);
        b.cell = 1;
        behind(b);
        b.cell = 2;
        ahead(b);
        return std::move(b.all);
    }();
    return all;
}
