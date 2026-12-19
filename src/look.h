#pragma once
#include <algorithm>
#include <cstdio>
#include <string>

// Values and comments live in look.def.
struct Look {
#define LOOK(name, value, low, high) float name = value;
#include "look.def"
#undef LOOK
    // Reads the text of look.def again. Returns an empty text or the first error.
    std::string parse(const std::string &text) {
        Look fresh;
        for (size_t at = 0; (at = text.find("\nLOOK(", at)) != std::string::npos; at++) {
            char key[32];
            float number;
            if (sscanf(text.c_str() + at, "\nLOOK(%31[a-zA-Z], %f", key, &number) != 2)
                return "look.def: linha inválida";
            std::string want = key;
            bool known = false;
#define LOOK(name, value, low, high)                                                                         \
    if (want == #name)                                                                                       \
        fresh.name = std::clamp(number, low, high), known = true;
#include "look.def"
#undef LOOK
            if (!known)
                return "look.def: nome desconhecido " + want;
        }
        fresh.bubbleOuter = std::max(fresh.bubbleOuter, fresh.bubbleClear + .01f);
        *this = fresh;
        return {};
    }
};
