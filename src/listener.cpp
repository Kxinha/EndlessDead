#include "listener.h"
#include "gait.h"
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
constexpr int most = 15;
// What is heard now and then, far away or behind a wall, in the order of Listener::Scenery::Kind.
constexpr Scare scares[6][most] = {
    // Home.
    {{sound::FarCreak, 6, .5f}, {sound::FarSteps, 3, .4f}, {sound::FarDoor, 3, .45f}, {sound::FarKnock, 1.6f, .4f},
     {sound::DoorCreak, 1.5f, .3f}, {sound::FarDrag, 1.5f, .35f}, {sound::FarDog, 1, .2f}, {sound::FarGroan, .9f, .22f},
     {sound::FarBreath, .6f, .25f}, {sound::FarChime, .5f, .2f}, {sound::FarCrow, .4f, .12f}, {sound::FarWolf, .5f, .15f},
     {sound::FarThunder, .8f, .22f}, {sound::FarShot, .5f, .14f}, {sound::FarGlass, .5f, .16f}},
    // Cellar.
    {{sound::FarMetal, 4, .4f}, {sound::FarSteps, 4, .5f}, {sound::FarDrag, 3, .45f}, {sound::FarChain, 2, .3f},
     {sound::FarDoor, 2.5f, .5f}, {sound::FarCreak, 2.5f, .5f}, {sound::FarGroan, 2, .28f}, {sound::FarBreath, 1.5f, .3f},
     {sound::FarKnock, 1, .4f}},
    // Building.
    {{sound::FarDoor, 5, .5f}, {sound::FarSteps, 3, .4f}, {sound::FarMetal, 2.5f, .3f}, {sound::FarDrag, 2, .35f},
     {sound::FarKnock, 1.3f, .4f}, {sound::FarGroan, 1.2f, .22f}, {sound::FarCreak, 1, .3f}, {sound::FarBreath, .5f, .22f},
     {sound::FarScream, .4f, .16f}, {sound::FarGlass, .9f, .2f}, {sound::FarThunder, .5f, .18f}, {sound::FarShot, .4f, .1f}},
    // Underground.
    {{sound::FarMetal, 5, .45f}, {sound::FarDoor, 4, .55f}, {sound::FarChain, 2, .3f}, {sound::FarSteps, 2.5f, .45f},
     {sound::FarDrag, 2, .4f}, {sound::FarGroan, 2, .28f}, {sound::FarBreath, .8f, .25f}, {sound::FarScream, .5f, .18f}},
    // Outside.
    {{sound::FarOwl, 4, .3f}, {sound::FarDog, 3, .3f}, {sound::FarWolf, 2, .25f}, {sound::FarCrow, 2, .22f},
     {sound::FarGate, 1.6f, .25f}, {sound::FarGroan, 2, .25f}, {sound::FarScream, .8f, .16f}, {sound::FarDoor, 1, .3f},
     {sound::FarThunder, 1.6f, .38f}, {sound::FarShot, 1.2f, .26f}, {sound::FarGlass, .5f, .16f}},
    // Heights.
    {{sound::FarMetal, 4, .35f}, {sound::FarGate, 2, .25f}, {sound::FarCrow, 2.5f, .25f}, {sound::FarDog, 1, .14f},
     {sound::FarChain, 1.5f, .25f}, {sound::FarScream, .6f, .12f}, {sound::FarGroan, .6f, .15f},
     {sound::FarThunder, 2, .45f}, {sound::FarShot, 1.4f, .24f}}};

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
         : id == sound::Drip ? .07f : .16f;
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
    for (Mouth &m : mouths)
        m = {};
    rain = pain = said = beat = breath = 0;
    late.clear();
    ride = 0, lid = 0, arrived = false, measured = false, level = -1, look = 0, effort = 0, wait = 8;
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

namespace {
bool cushioned(int kind) {
    switch (kind) {
    case Bed: case Single: case Couch: case Couch2: case Couch4: case Armchair: case Ottoman: case Gurney: case ClothesRack:
    case Laundry: case Lounger: case Seats: return true;
    default: return false;
    }
}
// Part of the sound that a square metre of floor swallows.
float swallows(int tone) {
    switch (tone) {
    case Runner: case Rug: case Mat: case Carpet: case FittedCarpet: case OfficeCarpet: return .35f;
    case Oak: case Parquet: case Walnut: case Rustic: return .1f;
    default: return .03f;
    }
}
} // namespace
Space Listener::acoustics(const Simulation &game) {
    const Player &p = game.player;
    const World &w = game.world;
    if (game.lifts.inside >= 0)
        return {.3f, .3f, 2, .6f};
    if (game.well >= 0) // The stairwell of a building: concrete from top to bottom.
        return {2.6f, .42f, 14, .8f};
    const Rooms &rooms = game.rooms[w.level];
    const int here = rooms.at(p.x, p.z);
    if (!here)
        return {};
    int tiles = 0, edges = 0, x0 = rooms.width, x1 = 0, z0 = rooms.depth, z1 = 0;
    float surface = 0;
    for (int j = 0; j < rooms.depth; ++j)
        for (int i = 0; i < rooms.width; ++i) {
            const int n = j * rooms.width + i;
            if (rooms.labels[n] != here)
                continue;
            ++tiles;
            surface += swallows(w.tileAt(i + rooms.x0, j + rooms.z0)) * .25f;
            x0 = std::min(x0, i), x1 = std::max(x1, i), z0 = std::min(z0, j), z1 = std::max(z1, j);
            edges += (!i || rooms.labels[n - 1] != here) + (i + 1 == rooms.width || rooms.labels[n + 1] != here) +
                     (!j || rooms.labels[n - rooms.width] != here) + (j + 1 == rooms.depth || rooms.labels[n + rooms.width] != here);
        }
    const float floor = tiles * .25f, walls = edges * .5f * ceilingCm * .01f;
    // Bare concrete below the ground, plaster above it.
    const float wall = w.heights[w.level] < 0 ? .05f : .12f;
    float furniture = .5f; // The character counts too, in square metres that swallow everything.
    int soft = 0;
    const Box b{(x0 + rooms.x0) * .5f, (z0 + rooms.z0) * .5f, (x1 + 1 + rooms.x0) * .5f, (z1 + 1 + rooms.z0) * .5f};
    w.visit(b, [&](ObjectId, const Fixture &o) {
        const Ground c = o.center();
        if (isMasonry(o.piece) || rooms.at(c.x, c.z) != here)
            return;
        const bool padded = cushioned(o.piece - 1);
        furniture += padded ? 2.2f : .7f, soft += padded;
    });
    const float area = surface + (floor + walls) * wall + furniture;
    Space s;
    s.seconds = std::clamp(.161f * floor * ceilingCm * .01f / area, .2f, 2.6f);
    s.wet = std::clamp(1.3f / sqrtf(area), .2f, .42f);
    s.size = hypotf(b.right - b.x, b.front - b.z);
    s.treble = std::clamp(1 - surface / std::max(1.f, floor) * 2 - soft * 1.5f / std::max(4.f, floor), .15f, 1.f);
    return s;
}
Listener::Leak Listener::leak(const Simulation &game) {
    Leak l;
    const Player &p = game.player;
    const World &w = game.world;
    const Rooms &rooms = game.rooms[w.level];
    const int here = rooms.at(p.x, p.z);
    if (!here || w.heights[w.level] < 0 || game.lifts.inside >= 0 || game.well >= 0)
        return l;
    w.visit({p.x - 9, p.z - 9, p.x + 9, p.z + 9}, [&](ObjectId, const Fixture &o) {
        const bool pane = o.piece == Pane + 1;
        if (!pane && o.piece != Door + 1)
            return;
        const int a = rooms.ahead(o), b = rooms.behind(o);
        if (!((a == here && !b) || (b == here && !a)))
            return;
        const Ground c = o.center();
        const float dx = c.x - p.x, dz = c.z - p.z, near = 1 / (1 + (dx * dx + dz * dz) / 7);
        if (pane)
            l.glass += near * (o.flags & Opaque ? .3f : .5f); // Curtains hold a little more.
        else if (!(o.flags & Solid))
            l.door += near;
        else
            l.glass += near * .2f;
    });
    l.glass = std::min(l.glass, 1.f), l.door = std::min(l.door, 1.f);
    return l;
}
Hearing Listener::hear(const Simulation &game, float x, float z, float reach) const {
    const Player &p = game.player;
    const float dx = x - p.x, dz = z - p.z, far = hypotf(dx, dz);
    Hearing h;
    h.gain = 1 / (1 + far * far / (reach * reach));
    h.echo = std::min(3.f, 1 / sqrtf(h.gain)); // The room carries further than the air.
    // On the screen +X -Z is right. What is at the feet has no side.
    h.pan = .75f * (dx - dz) * .7071f / (far + 1.5f);
    const Rooms &rooms = game.rooms[game.world.level];
    if (far > .8f && !rooms.labels.empty()) {
        const int here = rooms.at(p.x, p.z), there = rooms.at(x, z);
        if (here != there && !game.world.clearReach(p.x, p.z, x, z))
{
            // Around the corner of an open door, or through the wall.
            const bool open = std::find(open_.begin(), open_.end(), there) != open_.end();
            h.gain *= open ? .75f : .45f, h.cutoff = open ? 4200 : 900;
            h.echo *= .6f;
        }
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

void Listener::speak(const Frame &now, const Noise &n) {
    const bool living = n.id >= sound::Effort && n.id <= sound::Dying, mine = living && !n.who;
    // A bite and the extra infection damage can kill in the same audio frame.
    if (mine && now.game->dead() && n.id != sound::Dying)
        return;
    if (living ? (mine && n.id == sound::Effort && said > 0) || n.who > Guest::most : !n.look || !now.undead || now.undead->empty())
        return;
    const Voice &voice = mine ? now.voice : living ? now.friends[n.who - 1] : (*now.undead)[(n.look - 1) % now.undead->size()];
    const unsigned who = mine ? 0 : living ? 0u - n.who : n.look;
    Mouth *mouth = &mouths[0];
    if (!mine) {
        constexpr int others = sizeof mouths / sizeof *mouths - 1;
        mouth = std::find_if(mouths + 1, std::end(mouths), [&](const Mouth &m) { return m.who == who; });
        if (mouth == std::end(mouths))
            mouth = &mouths[1 + (turn = (turn + 1) % others)];
    }
    if (mouth->voice)
        mixer.stop(mouth->voice, .06f);
    sound::Id id = n.id == sound::Choke ? sound::UndeadChoke
                   : n.id == sound::Pain ? voice.woman() ? sound::PainWoman : sound::PainMan
                   : n.id == sound::Cough ? voice.woman() ? sound::CoughWoman : sound::CoughMan
                   : n.id == sound::Dying ? voice.woman() ? sound::DyingWoman : sound::DyingMan
                                          : sound::Id(voice.first + n.id - (living ? sound::Effort : sound::Groan));
    Hearing h = mine ? Hearing{} : hear(*now.game, n.x, n.z, 5);
    h.pitch = voice.pitch;
    h.gain *= n.power * (living ? n.id == sound::Effort ? .65f : n.id == sound::Cough ? .6f : .8f : n.id == sound::Groan ? .6f : .9f);
    *mouth = {who, play(id, h, living ? volume.voice : volume.undead)};
    if (mine) {
        said = n.id == sound::Effort ? .45f : 1.f;
        // Leave a small gap after this particular take, including the pitch variation in play().
        if (pain > 0 && mouth->voice)
            said = mixer.seconds(id, last[id] - 1) / (.96f * h.pitch) + .08f;
        breath = std::max(breath, std::max(said, .8f));
    }
}
void Listener::noises(const Frame &now) {
    Simulation &game = *now.game;
    said -= now.elapsed;
    for (size_t i = 0; i < late.size();)
        if ((late[i].in -= now.elapsed) <= 0) {
            const Noise cry = late[i].noise;
            late.erase(late.begin() + i);
            speak(now, cry);
        } else
            ++i;
    for (const Noise &n : game.noises) {
        const sound::Id id = n.id;
        if (id == sound::Pain && !n.who) {
            // A bite also has the character's own shout. Let it finish before the gasp.
            pain = std::max(pain, n.power);
            continue;
        }
        if (id == sound::Hurt || id == sound::Death) {
            late.push_back({n, .09f});
            continue;
        }
        if (id > sound::Count) {
            speak(now, n);
            continue;
        }
        float volumeOf = volume.items, base = .7f, reach = 5;
        if (id <= sound::RunMetal) {
            volumeOf = volume.steps, base = .95f;
            if (n.look || n.who) { // Of a zombie or a friend. What follows is about the player.
                play(id, hear(game, n.x, n.z, 5), (n.who ? .95f : .7f) * n.power * volumeOf);
                continue;
            }
            // Clothes move with the legs, and old boards complain.
            if (chance() < .3f)
                play(sound::Cloth, {.25f * n.power}, volume.voice);
            // Things knock against each other in a full backpack, more so when running.
            if (loaded != game.items.version())
                loaded = game.items.version(), load = game.items.carried(game.carrier.who);
            const float heavy = std::min(1.f, (load - 4) / 20);
            if (heavy > 0 && chance() < (id >= sound::RunWood ? .8f : .35f))
                play(sound::Gear, {(id >= sound::RunWood ? .4f : .2f) * heavy * (.4f + .6f * n.power)}, volume.voice);
            const bool wood = id == sound::StepWood || id == sound::RunWood;
            if (wood && !game.world.tower() && chance() < (game.flight ? .3f : .06f))
                play(sound::StairCreak, {.4f * n.power + .08f}, volume.steps);
        } else if (id == sound::Bite || id == sound::Chew) {
            volumeOf = volume.combat, base = .9f;
        } else if (id >= sound::SwingLight && id <= sound::Fall) {
            volumeOf = volume.combat, base = id <= sound::SwingBlade ? .55f : id == sound::HitFist ? 1.4f : 1, reach = 7;
            // Not at every blow. The finishing moves say when.
            const int held = !n.who ? game.victim : n.who <= game.guests.size() ? game.guests[n.who - 1].victim : 0;
            if (id <= sound::SwingBlade && held < 0 && chance() < (id == sound::SwingHeavy ? .8f : .5f))
                speak(now, {sound::Effort, n.x, n.z, id == sound::SwingHeavy ? 1.f : .75f, 0, n.who});
            if (id == sound::HitBlunt && chance() < .3f)
                play(sound::HitSkull, hear(game, n.x, n.z, reach), .6f * n.power * volumeOf);
            // Under the skin there is a body: the harder the blow, the more of its weight is heard.
            if (id >= sound::HitBlunt && id <= sound::HitStab && id != sound::HitThud)
                play(sound::HitThud, hear(game, n.x, n.z, reach),
                     (id == sound::HitCut || id == sound::HitStab ? .45f : .9f) * n.power * n.power * volumeOf);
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
    if (game.dead())
        pain = 0;
    if (pain > 0 && said <= 0) {
        speak(now, {sound::Pain, game.player.x, game.player.z, pain});
        pain = 0;
    }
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
    if (now.game->dead())
        return;
    if (effort > 7 && breath <= 0) {
        const float tired = (effort - 7) / 15;
        play(now.voice.woman() ? sound::BreathWoman : sound::BreathMan, {.2f + .3f * tired, 0, 20000, now.voice.pitch}, volume.voice);
        breath = 1.7f - .6f * tired + .2f * chance();
    }
    // After a long run the heart is heard, and slows down with the character.
    beat -= now.elapsed;
    // And in the arms of a zombie, and with the fever.
    const Simulation &game = *now.game;
    const float fear = std::max(game.held() ? .6f + .4f * std::max(0.f, game.teeth) : 0.f, 1.2f * (game.infection.progress - .35f));
    if ((effort > 11 || fear > 0) && beat <= 0) {
        const float hard = std::max((effort - 11) / 11, std::min(fear, 1.f));
        play(sound::Heart, {.12f + .3f * hard, 0, 20000, 1, 0}, volume.voice);
        beat = 60 / (95 + 45 * hard);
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
        const Simulation &game = *now.game;
        const Rooms &rooms = game.rooms[game.world.level];
        const int here = rooms.at(game.player.x, game.player.z);
        air = leak(game);
        open_.clear();
        const Player &p = game.player;
        if (here)
            game.world.visit({p.x - 9, p.z - 9, p.x + 9, p.z + 9}, [&](ObjectId, const Fixture &o) {
                if (o.piece != Arch + 1 && (o.piece != Door + 1 || o.flags & Solid))
                    return;
                const int a = rooms.ahead(o), b = rooms.behind(o);
                if (a == here || b == here)
                    open_.push_back(a == here ? b : a);
            });
        // Counting a whole storey is not for four times a second.
        const int where = game.lifts.inside >= 0 ? -2 : game.well >= 0 ? -1 : here;
        if (!measured || where != room || game.world.level != storey)
            room = where, storey = game.world.level, measured = true, answer = acoustics(game);
        Space space = answer;
        space.wet *= echo;
        mixer.space(space);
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
        ride = mixer.play(sound::LiftRide, 0, {.1f * volume.doors, 0, 20000, .8f}, false, true), braked = false;
    else if (moving) { // The motor answers to the speed, and the brake is heard before the stop.
        const Lifts::Lift &l = game.lifts.all[k];
        const float speed = l.speed();
        mixer.change(ride, {(.1f + .4f * speed) * volume.doors, 0, 20000, .8f + .2f * speed});
        if (!braked && l.total - l.clock < Lifts::gather * .8f)
            braked = true, play(sound::LiftStop, {.4f}, volume.doors);
    }
    else if (!moving && ride) {
        mixer.stop(ride, .5f), ride = 0;
    }
}
// Now and then something, somewhere near. Never the same three in a row, and never at a fixed time.
void Listener::scare(const Frame &now) {
    rain = std::max(0.f, rain - now.elapsed);
    if ((wait -= now.elapsed) > 0)
        return;
    const auto &list = scares[place.kind];
    const float hurry = place.kind == Scenery::Cellar || place.kind == Scenery::Underground ? .7f : 1;
    wait = (12 + 30 * chance()) * hurry;
    float total = 0;
    auto fresh = [&](const Scare &s) {
        return s.weight > 0 && std::find(recent, recent + 4, int(s.id)) == recent + 4;
    };
    for (const Scare &s : list)
        total += fresh(s) ? s.weight : 0;
    float at = chance() * total;
    for (const Scare &s : list) {
        if (!fresh(s) || (at -= s.weight) > 0)
            continue;
        recent[3] = recent[2], recent[2] = recent[1], recent[1] = recent[0], recent[0] = s.id;
        Hearing h;
        h.gain = s.gain * (.6f + .5f * chance());
        h.pan = 1.7f * chance() - .85f;
        // Outside it is only far. Inside there are walls, and an open door lets more of it in.
        h.cutoff = place.kind >= Scenery::Outside ? 3500 + 2500 * chance() : 1100 + 2200 * chance() + 2000 * air.door;
        // In another room of this storey, when there is one near: from there, and not from anywhere.
        const Simulation &game = *now.game;
        const Rooms &rooms = game.rooms[game.world.level];
        const int here = rooms.at(game.player.x, game.player.z);
        for (int tries = 0; here && tries < 12; ++tries) {
            const float a = chance() * 2 * pi, far = 5 + 11 * chance(), dx = sinf(a) * far, dz = cosf(a) * far;
            const int there = rooms.at(game.player.x + dx, game.player.z + dz);
            if (there && there != here) {
                h.pan = .85f * (dx - dz) * .7071f / far;
                h.gain *= 1.25f - .03f * far;
                break;
            }
        }
        // Keep the same cooldown for a near and a distant version of the same event.
        sound::Id id = s.id;
        if (id == sound::FarThunder)
            rain = 35 + 40 * chance();
        if ((id == sound::FarShot || id == sound::FarGlass) && chance() < .4f) {
            id = id == sound::FarShot ? sound::NearShot : sound::Shatter;
            const bool outside = place.kind >= Scenery::Outside;
            h.gain *= outside ? 2.f : 1.7f;
            h.cutoff = outside ? 18000 : 4500 + 3500 * air.door;
        }
        play(id, h, volume.horror);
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
                              {sound::DoorOpen, .85f}, {sound::ItemMetal, .6f}, {sound::HitBlunt, .9f}, {sound::UndeadManGroan, .6f}, {sound::UiClick, .35f}};
    if (moved == 0)
        sample = 4;
    else if (moved < groups - 1) // The music is already playing.
        play(examples[moved].id, {examples[moved].gain}, is[moved], true);
}
void Listener::frame(const Frame &now, const Options &o) {
    volume = {gainOf(o.ambient), gainOf(o.horror), gainOf(o.steps), gainOf(o.character), gainOf(o.doors),
              gainOf(o.items), gainOf(o.combat), gainOf(o.undead), gainOf(o.clicks), gainOf(o.music)};
    echo = o.echo * .0125f; // The slider starts at 80.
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
            const bool inside = place.kind < Scenery::Outside;
            const float in = std::min(1.f, place.outside + .6f * air.glass + air.door);
            // The street under the windows, and only the wind behind the high ones.
            const bool high = now.game->world.tower() && now.game->world.heights[now.game->world.level] >= 3;
            if (i == bed::Rain && rain > 0 && place.outside > 0) {
                // The roof muffles the shower. A door or an open window lets it in.
                gain = inside ? .32f * in : .37f;
                cutoff = inside ? 950 + 4300 * in : 16000;
            } else if (i == place.bed)
                gain = i == bed::Night ? .42f : i == bed::Cellar ? .27f : i == bed::Machinery || i == bed::Corridor ? .4f : .5f; // Crickets pierce, and so do drops.
            else if (i == (inside && high ? bed::HighWind : bed::ForestWind) && in > 0) {
                gain = .45f * in; // Through the walls only the low part comes.
                cutoff = !inside ? 20000 : 380 + 700 * air.glass + 6000 * air.door;
            } else if (i == bed::Night && inside && !high && air.glass + air.door > .02f) {
                gain = .3f * (.35f * air.glass + air.door);
                cutoff = 1500 + 9000 * air.door;
            }
        }
        if (!live && sample > 0 && i == bed::House)
            gain = .5f;
        const float fade = !live ? .5f : i == bed::Rain ? 3.f : 1.6f;
        mixer.ambience(bed::Id(i), gain * volume.ambience, cutoff, fade);
    }
    mixer.ambience(bed::Music, now.menu ? 1.8f * volume.music : 0, 20000, now.menu ? 2.5f : 1.5f);
}
