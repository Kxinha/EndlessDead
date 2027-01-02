#pragma once
#include "bytes.h"
#include <deque>

// The way between two computers, over datagrams that may get lost, arrive twice or change their order. Two things go
// through it: messages, which always arrive, once and in order, whatever their length (a map has a megabyte), and
// pictures of a moment, which are sent once because a newer one is always coming. They share the same packets. It knows
// nothing of sockets nor of the game: src/session.cpp carries the packets. Times are seconds of this computer.
class Link {
  public:
    static constexpr size_t packet = 1200; // Bytes. Every VPN takes it in one piece.
    static constexpr size_t head = 20;     // Of each packet: 10 of them here, and the first 7 of the session.
    static constexpr size_t slice = 1000;  // The messages are cut in pieces of this much.
    static constexpr int window = 256;     // Pieces on their way at once, at the most.
    static constexpr uint32_t longest = 8 << 20; // Bytes of one message.

    std::deque<std::vector<uint8_t>> inbox; // Messages that arrived whole. Whoever reads them takes them out.

    void open(double now) { *this = {}, heard = sentAt = now; }
    void send(const std::vector<uint8_t> &message) {
        for (uint32_t n = uint32_t(message.size());; n >>= 7) { // Its length goes first.
            queue.push_back(uint8_t(n > 127 ? (n & 127) | 128 : n));
            if (n < 128)
                break;
        }
        queue.insert(queue.end(), message.begin(), message.end());
    }
    // Writes the next packet, with the picture in it, or returns false when there is nothing to send now. Call it until
    // then, but give the picture only once. A picture has up to packet - head bytes.
    bool pack(Encoder &out, double now, const std::vector<uint8_t> *picture = nullptr) {
        // Which ones came before one that is still missing, a bit for each.
        uint8_t have[window / 8] = {}, wide = 0;
        for (int i = 0; i < window - 1; i++)
            if (!early[(next + 1 + i) % window].empty())
                have[i / 8] |= uint8_t(1 << i % 8), wide = uint8_t(i / 8 + 1);
        size_t room = packet - head - wide - (picture ? std::min(picture->size(), packet - head - wide) : 0);
        std::vector<Piece *> going;
        for (size_t i = 0; going.size() < 255 && room > 64; i++) {
            if (i == flying.size() && !cut())
                break;
            Piece &p = flying[i];
            if (p.arrived || !due(p, now))
                continue;
            if (p.data.size() + 4 > room)
                break;
            room -= p.data.size() + 4;
            going.push_back(&p);
        }
        const bool owes = news >= 4 || (news && now - sentAt > .012);
        if (going.empty() && !picture && !owes && now - sentAt < .1)
            return false;
        uint16_t stamp = ticks(now), held = echo < 0 ? 0xffff : uint16_t(std::min(now - echoAt, 60.) * 1000), last = uint16_t(echo < 0 ? 0 : echo);
        uint8_t count = uint8_t(going.size());
        out.u16(stamp), out.u16(last), out.u16(held), out.u16(next), out.u8(wide), out.u8(count);
        for (int i = 0; i < wide; i++)
            out.u8(have[i]);
        for (Piece *p : going) {
            uint16_t size = uint16_t(p->data.size());
            out.u16(p->number), out.u16(size);
            out.bytes.insert(out.bytes.end(), p->data.begin(), p->data.end());
            lost += p->tries > 0;
            p->sent = now, p->tries++, p->hurry = false;
        }
        if (picture)
            out.bytes.insert(out.bytes.end(), picture->begin(), picture->end());
        sentAt = now, news = 0;
        return true;
    }
    // Takes a packet. What is left in the reader is the picture. False: it makes no sense.
    bool unpack(Decoder &in, double now) {
        uint16_t stamp, last, held, until;
        uint8_t have[window / 8] = {}, wide, count;
        in.u16(stamp), in.u16(last), in.u16(held), in.u16(until), in.u8(wide), in.u8(count);
        for (int i = 0; i < wide && !in.bad; i++)
            in.u8(have[i % (window / 8)]);
        if (in.bad || wide > window / 8)
            return false;
        heard = now;
        if (echo < 0 || int16_t(stamp - uint16_t(echo)) > 0)
            echo = stamp, echoAt = now;
        if (held != 0xffff)
            measure(float(uint16_t(ticks(now) - last - held)) * .001f);
        arrived(until, have, now);
        for (int i = 0; i < count; i++) {
            uint16_t number, size;
            in.u16(number), in.u16(size);
            if (in.bad || !size || size > slice || in.left() < size)
                return false;
            news++;
            const int ahead = int16_t(number - next);
            if (ahead >= 0 && ahead < window && early[number % window].empty())
                early[number % window].assign(in.at, in.at + size);
            in.at += size;
        }
        for (auto *p = &early[next % window]; !p->empty(); p = &early[++next % window]) {
            stream.insert(stream.end(), p->begin(), p->end());
            p->clear();
        }
        return deliver();
    }
    double quiet(double now) const { return now - heard; } // Seconds without news.
    float rtt() const { return trip; }                    // Seconds, there and back.
    size_t waiting() const { return queue.size() + flying.size() * slice; } // About how many bytes are still to arrive there.
    size_t arriving() const { return stream.size(); }                          // And how many came of a message that is not whole.
    int again() const { return lost; }                                         // Pieces sent more than once.

  private:
    struct Piece {
        uint16_t number;
        std::vector<uint8_t> data;
        double sent = 0;
        int tries = 0;
        bool arrived = false, hurry = false; // Hurry: one sent after it arrived first, so it was lost.
    };
    std::deque<uint8_t> queue; // Of messages, not cut yet.
    std::deque<Piece> flying;
    uint16_t number = 0;       // Of the next piece.
    float share = 16;          // How many may fly now.
    double cutAt = -9;         // When that last went down.
    float trip = .1f, swing = .05f, best = 9; // There and back: now, how much it changes, and the shortest one lately.
    bool measured = false;
    std::vector<uint8_t> early[window], stream;
    size_t used = 0; // Of the stream.
    uint16_t next = 0;
    int news = 0, lost = 0; // Pieces that came since the last packet sent.
    int echo = -1;
    double echoAt = 0, heard = 0, sentAt = 0;

    static uint16_t ticks(double now) { return uint16_t(uint64_t(now * 1000)); }
    bool cut() {
        if (queue.empty() || int(flying.size()) >= std::min(int(share), window))
            return false;
        const size_t n = std::min(queue.size(), slice);
        flying.push_back({number++, {queue.begin(), queue.begin() + long(n)}});
        queue.erase(queue.begin(), queue.begin() + long(n));
        return true;
    }
    bool due(const Piece &p, double now) const {
        return !p.tries || p.hurry || now - p.sent > std::min(2.f, std::clamp(trip + 4 * swing + .02f, .05f, 1.f) * float(1 << std::min(p.tries - 1, 4)));
    }
    void measure(float seconds) {
        if (seconds > 30) // The clock went around.
            return;
        if (!measured)
            measured = true, trip = seconds, swing = seconds / 2;
        swing += (fabsf(seconds - trip) - swing) / 4;
        trip += (seconds - trip) / 8;
        best = std::min(seconds, best + .0005f * (trip - best));
    }
    // The packets wait in line somewhere on the way: more of them would only make the line longer.
    bool crowded() const { return trip > best + std::max(.03f, .5f * best); }
    void arrived(uint16_t until, const uint8_t *have, double now) {
        double latest = -9;
        for (Piece &p : flying) {
            const int at = int16_t(p.number - until);
            if (p.arrived || at == 0 || at >= window || (at > 0 && !(have[(at - 1) / 8] >> (at - 1) % 8 & 1)))
                continue;
            p.arrived = true;
            latest = std::max(latest, p.sent);
            share = std::min<float>(window, share + (crowded() ? 1 / share : share < 32 ? 1 : .125f));
        }
        while (!flying.empty() && flying.front().arrived)
            flying.pop_front();
        bool missing = false;
        for (Piece &p : flying)
            if (!p.arrived && p.tries && p.sent + std::max(.01f, trip / 4) < latest)
                missing = p.hurry = true;
        if (missing && now - cutAt > trip) // Some get lost on any Wi-Fi: that alone is no reason to go much slower.
            cutAt = now, share = std::max(8.f, share * (crowded() ? .6f : .9f));
    }
    bool deliver() {
        for (;;) {
            uint32_t size = 0;
            size_t at = used;
            int shift = 0;
            bool whole = false;
            for (; at < stream.size() && !whole; shift += 7) {
                if (shift > 28)
                    return false;
                whole = stream[at] < 128;
                size |= uint32_t(stream[at++] & 127) << shift;
            }
            if (whole && size > longest)
                return false;
            if (!whole || stream.size() - at < size)
                break;
            inbox.emplace_back(stream.begin() + long(at), stream.begin() + long(at + size));
            used = at + size;
        }
        if (used)
            stream.erase(stream.begin(), stream.begin() + long(used)), used = 0;
        return true;
    }
};
