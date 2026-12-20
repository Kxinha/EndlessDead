#include "health.h"
#include <algorithm>
#include <cstring>

#define MALE(name) name " direito", name " esquerdo"
#define FEMALE(name) name " direita", name " esquerda"
static const char *const parts[] = {"Cabeça", "Pescoço", "Peito", "Abdômen", "Quadril", MALE("Braço"), MALE("Antebraço"),
                                    FEMALE("Mão"), FEMALE("Coxa"), FEMALE("Canela"), MALE("Pé")};
static const char *const bones[] = {
    "Crânio", "Mandíbula", "Coluna cervical", "Coluna torácica", "Coluna lombar", "Esterno", "Bacia",
    FEMALE("Clavícula"), FEMALE("Escápula"), MALE("Úmero"), MALE("Rádio"), FEMALE("Ulna"),
    "Ossos da mão direita", "Ossos da mão esquerda", MALE("Fêmur"), FEMALE("Patela"), FEMALE("Tíbia"), FEMALE("Fíbula"), MALE("Ossos do pé"),
    FEMALE("1ª costela"), FEMALE("2ª costela"), FEMALE("3ª costela"), FEMALE("4ª costela"),
    FEMALE("5ª costela"), FEMALE("6ª costela"), FEMALE("7ª costela"), FEMALE("8ª costela"),
    FEMALE("9ª costela"), FEMALE("10ª costela"), FEMALE("11ª costela"), FEMALE("12ª costela")};
static const char *const organs[] = {"Cérebro", "Traqueia", "Coração", "Fígado", "Estômago", "Baço", "Intestino delgado",
                                     "Intestino grosso", "Bexiga", MALE("Pulmão"), MALE("Rim")};
#undef MALE
#undef FEMALE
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
// Provisional: there is no damage, bleeding or death yet. Each wound takes a fixed slice of the life.
void Health::recount() {
    life = 100;
    for (const Wound &w : wounds)
        life -= w.severity * 20;
    life = std::max(life, 1.f);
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
    return layer == SkinLayer ? "Ferida" : layer == BoneLayer ? "Osso quebrado" : "Órgão danificado";
}
const char *severityName(float s) { return s < .3f ? "Leve" : s < .55f ? "Moderado" : s < .8f ? "Grave" : "Crítico"; }
bool findPlace(const char *name, Layer &layer, int &place) {
    for (int l = 0; l < Layers; l++)
        for (int i = 0; i < placeCount(Layer(l)); i++)
            if (!strcmp(name, placeName(Layer(l), i))) {
                layer = Layer(l), place = i;
                return true;
            }
    return false;
}
