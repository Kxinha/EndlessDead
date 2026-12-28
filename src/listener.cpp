#include "listener.h"
#include "raylib.h"

namespace {
SoundMixer *playing = nullptr; // Of the sound card thread. Set before it starts and cleared after it stops.
AudioStream stream{};

void feed(void *data, unsigned frames) {
    if (playing)
        playing->render(static_cast<float *>(data), int(frames));
}
float gainOf(int percent) { return percent * percent * .0001f; } // Half of the slider sounds like half.

struct Scare {
    sound::Id id;
    float weight; // Against the others of the same place.
    float gain;
};
constexpr int most = 12;
// What is heard now and then, far away or behind a wall, in the order of Listener::Scenery::Kind.
constexpr Scare scares[6][most] = {
    // Home.
    {{sound::FarCreak, 6, .5f}, {sound::FarSteps, 3, .4f}, {sound::FarDoor, 3, .45f}, {sound::FarKnock, 1.6f, .4f},
     {sound::DoorCreak, 1.5f, .3f}, {sound::FarDrag, 1.5f, .35f}, {sound::FarDog, 1, .2f}, {sound::FarGroan, .9f, .22f},
     {sound::FarBreath, .6f, .25f}, {sound::FarChime, .5f, .2f}, {sound::FarCrow, .4f, .12f}, {sound::FarWolf, .5f, .15f}},
    // Cellar.
    {{sound::FarMetal, 4, .4f}, {sound::FarSteps, 4, .5f}, {sound::FarDrag, 3, .45f}, {sound::FarChain, 2, .3f},
     {sound::FarDoor, 2.5f, .5f}, {sound::FarCreak, 2.5f, .5f}, {sound::FarGroan, 2, .28f}, {sound::FarBreath, 1.5f, .3f},
     {sound::FarKnock, 1, .4f}},
    // Building.
    {{sound::FarDoor, 5, .5f}, {sound::FarSteps, 3, .4f}, {sound::FarMetal, 2.5f, .3f}, {sound::FarDrag, 2, .35f},
     {sound::FarKnock, 1.3f, .4f}, {sound::FarGroan, 1.2f, .22f}, {sound::FarCreak, 1, .3f}, {sound::FarBreath, .5f, .22f},
     {sound::FarScream, .4f, .16f}},
    // Underground.
    {{sound::FarMetal, 5, .45f}, {sound::FarDoor, 4, .55f}, {sound::FarChain, 2, .3f}, {sound::FarSteps, 2.5f, .45f},
     {sound::FarDrag, 2, .4f}, {sound::FarGroan, 2, .28f}, {sound::FarBreath, .8f, .25f}, {sound::FarScream, .5f, .18f}},
    // Outside.
    {{sound::FarOwl, 4, .3f}, {sound::FarDog, 3, .3f}, {sound::FarWolf, 2, .25f}, {sound::FarCrow, 2, .22f},
     {sound::FarGate, 1.6f, .25f}, {sound::FarGroan, 2, .25f}, {sound::FarScream, .8f, .16f}, {sound::FarDoor, 1, .3f}},
    // Heights.
    {{sound::FarMetal, 4, .35f}, {sound::FarGate, 2, .25f}, {sound::FarCrow, 2.5f, .25f}, {sound::FarDog, 1, .14f},
     {sound::FarChain, 1.5f, .25f}, {sound::FarScream, .6f, .12f}, {sound::FarGroan, .6f, .15f}}};

// Machines that are never quiet.
sound::Id humOf(const Fixture &o, ObjectId id) {
    switch (o.piece - 1) {
    case Fridge: case DoubleFridge: case ChestFreezer: return sound::Fridge;
    case Vending: case WaterCooler: return sound::Vending;
    case WallClock: return sound::Clock;
    case GrandfatherClock: return sound::GrandfatherClock;
    case ServerRack: return sound::Server;
    case Generator: return sound::Generator;
    case Pump: return sound::Pump;
    case Boiler: return sound::Heating;
    case AirUnit: case Transformer: case Switchgear: return sound::AirUnit;
    // One tap in eight leaks.
    case Sink: case UpperSink: case Basin: case UpperBasin: case Tub: case Pedestal: case DoubleBasin:
        return (id * 2654435761u >> 29) == 0 ? sound::Drip : sound::None;
    default: return sound::None;
    }
}
constexpr float loudness(sound::Id id) {
    return id == sound::Generator ? .5f : id == sound::Pump ? .35f : id == sound::Server ? .3f : id == sound::AirUnit ? .3f
         : id == sound::Heating ? .22f : id == sound::Clock ? .16f : id == sound::GrandfatherClock ? .3f
         : id == sound::Drip ? .16f : .16f;
}
bool starts(const std::string &text, const char *with) { return text.rfind(with, 0) == 0; }
} // namespace

void Listener::open(const std::string &folder, bool card) {
    const std::string error = mixer.open(folder);
    if (!error.empty())
        TraceLog(LOG_WARNING, "%s", error.c_str());
    if (!card)
        return;
    InitAudioDevice();
    if (!IsAudioDeviceReady())
        return;
    stream = LoadAudioStream(SoundMixer::rate, 32, 2);
    playing = &mixer;
    SetAudioStreamCallback(stream, feed);
    PlayAudioStream(stream);
    device = true;
}
void Listener::close() {
    if (!device)
        return;
    StopAudioStream(stream);
    UnloadAudioStream(stream);
    CloseAudioDevice();
    playing = nullptr;
    device = false;
}
void Listener::leave() {
    mixer.silence();
    for (Machine &m : running)
        m = {};
    ride = 0, lid = 0, arrived = false, level = -1, look = 0, effort = 0, wait = 8;
}

Listener::Scenery Listener::scenery(const Simulation &game) {
    const World &w = game.world;
    const Player &p = game.player;
    const Rooms &rooms = game.rooms[w.level];
    const int floor = w.tileAt(int(floorf(p.x / World::tile)), int(floorf(p.z / World::tile)));
    const int height = w.heights[w.level];
    const bool shaft = game.well >= 0 || game.lifts.inside >= 0;
    // A map without rooms, like the test one, is all indoors.
    const bool inside = shaft || (!outdoors(floor) && (rooms.labels.empty() || rooms.at(p.x, p.z)));
    if (!w.tower()) {
        if (!inside)
            return {Scenery::Outside, bed::Night, 1};
        return height < 0 ? Scenery{Scenery::Cellar, bed::Cellar, 0}
             : height > 0 ? Scenery{Scenery::Home, bed::Upstairs, .4f} : Scenery{Scenery::Home, bed::House, .25f};
    }
    const std::string &title = w.titles[w.level];
    if (shaft)
        return {height < 0 ? Scenery::Underground : Scenery::Building, bed::Corridor, 0};
    if (height < 0)
        return {Scenery::Underground, bed::Garage, 0};
    if (!inside)
        return height >= 3 ? Scenery{Scenery::Heights, bed::HighWind, .4f} : Scenery{Scenery::Outside, bed::Night, 1};
    if (starts(title, "Technical") || starts(title, "Machine"))
        return {Scenery::Underground, bed::Machinery, 0};
    if (height == 0)
        return {Scenery::Building, bed::Hall, .1f};
    // The corridor is the room the lifts open on.
    const int here = rooms.at(p.x, p.z);
    for (const World::Stop &s : w.stops[w.level]) {
        const Fixture &door = w.get(s.door);
        if (rooms.ahead(door) == here || rooms.behind(door) == here)
            return {Scenery::Building, bed::Corridor, 0};
    }
    if (starts(title, "Flats") || starts(title, "Penthouses"))
        return {Scenery::Home, bed::Apartment, .2f};
    return {Scenery::Building, bed::Office, .1f};
}

Hearing Listener::hear(const Simulation &game, float x, float z, float reach) {
    const Player &p = game.player;
    const float dx = x - p.x, dz = z - p.z, far = hypotf(dx, dz);
    Hearing h;
    h.gain = 1 / (1 + far * far / (reach * reach));
    // On the screen +X -Z is right. What is at the feet has no side.
    h.pan = .75f * (dx - dz) * .7071f / (far + 1.5f);
    const Rooms &rooms = game.rooms[game.world.level];
    if (far > .8f && !rooms.labels.empty()) {
        const int here = rooms.at(p.x, p.z), there = rooms.at(x, z);
        if (here != there && !game.world.clearReach(p.x, p.z, x, z))
            h.gain *= .5f, h.cutoff = 1100;
    }
    return h;
}
// One of the recordings, never the one of the last time, and never twice exactly at the same speed.
int Listener::play(sound::Id id, Hearing h, float volume, bool interface) {
    const int n = id < sound::Count ? mixer.takes(id) : 0;
    if (!n || volume <= 0)
        return 0;
    int take = std::min(int(chance() * n), n - 1);
    if (n > 1 && take + 1 == last[id])
        take = (take + 1) % n;
    last[id] = take + 1;
    h.gain *= volume * (interface ? 1 : .85f + .3f * chance());
    if (!interface)
        h.pitch *= .96f + .08f * chance();
    return mixer.play(id, take, h, interface);
}

void Listener::noises(const Frame &now) {
    Simulation &game = *now.game;
    for (const Noise &n : game.noises) {
        const sound::Id id = n.id;
        float volumeOf = volume.items, base = .7f, reach = 5;
        if (id <= sound::RunMetal) {
            volumeOf = volume.steps, base = .95f;
            // Clothes move with the legs, and old boards complain.
            if (chance() < .3f)
                play(sound::Cloth, {.25f * n.power}, volume.voice);
            const bool wood = id == sound::StepWood || id == sound::RunWood;
            if (wood && !game.world.tower() && chance() < (game.flight ? .3f : .06f))
                play(sound::StairCreak, {.4f * n.power + .08f}, volume.steps);
        } else if (id >= sound::SwingLight && id <= sound::Fall) {
            volumeOf = volume.combat, base = id <= sound::SwingBlade ? .55f : 1, reach = 7;
            if (id == sound::SwingHeavy && chance() < .45f)
                play(now.woman ? sound::EffortWoman : sound::EffortMan, {.45f}, volume.voice);
            if (id == sound::HitBlunt && chance() < .3f)
                play(sound::HitSkull, hear(game, n.x, n.z, reach), .6f * n.power * volumeOf);
        } else if (id >= sound::DoorOpen && id <= sound::LiftStop) {
            volumeOf = volume.doors, base = id == sound::SwitchOn || id == sound::SwitchOff ? .4f : id == sound::LiftBell ? .35f : .85f, reach = 8;
            if (id == sound::DoorOpen && chance() < .3f) { // Some doors of an old house were never oiled.
                play(sound::DoorCreak, hear(game, n.x, n.z, reach), .45f * volumeOf);
                base = .4f;
            }
        } else if (id == sound::Rummage || id == sound::Zip)
            base = .5f;
        play(id, hear(game, n.x, n.z, reach), base * n.power * volumeOf);
    }
    game.noises.clear();
    // The lid of what is being looked into, and of what was left.
    if (now.opened != lid) {
        if (lid)
            play(lidSounds(lidKind).close, hear(game, lidAt.x, lidAt.z, 5), .5f * volume.doors);
        lid = now.opened;
        if (lid) {
            const Fixture &o = game.world.get(lid);
            lidKind = o.piece - 1, lidAt = o.center();
            play(lidSounds(lidKind).open, hear(game, lidAt.x, lidAt.z, 5), .5f * volume.doors);
        }
    }
}
// Running takes the breath away: it comes back in a while.
void Listener::body(const Frame &now) {
    const Player &p = now.game->player;
    const bool fast = p.speed > p.stats.walk + .3f;
    effort = std::clamp(effort + now.elapsed * (!fast ? -.7f : p.speed > p.stats.run + .3f ? 1.6f : 1.f), 0.f, 22.f);
    breath -= now.elapsed;
    if (effort > 7 && breath <= 0) {
        const float tired = (effort - 7) / 15;
        play(now.woman ? sound::BreathWoman : sound::BreathMan, {.2f + .3f * tired}, volume.voice);
        breath = 1.7f - .6f * tired + .2f * chance();
    }
}
void Listener::surroundings(const Frame &now) {
    if ((look -= now.elapsed) <= 0) {
        look = .25f;
        const Scenery next = scenery(*now.game);
        if (!arrived || !(next == place)) {
            if (!arrived || next.kind != place.kind)
                wait = 5 + 9 * chance(); // A new place lets itself be heard first.
            place = next, arrived = true;
        }
    }
}
void Listener::machines(const Frame &now) {
    Simulation &game = *now.game;
    if (level != game.world.level) { // Numbers of pieces of another storey.
        level = game.world.level;
        for (Machine &m : running)
            if (m.voice)
                mixer.stop(m.voice, .4f), m = {};
    }
    const Player &p = game.player;
    for (Machine &m : running)
        m.kept = false;
    game.world.visit({p.x - 9, p.z - 9, p.x + 9, p.z + 9}, [&](ObjectId id, const Fixture &o) {
        const sound::Id hum = humOf(o, id);
        if (hum == sound::None)
            return;
        const Ground at = o.center();
        const float far = hypotf(at.x - p.x, at.z - p.z);
        Machine *spot = nullptr;
        for (Machine &m : running) {
            if (m.id == id) {
                m.kept = far < 10;
                return;
            }
            if (m.sound == hum && hypotf(m.x - at.x, m.z - at.z) < 2.5f && m.voice)
                return; // Two alike side by side sound like one.
            if (!m.voice)
                spot = &m;
        }
        if (!spot || far > 8.5f)
            return;
        *spot = {id, 0, hum, at.x, at.z, hum == sound::Generator || hum == sound::Pump ? 4.f : 2.2f, true};
        Hearing h = hear(game, at.x, at.z, spot->reach);
        h.gain *= loudness(hum) * volume.ambience;
        spot->voice = mixer.play(hum, 0, h, false, true, float(id * 2654435761u >> 24) / 256);
    });
    for (Machine &m : running) {
        if (!m.id)
            continue;
        if (!m.kept || !m.voice) {
            mixer.stop(m.voice, .5f);
            m = {};
            continue;
        }
        Hearing h = hear(game, m.x, m.z, m.reach);
        h.gain *= loudness(m.sound) * volume.ambience;
        mixer.change(m.voice, h);
    }
    // The cabin on its way.
    const int k = game.lifts.inside;
    const bool moving = k >= 0 && game.lifts.all[k].state == Lifts::Moving;
    if (moving && !ride)
        ride = mixer.play(sound::LiftRide, 0, {.45f * volume.doors}, false, true);
    else if (!moving && ride) {
        mixer.stop(ride, .6f), ride = 0;
        play(sound::LiftStop, {.4f}, volume.doors);
    }
}
// Now and then something, somewhere near. Never the same three in a row, and never at a fixed time.
void Listener::scare(const Frame &now) {
    if ((wait -= now.elapsed) > 0)
        return;
    const auto &list = scares[place.kind];
    const float hurry = place.kind == Scenery::Cellar || place.kind == Scenery::Underground ? .7f : 1;
    wait = (12 + 30 * chance()) * hurry;
    float total = 0;
    auto fresh = [&](const Scare &s) {
        return s.weight > 0 && std::find(recent, recent + 3, int(s.id)) == recent + 3;
    };
    for (const Scare &s : list)
        total += fresh(s) ? s.weight : 0;
    float at = chance() * total;
    for (const Scare &s : list) {
        if (!fresh(s) || (at -= s.weight) > 0)
            continue;
        recent[2] = recent[1], recent[1] = recent[0], recent[0] = s.id;
        Hearing h;
        h.gain = s.gain * (.6f + .5f * chance());
        h.pan = 1.7f * chance() - .85f;
        // Outside it is only far. Inside there are walls.
        h.cutoff = place.kind >= Scenery::Outside ? 3500 + 2500 * chance() : 1100 + 2200 * chance();
        play(s.id, h, volume.horror);
        break;
    }
}
// One example of the group whose volume moved, once it stops moving.
void Listener::preview(const Frame &now) {
    const float *is = &volume.ambience, *was = &before.ambience;
    constexpr int groups = sizeof(Volumes) / sizeof(float);
    for (int i = 0; i < groups && known && now.menu; ++i)
        if (is[i] != was[i])
            moved = i, quiet = .22f;
    before = volume, known = true;
    sample -= now.elapsed;
    if (quiet <= 0 || (quiet -= now.elapsed) > 0 || !now.menu)
        return;
    struct {
        sound::Id id;
        float gain;
    } constexpr examples[] = {{sound::None, 0}, {sound::FarDoor, .5f}, {sound::StepWood, .5f}, {sound::BreathMan, .4f},
                              {sound::DoorOpen, .85f}, {sound::ItemMetal, .6f}, {sound::HitBlunt, .9f}, {sound::UiClick, .35f}};
    if (moved == 0)
        sample = 4;
    else if (moved < groups - 1) // The music is already playing.
        play(examples[moved].id, {examples[moved].gain}, is[moved], true);
}
void Listener::frame(const Frame &now, const Options &o) {
    volume = {gainOf(o.ambient), gainOf(o.horror), gainOf(o.steps), gainOf(o.character), gainOf(o.doors),
              gainOf(o.items), gainOf(o.combat), gainOf(o.clicks), gainOf(o.music)};
    mixer.master(now.heard ? 2.6f * gainOf(o.master) : 0); // The limiter of the mixer holds what is too much.
    const bool live = now.game && !now.menu;
    mixer.running(live && now.running);
    if (now.clicked && now.over != 0)
        play(sound::UiClick, {now.menu ? .35f : .2f}, volume.interface, true);
    else if (now.menu && now.over != over && now.over != 0) // Rows of items pass by too fast for this.
        play(sound::UiMove, {.1f}, volume.interface, true);
    over = now.over;
    preview(now);
    if (live && now.running) {
        noises(now);
        if (now.page != page)
            play(now.page && page ? sound::UiPage : sound::ItemBag, {.4f}, volume.interface, true);
        body(now);
        surroundings(now);
        machines(now);
        scare(now);
    } else if (now.game)
        now.game->noises.clear();
    page = now.page;
    // Where the character is: everything else goes quiet slowly.
    for (int i = 0; i < bed::Music; ++i) {
        float gain = 0, cutoff = 20000;
        if (live && arrived) {
            if (i == place.bed)
                gain = i == bed::Night ? .42f : i == bed::Machinery || i == bed::Corridor ? .4f : .5f; // Crickets pierce.
            else if (i == bed::ForestWind && place.outside > 0) {
                gain = .45f * place.outside; // Through the walls only the low part comes.
                cutoff = place.kind >= Scenery::Outside ? 20000 : 420;
            }
        }
        if (!live && sample > 0 && i == bed::House)
            gain = .5f;
        mixer.ambience(bed::Id(i), gain * volume.ambience, cutoff, live ? 1.6f : .5f);
    }
    mixer.ambience(bed::Music, now.menu ? 1.8f * volume.music : 0, 20000, now.menu ? 2.5f : 1.5f);
}
