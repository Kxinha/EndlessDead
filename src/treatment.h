#pragma once
#include "condition.h"
#include "health.h"
#include "items.h"

// How much the character needs each thing an item can treat. Zero is no need, 100 is the worst.
struct Urgency {
    uint8_t of[need::Count + 1] = {}; // The last one is need::Wounds.
    Urgency() = default;
    Urgency(const Condition &condition, const Health &health) {
        for (int i = 0; i < need::Count; i++)
            if (condition.effect(i))
                of[i] = uint8_t(100 - condition.level[i]);
        for (const Wound &w : health.wounds)
            of[need::Wounds] = std::max(of[need::Wounds], uint8_t(std::clamp(w.severity * 100, 1.f, 100.f)));
    }
    bool operator==(const Urgency &o) const { return std::equal(of, of + need::Count + 1, o.of); }
    bool any() const { return *std::max_element(of, of + need::Count + 1) > 0; }
    // The most urgent need this item treats, or the first one when none is needed now. -1 if it treats nothing.
    int reason(const ItemType &type) const {
        int best = -1;
        for (int i = 0; i <= need::Count; i++)
            if ((type.treats & need::bit(i)) && (best < 0 || of[i] > of[best]))
                best = i;
        return best;
    }
};
