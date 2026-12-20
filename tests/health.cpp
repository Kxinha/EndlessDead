#undef NDEBUG
#include "../src/health.h"
#include <cassert>
#include <cstring>
#include <set>
#include <string>
int main() {
    std::set<std::string> names;
    for (int l = 0; l < Layers; l++)
        for (int i = 0; i < placeCount(Layer(l)); i++) {
            const char *name = placeName(Layer(l), i);
            assert(names.insert(name).second); // No two places share a name.
            Layer layer;
            int place;
            assert(findPlace(name, layer, place) && layer == l && place == i);
            const int over = partOf(Layer(l), i);
            assert(over >= 0 && over < part::Count);
            // The side never changes between a bone and the skin over it.
            auto ends = [](const char *text, const char *end) {
                size_t n = strlen(text), m = strlen(end);
                return n >= m && !strcmp(text + n - m, end);
            };
            const char *skin = placeName(SkinLayer, over);
            for (auto side : {"direito", "direita", "esquerdo", "esquerda"})
                if (ends(skin, side))
                    assert(strstr(name, std::string(side, 6).c_str()));
        }
    assert(partOf(BoneLayer, bone::Femur + 1) == part::Thigh + 1 && partOf(BoneLayer, bone::Foot) == part::Foot);
    assert(partOf(BoneLayer, bone::Rib + 23) == part::Chest && partOf(OrganLayer, organ::Kidney) == part::Belly);
    Layer layer;
    int place;
    assert(!findPlace("Asa", layer, place));

    Health h;
    assert(h.life == 100 && h.worst(BoneLayer, bone::Skull) == 0);
    h.hurt(BoneLayer, bone::Skull, .4f);
    h.hurt(BoneLayer, bone::Skull, .4f);
    assert(h.wounds.size() == 1 && h.worst(BoneLayer, bone::Skull) == .8f);
    h.hurt(BoneLayer, bone::Skull, 5);
    assert(h.worst(BoneLayer, bone::Skull) == 1);
    h.hurt(SkinLayer, part::Chest, .2f);
    h.hurt(SkinLayer, part::Chest, .6f);
    assert(h.wounds.size() == 3 && h.worst(SkinLayer, part::Chest) == .6f && h.life < 100);
    for (int i = 0; i < 20; i++)
        h.hurt(SkinLayer, part::Belly, 1);
    assert(h.life == 1);
    h.heal(999);
    while (!h.wounds.empty())
        h.heal(0);
    assert(h.life == 100);
}
