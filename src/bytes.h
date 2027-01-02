#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

// Numbers to bytes and back, the same on every computer. Encoder and Decoder have the same functions, so one text
// describes both ways (src/bodies.h). What arrives may come from anybody: a Decoder never passes its end, and once
// something is wrong everything it gives is zero, and bad stays true.
struct Encoder {
    static constexpr bool writes = true;
    std::vector<uint8_t> bytes;
    bool bad = false;

    void raw(uint32_t v, int count) {
        for (int i = 0; i < count; i++)
            bytes.push_back(uint8_t(v >> 8 * i));
    }
    void u8(uint8_t &v) { raw(v, 1); }
    void u16(uint16_t &v) { raw(v, 2); }
    void u32(uint32_t &v) { raw(v, 4); }
    // Small numbers take one byte. Never below zero.
    template <class T> void number(T &v, uint32_t = 0xffffffff) {
        uint32_t n = uint32_t(v);
        for (; n > 127; n >>= 7)
            raw((n & 127) | 128, 1);
        raw(n, 1);
    }
    void flag(bool &v) { raw(v, 1); }
    void real(float &v) {
        uint32_t n;
        memcpy(&n, &v, 4);
        raw(n, 4);
    }
    // In equal steps from low to high, so the middle and both ends arrive exact.
    void near(float &v, float low, float high) { raw(uint32_t(std::lround(std::clamp((v - low) / (high - low), 0.f, 1.f) * 254)), 1); }
    void fine(float &v, float low, float high) { raw(uint32_t(std::lround(std::clamp((v - low) / (high - low), 0.f, 1.f) * 65534)), 2); }
    void turn(float &v) { fine(v, -3.14159265f, 3.14159265f); } // Radians.
    void text(std::string &s, uint32_t most) {
        uint32_t n = std::min(uint32_t(s.size()), most);
        number(n);
        bytes.insert(bytes.end(), s.begin(), s.begin() + n);
    }
};
struct Decoder {
    static constexpr bool writes = false;
    const uint8_t *at = nullptr, *end = nullptr;
    bool bad = false;

    Decoder(const uint8_t *data, size_t size) : at(data), end(data + size) {}
    explicit Decoder(const std::vector<uint8_t> &data) : Decoder(data.data(), data.size()) {}
    size_t left() const { return size_t(end - at); }
    uint32_t raw(int count) {
        if (bad || left() < size_t(count)) {
            bad = true;
            return 0;
        }
        uint32_t v = 0;
        for (int i = 0; i < count; i++)
            v |= uint32_t(*at++) << 8 * i;
        return v;
    }
    void u8(uint8_t &v) { v = uint8_t(raw(1)); }
    void u16(uint16_t &v) { v = uint16_t(raw(2)); }
    void u32(uint32_t &v) { v = raw(4); }
    template <class T> void number(T &v, uint32_t most = 0xffffffff) {
        uint32_t n = 0;
        for (int shift = 0;; shift += 7) {
            const uint32_t b = raw(1);
            if (shift > 28 || bad)
                bad = true;
            else
                n |= (b & 127) << shift;
            if (bad || b < 128)
                break;
        }
        bad = bad || n > most;
        v = T(bad ? 0 : n);
    }
    void flag(bool &v) { v = raw(1) == 1; }
    void real(float &v) {
        const uint32_t n = raw(4);
        memcpy(&v, &n, 4);
        if (!std::isfinite(v))
            bad = true, v = 0;
    }
    void near(float &v, float low, float high) { v = spread(raw(1), 254, low, high); }
    void fine(float &v, float low, float high) { v = spread(raw(2), 65534, low, high); }
    void turn(float &v) { fine(v, -3.14159265f, 3.14159265f); }
    void text(std::string &s, uint32_t most) {
        uint32_t n = 0;
        number(n, most);
        s.clear();
        if (bad || left() < n) {
            bad = true;
            return;
        }
        s.assign(reinterpret_cast<const char *>(at), n);
        at += n;
    }

  private:
    float spread(uint32_t n, uint32_t steps, float low, float high) const {
        return bad ? 0 : low + (high - low) * (float(std::min(n, steps)) / float(steps));
    }
};
