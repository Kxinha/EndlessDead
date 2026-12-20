#pragma once
#include "items.h"

// What is selected in the inventory window: whole stacks, or some units of an open stack.
// Units are equal, so only how many matters in the end. The numbers are the lines the player sees.
struct Selection {
    struct Unit {
        ItemId item;
        int number; // From 1.
    };
    std::vector<ItemId> items;
    std::vector<Unit> units; // An item without units here is selected whole.

    bool has(ItemId id) const { return std::find(items.begin(), items.end(), id) != items.end(); }
    int part(ItemId id) const { // Units selected. Zero is the whole stack.
        return int(std::count_if(units.begin(), units.end(), [&](const Unit &u) { return u.item == id; }));
    }
    bool has(ItemId id, int unit) const { // Unit zero is the whole stack.
        const bool listed = std::any_of(units.begin(), units.end(), [&](const Unit &u) { return u.item == id && u.number == unit; });
        return has(id) && (listed || !part(id));
    }
    void clear() { items.clear(), units.clear(); }
    void add(ItemId id, int unit = 0) {
        if (has(id, unit))
            return;
        if (!has(id))
            items.push_back(id);
        if (unit)
            units.push_back({id, unit});
        else
            dropUnits(id);
    }
    void only(ItemId id, int unit = 0) { clear(), add(id, unit); }
    void range(ItemId id, int from, int to) {
        clear();
        for (int i = std::min(from, to); i <= std::max(from, to); i++)
            units.push_back({id, i});
        items.push_back(id);
    }
    void remove(ItemId id, int unit, int count) { // Count: of the whole stack.
        if (unit && !part(id))
            for (int i = 1; i <= count; i++)
                units.push_back({id, i});
        if (unit)
            units.erase(std::remove_if(units.begin(), units.end(), [&](const Unit &u) { return u.item == id && u.number == unit; }), units.end());
        if (unit && part(id))
            return;
        dropUnits(id);
        items.erase(std::remove(items.begin(), items.end(), id), items.end());
    }
    void forgetParts() { // After sending them away: the units left are others.
        while (!units.empty())
            remove(units.back().item, 0, 0);
    }
    // A stack may shrink while some of its last units are selected: others take their place.
    void shrink(const Items &world) {
        for (Unit &u : units)
            if (const Item *item = world.get(u.item); item && u.number > item->count) {
                int free = item->count;
                while (free && has(u.item, free))
                    free--;
                u.number = free;
            }
        units.erase(std::remove_if(units.begin(), units.end(), [&](const Unit &u) { return !u.number || !world.get(u.item); }), units.end());
        items.erase(std::remove_if(items.begin(), items.end(), [&](ItemId id) { return !world.get(id); }), items.end());
    }

  private:
    void dropUnits(ItemId id) {
        units.erase(std::remove_if(units.begin(), units.end(), [&](const Unit &u) { return u.item == id; }), units.end());
    }
};
