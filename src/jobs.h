#pragma once
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

// Every core of the computer. Two kinds of work, both for things that do not touch each other:
//   each(count, grain, fn)  runs fn(i) for every i and returns when all are done. The caller works too, so with
//                           two cores or with every worker busy it is still at least as fast as a plain loop. It
//                           may be called from inside another job.
//   later(fn)               runs in the background and never makes a frame wait. Keep the ticket: done() asks,
//                           finish() needs it now (and does it right here when nobody has started it).
// Rules: OpenGL and Raylib's drawing only on the main thread. A job reads what nobody changes meanwhile (or its
// own copy) and writes only what is its own: element i of a list, never the list. The result cannot depend on
// the number of threads or on their order, so a seed, a route and a photo are the same on every computer.
struct Jobs {
    explicit Jobs(int threads = 0); // Zero: one per core.
    ~Jobs();
    Jobs(const Jobs &) = delete;
    Jobs &operator=(const Jobs &) = delete;
    static Jobs &shared();
    static int wanted; // Threads of shared(), before its first use. Zero: one per core (--threads).
    int threads() const { return int(workers.size()) + 1; } // With the caller.

    template <class F> void each(int count, int grain, F fn) {
        run(count, grain, [](void *data, int from, int to) {
            F &call = *static_cast<F *>(data);
            for (int i = from; i < to; ++i)
                call(i);
        }, &fn);
    }
    struct Task {
        std::function<void()> work;
        std::atomic<int> state{0}; // Waiting, running, done.
    };
    using Ticket = std::shared_ptr<Task>;
    Ticket later(std::function<void()> work);
    static bool done(const Ticket &t) { return !t || t->state.load(std::memory_order_acquire) == 2; }
    void finish(const Ticket &t);

  private:
    using Slice = void (*)(void *, int, int);
    struct Loop {
        Slice slice;
        void *data;
        int count, grain;
        std::atomic<int> next{0};
        int users = 0; // Workers inside it, under the lock.
        bool take() {
            int from = next.fetch_add(grain, std::memory_order_relaxed);
            if (from >= count)
                return false;
            slice(data, from, std::min(count, from + grain));
            return true;
        }
    };
    std::vector<std::thread> workers;
    std::vector<Loop *> loops;
    std::deque<Ticket> tasks;
    std::mutex lock;
    std::condition_variable wake, idle;
    std::atomic<unsigned> news{0}; // Changes with every new piece of work, for the short wait before sleeping.
    bool quit = false;
    void run(int count, int grain, Slice slice, void *data);
    void work();
    bool perform(const Ticket &t);
};
