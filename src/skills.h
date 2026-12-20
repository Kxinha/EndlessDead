#pragma once
#include "regions.h"
#include <algorithm>

// What the character learns by doing, with the numbers of Project Zomboid: ten levels, each one asking for more XP,
// and multipliers for talent, books and the world. Efficiency follows
// the mod Efficiency Skill 2 instead. Levels change nothing in the game yet.
namespace skill {
enum { Fitness, Strength, Efficiency, Running, Lightfoot, Nimble, Sneaking, Axe, LongBlunt, ShortBlunt, LongBlade, ShortBlade, Spear, Maintenance,
       Farming, Animals, Carpentry, Carving, Cooking, Electrical, FirstAid, Knapping, Masonry, Metalworking, Mechanics, Pottery,
       Tailoring, Welding, Aiming, Reloading, Fishing, Foraging, Tracking, Trapping, Count };
enum Group { Passive, Agility, Combat, Crafting, Firearm, Survival, Groups };
}
constexpr const char *skillGroups[skill::Groups] = {"PASSIVAS", "MOBILIDADE", "COMBATE", "FABRICAÇÃO", "ARMAS DE FOGO", "SOBREVIVÊNCIA"};
struct SkillInfo {
    const char *name;
    skill::Group group; // Skills of a group are together in the table.
    const char *about;
};
constexpr SkillInfo skillTable[skill::Count] = { // Same order as above.
    {"Condicionamento", skill::Passive, "Fôlego e recuperação. Treina correndo."},
    {"Força", skill::Passive, "Peso que carrega e força dos golpes. Treina andando com mais da metade do peso."},
    {"Eficiência", skill::Passive, "Rapidez em ações que levam tempo, como mover itens e fabricar."},
    {"Corrida", skill::Agility, "Velocidade ao correr. Treina correndo."},
    {"Passos leves", skill::Agility, "Menos barulho ao se mover. Treina andando agachado."},
    {"Destreza", skill::Agility, "Mover-se em postura de combate. Treina andando com ela."},
    {"Furtividade", skill::Agility, "Passar sem ser visto."},
    {"Machados", skill::Combat, "Golpes com machados."},
    {"Contundentes longos", skill::Combat, "Golpes com tacos, pés de cabra e marretas."},
    {"Contundentes curtos", skill::Combat, "Golpes com martelos, canos e cassetetes."},
    {"Lâminas longas", skill::Combat, "Golpes com facões e espadas."},
    {"Lâminas curtas", skill::Combat, "Golpes com facas."},
    {"Lanças", skill::Combat, "Golpes com lanças."},
    {"Manutenção", skill::Combat, "Armas que demoram mais para quebrar."},
    {"Agricultura", skill::Crafting, "Plantar, cuidar e colher."},
    {"Cuidado com animais", skill::Crafting, "Criar e tratar animais."},
    {"Carpintaria", skill::Crafting, "Construir com madeira."},
    {"Entalhe", skill::Crafting, "Esculpir madeira e osso."},
    {"Culinária", skill::Crafting, "Preparar comida melhor."},
    {"Elétrica", skill::Crafting, "Aparelhos, fiação e geradores."},
    {"Primeiros socorros", skill::Crafting, "Tratar ferimentos."},
    {"Lascamento", skill::Crafting, "Ferramentas de pedra."},
    {"Alvenaria", skill::Crafting, "Construir com tijolo e pedra."},
    {"Metalurgia", skill::Crafting, "Forjar peças de metal."},
    {"Mecânica", skill::Crafting, "Consertar veículos."},
    {"Cerâmica", skill::Crafting, "Moldar e queimar argila."},
    {"Costura", skill::Crafting, "Remendar e reforçar roupas."},
    {"Soldagem", skill::Crafting, "Unir metal com maçarico."},
    {"Pontaria", skill::Firearm, "Acertar com armas de fogo."},
    {"Recarga", skill::Firearm, "Recarregar mais rápido."},
    {"Pesca", skill::Survival, "Pegar peixes."},
    {"Coleta", skill::Survival, "Achar comida e materiais na natureza."},
    {"Rastreamento", skill::Survival, "Seguir pegadas de animais."},
    {"Armadilhas", skill::Survival, "Pegar animais pequenos."}};
inline int findSkill(const char *name) { // -1 if unknown.
    for (int i = 0; i < skill::Count; i++)
        if (!strcmp(name, skillTable[i].name))
            return i;
    return -1;
}

struct Skills {
    static constexpr int levels = 10;
    struct Study { // Multiplies the XP only while the level being learned is one of these.
        float times = 1;
        uint8_t from = 0, to = 0;
        bool helps(int learning) const { return times != 1 && learning >= from && learning <= to; }
    };
    uint8_t level[skill::Count] = {};
    float xp[skill::Count] = {}; // Of the level being learned.
    uint8_t talent[skill::Count] = {}; // From 0 to 3, given by the profession and traits.
    Study books[skill::Count], magazines[skill::Count];
    float world = 1; // Chosen for the whole game.

    Skills() { level[skill::Fitness] = level[skill::Strength] = 5, level[skill::Efficiency] = 3; }

    // XP from a level to the next one.
    static float needed(int i, int level) {
        constexpr float common[levels] = {75, 150, 300, 750, 1500, 3000, 4500, 6000, 7500, 9000},
                        passive[levels] = {1500, 3000, 6000, 9000, 18000, 30000, 60000, 90000, 120000, 150000},
                        efficiency[levels] = {1000, 2000, 4000, 6000, 12000, 20000, 40000, 60000, 80000, 100000};
        const int at = std::clamp(level, 0, levels - 1); // Named: g++ 12 loses a temporary used as index here.
        return (i == skill::Efficiency ? efficiency : skillTable[i].group == skill::Passive ? passive : common)[at];
    }
    bool full(int i) const { return level[i] >= levels; }
    // Without talent almost everything is learned at a quarter of the pace.
    float natural(int i) const {
        if (i == skill::Fitness || i == skill::Strength)
            return 1;
        constexpr float pace[] = {.25f, 1, 1.33f, 1.66f}, running[] = {1, 1.25f, 1.33f, 1.66f};
        const int at = std::min<int>(talent[i], 3);
        return (i == skill::Running ? running : pace)[at];
    }
    float multiplier(int i) const {
        const int learning = level[i] + 1;
        const float book = books[i].helps(learning) ? books[i].times : 1,
                    magazine = magazines[i].helps(learning) ? magazines[i].times : 1;
        return natural(i) * book * magazine * world;
    }
    // XP of one action, before the multipliers.
    void earn(int i, float amount) {
        if (full(i))
            return;
        xp[i] += amount * multiplier(i);
        while (!full(i) && xp[i] >= needed(i, level[i]))
            xp[i] -= needed(i, level[i]++);
        if (full(i))
            xp[i] = 0;
    }
};
