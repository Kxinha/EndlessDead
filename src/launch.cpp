#include "plantext.h"
#include "launch.h"
#include "maps.h"
#include "scene.h"
#include "simulation.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>

static const char help[] = R"(EndlessDead test options
  --scene NAME          assets/NAME.txt, a scene path, random[:SEED] for a generated house,
                        zombies[:SEED] for the same one with zombies inside, or
                        building:KIND[:SEED], commercial, residential, government or construction
  --storey N            start on this storey of a building, at the lifts (0 is the street)
  --reveal              show the whole storey at once, to check a map. Allows --zoom from 10
  --threads N           threads to use, 1 to 64. By default, one per core
  --dummy X,Z           stationary visibility test character in meters, not hit by blows
  --pos X,Z             starting position in meters
  --aim DEGREES         0 faces +Z, 90 faces +X, 180 faces -Z, 270 faces -X
  --character NAME      character from assets/characters.txt
  --stat NAME=N         height, walk, side, run, sprint or limp (repeatable)
  --scroll N            scroll down N units on the settings page
  --search TEXT         fill both inventory panel searches
  --zoom N              zoom percentage, 55 to 315
  --option KEY=VALUE    override a settings.ini option for this run (repeatable)
  --route T             file or route text, e.g. "1.5s sd 200 run; 60 - 90"
  --record FILE         record gameplay for --route
  --photo FILE.png      replay the route, save an image and exit
  --photos N            combine N frames into one image
  --size WxH            photo size, default 1280x720
  --screen NAME         game, panels, inventory, health, skills, start, friends, maps, buildings, zombies, general, hud, video, controls, sound or debug
  --mouse T             scripted input for panels, inventory, health or skills
                        e.g. "0.2s 300,200; 0.3s 700,300 left" (left, right, ctrl, shift, wheel+, wheel-)
  --hold ITEM           start with this item in the main hand, e.g. fire_axe (src/items.cpp)
  --offhand ITEM        the same in the other hand
  --weak PERCENT        the life the zombies start with, e.g. 40 to try the finishing moves
  --infected N          bitten already, from 0 to 1, where 1 is death
  --tame                the zombies do not attack
  --wound PLACE=N       severity from 0 to 1, e.g. "Left femur=0.8" (src/health.cpp)
  --effect NAME=N       status bar percentage, e.g. Hunger=30 (src/condition.h)
  --temperature NAME=N  temperature in degrees Celsius, e.g. "Right hand=30" (src/regions.h)
  --skill NAME=N        level from 0 to 10, e.g. Carpentry=3.5 (src/skills.h)
  --host                open the scene to friends, on UDP port 27777 (src/session.h)
  --join ADDRESS[:PORT] go into the game of a friend
  --port N              another UDP port for --host
  --name TEXT           the name that the friends see
  --lag MS[,MS[,N]]     a bad network on purpose: milliseconds each way, more at random, percent lost
  --friend NAME,WHO,X,Z,AIM,LIFE  a friend that stands there, for photos (repeatable)
  --simulate            run and log a route without a window
  --plan                print a top view of the scene as text and exit. With --storey, only of that one
  --seed N              generate a repeatable random walk with --simulate
  --time S              walk duration in seconds, default 60
  --dev FOLDER          project folder for live scene, shader and look.def reloads
)";
void Launch::fail(const std::string &why) {
    if (stop)
        return;
    fprintf(stderr, "%s\nUse --help to list options.\n", why.c_str());
    stop = true;
    code = 2;
}
Launch::Launch(int count, char **args) {
    active = count > 1;
    for (int i = 1; i < count && !stop; i++) {
        std::string name = args[i];
        if (name == "--help") {
            fputs(help, stdout);
            stop = true;
            return;
        }
        if (name == "--host") {
            hosts = true;
            continue;
        }
        if (name == "--tame") {
            tame = true;
            continue;
        }
        if (name == "--reveal") {
            reveal = true;
            continue;
        }
        if (name == "--simulate" || name == "--plan") {
            headless = true;
            planOnly = name == "--plan";
            continue;
        }
        if (i + 1 >= count) {
            fail("Unknown option or missing value: " + name);
            return;
        }
        std::string value = args[++i];
        float *none = nullptr;
        // Paths are relative to where the command runs. The game later moves to its own folder.
        auto path = [&] { return std::filesystem::absolute(value).string(); };
        auto numbers = [&](const char *format, auto *a, auto *b) {
            char extra;
            int want = b ? 2 : 1;
            if (sscanf(value.c_str(), (std::string(format) + "%c").c_str(), a, b ? (void *)b : &extra, &extra) != want ||
                !std::isfinite(*a) || (b && !std::isfinite(*b)))
                fail("Invalid value for " + name + ": " + value);
        };
        auto scalar = [&](size_t at, float &out) {
            char extra;
            return at != std::string::npos && sscanf(value.c_str() + at + 1, "%f%c", &out, &extra) == 1 && std::isfinite(out);
        };
        if (name == "--scene") {
            const std::string made = MapMaker::named(value);
            sceneFile = !made.empty()                             ? made
                        : std::filesystem::is_regular_file(value) ? path()
                                                                  : "assets/" + value + ".txt";
        } else if (name == "--dev") {
            dev = path();
            if (!std::filesystem::is_directory(dev + "/src/shaders"))
                fail("--dev requires the project folder: " + value);
        } else if (name == "--storey") {
            int *single = nullptr;
            numbers("%d", &storey, single);
            oneStorey = true;
        } else if (name == "--threads") {
            int *single = nullptr;
            numbers("%d", &Jobs::wanted, single);
            if (!stop && (Jobs::wanted < 1 || Jobs::wanted > 64))
                fail("Threads must be between 1 and 64");
        } else if (name == "--seed") {
            unsigned *single = nullptr;
            numbers("%u", &seed, single);
            seeded = true;
        } else if (name == "--time") {
            numbers("%f", &seconds, none);
            if (!stop && !(seconds > 0 && seconds < 1e6f))
                fail("Invalid duration");
        } else if (name == "--pos") {
            numbers("%f,%f", &x, &z);
            placed = true;
        } else if (name == "--dummy") {
            numbers("%f,%f", &dummyX, &dummyZ);
            dummy = true;
        } else if (name == "--aim") {
            numbers("%f", &aim, none);
            aimed = true;
        } else if (name == "--stat") {
            size_t at = value.find('=');
            float number = 0;
            bool known = false;
            if (scalar(at, number))
                for (auto &f : statFields)
                    if (value.substr(0, at) == f.name && number >= f.low && number <= f.high) {
                        changes.push_back({f.value, number});
                        known = true;
                    }
            if (!known)
                fail("Unknown or out-of-range stat: " + value);
        } else if (name == "--character") {
            character.name = value;
        } else if (name == "--join") {
            if (!Address::parse(value, Session::usual, calls))
                fail("Invalid address: " + value);
        } else if (name == "--port") {
            int number = 0, *single = nullptr;
            numbers("%d", &number, single);
            if (!stop && (number < 1 || number > 65535))
                fail("Invalid port");
            port = uint16_t(number);
        } else if (name == "--name") {
            named = value;
        } else if (name == "--lag") {
            float delay = 0, swing = 0, loss = 0;
            char extra;
            const int read = sscanf(value.c_str(), "%f,%f,%f%c", &delay, &swing, &loss, &extra);
            if (read < 1 || read > 3 || !(delay >= 0 && swing >= 0 && loss >= 0 && delay + swing < 5000 && loss < 100))
                fail("Invalid lag: " + value);
            lag.delay = delay * .001f, lag.swing = swing * .001f, lag.loss = loss * .01f;
        } else if (name == "--friend") {
            char who[2][40];
            Guest g;
            float at[3];
            if (sscanf(value.c_str(), "%39[^,],%39[^,],%f,%f,%f,%f", who[0], who[1], &at[0], &at[1], &at[2], &g.life) != 6 || friends.size() + 1 >= Guest::most)
                fail("Invalid friend: " + value);
            else {
                g.here = true, g.name = who[0], g.look = who[1];
                g.player = standing({}, at[0], at[1], at[2]);
                g.player.daze.dead = g.life > 0 ? -1.f : 2.f;
                friends.push_back(g);
            }
        } else if (name == "--hold" || name == "--offhand") {
            int &type = name == "--hold" ? hold : offhand;
            type = findItemType(value);
            if (type < 0)
                fail("Unknown item: " + value);
        } else if (name == "--search") {
            search = value;
        } else if (name == "--scroll") {
            numbers("%f", &scroll, none);
        } else if (name == "--zoom") {
            numbers("%f", &zoom, none);
            zoomed = true;
        } else if (name == "--size") {
            numbers("%dx%d", &width, &height);
            if (!stop && (width < 64 || height < 64 || width > 4096 || height > 4096))
                fail("Size must be between 64 and 4096");
        } else if (name == "--photos") {
            int *single = nullptr;
            numbers("%d", &photos, single);
            if (!stop && (photos < 1 || photos > 64))
                fail("--photos accepts 1 to 64");
        } else if (name == "--photo")
            photo = path();
        else if (name == "--record")
            record = path();
        else if (name == "--screen")
            screen = value;
        else if (name == "--mouse") {
            std::string error = pointer.parse(value);
            if (!error.empty())
                fail(error);
        } else if (name == "--infected") {
            infected = std::clamp(float(atof(value.c_str())), .001f, 1.f);
        } else if (name == "--weak") {
            weak = std::clamp(float(atof(value.c_str())), 1.f, 100.f);
        } else if (name == "--wound") {
            const size_t at = value.find('=');
            Layer layer;
            int place;
            float severity = 0;
            if (at == std::string::npos || !findPlace(value.substr(0, at).c_str(), layer, place) ||
                !scalar(at, severity) || !(severity > 0 && severity <= 1))
                fail("Invalid wound: " + value);
            else
                health.hurt(layer, place, severity);
        } else if (name == "--effect") {
            const size_t at = value.find('=');
            const int found = at == std::string::npos ? -1 : findNeed(value.substr(0, at).c_str());
            float level = 0;
            if (found < 0 || !scalar(at, level) || !(level >= 0 && level <= 100))
                fail("Invalid effect: " + value);
            else
                condition.level[found] = level;
        } else if (name == "--temperature") {
            const size_t at = value.find('=');
            const int found = at == std::string::npos ? -1 : findRegion(value.substr(0, at).c_str());
            float degrees = 0;
            if (found < 0 || !scalar(at, degrees) || !(degrees >= Condition::coldest && degrees <= Condition::hottest))
                fail("Invalid temperature: " + value);
            else
                condition.celsius[found] = degrees;
        } else if (name == "--skill") {
            const size_t at = value.find('=');
            const int found = at == std::string::npos ? -1 : findSkill(value.substr(0, at).c_str());
            float level = 0;
            if (found < 0 || !scalar(at, level) || !(level >= 0 && level <= Skills::levels))
                fail("Invalid skill: " + value);
            else {
                skills.level[found] = uint8_t(level);
                skills.xp[found] = skills.full(found) ? 0 : (level - int(level)) * Skills::needed(found, int(level));
            }
        } else if (name == "--option")
            settings.push_back(value);
        else if (name == "--route") {
            std::string text;
            if (!readText(value, text))
                text = value;
            std::string error = route.parse(text);
            if (!error.empty())
                fail(error);
            if (route.placed && !placed) {
                x = route.x, z = route.z, aim = route.aim;
                placed = true;
            }
            routed = true;
        } else
            fail("Unknown option: " + name);
    }
    const char *screens[] = {"game", "panels", "inventory", "health", "skills", "start", "friends", "character", "maps", "buildings", "zombies", "general", "hud", "video", "controls", "sound", "debug"};
    bool known = false;
    for (auto name : screens)
        known = known || screen == name;
    if (!known)
        fail("Unknown screen: " + screen);
}
void Launch::applySettings(Options &options) {
    for (auto &pair : settings) {
        size_t at = pair.find('=');
        if (at == std::string::npos || !options.set(pair.substr(0, at).c_str(), atoi(pair.c_str() + at + 1)))
            return fail("Unknown settings.ini option: " + pair);
    }
}
void Launch::loadScene() {
    if (!dev.empty())
        assets = dev + "/assets";
    std::string list;
    std::vector<Character> all;
    std::string wrong = readText(assets + "/characters.txt", list) ? readCharacters(list, all) : "could not open file";
    bool found = false;
    for (auto &c : all)
        if (c.name == character.name) {
            character = c;
            found = true;
        }
    if (!found && (active || !wrong.empty())) {
        wrong = "characters.txt: " + (wrong.empty() ? "missing " + character.name : wrong);
        if (character.name != "default")
            return fail(wrong);
        fprintf(stderr, "%s\n", wrong.c_str());
    }
    for (auto &c : changes)
        character.stats.*c.first = c.second;
    character.stats = resolve(character.stats, {});
    bool chosen = !sceneFile.empty();
    if (!chosen)
        sceneFile = dev.empty() ? "assets/debug.txt" : dev + "/assets/debug.txt";
    World probe;
    Start entry;
    const bool generated = !MapMaker::named(sceneFile).empty();
    if (generated)
        scene = MapMaker::make(sceneFile);
    std::string error = generated || readText(sceneFile, scene) ? readScene(scene, probe, entry)
                                                                                   : "could not open file";
    if (error.empty()) {
        const int n = probe.at(storey);
        if (storey && (n < 0 || probe.wells[n].empty()))
            return fail("There is no storey " + std::to_string(storey) + " with stairs in " + sceneFile);
        if (storey && !placed) { // In front of the first stairs.
            const Box door = stairPart(probe.get(probe.wells[n][0]), .5f, 1, .5f, 1);
            x = door.x + (probe.stops[n].empty() ? 0 : 5.5f), z = door.z + 2.8f, aim = 180, placed = true;
        }
        return;
    }
    if (chosen || headless || !photo.empty())
        return fail(sceneFile + ": " + error);
    // A player with a damaged file still gets a room.
    fprintf(stderr, "%s: %s\n", sceneFile.c_str(), error.c_str());
    scene = "room -1000 -800 1000 800\nstart -350 0 90\nfurniture column -50 -50\n";
}
int Launch::simulate() {
    Simulation game;
    game.player.stats = character.stats;
    Start entry;
    game.health = health;
    game.condition = condition;
    game.skills = skills;
    std::string error = readScene(scene, game.world, entry, &game.items);
    if (!error.empty()) {
        fprintf(stderr, "%s\n", error.c_str());
        return 1;
    }
    if (planOnly) {
        const int n = game.world.at(storey);
        if (oneStorey && n >= 0)
            game.world.selectLevel(n);
        fputs(planText(game.world, placed ? x : entry.x, placed ? z : entry.z, !oneStorey).c_str(), stdout);
        return 0;
    }
    if (hold >= 0)
        game.items.add(hold, 1, Place::worn(MainHand));
    if (offhand >= 0)
        game.items.add(offhand, 1, Place::worn(OffHand));
    if (placed)
        entry = {x, z, aim};
    else if (aimed)
        entry.aim = aim;
    game.start(entry.x, entry.z, entry.aim);
    if (seeded)
        route = Route::random(seed, int(seconds * 120));
    else if (!routed)
        route.legs.push_back({int(seconds * 120), {0, 0, entry.aim, false}});
    auto &p = game.player;
    int total = route.steps(), now = 0;
    float walked = 0, top = 0;
    auto log = [&](const char *note) {
        float facing = p.angle * 180 / pi;
        printf("step %d  t %.2f  x %.3f  z %.3f  speed %.2f  aim %.0f  feet %s%s%s\n", now, now * dt, p.x, p.z,
               p.speed, facing < 0 ? facing + 360 : facing, p.feet[1].planted ? "L" : "-",
               p.feet[0].planted ? "R" : "-", note);
    };
    log("");
    Command c;
    while (route.next(c)) {
        float oldX = p.x, oldZ = p.z;
        int level = game.world.level;
        game.step(c);
        now++;
        if (level == game.world.level)
            walked += hypotf(p.x - oldX, p.z - oldZ);
        top = std::max(top, p.speed);
        std::string error = game.check();
        if (!error.empty()) {
            log(("  ERROR: " + error).c_str());
            return 1;
        }
        if (now % 60 == 0 || now == total)
            log("");
    }
    printf("end  walked %.2f m  top speed %.2f m/s  objects %zu  no errors\n", walked, top,
           game.world.countObjects());
    return 0;
}
