#include "maps.h"
#include "housegen.h"
#include "towergen.h"

// "zombies" or "zombies:SEED": the same house as "random:SEED", with zombies that wander inside.
static bool deadScene(const std::string &name, unsigned &seed) {
    return name.rfind("zombies", 0) == 0 && randomScene("random" + name.substr(7), seed);
}
std::string MapMaker::named(const std::string &name) {
    unsigned seed = 0;
    int kind = 0;
    if (randomScene(name, seed))
        return "random:" + std::to_string(seed);
    if (deadScene(name, seed))
        return "zombies:" + std::to_string(seed);
    if (buildingScene(name, kind, seed))
        return std::string("building:") + buildingNames[kind] + ":" + std::to_string(seed);
    return {};
}
std::string MapMaker::make(const std::string &named, std::atomic<int> *done, std::atomic<int> *total) {
    unsigned seed = 0;
    int kind = 0;
    if (randomScene(named, seed))
        return generateHouse(seed);
    if (deadScene(named, seed))
    {
        // One more for each storey that the house has besides the ground floor.
        const std::string house = generateHouse(seed);
        const int others = (house.find("\nbasement ") != house.npos) + (house.find("\nupper ") != house.npos);
        return house + "\nroamers " + std::to_string(5 + others) + "\n";
    }
    return buildingScene(named, kind, seed) ? generateBuilding(kind, seed, done, total) : std::string();
}
void MapMaker::start(const std::string &map) {
    name = map;
    work = std::make_shared<Work>();
    ticket = Jobs::shared().later([job = work, map] { job->text = make(map, &job->done, &job->total); });
}
std::string MapMaker::take() {
    Jobs::shared().finish(ticket);
    std::string text = std::move(work->text);
    cancel();
    return text;
}
