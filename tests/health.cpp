#undef NDEBUG
#include "../src/condition.h"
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
            const char *skin = placeName(SkinLayer, over);
            for (auto side : {"Right ", "Left "})
                if (!strncmp(skin, side, strlen(side)))
                    assert(!strncmp(name, side, strlen(side)));
        }
    assert(partOf(BoneLayer, bone::Femur + 1) == part::Thigh + 1 && partOf(BoneLayer, bone::Foot) == part::Foot);
    assert(partOf(BoneLayer, bone::Rib + 23) == part::Chest && partOf(OrganLayer, organ::Kidney) == part::Belly);
    Layer layer;
    int place;
    assert(!findPlace("Wing", layer, place));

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
    assert(h.life == 0);
    h.heal(999);
    while (!h.wounds.empty())
        h.heal(0);
    assert(h.life == 100);

    Health head, arm; // The same wound is worse in the head.
    head.hurt(OrganLayer, organ::Brain, .5f), arm.hurt(BoneLayer, bone::Humerus, .5f);
    assert(head.life < arm.life && arm.life < 100);

    Condition c; // Each section lost makes the effect worse, and only below the first one.
    for (int i = 0; i < need::Count; i++)
        assert(!c.effect(i) && findNeed(needNames[i]) == i);
    constexpr float levels[] = {80, 79, 60, 59, 20, 19, 0};
    constexpr int effects[] = {0, 1, 1, 2, 3, 4, 4};
    for (int i = 0; i < 7; i++) {
        c.level[need::Water] = levels[i];
        assert(c.effect(need::Water) == effects[i]);
    }
    assert(findNeed("Wing") < 0);
}
