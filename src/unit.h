#pragma once
#include "house.h"
#include "units.h"

// One part of a storey of a tall building: a flat, an office suite, a lobby. It is laid, furnished and checked
// like a house of a single floor (src/house.h), inside walls that belong to the storey: the outer ones and the
// corridor. What it gives are the lines of a scene, in the coordinates it was given.
namespace housegen {
struct Unit : House {
    const UnitPlan &what;
    Rect at;
    int doorFrom, doorTo; // Where the corridor touches it, along its side.
    bool glazed;          // Walls of glass instead of windows.
    int taste;            // Picks the colours of the whole building.
    // toCorridor: the side of the door. facade: the outer sides, with windows.
    Unit(const UnitPlan &p, Rect place, Side toCorridor, int from, int to, std::array<bool, 4> facade, bool glass, int colours,
         unsigned layout);
    // Walls, doors and windows, always the same for a layout seed. False when the plan does not fit.
    bool shape(bool mirror);
    // Furniture, colours and items. False when something a room needs did not fit.
    bool settle(unsigned seed);
    std::string why; // The first thing that did not fit, for the tests.
    const std::vector<std::string> &lines() const { return floors[Street].text; }

  private:
    std::vector<int> fit(const char *text, int total);
    std::vector<Use> uses;
    Use useOf(char letter) const;
    void lay(bool mirror);
    void addWalls();
    void addLinks();
    void entry(char letter, char type);
    void addGlass();
    void colours();
    void furnish();
    bool complete();
    // Several pieces that only make sense together. All of them, or none.
    struct Piece {
        Kind kind;
        int x, z, turn, width = 0, depth = 0;
    };
    bool group(const Space &room, const std::vector<Piece> &pieces);
    // Pieces side by side along a wall, as many as fit from most down to one.
    int run(Kind kind, const Space &room, int most, int clearance, int gap = 0, bool windows = false);
    void hang(const Space &room); // A whiteboard.
    // Shelves back to back in rows across the room, from a distance of the wall, with aisles of a width between them.
    void aisles(const Space &room, Kind kind, int from, int aisle);
    // Desks with their chairs side by side against a wall. Returns how many.
    int posts(const Space &room, int most);
    // One piece after the other down the middle of the room, or pairs of them back to back.
    void island(const Space &room, Kind kind, int most, int gap, bool pairs);
    // Rooms, src/unit_rooms.cpp.
    void desks(const Space &room);
    void meeting(const Space &room);
    void boss(const Space &room, bool two);
    void rest(const Space &room);
    void servers(const Space &room);
    void files(const Space &room);
    void copy(const Space &room);
    void front(const Space &room);
    void stalls(const Space &room, bool men);
    void gym(const Space &room);
    void party(const Space &room);
    void washers(const Space &room);
    void tables(const Space &room);
    void hearing(const Space &room);
    void tellers(const Space &room);
    void lobby(const Space &room);
    void shop(const Space &room);
    void mail(const Space &room);
    void cell(const Space &room);
    void security(const Space &room);
    void classroom(const Space &room);
    void firstAid(const Space &room);
    void power(const Space &room);
    void water(const Space &room);
    void workshop(const Space &room);
    void machines(const Space &room);
    // Coordinates along the room: u its long axis and v across, from its corner. Turns: 0 faces +v and 2 faces -v,
    // 1 and 3 face -u and +u.
    struct Axes {
        Rect in;
        bool x;
        int length() const { return x ? in.w() : in.d(); }
        int width() const { return x ? in.d() : in.w(); }
        Piece at(Kind kind, int u, int v, int facing, int along = 0, int across = 0) const;
    };
    static Axes axes(const Space &room);
};
// The plans of a list for one kind of place.
template <size_t N> std::vector<const UnitPlan *> plansFor(const UnitPlan (&list)[N], Where where) {
    std::vector<const UnitPlan *> out;
    for (const UnitPlan &p : list)
        if (p.where == where)
            out.push_back(&p);
    return out;
}
} // namespace housegen
