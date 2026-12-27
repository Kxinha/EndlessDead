#include "solids.h"
#include "raymath.h"
#include "rlgl.h"
#include <cstddef>
#include <cstring>

bool Solids::Key::operator==(const Key &o) const {
    return id == o.id && box.x == o.box.x && box.z == o.box.z && box.right == o.box.right && box.front == o.box.front &&
           height == o.height && halfW == o.halfW && halfD == o.halfD && c == o.c && s == o.s && flags == o.flags &&
           visual == o.visual && piece == o.piece && turn == o.turn && eye == o.eye && extra == o.extra;
}
Faces &Solids::fresh() {
    if (used == spare.size())
        spare.emplace_back();
    spare[used].clear();
    return spare[used++];
}
void Solids::begin(const Pass &p, bool keep) {
    pass = p;
    keeping = keep;
    parts.clear();
    keys.clear();
    runs.clear();
    used = 0;
}
void Solids::add(const Part &p) {
    const Fixture &o = p.piece;
    if (runs.empty() || runs.back().id != p.id || !keeping) {
        runs.push_back({p.id, parts.size(), 0, used});
        if (!keeping)
            fresh();
    }
    runs.back().count++;
    parts.push_back(p);
    if (keeping)
        keys.push_back({p.id, o.box, p.height, o.halfW, o.halfD, o.c, o.s, o.flags, o.visual, o.piece, o.turn,
                        uint8_t(eyeSide(o, pass)), uint8_t(p.glass | p.bare << 1)});
}
void Solids::loose(const Faces &faces) {
    runs.push_back({0, 0, 0, used});
    fresh() = faces;
}
void Solids::again(const Vision &vision, float opacity) {
    if (!last->all.empty())
        send(vision, opacity);
}
void Solids::draw(const Vision &vision, float opacity) {
    if (runs.empty())
        return;
    stale.clear();
    for (size_t i = 0; i < runs.size(); ++i) {
        const Run &r = runs[i];
        if (!r.count)
            continue;
        if (keeping) {
            if (r.id >= kept.size())
                kept.resize(r.id + 1);
            Kept &k = kept[r.id];
            if (k.keys.size() == r.count && std::equal(k.keys.begin(), k.keys.end(), keys.begin() + r.first))
                continue;
            k.keys.assign(keys.begin() + r.first, keys.begin() + r.first + r.count);
        }
        stale.push_back(int(i));
    }
    auto faces = [&](const Run &r) -> Faces & { return keeping && r.count ? kept[r.id].faces : spare[r.slot]; };
    Jobs &jobs = Jobs::shared();
    // Each piece writes only its own list. A few at a time: some have hundreds of faces and some have six.
    jobs.each(int(stale.size()), 4, [&](int n) {
        const Run &r = runs[stale[n]];
        Pass own = pass;
        own.out = &faces(r);
        own.out->clear();
        for (size_t i = r.first; i < r.first + r.count; ++i) {
            const Part &part = parts[i];
            own.bare = part.bare;
            own.joints = pass.joints + part.joints.first, own.jointCount = part.joints.count;
            own.skirts = pass.skirts + part.joints.skirtFirst, own.skirtCount = part.joints.skirtCount;
            drawFixture(part.piece, part.height, part.glass, own);
        }
    });
    last = keeping ? &whole : &loosely;
    Faces &all = last->all;
    // Most frames show the same pieces as the one before: then the card already has them.
    bool same = keeping && stale.empty() && order.size() == runs.size();
    at.resize(runs.size());
    size_t total = 0;
    for (size_t i = 0; i < runs.size(); ++i) {
        const Faces &f = faces(runs[i]);
        at[i] = total, total += f.size();
        same = same && order[i] == runs[i].id && total <= all.size() &&
               (runs[i].count || f.empty() || !memcmp(all.data() + at[i], f.data(), f.size() * sizeof(Vertex)));
    }
    if (!same || total != all.size()) {
        all.resize(total);
        last->fresh = true;
        jobs.each(int(runs.size()), 256, [&](int i) {
            const Faces &f = faces(runs[i]);
            if (!f.empty())
                memcpy(all.data() + at[i], f.data(), f.size() * sizeof(Vertex));
        });
        if (keeping) {
            order.clear();
            for (const Run &r : runs)
                order.push_back(r.id);
        }
    }
    if (keeping)
        made = int(stale.size()), corners = 0;
    corners += int(total);
    if (total)
        send(vision, opacity);
}
// Raylib's own batch copies every corner once more and holds 8192 of them. This is the same draw, state and
// shader, from a buffer of any size.
void Solids::send(const Vision &vision, float opacity) {
    static_assert(sizeof(Vertex) == 36, "no gaps between corners");
    rlDrawRenderBatchActive();
    if (!indices) {
        std::vector<unsigned short> order;
        for (int q = 0; q + 3 < most; q += 4)
            for (int k : {0, 1, 2, 0, 2, 3})
                order.push_back((unsigned short)(q + k));
        indices = rlLoadVertexBufferElement(order.data(), int(order.size() * sizeof(short)), false);
        rlDisableVertexBufferElement();
    }
    auto &[all, buffers, arrays, sizes, turn, fresh] = *last;
    if (fresh)
        turn = (turn + 1) % turns;
    if (!arrays[turn])
        arrays[turn] = rlLoadVertexArray(); // Zero on cards without vertex arrays: bound by hand every time.
    rlEnableVertexArray(arrays[turn]);
    const size_t bytes = all.size() * sizeof(Vertex);
    if (sizes[turn] < bytes) {
        if (buffers[turn])
            rlUnloadVertexBuffer(buffers[turn]);
        sizes[turn] = bytes + bytes / 2;
        buffers[turn] = rlLoadVertexBuffer(nullptr, int(sizes[turn]), true);
    }
    if (fresh)
        rlUpdateVertexBuffer(buffers[turn], all.data(), int(bytes), 0);
    fresh = false;
    vision.bindSolids(opacity);
    const Shader &s = vision.solid;
    rlSetUniformMatrix(s.locs[SHADER_LOC_MATRIX_MVP], MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection()));
    const int places[] = {s.locs[SHADER_LOC_VERTEX_POSITION], s.locs[SHADER_LOC_VERTEX_TEXCOORD01],
                          s.locs[SHADER_LOC_VERTEX_NORMAL], s.locs[SHADER_LOC_VERTEX_COLOR]};
    const int counts[] = {3, 2, 3, 4};
    const size_t offsets[] = {offsetof(Vertex, x), offsetof(Vertex, u), offsetof(Vertex, nx), offsetof(Vertex, color)};
    for (int first = 0; first < int(all.size()); first += most) {
        rlEnableVertexBuffer(buffers[turn]);
        for (int k = 0; k < 4; ++k)
            if (places[k] >= 0) {
                rlSetVertexAttribute(places[k], counts[k], k == 3 ? RL_UNSIGNED_BYTE : RL_FLOAT, k == 3, sizeof(Vertex),
                                     int(first * sizeof(Vertex) + offsets[k]));
                rlEnableVertexAttribute(places[k]);
            }
        rlEnableVertexBufferElement(indices);
        rlDrawVertexArrayElements(0, std::min(most, int(all.size()) - first) / 4 * 6, nullptr);
    }
    if (!arrays[turn])
        for (int k = 0; k < 4; ++k)
            if (places[k] >= 0)
                rlDisableVertexAttribute(places[k]);
    rlDisableVertexArray();
    rlDisableVertexBuffer();
    rlDisableVertexBufferElement();
    vision.releaseSolids();
}
void Solids::forget() {
    kept.clear();
    order.clear();
}
void Solids::close() {
    for (Sent *sent : {&whole, &loosely}) {
        for (int i = 0; i < turns; ++i) {
            if (sent->buffers[i])
                rlUnloadVertexBuffer(sent->buffers[i]);
            if (sent->arrays[i])
                rlUnloadVertexArray(sent->arrays[i]);
        }
        *sent = {};
    }
    if (indices)
        rlUnloadVertexBuffer(indices);
    indices = 0;
    forget();
}
