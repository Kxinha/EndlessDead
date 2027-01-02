#undef NDEBUG
#include "../src/listener.h"
#include "../src/scene.h"
#include "../src/towergen.h"
#include "../src/housegen.h"
#include "raylib.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>

// The sounds, without a sound card: what the mixer writes is measured here.
namespace {
const std::string assets = SOURCE_DIR "/assets";
int faults = 0;
void fault(const std::string &what) { fprintf(stderr, "%s\n", what.c_str()), ++faults; }

struct Level {
    float peak = 0, rms = 0, left = 0, right = 0;
};
Level run(SoundMixer &m, float seconds, std::vector<float> *keep = nullptr) {
    Level r;
    double sum = 0, l = 0, rr = 0;
    size_t n = 0;
    std::vector<float> block(1024);
    for (int left = int(seconds * SoundMixer::rate); left > 0; left -= 512) {
        m.render(block.data(), 512);
        for (int i = 0; i < 1024; ++i) {
            assert(std::isfinite(block[i]));
            r.peak = std::max(r.peak, fabsf(block[i]));
            sum += block[i] * block[i], ++n;
            (i & 1 ? rr : l) += block[i] * block[i];
        }
        if (keep)
            keep->insert(keep->end(), block.begin(), block.end());
    }
    r.rms = float(sqrt(sum / n)), r.left = float(l), r.right = float(rr);
    return r;
}
std::string read(const std::string &path) {
    std::ifstream in(path);
    std::ostringstream all;
    all << in.rdbuf();
    return all.str();
}

void recordings() {
    SoundMixer m;
    const std::string error = m.open(assets);
    assert(error.empty());
    m.wait();
    assert(m.ready());
    int files = 0;
    const std::string list = read(assets + "/sounds.txt"), credits = read(assets + "/LICENSE-sounds");
    assert(!credits.empty());
    for (auto &f : std::filesystem::directory_iterator(assets)) {
        const std::string name = f.path().stem().string();
        if (name.rfind("snd_", 0) == 0 && ++files && list.find(" " + name.substr(4)) == std::string::npos)
            fault(name + " is not in sounds.txt");
    }
    // Copies up to 0.9.3 take at most 32 new files in one update.
    if (files > 28)
        fault("too many sound files for the updater of the older versions");
    int all = 0;
    for (int id = 0; id < sound::Count; ++id) {
        const int n = m.takes(sound::Id(id));
        all += n;
        // What happens all the time needs variety. What is heard once in a while, only to exist.
        if (n < (id <= sound::RunMetal ? 7 : id <= sound::DoorClose || (id >= sound::ItemCloth && id <= sound::ItemFloor) ? 4
                 : id >= sound::BetoEffort && id < sound::UndeadManGroan ? id % 2 == sound::BetoEffort % 2 ? 4 : 2
                 : id >= sound::UndeadManGroan && id <= sound::UndeadChoke ? (id - sound::UndeadManGroan) % 3 == 2 ? 2 : 4
                 : id > sound::UndeadChoke && id <= sound::Bite ? id == sound::DyingMan || id == sound::DyingWoman ? 2 : 4
                 : id >= sound::PainMan && id <= sound::Shatter ? 2 : 1))
            fault(std::string(sound::names[id]) + ": too few recordings");
        for (int k = 0; k < n; ++k) {
            m.play(sound::Id(id), k, {1}, true);
            const Level heard = run(m, std::min(m.seconds(sound::Id(id), k), 6.f) + .05f);
            if (heard.peak < .04f || heard.peak > .9f)
                fault(TextFormat("%s %d: peak %.3f", sound::names[id], k, heard.peak));
            if (id < sound::Fridge && m.busy())
                run(m, m.seconds(sound::Id(id), k));
            m.silence();
            for (int v = 0; v < 2000; ++v) // The loops of this test.
                m.stop(v + 1, .01f);
            run(m, .05f);
            assert(!m.busy());
        }
    }
    printf("%d recordings of %d sounds, %.1f MB in memory\n", all, sound::Count, m.bytes() / 1048576.f);
    assert(m.bytes() < 48u << 20);
}
void everythingHasASound() {
    SoundMixer m;
    m.open(assets);
    for (int i = 0; i < itemTypeCount; ++i)
        if (m.takes(itemSound(itemTypes[i])) < 4)
            fault(std::string(itemTypes[i].id) + ": no sound");
    std::set<int> floors;
    for (int tone = 1; tone < SurfaceEnd; ++tone)
        floors.insert(stepSound(tone, false)), assert(m.takes(stepSound(tone, true)) >= 4);
    assert(floors.size() == 8);
    for (int k = 0; k < KindCount; ++k)
        assert(m.takes(lidSounds(k).open) >= 1 && (lidSounds(k).close == sound::None || m.takes(lidSounds(k).close) >= 1));
}
void mixing() {
    SoundMixer m;
    m.open(assets);
    m.wait();
    // Everything at once stays below the limit, and there is no voice for the 41st.
    for (int i = 0; i < 60; ++i)
        m.play(sound::HitBlunt, i % m.takes(sound::HitBlunt), {1});
    assert(m.busy() == SoundMixer::voices);
    assert(run(m, .5f).peak <= .9f);
    run(m, 4);
    assert(!m.busy());
    // Sides, distance and a wall in between.
    m.play(sound::DoorOpen, 0, {1, -1});
    Level a = run(m, 1);
    assert(a.left > 50 * a.right);
    run(m, 5);
    m.play(sound::StepTile, 0, {.5f});
    a = run(m, .6f);
    m.play(sound::StepTile, 0, {.5f, 0, 500});
    const Level wall = run(m, .6f);
    assert(wall.rms < .8f * a.rms && wall.rms > 0);
    // Paused: the game freezes, and goes on from the same point. The interface does not.
    m.play(sound::FarSteps, 0, {1});
    run(m, .3f);
    m.running(false);
    run(m, .4f);
    assert(m.busy() == 1 && run(m, 20).peak == 0 && m.busy() == 1);
    m.play(sound::UiClick, 0, {1}, true);
    assert(run(m, .3f).peak > .01f);
    m.running(true);
    assert(run(m, 1).peak > 0);
    m.silence();
    run(m, .5f);
    assert(!m.busy());
    m.master(0);
    m.play(sound::HitBlunt, 0, {1});
    run(m, .1f);
    assert(run(m, .3f).peak == 0);
    m.master(1);
    run(m, 5);
    // Every place is heard, is not loud, and goes quiet again.
    for (int b = 0; b < bed::Count; ++b) {
        m.ambience(bed::Id(b), 1, 20000, .2f);
        m.wait();
        run(m, 1);
        const Level heard = run(m, 8);
        if (heard.rms < .008f || heard.rms > .2f)
            fault(TextFormat("ambience %s: %.4f", bed::names[b], heard.rms));
        m.ambience(bed::Id(b), 0, 20000, .2f);
        run(m, 2);
        assert(run(m, .2f).peak == 0);
    }
}

// Who speaks with which recordings, from assets/characters.txt.
struct Speakers {
    std::map<std::string, Voice> people;
    std::vector<Voice> undead;
};
const Speakers &speakers() {
    static Speakers all;
    if (!all.undead.empty())
        return all;
    std::istringstream lines(read(assets + "/characters.txt"));
    std::string line, word, name;
    for (bool dead = false; std::getline(lines, line);) {
        std::istringstream in(line.substr(0, line.find('#')));
        if (!(in >> word))
            continue;
        if (word == "character")
            in >> name, dead = false;
        else if (word == "undead")
            dead = true;
        else if (word == "voice") {
            Voice v;
            assert(in >> word && findVoice(word, dead, v));
            if (float speed; in >> speed)
                v.pitch = speed;
            dead ? all.undead.push_back(v) : void(all.people[name] = v);
        }
    }
    return all;
}
struct Heard : Simulation {
    Listener ears;
    Options options;
    Listener::Frame now;
    std::vector<float> *keep = nullptr;
    Heard(const std::string &text) {
        ears.open(assets, false);
        ears.mixer.wait();
        Start s;
        const std::string error = readScene(text, world, s, &items);
        if (!error.empty())
            printf("%s\n", error.c_str());
        assert(error.empty());
        raiseDummies();
        Simulation::start(s.x, s.z, s.aim);
        now.undead = &speakers().undead;
        now.game = this, now.menu = false, now.elapsed = 1 / 60.f;
    }
    // Two simulation steps, one frame.
    Level frame(const Command &a, const Command &b) {
        step(a), step(b);
        ears.frame(now, options);
        std::vector<float> out(735 * 2);
        ears.mixer.render(out.data(), 735);
        Level r;
        for (float s : out)
            r.peak = std::max(r.peak, fabsf(s)), r.rms += s * s;
        r.rms = sqrtf(r.rms / out.size());
        if (keep)
            keep->insert(keep->end(), out.begin(), out.end());
        return r;
    }
};
// The people and the zombies of assets/characters.txt: each one has a voice of its own, heard in the right moments.
void voices() {
    std::map<std::string, Voice> people = speakers().people;
    const std::vector<Voice> &undead = speakers().undead;
    people.erase("woman"); // Only for tests.
    assert(people.size() == 12 && undead.size() == 8);
    std::set<std::pair<int, float>> different;
    std::set<int> recordings;
    for (auto &[who, v] : people)
        recordings.insert(v.first);
    assert(recordings.size() == 12);
    for (const Voice &v : undead)
        different.insert({v.first, v.pitch});
    assert(different.size() == 8);

    // A room with a zombie, first alone with it and then hitting it until it dies.
    const std::string scene = "room -500 -500 500 500\nstart 0 0 90\nzombie 95 0 270\n";
    std::map<int, int> said;
    // What everybody says during a step. A zombie always tells which one it is, and the player never does.
    auto listen = [&](Heard &g, const Command &c) {
        g.noises.clear();
        g.step(c);
        for (const Noise &n : g.noises)
            if (n.id > sound::Count)
                ++said[n.id], assert((n.id <= sound::Dying) == !n.look);
    };
    Heard room(scene);
    room.tame = true;
    assert(room.dummies.size() == 1 && room.dummies[0].undead);
    for (int i = 0; i < 120 * 30; ++i)
        listen(room, {});
    printf("zombie alone for 30 s: %d groans\n", said[sound::Groan]);
    assert(said[sound::Groan] >= 7 && said[sound::Groan] <= 16 && !said[sound::Hurt] && !said[sound::Death]);
    said.clear();
    int blows = 0, fists = 0;
    while (!said[sound::Death] && ++blows < 60)
        for (int i = 0; i < 100; ++i) {
            Command hit;
            hit.aim = 90, hit.ready = true, hit.reach = 1, hit.action = i < 5 ? int(Cross) : int(NoAction);
            listen(room, hit);
            for (const Noise &n : room.noises)
                fists += n.id == sound::HitFist, assert(n.id != sound::HitBlunt);
        }
    printf("beaten to death: %d blows, %d cries, %d groans\n", blows, said[sound::Hurt], said[sound::Groan]);
    assert(fists == said[sound::Hurt] + said[sound::Death]); // Every punch that lands sounds like one, and not like a club.
    assert(said[sound::Death] == 1 && said[sound::Hurt] > 3);
    said.clear();
    for (int i = 0; i < int(3.5f * 120); ++i) // Before the next one comes.
        listen(room, {});
    assert(said.empty());

    // Each finishing move: what is said, by whom, and never by a dead one.
    for (int move = BodySlam; move < Actions; ++move) {
        Heard g(scene);
        g.tame = true;
        g.dummies[0].weaken(40);
        g.dummies[0].zombie.stun = 5;
        said.clear();
        bool silent = true, dead = false;
        for (int i = 0; i < 120 * 4; ++i) {
            Command c;
            c.aim = 90, c.ready = true, c.reach = 1, c.action = i == 0 ? move : int(NoAction);
            listen(g, c);
            for (const Noise &n : g.noises)
                silent = silent && !(dead && n.look && n.id != sound::Death);
            dead = g.dummies[0].player.daze.dead >= 0;
        }
        printf("%s: %d efforts, %d shouts, %d cries, %d chokes, %d deaths\n", finishOf(move).title, said[sound::Effort], said[sound::Shout],
               said[sound::Hurt], said[sound::Choke], said[sound::Death]);
        assert(dead && silent && said[sound::Effort] && said[sound::Shout] == 1 && said[sound::Hurt]);
    }

    // Left alone in the arms of a zombie: it bites, the player shouts, falls ill, coughs and dies, and then nobody speaks for it.
    {
        Heard g(scene);
        said.clear();
        int bites = 0, chews = 0;
        for (int i = 0; i < 120 * 150; ++i) {
            const bool dead = g.dead();
            if (bites >= 2) // Two are enough: the rest is the infection.
                g.tame = true, g.release(), g.infection.progress = std::max(g.infection.progress, .4f);
            listen(g, {});
            for (const Noise &n : g.noises) {
                if (dead)
                    assert(n.id < sound::Effort || n.id > sound::Dying);
                if (n.id == sound::Bite) {
                    ++bites;
                    assert(!dead);
                }
                if (n.id == sound::Chew) {
                    ++chews;
                    assert(dead);
                }
            }
        }
        printf("bitten %d times: %d shouts, %d coughs, %d last breaths\n", bites, said[sound::Shout], said[sound::Cough], said[sound::Dying]);
        assert(bites == 2 && said[sound::Pain] == bites && said[sound::Shout] == bites && chews > 0);
        assert(said[sound::Cough] >= 3 && said[sound::Dying] == 1 && g.cause == Simulation::Infected);
    }

    // A friend (src/guest.h): its steps and its voice come from where it stands, through the same sliders as the ones of the player.
    for (const auto &[id, slider] : {std::pair{sound::StepConcrete, &Options::steps}, {sound::Shout, &Options::character}, {sound::Pain, &Options::character},
                                     {sound::Dying, &Options::character}, {sound::SwingHeavy, &Options::combat}})
        for (const bool on : {true, false}) {
            Heard g("room -500 -500 500 500\nstart 0 0 90\n");
            Options &o = g.options;
            o.ambient = o.horror = o.steps = o.character = o.doors = o.items = o.combat = o.undead = o.echo = 0;
            o.*slider = on ? 80 : 0;
            g.guests.assign(2, {});
            g.guests[1].here = true, g.guests[1].player = standing({}, 2, 0, 0);
            g.now.friends[1] = speakers().people.at("rosa");
            float peak = 0;
            for (int i = 0; i < 60; ++i) {
                if (i == 5)
                    g.noises.push_back({id, 2, 0, 1, 0, 2});
                peak = std::max(peak, g.frame({}, {}).peak);
            }
            assert(on ? peak > .01f : peak == 0);
        }

    // A wound is audible once, through the player slider. The infection draining life is not a new wound.
    for (const char *who : {"beto", "rosa"}) {
        Heard g("room -500 -500 500 500\nstart 0 0 90\n");
        Options &o = g.options;
        o.ambient = o.horror = o.steps = o.doors = o.items = o.combat = o.undead = o.echo = 0;
        g.now.voice = people.at(who);
        for (int percent : {0, 80}) {
            o.character = percent;
            g.injure(SkinLayer, part::Hand, .4f);
            float loud = 0;
            for (int i = 0; i < 100; ++i)
                loud = std::max(loud, g.frame({}, {}).peak);
            assert(percent ? loud > .04f : loud == 0);
        }
        g.infection.bitten();
        for (int i = 0; i < 120; ++i)
            assert(g.frame({}, {}).peak == 0);
        // The mixer sees two simulation steps together. Only the last breath gets through.
        g.injure(SkinLayer, part::Neck, .4f);
        g.noise(sound::Shout);
        g.die(Simulation::Eaten, 0, 1, .3f);
        g.frame({}, {});
        assert(g.ears.mixer.busy() == 1);
        for (int i = 0; i < 180; ++i)
            g.frame({}, {});
        assert(g.ears.mixer.busy() == 0);
    }

    // They reach the ears, each under its own volume. Nothing else is on.
    for (bool mine : {true, false})
        for (int percent : {80, 0}) {
            Heard g(scene);
            g.tame = true;
            Options &o = g.options;
            o.ambient = o.horror = o.steps = o.doors = o.items = o.combat = o.character = o.undead = 0;
            (mine ? o.character : o.undead) = percent;
            g.now.voice = people["marta"];
            float loud = 0;
            for (int i = 0; i < 300; ++i) {
                if (i % 60 == 0)
                    g.noises.push_back({mine ? sound::Shout : sound::Hurt, 1, 0, 1, mine ? 0u : 1u});
                loud = std::max(loud, g.frame({}, {}).peak);
            }
            printf("%s at %d%%: peak %.3f\n", mine ? "voice" : "zombie", percent, loud);
            assert(percent ? loud > .05f : loud == 0);
        }
}
void places() {
    using S = Listener::Scenery;
    std::set<int> beds;
    Heard house(read(assets + "/house.txt"));
    assert(Listener::scenery(house).kind == S::Outside && Listener::scenery(house).bed == bed::Night);
    int tall = 0; // A house with bedrooms upstairs and a basement.
    while (!planHasUpper(tall) || !planHasBasement(tall))
        ++tall;
    Heard storeys(generateHouse(7, nullptr, tall, 1));
    auto every = [&](Heard &g, auto check) {
        for (int n = 0; n < g.world.storeys(); ++n) {
            g.world.selectLevel(n);
            const Box b = g.world.levels[n];
            for (float x = b.x + .25f; x < b.right; x += 1.5f)
                for (float z = b.z + .25f; z < b.front; z += 1.5f) {
                    g.player.x = x, g.player.z = z;
                    const S s = Listener::scenery(g);
                    beds.insert(s.bed);
                    check(n, s, g.rooms[n].at(x, z) > 0 && !outdoors(g.world.tileAt(int(floorf(x / World::tile)), int(floorf(z / World::tile)))));
                }
        }
    };
    auto home = [&](Heard &house) {
        every(house, [&](int n, S s, bool inside) {
        const int height = house.world.heights[n];
        if (inside)
            assert(s.bed == (height < 0 ? bed::Cellar : height ? bed::Upstairs : bed::House));
        else if (house.world.tileAt(int(floorf(house.player.x / World::tile)), int(floorf(house.player.z / World::tile))))
            assert(s.kind == S::Outside);
        });
    };
    home(house), home(storeys);
    for (int kind = 0; kind < BuildingKinds; ++kind) {
        Heard tall(generateBuilding(kind, 42));
        every(tall, [&](int n, S s, bool) {
            if (tall.world.heights[n] < 0)
                assert(s.kind == S::Underground);
        });
    }
    for (int b = 0; b < bed::Music; ++b)
        if (!beds.count(b) && b != bed::ForestWind && b != bed::Rain) // Layers over a place.
            fault(std::string("no place has the ambience ") + bed::names[b]);
}
void playing() {
    Heard g(read(assets + "/house.txt"));
    // In the menu there is music and nothing else. In the game, no music.
    g.now.menu = true;
    for (int i = 0; i < 240; ++i)
        g.frame({}, {});
    g.ears.mixer.wait();
    float loud = 0;
    for (int i = 0; i < 600; ++i)
        loud = std::max(loud, g.frame({}, {}).peak);
    assert(loud > .01f && !g.ears.mixer.busy());
    g.options.ambient = g.options.horror = g.options.steps = g.options.character = 0;
    g.now.menu = false;
    for (int i = 0; i < 600; ++i)
        g.frame({}, {});
    for (int i = 0; i < 600; ++i)
        assert(g.frame({}, {}).peak == 0);
    // Each foot is heard once when it lands, at the rate of the legs.
    Heard yard("room -500 -500 500 9000\nstart 0 0 0\n");
    for (int pace : {Walking, Running, Sprinting}) {
        Command go;
        go.z = 1, go.pace = pace;
        yard.start(0, 0, 0);
        std::vector<int> when;
        bool right = true;
        for (int i = 0; i < 720; ++i) {
            yard.noises.clear();
            yard.step(go);
            for (const Noise &n : yard.noises)
                if (n.id <= sound::RunMetal && i > 120)
                    when.push_back(i), right = right && (n.id >= sound::RunWood) == (pace != Walking);
        }
        int least = 1000, most = 0;
        for (size_t i = 1; i < when.size(); ++i)
            least = std::min(least, when[i] - when[i - 1]), most = std::max(most, when[i] - when[i - 1]);
        printf("pace %d: %zu steps in 5 s, %.2f to %.2f s apart\n", pace, when.size(), least / 120.f, most / 120.f);
        assert(right && when.size() >= 6 && when.size() <= 22 && most < 2 * least);
    }
    // The weapon cuts the air and then lands. Without somebody in front it only cuts the air.
    for (auto [weapon, air, blow] : {std::tuple{"bat", sound::SwingLight, sound::HitBlunt}, {"sledgehammer", sound::SwingHeavy, sound::HitBlunt},
                                     {"machete", sound::SwingBlade, sound::HitCut}, {"knife", sound::SwingBlade, sound::HitStab},
                                     {"ice_pick", sound::SwingBlade, sound::HitStab}, {"club", sound::SwingLight, sound::HitBlunt}})
        for (bool alone : {false, true}) {
            Heard fight(std::string("room -500 -500 500 500\nstart 0 0 90\n") + (alone ? "" : "dummy 95 0 270\n"));
            fight.items.add(findItemType(weapon), 1, Place::worn(MainHand));
            std::map<int, int> heard;
            int first = -1, second = -1;
            for (int i = 0; i < 120 * 60; ++i) {
                Command hit;
                hit.aim = 90, hit.ready = true, hit.reach = 1;
                hit.action = i > 120 ? Swinging : NoAction;
                fight.noises.clear();
                fight.step(hit);
                for (const Noise &n : fight.noises) {
                    ++heard[n.id];
                    first = first < 0 && n.id == air ? i : first, second = second < 0 && n.id >= sound::HitBlunt && n.id <= sound::HitStab ? i : second;
                }
            }
            printf("%s%s: %d swings, %d blunt, %d cuts, %d stabs, %d falls\n", weapon, alone ? ", alone" : "", heard[air], heard[sound::HitBlunt],
                   heard[sound::HitCut], heard[sound::HitStab], heard[sound::Fall]);
            assert(heard[air] > 5 && (alone ? second < 0 : second > first && second < first + 60 && heard[blow]));
        }
    // Doors and curtains.
    g.noises.clear();
    ObjectId door = 0, curtain = 0;
    g.world.visit(g.world.levels[g.world.level], [&](ObjectId id, const Fixture &o) {
        door = o.piece == Door + 1 && o.flags & Solid ? id : door;
        curtain = o.piece == Pane + 1 ? id : curtain;
    });
    g.interact(door), g.interact(door), g.interact(curtain);
    assert(g.noises.size() == 3 && g.noises[2].id == sound::Curtain && g.noises[0].id != g.noises[1].id);
    assert(g.noises[0].id >= sound::DoorOpen && g.noises[1].id <= sound::GlassClose);
    g.noises.clear();
    // Taking something from the floor.
    const int can = findItemType("beans");
    const ItemId id = g.items.add(can, 1, Place::floor(g.player.x + .3f, g.player.z));
    const ItemId bag = g.items.add(findItemType("backpack"), 1, Place::worn(Back));
    if (g.items.get(bag)) {
        Order o;
        o.item = id, o.to = Place::inside(bag);
        g.carrier.order(o);
        for (int i = 0; i < 1200 && !g.carrier.orders().empty(); ++i)
            g.step({});
        assert(std::any_of(g.noises.begin(), g.noises.end(), [](const Noise &n) { return n.id == sound::ItemCan; }));
    }
    // Frightened now and then, not all the time, and it is the volume of its own that does it.
    g.options.horror = 100;
    int scares = 0;
    bool was = false;
    for (int i = 0; i < 60 * 600; ++i) { // Ten minutes.
        g.step({});
        g.ears.frame(g.now, g.options);
        float out[2 * 735];
        g.ears.mixer.render(out, 735);
        const bool is = g.ears.mixer.busy() > 0;
        scares += is && !was, was = is;
    }
    printf("distant noises in ten minutes: %d\n", scares);
    assert(scares >= 10 && scares <= 40);
}
// The echo lasts as long as the size of the room says, goes on after leaving it, and never grows.
void echoes() {
    SoundMixer m;
    m.open(assets);
    m.wait();
    auto tail = [&](float seconds, float wet, float after) {
        m.space({seconds, wet, 12, 1});
        m.play(sound::StepWood, 0, {1});
        run(m, after);
        return run(m, .1f).rms;
    };
    const float dry = tail(1, 0, 1), small = tail(.3f, .4f, 1), hall = tail(2.5f, .4f, 1);
    assert(dry == 0 && small < .1f * hall && hall > 1e-5f);
    // The same place again: 60 dB in the time asked for, more or less.
    for (float seconds : {.8f, 1.5f, 2.5f}) {
        run(m, 8);
        const float early = tail(seconds, .4f, .5f), late = run(m, seconds * .4f).rms;
        const float later = run(m, .1f).rms, fall = 20 * log10f(later / early) / (seconds * .4f + .1f) * seconds;
        printf("echo of %.1f s: %.0f dB in that time\n", seconds, fall);
        assert(late > 0 && fall < -40 && fall > -85);
    }
    run(m, 8);
    m.space({2.5f, .4f, 12, 1});
    m.play(sound::StepWood, 0, {1});
    run(m, .6f);
    m.space({});
    assert(run(m, .1f).rms > 1e-5f); // It still rings where it was made.
    m.space({2.6f, .42f, 40, 1});
    for (int i = 0; i < 200; ++i) {
        m.play(sound::HitMetal, i % 6, {1});
        assert(run(m, .1f).peak <= .9f);
    }
    run(m, 15);
    assert(run(m, .1f).peak < 1e-4f);
}
void rooms() {
    auto at = [](Heard &g, const char *what, float x, float z) {
        g.player.x = x, g.player.z = z;
        const Space s = Listener::acoustics(g);
        printf("%-22s %.2f s, %2.0f%% echo, %.0f m, treble %.2f\n", what, s.seconds, 100 * s.wet, s.size, s.treble);
        return s;
    };
    // The same room: bare, carpeted, with sofas, and a huge one.
    auto box = [](int half, const char *floor) {
        const int full = 2 * half;
        return std::string(TextFormat("room %d %d %d %d\nstart 0 0 0\nfloor %d %d %d %d %s\nwall %d %d %d %d\nwall %d %d %d %d\nwall %d %d %d %d\nwall %d %d %d %d\n",
                                      -half, -half, half, half, -half, -half, full, full, floor, -half, -half, half, -half, half, -half, half, half,
                                      half, half, -half, half, -half, half, -half, -half));
    };
    Heard bare(box(200, "wood")), soft(box(200, "carpet")), huge(box(2000, "concrete"));
    const Space a = at(bare, "bare wood 4 x 4", 0, 0), b = at(soft, "carpet 4 x 4", 0, 0), c = at(huge, "concrete 40 x 40", 0, 0);
    assert(a.wet > 0 && b.seconds < a.seconds && b.treble < a.treble && c.seconds > a.seconds);
    Heard house(read(assets + "/house.txt"));
    for (int n = 0; n < house.world.storeys(); ++n) {
        if (!house.world.has(n))
            continue;
        house.world.selectLevel(n);
        for (size_t r = 1; r < house.rooms[n].lamps.size(); ++r) {
            const Ground m = house.rooms[n].lamps[r].center;
            if (house.rooms[n].at(m.x, m.z) != int(r))
                continue;
            const Space s = at(house, TextFormat("house %d, room %d", house.world.heights[n], int(r)), m.x, m.z);
            assert(s.seconds >= .2f && s.seconds < 1.6f && s.wet > 0);
        }
    }
    house.world.selectLevel(house.world.at(0));
    assert(at(house, "street", 3, 8).wet == 0);
    Heard tall(generateBuilding(Commercial, 42));
    tall.world.selectLevel(tall.world.at(-1));
    float longest = 0;
    for (const Rooms::Lamp &l : tall.rooms[tall.world.level].lamps)
        longest = std::max(longest, (tall.player.x = l.center.x, tall.player.z = l.center.z, Listener::acoustics(tall).seconds));
    printf("garage: %.2f s\n", longest);
    assert(longest > 1.2f);
    // An open street door lets the outside in.
    const World &w = house.world;
    ObjectId door = 0;
    w.visit(w.levels[w.level], [&](ObjectId id, const Fixture &o) {
        const Rooms &r = house.rooms[w.level];
        if (o.piece == Door + 1 && !r.ahead(o) != !r.behind(o))
            door = id;
    });
    assert(door);
    const Fixture &o = w.get(door);
    const bool front = house.rooms[w.level].ahead(o);
    house.player.x = o.center().x + (o.turn ? front ? 1.f : -1.f : 0), house.player.z = o.center().z + (o.turn ? 0 : front ? 1.f : -1.f);
    const auto closed = Listener::leak(house);
    house.interact(door);
    const auto open = Listener::leak(house);
    printf("street door: %.2f closed, %.2f open\n", closed.door, open.door);
    assert(closed.door == 0 && open.door > .5f);
}
void struck() {
    // A blow with nobody ahead lands on what is there.
    for (auto [thing, made] : {std::pair{"furniture wardrobe 60 -60 3\n", sound::HitWood}, {"furniture fridge 60 -40 3\n", sound::HitMetal},
                               {"wall 80 -300 80 300\n", sound::HitWall}, {"facade 80 -300 80 300\nwindow 80 0\n", sound::HitGlass},
                               {"furniture bed 60 -100\n", sound::ItemBag}, {"", sound::None}}) {
        Heard g(std::string("room -500 -500 500 500\nstart 0 0 90\n") + thing);
        g.items.add(findItemType("bat"), 1, Place::worn(MainHand));
        int right = 0, wrong = 0;
        for (int i = 0; i < 1200; ++i) {
            Command hit;
            hit.aim = 90, hit.ready = true, hit.reach = 1, hit.action = i > 120 ? Swinging : NoAction;
            g.noises.clear();
            g.step(hit);
            for (const Noise &n : g.noises)
                if (n.id == made)
                    ++right;
                else if ((n.id >= sound::HitBlunt && n.id <= sound::HitGlass) || n.id == sound::ItemBag)
                    ++wrong;
        }
        if (wrong || (made != sound::None && right < 3))
            fault(TextFormat("blow on %s: %d right, %d wrong", thing, right, wrong));
    }
}
void wav(const std::string &path, const std::vector<float> &all) {
    std::ofstream out(path, std::ios::binary);
    auto word = [&](uint32_t v, int n) { out.write(reinterpret_cast<char *>(&v), n); };
    const uint32_t bytes = uint32_t(all.size() * 2);
    out << "RIFF", word(36 + bytes, 4), out << "WAVEfmt ", word(16, 4), word(1, 2), word(2, 2), word(44100, 4), word(176400, 4), word(4, 2), word(16, 2);
    out << "data", word(bytes, 4);
    for (float s : all)
        word(uint16_t(int16_t(std::clamp(s, -1.f, 1.f) * 32767)), 2);
}
} // namespace
int main(int count, char **args) {
    SetTraceLogLevel(LOG_WARNING);
    if (count >= 5 && count <= 7 && !strcmp(args[1], "listen")) {
        const std::string name = args[2];
        int kind;
        unsigned seed;
        Heard g(buildingScene(name, kind, seed) ? generateBuilding(kind, seed) : read(name));
        Route route;
        const std::string error = route.parse(read(args[3]));
        if (!error.empty())
            return printf("%s\n", error.c_str()), 1;
        if (route.placed)
            static_cast<Simulation &>(g).start(route.x, route.z, route.aim);
        for (Dummy &d : g.dummies) // Ready for a finishing move.
            if (count > 5)
                d.weaken(float(atof(args[5])));
        if (count == 7 && speakers().people.count(args[6]))
            g.now.voice = speakers().people.at(args[6]);
        std::vector<float> all;
        g.keep = &all;
        const int steps = route.steps();
        double spent = 0;
        for (int i = 0; i + 1 < steps; i += 2) {
            const auto from = std::chrono::steady_clock::now();
            Command a, b;
            route.next(a), route.next(b);
            g.frame(a, b);
            spent += std::chrono::duration<double>(std::chrono::steady_clock::now() - from).count();
        }
        wav(args[4], all);
        printf("%.1f s written, %.2f%% of one core\n", steps / 120.f, 100 * spent / (steps / 120.f));
        return 0;
    }
    setvbuf(stdout, nullptr, _IOLBF, 0);
    recordings();
    everythingHasASound();
    mixing();
    echoes();
    places();
    rooms();
    struck();
    voices();
    playing();
    if (faults)
        return 1;
    puts("sounds OK");
}
