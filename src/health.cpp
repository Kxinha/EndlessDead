#include "health.h"
#include <algorithm>
#include <cstring>

#define PAIR(name) "Right " name, "Left " name
static const char *const parts[] = {"Head", "Neck", "Chest", "Abdomen", "Hips", PAIR("upper arm"), PAIR("forearm"),
                                    PAIR("hand"), PAIR("thigh"), PAIR("shin"), PAIR("foot")};
static const char *const bones[] = {
    "Skull", "Jaw", "Cervical spine", "Thoracic spine", "Lumbar spine", "Sternum", "Pelvis",
    PAIR("clavicle"), PAIR("scapula"), PAIR("humerus"), PAIR("radius"), PAIR("ulna"),
    "Right hand bones", "Left hand bones", PAIR("femur"), PAIR("kneecap"), PAIR("tibia"), PAIR("fibula"), PAIR("foot bones"),
    PAIR("rib 1"), PAIR("rib 2"), PAIR("rib 3"), PAIR("rib 4"),
    PAIR("rib 5"), PAIR("rib 6"), PAIR("rib 7"), PAIR("rib 8"),
    PAIR("rib 9"), PAIR("rib 10"), PAIR("rib 11"), PAIR("rib 12")};
static const char *const organs[] = {"Brain", "Trachea", "Heart", "Liver", "Stomach", "Spleen", "Small intestine",
                                     "Large intestine", "Bladder", PAIR("lung"), PAIR("kidney")};
#undef PAIR
static_assert(sizeof parts / sizeof *parts == part::Count && sizeof bones / sizeof *bones == bone::Count &&
              sizeof organs / sizeof *organs == organ::Count, "one name per place");

void Health::hurt(Layer layer, int place, float severity) {
    severity = std::clamp(severity, .05f, 1.f);
    auto same = [&](const Wound &w) { return layer != SkinLayer && w.layer == layer && w.place == place; };
    auto old = std::find_if(wounds.begin(), wounds.end(), same);
    if (old == wounds.end())
        wounds.push_back({layer, uint8_t(place), severity});
    else
        old->severity = std::min(1.f, old->severity + severity);
    recount();
}
void Health::heal(size_t wound) {
    if (wound < wounds.size())
        wounds.erase(wounds.begin() + long(wound));
    recount();
}
float Health::worst(Layer layer, int place) const {
    float most = 0;
    for (const Wound &w : wounds)
        if (w.layer == layer && w.place == place)
            most = std::max(most, w.severity);
    return most;
}
// How much more a wound here takes from the life than one in an arm.
static float vital(const Wound &w) {
    if (w.layer == OrganLayer)
        return w.place == organ::Brain || w.place == organ::Heart || w.place == organ::Trachea ? 3 : 1;
    if (w.layer == BoneLayer)
        return w.place == bone::Skull || w.place == bone::Cervical ? 2 : 1;
    return w.place == part::Neck ? 2 : 1;
}
// Provisional: there is no bleeding yet. Each wound takes a slice of the life. Zero is dead.
void Health::recount() {
    life = 100 - sickness;
    for (const Wound &w : wounds)
        life -= w.severity * 20 * vital(w);
    life = std::max(life, 0.f);
}
int placeCount(Layer layer) {
    return layer == SkinLayer ? int(part::Count) : layer == BoneLayer ? int(bone::Count) : int(organ::Count);
}
const char *placeName(Layer layer, int place) {
    return (layer == SkinLayer ? parts : layer == BoneLayer ? bones : organs)[place];
}
int partOf(Layer layer, int place) {
    if (layer == SkinLayer)
        return place;
    if (layer == OrganLayer)
        return place == organ::Brain ? part::Head : place == organ::Trachea ? part::Neck : place == organ::Bladder ? part::Hips
               : place == organ::Heart || place == organ::Lung || place == organ::Lung + 1 ? part::Chest : part::Belly;
    constexpr uint8_t single[] = {part::Head, part::Head, part::Neck, part::Chest, part::Belly, part::Chest, part::Hips};
    constexpr uint8_t pairs[] = {part::Chest, part::Chest, part::UpperArm, part::Forearm, part::Forearm, part::Hand,
                                 part::Thigh, part::Shin, part::Shin, part::Shin, part::Foot};
    if (place < bone::Clavicle)
        return single[place];
    const int pair = (place - bone::Clavicle) / 2;
    return place >= bone::Rib || pair < 2 ? part::Chest : pairs[pair] + (place - bone::Clavicle) % 2;
}
const char *woundName(Layer layer) {
    return layer == SkinLayer ? "Wound" : layer == BoneLayer ? "Fracture" : "Organ damage";
}
const char *severityName(float s) { return s < .3f ? "Mild" : s < .55f ? "Moderate" : s < .8f ? "Severe" : "Critical"; }
bool findPlace(const char *name, Layer &layer, int &place) {
    for (int l = 0; l < Layers; l++)
        for (int i = 0; i < placeCount(Layer(l)); i++)
            if (!strcmp(name, placeName(Layer(l), i))) {
                layer = Layer(l), place = i;
                return true;
            }
    return false;
}
