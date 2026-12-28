#include "body.h"
#include "raymath.h"
#include <algorithm>
#include <array>
#include <cmath>
namespace {
using V = Vector3;
using Ring = std::array<int, 8>;
struct Section {
    float y, width, depth, x = 0, z = 0;
    int bone = Spine, other = Spine;
    float weight = 0;
};
} // namespace
std::vector<unsigned short> Body::geometry() {
    points.clear();
    std::vector<unsigned short> faces;
    auto vertex = [&](Point v) {
        points.push_back(v);
        return int(points.size() - 1);
    };
    auto ring = [&](int tint, int sign, Section s, bool sockets = false) {
        Ring r{};
        for (int j = 0; j < 8; j++) {
            if (sockets && j % 4 == 0)
                continue;
            float a = PI * j / 4;
            float x = cosf(a), z = sinf(a);
            if (j % 2) {
                x *= 1.065f;
                z *= 1.055f;
            }
            V v = {sign * s.x + s.width * x, s.y, s.z + s.depth * z};
            int shift = sign > 0 ? 5 : 0;
            r[j] = vertex(
                {v, {}, s.bone + shift, s.other >= Thigh ? s.other + shift : s.other, s.weight, tint});
        }
        return r;
    };
    auto connect = [&](Ring a, Ring b, bool sockets = false) {
        for (int j = 0; j < 8; j++) {
            int k = (j + 1) % 8;
            if (sockets && (j % 4 == 0 || k % 4 == 0))
                continue;
            for (int i : {a[j], b[j], b[k], a[j], b[k], a[k]})
                faces.push_back(i);
        }
    };
    auto cap = [&](Ring a, bool top) {
        for (int j = 1; j < 7; j++)
            for (int i : {a[0], a[top ? j + 1 : j], a[top ? j : j + 1]})
                faces.push_back(i);
    };
    auto chain = [&](Ring start, int color, int sign, std::initializer_list<Section> list) {
        for (auto s : list) {
            auto next = ring(color, sign, s);
            connect(start, next);
            start = next;
        }
        return start;
    };
    // All branches share boundary indices. Only the crown, hands and soles have caps.
    Ring hip = ring(2, 0, {.909f, .179f, .118f, 0, -.010f, Pelvis});
    Ring waist = chain(hip, 2, 0,
                       {{.981f, .166f, .114f, 0, -.008f, Pelvis}, {1.016f, .158f, .112f, 0, 0, Pelvis}});
    Ring low = chain(waist, 1, 0,
                     {{1.028f, .161f, .117f, 0, 0, Pelvis, Spine, .1f},
                      {1.127f, .146f, .108f, 0, .007f, Pelvis, Spine, .37f},
                      {1.244f, .162f, .119f, 0, .003f, Pelvis, Spine, .77f},
                      {1.317f, .174f, .129f, 0, .003f}});
    Ring mid = ring(1, 0, {1.399f, .186f, .136f, 0, .006f}, true);
    Ring high = ring(1, 0, {1.471f, .172f, .104f, 0, -.009f});
    connect(low, mid, true);
    connect(mid, high, true);
    auto collar = chain(high, 1, 0, {{1.506f, .105f, .078f, 0, -.007f}, {1.517f, .073f, .069f}});
    auto head = chain(collar, 0, 0,
                      {{1.544f, .062f, .062f, 0, .008f, Spine, Head, .4f},
                       {1.571f, .061f, .076f, 0, .026f, Spine, Head, .85f},
                       {1.593f, .071f, .098f, 0, .038f, Head},
                       {1.656f, .091f, .11f, 0, .022f, Head},
                       {1.722f, .095f, .111f, 0, .014f, Head},
                       {1.771f, .078f, .092f, 0, .01f, Head},
                       {1.796f, .04f, .052f, 0, .008f, Head}});
    cap(head, true);
    int crotch[3];
    for (int i = 0; i < 3; i++)
        crotch[i] = vertex({{0, i == 1 ? .828f : .856f, .059f * (1 - i)}, {}, Pelvis, Pelvis, 0, 2});
    for (int sign : {-1, 1}) {
        int outer = sign > 0 ? 0 : 4;
        auto sole = ring(3, sign, {.003f, .058f, .131f, .098f, .058f, Foot});
        cap(sole, false);
        auto boot = chain(sole, 3, sign,
                          {{.023f, .064f, .141f, .098f, .061f, Foot},
                           {.058f, .062f, .133f, .098f, .059f, Foot},
                           {.091f, .056f, .095f, .098f, .025f, Foot},
                           {.126f, .051f, .061f, .098f, 0, Foot, Shin, .64f}});
        // The front of the shoe bends with the toes.
        for (int j = sole[0]; j < sole[0] + 3 * 8; j++)
            if (points[j].rest.z > .13f)
                points[j].a = points[j].b = sign > 0 ? RightToe : LeftToe;
        auto thigh = chain(boot, 2, sign,
                           {{.143f, .052f, .059f, .098f, 0, Shin},
                            {.202f, .05f, .055f, .098f, 0, Shin},
                            {.326f, .069f, .08f, .098f, -.014f, Shin},
                            {.39f, .067f, .075f, .098f, -.007f, Shin},
                            {.46f, .059f, .066f, .098f, .009f, Shin, Thigh, .1f},
                            {.502f, .064f, .072f, .098f, .014f, Shin, Thigh, .5f},
                            {.55f, .069f, .078f, .098f, .01f, Shin, Thigh, .9f},
                            {.684f, .084f, .095f, .095f, .007f, Thigh},
                            {.776f, .09f, .103f, .094f, 0, Thigh},
                            {.824f, .09f, .108f, .092f, -.004f, Thigh, Pelvis, .14f}});
        // The upper rear contour follows the pelvis and the ipsilateral thigh.
        auto &rear = points[hip[6 + sign]];
        rear.rest.z -= .010f;
        rear.b = Thigh + (sign > 0 ? 5 : 0);
        rear.blend = .27f;
        for (int k : {5, 6, 7}) {
            auto &v = points[thigh[k]];
            v.rest.z -= k == 6 ? .008f : .010f;
            v.blend = .42f;
        }
        Ring leg = hip;
        for (int k = 0; k < 3; k++)
            leg[(outer + sign * (3 + k) + 8) % 8] = crotch[k];
        // Blend the lower gluteal fold into each thigh, leaving the sacrum on the pelvis.
        Ring fold;
        for (int k = 0; k < 8; ++k) {
            Vector3 v = Vector3Lerp(points[thigh[k]].rest, points[leg[k]].rest, .53f);
            float rearArc = k == 6 ? 1.f : (k == 5 || k == 7 ? .46f : 0.f);
            v.z -= .006f * rearArc;
            fold[k] = vertex({v, {}, Thigh + (sign > 0 ? 5 : 0), Pelvis, .59f + .055f * rearArc, 2});
        }
        connect(thigh, fold);
        connect(fold, leg);
        int firstHand = points.size();
        auto hand = ring(0, sign, {.675f, .022f, .035f, .344f, .06f, Forearm});
        cap(hand, false);
        auto arm = chain(hand, 0, sign,
                         {{.711f, .033f, .048f, .345f, .058f, Forearm},
                          {.773f, .039f, .053f, .341f, .054f, Forearm},
                          {.814f, .036f, .048f, .337f, .047f, Forearm},
                          {.852f, .028f, .033f, .336f, .039f, Forearm},
                          {.922f, .034f, .038f, .322f, .03f, Forearm},
                          {1.03f, .048f, .055f, .302f, .012f, Forearm},
                          {1.098f, .046f, .049f, .283f, .003f, Forearm, Arm, .2f},
                          {1.131f, .044f, .047f, .277f, 0, Forearm, Arm, .5f},
                          {1.17f, .05f, .054f, .268f, 0, Forearm, Arm, .9f},
                          {1.237f, .058f, .065f, .254f, 0, Arm}});
        for (int j = firstHand; j < firstHand + 4 * 8; j++) {
            Point &v = points[j];
            v.b = sign < 0 ? LeftHand : RightHand;
            v.blend = std::clamp((.861f - v.rest.y) / .061f, 0.f, 1.f);
            if (j == firstHand + 18) {
                v.rest.z += .017f;
                v.rest.x -= sign * .014f;
            }
        }
        auto sleeve = chain(arm, 1, sign,
                            {{1.252f, .064f, .07f, .25f, 0, Arm},
                             {1.318f, .065f, .074f, .231f, 0, Arm, Spine, .06f},
                             {1.388f, .071f, .083f, .211f, 0, Arm, Spine, .22f}});
        // Turn the sleeve's last cross-section toward the chest.
        for (int j = 0; j < 8; j++) {
            auto &v = points[sleeve[j]];
            float outside = sign * cosf(PI * j / 4);
            v.rest.y += .048f * outside;
            v.rest.x -= sign * .026f * outside;
            v.blend = .28f - .15f * outside;
        }
        int front = outer + sign, back = (outer - sign + 8) % 8;
        Ring socket = {high[outer], high[front], mid[front], low[front],
                       low[outer],  low[back],   mid[back],  high[back]};
        Ring rim;
        for (int k = 0; k < 8; k++)
            rim[(outer + sign * k + 8) % 8] = socket[k];
        // Round the top of the deltoid while keeping the armpit close to the torso.
        Ring shoulder;
        for (int j = 0; j < 8; j++) {
            const Point &edge = points[sleeve[j]];
            V pos = Vector3Lerp(edge.rest, points[rim[j]].rest, .46f);
            float top = std::max(0.f, sign * cosf(PI * j / 4));
            pos.y += .011f * top;
            pos.x += sign * .009f * top;
            shoulder[j] = vertex({pos, {}, edge.a, Spine, .53f + .47f * edge.blend, 1});
        }
        connect(sleeve, shoulder);
        connect(shoulder, rim);
    }
    // Smooth normals across adjacent faces without subdividing the silhouette.
    for (size_t i = 0; i < faces.size(); i += 3) {
        Point &a = points[faces[i]], &b = points[faces[i + 1]], &c = points[faces[i + 2]];
        V n = Vector3CrossProduct(b.rest - a.rest, c.rest - a.rest);
        a.normal += n;
        b.normal += n;
        c.normal += n;
    }
    for (auto &v : points)
        v.normal = Vector3Normalize(v.normal);
    return faces;
}
const Clip *Body::clip(const std::string &name) const {
    for (auto &c : clips)
        if (c.name == name)
            return &c;
    return nullptr;
}
void Body::init() {
    if (points.empty()) {
        faces = geometry();
        tints = {{"skin", {182, 182, 182, 255}},
                 {"shirt", {150, 150, 150, 255}},
                 {"pants", {111, 111, 111, 255}},
                 {"boots", {65, 65, 65, 255}}};
    }
    material = LoadMaterialDefault();
    if (image.data) {
        Texture2D texture = LoadTextureFromImage(image);
        GenTextureMipmaps(&texture);
        SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
        material.maps[MATERIAL_MAP_DIFFUSE].texture = texture;
        UnloadImage(image);
        image = {};
    }
    TraceLog(LOG_INFO, "Avatar: %i vertices, %i triangles", int(points.size()), int(faces.size() / 3));
}
void Body::close() {
    UnloadMaterial(material);
    material = {};
    if (image.data)
        UnloadImage(image);
    image = {};
}
