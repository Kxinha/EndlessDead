#pragma once
#include "jobs.h"
#include "props.h"
#include "vision.h"

// The walls and furniture of one frame. Making their faces costs far more than drawing them, and almost nothing
// changes from a frame to the next: each piece keeps its faces until something it is made from changes (its
// flags, its height in the cutaway, the side the eyes are on). What did change is made again on every core, and
// the whole list goes to the card in one piece.
struct Solids {
    // One thing to draw, in order. A wall in the cutaway is several parts with the same id.
    struct Part {
        ObjectId id;
        Fixture piece;
        float height;
        bool glass, bare;    // bare: without the wall around a door or window (Pass::bare).
        Joints::Span joints; // Of this wall or opening, in Pass::joints. They never change within a map.
    };
    // keep: remembers the faces. Off for the few see-through parts, which are sorted and mixed every frame.
    void begin(const Pass &pass, bool keep = true);
    void add(const Part &part);
    void loose(const Faces &faces); // Small things made by the caller, in their place in the order.
    // Makes what is missing and draws it all. Between begin and end of the 3D camera.
    void draw(const Vision &vision, float opacity);
    void again(const Vision &vision, float opacity); // The same faces as the last draw.
    void forget(); // The pieces are others: a new scene or the next storey.
    void close();
    int made = 0, corners = 0; // Of the last frame: pieces made again and vertices drawn, for the panel.

  private:
    struct Key {
        ObjectId id;
        Box box;
        float height, halfW, halfD, c, s;
        unsigned flags;
        uint16_t visual;
        uint8_t piece, turn, eye, extra;
        bool operator==(const Key &o) const;
    };
    struct Kept {
        std::vector<Key> keys;
        Faces faces;
    };
    struct Run { // Parts of one piece, or loose faces. slot: the list of faces when they are not kept by id.
        ObjectId id;
        size_t first, count, slot;
    };
    bool keeping = true;
    Pass pass;
    std::vector<Part> parts;
    std::vector<Key> keys;
    std::vector<Run> runs;
    std::vector<Faces> spare; // Faces of this frame only, reused.
    Faces &fresh();
    size_t used = 0;
    std::vector<Kept> kept; // By object id.
    std::vector<int> stale;
    std::vector<size_t> at;
    // The card may still be reading what the last frame sent: a few buffers take turns.
    static constexpr int turns = 3, most = 65536; // most: corners per draw with 16-bit indices.
    struct Sent {
        Faces all;
        unsigned buffers[turns]{}, arrays[turns]{};
        size_t sizes[turns]{};
        int turn = 0;
        bool fresh = false; // Not on the card yet.
    };
    Sent whole, loosely;   // The kept pieces, and what is made every frame.
    Sent *last = &whole;   // Of the last draw.
    std::vector<ObjectId> order; // Of the pieces in whole: with the same ones and nothing made again, it is still right.
    unsigned indices = 0;
    void send(const Vision &vision, float opacity);
};
