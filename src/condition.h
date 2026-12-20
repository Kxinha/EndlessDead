#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>

// How the character is, besides the life. Every bar is in percent and full is good. Nothing in the game
// changes them yet: only the screen exists.
namespace need {
enum { Food, Water, Sleep, Breath, Calm, Courage, Painless, Mood, Warmth, Dryness, Stomach, Immunity, Feverless, Load,
       BodyWeight, Count };
}
struct NeedName {
    const char *bar, *effect; // Of the bar, and of what appears when it falls.
};
constexpr NeedName needNames[need::Count] = {
    {"Alimentação", "Fome"}, {"Hidratação", "Sede"}, {"Descanso", "Sono"}, {"Fôlego", "Cansaço"}, {"Calma", "Estresse"},
    {"Coragem", "Pânico"}, {"Sem dor", "Dor"}, {"Humor", "Tristeza"}, {"Temperatura", "Frio ou calor"}, {"Secura", "Molhado"},
    {"Estômago", "Enjoo"}, {"Imunidade", "Infecção"}, {"Sem febre", "Febre"}, {"Carga", "Sobrecarga"},
    {"Peso corporal", "Peso ruim"}};
constexpr int needParts = 5; // Sections of a bar.

struct Condition {
    float level[need::Count];
    Condition() { std::fill(level, level + need::Count, 100.f); }
    // Sections lost, from 0 to 4. The effect appears from 1, below 80%.
    int effect(int i) const { return std::clamp(needParts - 1 - int(floorf(level[i] * needParts / 100)), 0, needParts - 1); }
};
inline int findNeed(const char *effect) { // -1 if unknown.
    for (int i = 0; i < need::Count; i++)
        if (!strcmp(effect, needNames[i].effect))
            return i;
    return -1;
}
