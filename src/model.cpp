// Reads the GLB files exported by Blender. modelos/LEIA.md explains how to make one.
#include "../vendor/raylib-5.5/src/external/cgltf.h"
#include "pose.h"
#include <map>
#include <memory>
namespace {
using V = Vector3;
enum Extra { Neck = Bones, Collar, Unknown = -1 };
struct Source {
    std::unique_ptr<cgltf_data, void (*)(cgltf_data *)> data{nullptr, cgltf_free};
    std::map<const cgltf_node *, int> bones; // Every node below a known bone belongs to one.
    std::map<int, cgltf_node *> joints;      // The node that gives the place of each bone.
    std::string open(const std::string &path);
};
// Accepts the names of modelos/base.glb, of Mixamo and the usual ones of Blender.
int boneOf(std::string name) {
    name = name.substr(name.find_last_of(':') + 1);
    std::string plain;
    for (char c : name)
        plain += c >= 'A' && c <= 'Z' ? char(c + 32) : c;
    int side = 0;
    auto cut = [&](const char *word, int value) {
        size_t at = plain.find(word);
        if (!side && at != std::string::npos) {
            plain.erase(at, strlen(word));
            side = value;
        }
    };
    cut("right", -1);
    cut("left", 1);
    if (!side && plain.size() > 2 && strchr("._-", plain[plain.size() - 2])) {
        side = plain.back() == 'r' ? -1 : plain.back() == 'l' ? 1 : 0;
        if (side)
            plain.resize(plain.size() - 2);
    }
    std::string word;
    for (char c : plain)
        if (c >= 'a' && c <= 'z')
            word += c;
    static const std::map<std::string, int> centre = {{"pelvis", Pelvis}, {"hips", Pelvis},  {"hip", Pelvis},
                                                      {"spine", Spine},   {"chest", Spine},  {"upperchest", Spine},
                                                      {"torso", Spine},   {"neck", Neck},    {"head", Head}};
    static const std::map<std::string, int> paired = {
        {"thigh", Thigh},     {"upleg", Thigh},        {"upperleg", Thigh}, {"shin", Shin},      {"leg", Shin},
        {"calf", Shin},       {"lowerleg", Shin},      {"foot", Foot},      {"toe", LeftToe},    {"toes", LeftToe},
        {"toebase", LeftToe}, {"ball", LeftToe},       {"arm", Arm},        {"upperarm", Arm},   {"forearm", Forearm},
        {"lowerarm", Forearm}, {"hand", LeftHand},     {"shoulder", Collar}, {"clavicle", Collar}};
    auto &table = side ? paired : centre;
    auto found = table.find(word);
    if (found == table.end())
        return Unknown;
    int bone = found->second;
    if (side > 0 && bone != Collar)
        bone += bone >= LeftHand ? 1 : 5;
    return bone;
}
const char *const boneNames[Bones] = {"pelvis", "spine",     "head",   "thigh.R", "shin.R",    "foot.R", "arm.R", "forearm.R",
                                      "thigh.L", "shin.L",   "foot.L", "arm.L",   "forearm.L", "hand.R", "hand.L", "toe.R",
                                      "toe.L"};
Matrix world(const cgltf_node *node) {
    float m[16];
    cgltf_node_transform_world(node, m);
    return {m[0], m[4], m[8], m[12], m[1], m[5], m[9], m[13], m[2], m[6], m[10], m[14], m[3], m[7], m[11], m[15]};
}
V place(const cgltf_node *node) { return Vector3Transform({}, world(node)); }
std::string Source::open(const std::string &path) {
    int size = 0;
    unsigned char *bytes = LoadFileData(path.c_str(), &size);
    if (!bytes)
        return "could not open file";
    cgltf_options options{};
    // Own copy, so the file may be released here.
    cgltf_data *raw = nullptr;
    cgltf_result result = cgltf_parse(&options, bytes, size, &raw);
    data.reset(raw);
    std::string error;
    if (result != cgltf_result_success || raw->file_type != cgltf_file_type_glb)
        error = "invalid GLB";
    else {
        for (size_t i = 0; i < raw->buffers_count; i++)
            if (raw->buffers[i].uri)
                error = "export a single file (glTF Binary)";
        if (error.empty() && (cgltf_load_buffers(&options, raw, nullptr) != cgltf_result_success ||
                              cgltf_validate(raw) != cgltf_result_success))
            error = "damaged file";
    }
    if (!error.empty()) {
        data.reset();
        UnloadFileData(bytes);
        return error;
    }
    // The buffers still point into the file.
    void *copy = nullptr;
    if (raw->bin && raw->bin_size) {
        copy = malloc(raw->bin_size);
        memcpy(copy, raw->bin, raw->bin_size);
        raw->buffers[0].data = copy;
        raw->buffers[0].data_free_method = cgltf_data_free_method_memory_free;
        raw->bin = nullptr;
    }
    raw->json = nullptr;
    UnloadFileData(bytes);
    // Parents first, so the bones without a known name follow the one above them.
    auto visit = [&](auto &self, cgltf_node *node, int above) -> void {
        int bone = node->name && !node->mesh ? boneOf(node->name) : Unknown;
        if (bone != Unknown) {
            // Of a chain such as Spine, Spine1 and Spine2, the last one carries the chest.
            if (bone == Spine || !joints.count(bone))
                joints[bone] = node;
            above = bone == Neck ? Head : bone == Collar ? Spine : bone;
        }
        bones[node] = above;
        for (size_t i = 0; i < node->children_count; i++)
            self(self, node->children[i], above);
    };
    for (size_t i = 0; i < raw->nodes_count; i++)
        if (!raw->nodes[i].parent)
            visit(visit, &raw->nodes[i], Unknown);
    for (int i = 0; i < Bones; i++)
        if (!joints.count(i) && i != LeftToe && i != RightToe)
            return std::string("missing bone ") + boneNames[i];
    return {};
}
// Joints in the scale of the file, with the mirrored ones at positive x.
Rig measure(Source &from) {
    auto &j = from.joints;
    auto pair = [&](int right, int left) {
        V a = place(j[right]), b = place(j[left]);
        return V{(b.x - a.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2};
    };
    Rig r;
    r.hip = pair(Thigh, Thigh + 5);
    r.knee = pair(Shin, Shin + 5);
    r.ankle = pair(Foot, Foot + 5);
    if (j.count(LeftToe) && j.count(RightToe))
        r.ball = pair(LeftToe, RightToe);
    else
        r.ball = r.ankle + V{0, -.88f, 1.37f} * r.ankle.y;
    r.shoulder = pair(Arm, Arm + 5);
    r.elbow = pair(Forearm, Forearm + 5);
    r.wrist = pair(LeftHand, RightHand);
    r.neck = place(j[j.count(Neck) ? int(Neck) : int(Head)]);
    r.chest = {0, r.shoulder.y, r.hip.z};
    r.hand = Vector3Normalize(r.wrist - r.elbow);
    r.thigh = Vector3Distance(r.hip, r.knee);
    r.shin = Vector3Distance(r.knee, r.ankle);
    r.upper = Vector3Distance(r.shoulder, r.elbow);
    r.fore = Vector3Distance(r.elbow, r.wrist);
    return r;
}
// Value of a channel at a time. Curves are read as straight lines, at 30 samples per second.
void value(const cgltf_animation_sampler &s, float time, float *out, int n, bool turn) {
    size_t last = s.input->count - 1, i = 0;
    float a = 0, b = 0;
    while (i < last && (cgltf_accessor_read_float(s.input, i + 1, &b, 1), b < time))
        i++;
    size_t next = std::min(i + 1, last);
    cgltf_accessor_read_float(s.input, i, &a, 1);
    cgltf_accessor_read_float(s.input, next, &b, 1);
    float t = b > a ? std::clamp((time - a) / (b - a), 0.f, 1.f) : 0;
    bool cubic = s.interpolation == cgltf_interpolation_type_cubic_spline;
    if (s.interpolation == cgltf_interpolation_type_step)
        t = 0;
    float p[4], q[4];
    cgltf_accessor_read_float(s.output, cubic ? i * 3 + 1 : i, p, n);
    cgltf_accessor_read_float(s.output, cubic ? next * 3 + 1 : next, q, n);
    if (turn) {
        Quaternion mixed = QuaternionSlerp({p[0], p[1], p[2], p[3]}, {q[0], q[1], q[2], q[3]}, t);
        out[0] = mixed.x, out[1] = mixed.y, out[2] = mixed.z, out[3] = mixed.w;
    } else
        for (int k = 0; k < n; k++)
            out[k] = p[k] + (q[k] - p[k]) * t;
}
Frame frameOf(const Matrix &m) {
    return {Vector3Normalize({m.m0, m.m1, m.m2}), Vector3Normalize({m.m4, m.m5, m.m6}),
            Vector3Normalize({m.m8, m.m9, m.m10}), {m.m12, m.m13, m.m14}};
}
std::string readClips(Source &from, const Rig &rig, std::vector<Clip> &clips) {
    auto &data = *from.data;
    cgltf_node *nodes[Bones];
    Frame rest[Bones], axes[Bones];
    for (int i = 0; i < Bones; i++) {
        nodes[i] = from.joints.count(i) ? from.joints[i] : from.joints[i == LeftToe ? Foot : Foot + 5];
        rest[i] = inverse(frameOf(world(nodes[i])));
        axes[i] = restBasis(rig, i);
    }
    const V middle{0, rig.hip.y, rig.hip.z};
    const Matrix hipInverse = MatrixInvert(world(nodes[Pelvis])), chestInverse = MatrixInvert(world(nodes[Spine]));
    std::vector<cgltf_node> original(data.nodes, data.nodes + data.nodes_count);
    for (size_t a = 0; a < data.animations_count; a++) {
        auto &animation = data.animations[a];
        Clip clip;
        clip.name = animation.name ? animation.name : "";
        // Normalize clip IDs embedded in older character and animation files.
        static const char *const aliases[][2] = {
            {"acenar", "wave"}, {"pegar", "pickup"}, {"agachado_parado", "crouch_idle"},
            {"agachado_andar", "crouch_walk"}, {"rastejando_parado", "crawl_idle"},
            {"rastejando_andar", "crawl_walk"}, {"em_pe_parado", "standing_idle"}, {"em_pe_andar", "standing_walk"}};
        for (auto &pair : aliases)
            if (clip.name == pair[0])
                clip.name = pair[1];
        float end = 0;
        for (size_t i = 0; i < animation.samplers_count; i++) {
            float time = 0;
            auto *input = animation.samplers[i].input;
            if (input->count)
                cgltf_accessor_read_float(input, input->count - 1, &time, 1);
            end = std::max(end, time);
        }
        if (!(end > 0))
            continue; // A still pose needs two keys.
        if (end > 60)
            return "animation longer than 60 s: " + clip.name;
        int count = std::max(1, int(lroundf(end * Clip::rate)));
        for (int k = 0; k <= count; k++) {
            for (size_t i = 0; i < animation.channels_count; i++) {
                auto &c = animation.channels[i];
                if (!c.target_node || !c.sampler->input->count)
                    continue;
                float time = end * k / count;
                if (c.target_path == cgltf_animation_path_type_rotation)
                    value(*c.sampler, time, c.target_node->rotation, 4, true), c.target_node->has_rotation = 1;
                else if (c.target_path == cgltf_animation_path_type_translation)
                    value(*c.sampler, time, c.target_node->translation, 3, false), c.target_node->has_translation = 1;
                else if (c.target_path == cgltf_animation_path_type_scale)
                    value(*c.sampler, time, c.target_node->scale, 3, false), c.target_node->has_scale = 1;
            }
            Pose pose;
            for (int i = 0; i < Bones; i++) {
                Frame moved = turned(frameOf(world(nodes[i])), rest[i]);
                pose.turn[i] = toQuaternion(turned(moved, axes[i]));
                for (int j = 0; j < 2; j++)
                    if (i == Arm + 5 * j || i == Forearm + 5 * j)
                        clip.arms[j] = clip.arms[j] || moved.x.x + moved.y.y + moved.z.z < 2.99f;
            }
            V hip = Vector3Transform(middle, MatrixMultiply(hipInverse, world(nodes[Pelvis])));
            V chest = Vector3Transform(rig.chest, MatrixMultiply(chestInverse, world(nodes[Spine])));
            pose.chest = (chest - hip) / (rig.chest.y - rig.hip.y);
            pose.hip = (hip - V{0, 0, rig.hip.z}) / rig.hip.y;
            clip.poses.push_back(pose);
        }
        std::copy(original.begin(), original.end(), data.nodes);
        clips.push_back(std::move(clip));
    }
    return {};
}
unsigned char srgb(float v) {
    v = v <= .0031308f ? v * 12.92f : 1.055f * powf(v, 1 / 2.4f) - .055f;
    return (unsigned char)lroundf(std::clamp(v, 0.f, 1.f) * 255);
}
// "Shirt.001" is the same part as "shirt".
std::string partName(const cgltf_material *m) {
    std::string name = m && m->name ? m->name : "body";
    name = name.substr(0, name.find('.'));
    for (char &c : name)
        c = c >= 'A' && c <= 'Z' ? char(c + 32) : c == ' ' ? '_' : c;
    // Legacy Blender exports still use the original material names.
    static const char *const aliases[][2] = {
        {"pele", "skin"}, {"camisa", "shirt"}, {"calca", "pants"}, {"botas", "boots"}, {"cabelo", "hair"}};
    for (const auto &pair : aliases)
        if (name == pair[0])
            return pair[1];
    return name;
}
// The deeper bone goes first, except the hand: the skinning treats knees, elbows and fingers by this order.
int depth(int bone) {
    const int order[Bones] = {0, 1, 2, 3, 5, 6, 3, 5, 3, 5, 6, 3, 5, 4, 4, 7, 7};
    return order[bone];
}
} // namespace
std::string Body::loadClips(const std::string &path) {
    Source from;
    std::string error = from.open(path);
    return error.empty() ? readClips(from, measure(from), clips) : error;
}
std::string Body::load(const std::string &path) {
    Source from;
    std::string error = from.open(path);
    if (!error.empty())
        return error;
    auto &data = *from.data;
    rig = measure(from);
    if (rig.hip.x < 0 || rig.shoulder.x < 0)
        return "sides reversed, character must face -Y in Blender";
    if (from.joints.count(LeftToe) && rig.ball.z < rig.ankle.z)
        return "facing backwards, character must face -Y in Blender";
    const cgltf_image *picture = nullptr;
    bool plainPart = false;
    points.clear(), faces.clear(), tints.clear(), clips.clear();
    for (size_t n = 0; n < data.nodes_count; n++) {
        auto &node = data.nodes[n];
        if (!node.mesh)
            continue;
        if (!node.skin)
            return std::string("mesh without armature: ") + (node.name ? node.name : "");
        std::vector<Matrix> skin(node.skin->joints_count);
        std::vector<int> owner(skin.size());
        for (size_t i = 0; i < skin.size(); i++) {
            float m[16];
            Matrix bind = MatrixIdentity();
            if (node.skin->inverse_bind_matrices) {
                cgltf_accessor_read_float(node.skin->inverse_bind_matrices, i, m, 16);
                bind = {m[0], m[4], m[8], m[12], m[1], m[5], m[9], m[13], m[2], m[6], m[10], m[14], m[3], m[7], m[11], m[15]};
            }
            skin[i] = MatrixMultiply(bind, world(node.skin->joints[i]));
            owner[i] = from.bones[node.skin->joints[i]];
        }
        for (size_t k = 0; k < node.mesh->primitives_count; k++) {
            auto &part = node.mesh->primitives[k];
            if (part.type != cgltf_primitive_type_triangles)
                continue;
            const cgltf_accessor *position = nullptr, *normal = nullptr, *uv = nullptr, *joint = nullptr, *weight = nullptr;
            for (size_t i = 0; i < part.attributes_count; i++) {
                auto &a = part.attributes[i];
                if (a.index)
                    continue;
                if (a.type == cgltf_attribute_type_position)
                    position = a.data;
                else if (a.type == cgltf_attribute_type_normal)
                    normal = a.data;
                else if (a.type == cgltf_attribute_type_texcoord)
                    uv = a.data;
                else if (a.type == cgltf_attribute_type_joints)
                    joint = a.data;
                else if (a.type == cgltf_attribute_type_weights)
                    weight = a.data;
            }
            if (!position || !normal || !joint || !weight)
                return "missing normals or bone weights";
            auto *m = part.material;
            std::string name = partName(m);
            int tint = 0;
            while (tint < int(tints.size()) && tints[tint].name != name)
                tint++;
            if (tint == int(tints.size())) {
                const float white[] = {1, 1, 1}, *c = m && m->has_pbr_metallic_roughness
                                                          ? m->pbr_metallic_roughness.base_color_factor
                                                          : white;
                tints.push_back({name, {srgb(c[0]), srgb(c[1]), srgb(c[2]), 255}});
            }
            auto *view = m && m->has_pbr_metallic_roughness ? m->pbr_metallic_roughness.base_color_texture.texture : nullptr;
            if (view && view->image && picture && view->image != picture)
                return "use one texture for the entire character";
            if (view && view->image)
                picture = view->image;
            else
                plainPart = true;
            int first = points.size();
            if (first + position->count > 65535)
                return "too many vertices";
            for (size_t i = 0; i < position->count; i++) {
                V rest, up;
                float w[4] = {}, share[Bones] = {};
                unsigned id[4] = {};
                cgltf_accessor_read_float(position, i, &rest.x, 3);
                cgltf_accessor_read_float(normal, i, &up.x, 3);
                cgltf_accessor_read_float(weight, i, w, 4);
                cgltf_accessor_read_uint(joint, i, id, 4);
                Point v{};
                float total = 0;
                for (int j = 0; j < 4; j++)
                    if (w[j] > 0 && id[j] < skin.size()) {
                        if (owner[id[j]] == Unknown) {
                            const char *lost = node.skin->joints[id[j]]->name;
                            return std::string("mesh attached to an unknown bone: ") + (lost ? lost : "?");
                        }
                        Matrix turn = skin[id[j]];
                        v.rest += Vector3Transform(rest, turn) * w[j];
                        turn.m12 = turn.m13 = turn.m14 = 0;
                        v.normal += Vector3Transform(up, turn) * w[j];
                        share[owner[id[j]]] += w[j];
                        total += w[j];
                    }
                if (total <= 0)
                    return "vertices without bone weights";
                v.rest = v.rest / total;
                v.normal = Vector3Normalize(v.normal);
                int best[4];
                for (int &b : best) {
                    b = std::max_element(share, share + Bones) - share;
                    w[&b - best] = share[b] / total;
                    share[b] = 0;
                }
                if (w[1] <= 0)
                    best[1] = best[0];
                if (depth(best[1]) > depth(best[0])) {
                    std::swap(best[0], best[1]);
                    std::swap(w[0], w[1]);
                }
                v.a = best[0], v.b = best[1], v.c = best[2], v.d = best[3];
                v.blend = w[1] / (w[0] + w[1]);
                v.third = w[2], v.fourth = w[3];
                v.tint = tint;
                if (uv)
                    cgltf_accessor_read_float(uv, i, &v.uv.x, 2);
                points.push_back(v);
            }
            size_t count = part.indices ? part.indices->count : position->count;
            for (size_t i = 0; i < count; i++)
                faces.push_back(first + (part.indices ? cgltf_accessor_read_index(part.indices, i) : i));
        }
    }
    if (faces.empty())
        return "file contains no mesh";
    if (picture && plainPart)
        return "missing material texture, use the same image for every material";
    // Every body has the height of the built-in one. The height in metres comes from its stats.
    float low = 1e9f, high = -1e9f, heel = 1e9f, face = -1e9f;
    for (auto &v : points)
        low = std::min(low, v.rest.y), high = std::max(high, v.rest.y);
    float scale = 1.793f / std::max(.001f, high - low);
    V centre{0, low - .003f / scale, rig.ankle.z};
    for (auto key : {&Rig::hip, &Rig::knee, &Rig::ankle, &Rig::ball, &Rig::chest, &Rig::neck, &Rig::shoulder, &Rig::elbow,
                     &Rig::wrist})
        rig.*key = (rig.*key - centre) * scale;
    for (auto key : {&Rig::thigh, &Rig::shin, &Rig::upper, &Rig::fore})
        rig.*key *= scale;
    rig.neck.x = 0;
    for (auto &v : points) {
        v.rest = (v.rest - centre) * scale;
        if (v.a == Foot || v.a == Foot + 5)
            heel = std::min(heel, v.rest.z - rig.ankle.z);
    }
    float eyes = rig.neck.y + (1.793f - rig.neck.y) * .57f;
    for (auto &v : points)
        if (v.a == Head && fabsf(v.rest.y - eyes) < .04f)
            face = std::max(face, v.rest.z);
    rig.heel = std::clamp(heel + .006f, -.12f, -.02f);
    rig.eyes = {0, eyes, face > 0 ? face - .004f : rig.neck.z + .12f};
    float legs = (rig.thigh + rig.shin) / (.435f + .418f);
    if (legs < .75f || legs > 1.3f)
        return "leg proportions outside the supported range (75% to 130% of base model)";
    if (rig.ankle.y < .02f || rig.chest.y < rig.hip.y + .2f || rig.upper < .1f || rig.fore < .1f)
        return "misplaced bones, compare with modelos/base.glb";
    // Clips use proportions, so they are read with the rig in the scale of the file.
    error = readClips(from, measure(from), clips);
    if (!error.empty())
        return error;
    if (picture) {
        if (!picture->buffer_view)
            return "embed the texture in the file";
        auto *bytes = cgltf_buffer_view_data(picture->buffer_view);
        bool jpeg = picture->mime_type && strstr(picture->mime_type, "jp");
        image = LoadImageFromMemory(jpeg ? ".jpg" : ".png", bytes, picture->buffer_view->size);
        if (!image.data)
            return "unsupported texture format, use PNG";
        constexpr int most = 1024; // Old cards have little memory.
        if (int big = std::max(image.width, image.height); big > most)
            ImageResize(&image, std::max(1, image.width * most / big), std::max(1, image.height * most / big));
    }
    return {};
}
