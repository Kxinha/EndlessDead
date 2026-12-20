#pragma once
#include <cstdint>
#include <cstring>

// Parts of the body that clothes cover, smaller than the ones of src/health.h. In pairs, the right side of the
// character comes first. Every map of the health page (temperature, insulation, protection) uses these.
namespace region {
enum : uint8_t { Head, Face, Neck, Chest, Belly, Groin, Shoulder, UpperArm = Shoulder + 2, Elbow = UpperArm + 2,
                 Forearm = Elbow + 2, Hand = Forearm + 2, Thigh = Hand + 2, Knee = Thigh + 2, Shin = Knee + 2,
                 Foot = Shin + 2, Count = Foot + 2 };
constexpr uint32_t bit(int i) { return 1u << i; }
constexpr uint32_t both(int i) { return 3u << i; }
}
constexpr const char *regionNames[region::Count] = {
    "Cabeça", "Rosto", "Pescoço", "Peito", "Abdômen", "Virilha", "Ombro direito", "Ombro esquerdo", "Braço direito",
    "Braço esquerdo", "Cotovelo direito", "Cotovelo esquerdo", "Antebraço direito", "Antebraço esquerdo", "Mão direita",
    "Mão esquerda", "Coxa direita", "Coxa esquerda", "Joelho direito", "Joelho esquerdo", "Canela direita",
    "Canela esquerda", "Pé direito", "Pé esquerdo"};
inline int findRegion(const char *name) { // -1 if unknown.
    for (int i = 0; i < region::Count; i++)
        if (!strcmp(name, regionNames[i]))
            return i;
    return -1;
}
namespace guard { // What clothes protect from.
enum : uint8_t { Cold, Wind, Water, Bullets, Cuts, Count };
}
