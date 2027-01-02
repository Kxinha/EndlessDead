#pragma once
#include "udp.h"
#include <vector>

// A bad network on purpose, to play and to test with (--lag): each datagram arrives later, some much later than others,
// and some never. Over another Mail, and the same numbers always lose the same ones.
struct Weather : Mail {
    float delay = 0, swing = 0, loss = 0; // Seconds each way, seconds more at random, and the part that gets lost.
    Mail *under = nullptr;
    double now = 0; // Whoever uses it keeps the time.
    unsigned seed = 1;

    bool send(const Address &to, const uint8_t *data, size_t size) override {
        if (!delay && !swing && !loss)
            return under->send(to, data, size);
        if (roll() < loss)
            return true;
        going.push_back({now + delay + swing * roll(), to, {data, data + size}});
        return true;
    }
    void carry() { // What is due goes on.
        for (size_t i = 0; i < going.size();)
            if (going[i].at <= now) {
                under->send(going[i].to, going[i].data.data(), going[i].data.size());
                going[i] = going.back(), going.pop_back();
            } else
                i++;
    }
    int receive(Address &from, uint8_t *data, size_t room) override {
        carry();
        return under->receive(from, data, room);
    }

  private:
    struct Parcel {
        double at;
        Address to;
        std::vector<uint8_t> data;
    };
    std::vector<Parcel> going;
    float roll() {
        seed = seed * 1664525u + 1013904223u;
        return float(seed >> 8) / 16777216.f;
    }
};
