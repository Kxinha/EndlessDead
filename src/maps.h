#pragma once
#include "jobs.h"
#include <atomic>
#include <memory>
#include <string>

// The maps that are made instead of read, by name: "random:SEED" is a house (src/housegen.h), "zombies:SEED"
// the same one with zombies inside, and "building:KIND:SEED" a tall building (src/towergen.h). The seed may be missing: any one will do.
struct MapMaker {
    // The full name, with its seed, or an empty text for a map that comes from a file.
    static std::string named(const std::string &name);
    static std::string make(const std::string &named, std::atomic<int> *done = nullptr, std::atomic<int> *total = nullptr);

    // In the background, so the window goes on drawing.
    void start(const std::string &named);
    bool busy() const { return work != nullptr; }
    bool ready() const { return work && Jobs::done(ticket); }
    std::string take(); // The scene. Only when ready.
    void cancel() { work.reset(), ticket.reset(); } // It ends alone and nobody looks at it.
    // Storeys made and storeys to make. Both zero while it does not know.
    int done() const { return work ? work->done.load() : 0; }
    int total() const { return work ? work->total.load() : 0; }
    std::string name;

  private:
    struct Work {
        std::string text;
        std::atomic<int> done{0}, total{0};
    };
    std::shared_ptr<Work> work;
    Jobs::Ticket ticket;
};
