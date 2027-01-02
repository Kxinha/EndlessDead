#pragma once
#include "build.h"
#include "items.h"

// What one character does with items: a queue of timed moves and the quick bar.
// The window, and later the network, only send orders. Every rule is checked here.
struct Order {
    ItemId item = 0;
    int count = 0; // Zero is the whole stack.
    Place to;
    bool alone = false; // A two-handed item into the main hand leaves the other hand as it is.
};
struct Carrier {
    static constexpr int quickSlots = 10, longest = 400; // Orders waiting.
    static constexpr float floorReach = 1.5f, furnitureReach = 1.1f; // Metres.

    uint32_t who = 0;
    float x = 0, z = 0, angle = 0; // Copied from the character at every step.
    ItemId quick[quickSlots] = {}; // Shortcuts: the item stays where it is.
    std::string notice;            // Why the last order failed.
    float noticeTime = 0;

    void order(const Order &o);
    void cancel();
    // Draws the item of a shortcut, or puts it back if it is already in the hands. Other: into the other hand,
    // keeping what the main hand holds.
    void use(const Items &items, int slot, bool other = false);
    void assign(const Items &items, int slot, ItemId item); // Only items on the body.
    void step(Items &items, const World &world, float px, float pz, float facing);

    bool reaches(const Items &items, const World &world, Place place) const;
    static Storage storage(const World &world, Place place);
    // Turns Body and Nearby into a real place. None, with the reason, when nothing fits.
    Place choose(const Items &items, const World &world, const Order &o, const char *&why) const;
    // Null when the order could start now.
    const char *refuse(const Items &items, const World &world, const Order &o) const;
    static float seconds(const Items &items, ItemId item, int count, Place to);
    // Seconds to reach a place on the body: a holster or a sling are at hand, a backpack is not.
    static float reach(int slot);

    const std::vector<Order> &orders() const { return queue; } // The first one is in progress.
    float progress() const { return total > 0 ? std::min(1.f, elapsed / total) : 0; }

    // With friends, in a computer that follows another one (src/session.h): when its time is over, a move is asked for and
    // waits for the answer.
    bool asks = false;
    enum Answer : uint8_t { Nothing, Wanted, Waiting } answer = Nothing;
    Order wanted() const { return {queue.front().item, queue.front().count, target}; } // The move that is asked for.
    void granted(ItemId now, Place from, bool whole); // It was done: what the item is now, where it was, and if all of it went.
    void refused(const Items &items, const char *why);

  private:
    std::vector<Order> queue;
    Place target, handOrigin[2]; // Drawing a second item must not overwrite the first one's return slot.
    Place origin(Place from) const {
        return from.kind == Place::Worn && inHand(from.slot) ? handOrigin[from.slot == OffHand] : Place{};
    }
    float elapsed = 0, total = 0;
    unsigned seen = 0, drops = 0;
    bool begin(Items &items, const World &world);
    void finish(Items &items, const World &world);
    void finished(const Order &o, ItemId now, Place from, bool whole);
    float waited = 0;
    void fail(const Items &items, const char *why);
    Place stow(const Items &items, const World &world, ItemId item, Place wish) const;
    Place spot(const World &world) const;
};
