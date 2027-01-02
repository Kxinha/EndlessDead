#pragma once
#include "bytes.h"

// Makes a long text shorter for the way: what was already said is replaced by where and how long. The text of a tower goes
// from a megabyte to a fifth of it. Unpacking checks everything, because it may come from anybody.
inline std::vector<uint8_t> pack(const std::string &text) {
    Encoder out;
    uint32_t size = uint32_t(text.size());
    out.number(size);
    std::vector<int> seen(1 << 16, -1);
    auto key = [&](size_t i) {
        uint32_t v;
        memcpy(&v, text.data() + i, 4);
        return v * 2654435761u >> 16;
    };
    size_t from = 0, i = 0;
    auto flush = [&](size_t until, uint32_t length, uint32_t back) { // Letters as they are, and then a repetition.
        uint32_t plain = uint32_t(until - from);
        out.number(plain);
        out.bytes.insert(out.bytes.end(), text.begin() + long(from), text.begin() + long(until));
        out.number(length);
        if (length)
            out.number(back);
    };
    while (i + 4 <= text.size()) {
        const uint32_t k = key(i);
        const int last = seen[k];
        seen[k] = int(i);
        size_t length = 0;
        if (last >= 0)
            while (i + length < text.size() && text[size_t(last) + length] == text[i + length])
                length++;
        if (length < 5) {
            i++;
            continue;
        }
        flush(i, uint32_t(length), uint32_t(i - size_t(last)));
        for (size_t j = i + 1; j < i + length && j + 4 <= text.size(); j += 3)
            seen[key(j)] = int(j);
        i += length, from = i;
    }
    flush(text.size(), 0, 0);
    return out.bytes;
}
// False when it makes no sense.
inline bool unpack(Decoder &in, std::string &text, uint32_t most = 8 << 20) {
    uint32_t size = 0;
    in.number(size, most);
    text.clear();
    text.reserve(in.bad ? 0 : size);
    while (!in.bad) {
        uint32_t plain = 0, length = 0, back = 0;
        in.number(plain, size - uint32_t(text.size()));
        if (in.bad || in.left() < plain)
            break;
        text.append(reinterpret_cast<const char *>(in.at), plain);
        in.at += plain;
        in.number(length, size - uint32_t(text.size()));
        if (!length)
            return !in.bad && text.size() == size;
        in.number(back, uint32_t(text.size()));
        if (in.bad || !back)
            break;
        for (uint32_t i = 0; i < length; i++)
            text += text[text.size() - back];
    }
    text.clear();
    in.bad = true;
    return false;
}
