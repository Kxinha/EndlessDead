#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

// Life and wounds of one character. In pairs, the right side of the character comes first.
namespace part { // Of the skin, as in the miniature.
enum : uint8_t { Head, Neck, Chest, Belly, Hips, UpperArm, Forearm = UpperArm + 2, Hand = Forearm + 2, Thigh = Hand + 2,
                 Shin = Thigh + 2, Foot = Shin + 2, Count = Foot + 2 };
}
namespace bone {
enum : uint8_t { Skull, Jaw, Cervical, Thoracic, Lumbar, Sternum, Pelvis, Clavicle, Scapula = Clavicle + 2,
                 Humerus = Scapula + 2, Radius = Humerus + 2, Ulna = Radius + 2, Hand = Ulna + 2, Femur = Hand + 2,
                 Patella = Femur + 2, Tibia = Patella + 2, Fibula = Tibia + 2, Foot = Fibula + 2, Rib = Foot + 2,
                 Count = Rib + 24 }; // Twelve pairs of ribs, from the top.
}
namespace organ {
enum : uint8_t { Brain, Trachea, Heart, Liver, Stomach, Spleen, SmallBowel, LargeBowel, Bladder, Lung, Kidney = Lung + 2,
                 Count = Kidney + 2 };
}
enum Layer : uint8_t { SkinLayer, BoneLayer, OrganLayer, Layers };
struct Wound {
    Layer layer;
    uint8_t place; // One of the names above, of that layer.
    float severity; // From 0 to 1.
};
struct Health {
    float life = 100; // Percent.
    float sickness = 0; // What an infection took of it (src/clinch.h).
    std::vector<Wound> wounds; // Oldest first.

    // A bone or an organ has one wound, which gets worse. The skin can have many.
    void hurt(Layer layer, int place, float severity);
    void heal(size_t wound);
    void sicken(float percent) { sickness = percent, recount(); }
    float worst(Layer layer, int place) const; // Zero when whole.

  private:
    void recount();
};
int placeCount(Layer layer);
const char *placeName(Layer layer, int place); // In English.
int partOf(Layer layer, int place);               // Part of the skin over it.
const char *woundName(Layer layer);
const char *severityName(float severity);
// Finds "Left femur" in any layer. False if unknown.
bool findPlace(const char *name, Layer &layer, int &place);
