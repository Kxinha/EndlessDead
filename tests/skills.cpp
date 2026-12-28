#undef NDEBUG
#include "../src/simulation.h"
#include <cassert>

static bool is(float a, float b) { return fabsf(a - b) < .01f; }
int main() {
    for (int i = 0; i < skill::Count; i++) {
        assert(findSkill(skillTable[i].name) == i && skillTable[i].about[0]);
        assert(!i || skillTable[i].group == skillTable[i - 1].group || skillTable[i].group == skillTable[i - 1].group + 1);
    }
    assert(findSkill("Wing") < 0);

    Skills s;
    constexpr int wood = skill::Carpentry;
    assert(s.level[skill::Strength] == 5 && !s.level[wood] && is(s.multiplier(wood), .25f) && is(s.multiplier(skill::Fitness), 1));
    assert(s.level[skill::Efficiency] == 3 && is(s.multiplier(skill::Efficiency), .25f));
    assert(is(Skills::needed(skill::Efficiency, 3), 6000) && is(Skills::needed(skill::Strength, 3), 9000) && is(Skills::needed(wood, 3), 750));
    s.earn(wood, 100);
    assert(!s.level[wood] && is(s.xp[wood], 25));
    s.talent[wood] = 1;
    s.earn(wood, 50); // Exactly one level.
    assert(s.level[wood] == 1 && is(s.xp[wood], 0));
    s.books[wood] = {3, 1, 2}, s.magazines[wood] = {1.5f, 1, 2}, s.world = 2;
    assert(is(s.multiplier(wood), 9));
    s.world = 1;
    s.earn(wood, 40); // 180 XP: 150 of the level and 30 of the next, that the book does not teach.
    assert(s.level[wood] == 2 && is(s.xp[wood], 30) && is(s.multiplier(wood), 1));
    s.books[wood] = {5, 5, 6}; // Too early.
    assert(is(s.multiplier(wood), 1));
    s.earn(wood, 1e6f);
    assert(s.full(wood) && s.xp[wood] == 0);
    s.earn(wood, 10);
    assert(s.level[wood] == 10 && s.xp[wood] == 0);

    // What the character already does teaches something, and standing still does not.
    auto after = [](Command c) {
        Simulation game;
        game.world.limits = {-500, -500, 500, 500};
        game.start(0, 0, 90);
        for (int i = 0; i < 120 * 60; i++)
            game.step(c);
        return game.skills;
    };
    Command c{1, 0, 90, false};
    Skills idle = after({0, 0, 90, false}), walk = after(c);
    for (int i = 0; i < skill::Count; i++)
        assert(!idle.xp[i] && !walk.xp[i]);
    c.pace = Running;
    Skills run = after(c);
    assert(run.xp[skill::Running] > 4 && run.xp[skill::Running] < 5.1f && is(run.xp[skill::Running], run.xp[skill::Fitness]) && !run.xp[skill::Nimble]);
    c.pace = Walking, c.ready = true;
    assert(after(c).xp[skill::Nimble] > 1);
    c.ready = false, c.stance = Crouching;
    Skills low = after(c);
    assert(low.xp[skill::Lightfoot] > 1 && !low.xp[skill::Running]);
}
