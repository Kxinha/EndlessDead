#pragma once
#include "items.h"

// What the clothes of one character protect, in percent, for each region. Layers add up without reaching 100:
// each one stops its part of what went through the others.
struct Protection {
    float of[guard::Count][region::Count];
    Protection(const Items &items, uint32_t who) {
        for (auto &line : of)
            for (float &open : line)
                open = 1;
        items.each([&](ItemId, const Item &item) {
            const ItemType &t = itemTypes[item.type];
            if (!dressed(item, who))
                return;
            for (int g = 0; g < guard::Count; g++)
                for (int r = 0; r < region::Count; r++)
                    if (t.covers & region::bit(r))
                        of[g][r] *= 1 - t.guards[g] * .01f;
        });
        for (auto &line : of)
            for (float &open : line)
                open = 100 * (1 - open);
    }
    // Worn in its own place. In the hands it covers nothing.
    static bool dressed(const Item &item, uint32_t who) {
        const ItemType &t = itemTypes[item.type];
        return t.covers && item.place.kind == Place::Worn && item.place.id == who && !inHand(item.place.slot) && t.fits(item.place.slot);
    }
};
