#include "jobs.h"
#include <algorithm>
#include <chrono>

int Jobs::wanted = 0;
Jobs &Jobs::shared() {
    static Jobs all(wanted);
    return all;
}
Jobs::Jobs(int threads) {
    if (threads <= 0)
        threads = int(std::thread::hardware_concurrency());
    // At least one worker, even with a single core: background work must not wait for a frame to end.
    for (int i = std::clamp(threads, 2, 64); i > 1; --i)
        workers.emplace_back([this] { work(); });
}
Jobs::~Jobs() {
    {
        std::lock_guard<std::mutex> guard(lock);
        quit = true;
    }
    wake.notify_all();
    for (auto &w : workers)
        w.join();
}
void Jobs::run(int count, int grain, Slice slice, void *data) {
    grain = std::max(1, grain);
    if (count <= grain) {
        if (count > 0)
            slice(data, 0, count);
        return;
    }
    Loop loop{slice, data, count, grain};
    {
        std::lock_guard<std::mutex> guard(lock);
        loops.push_back(&loop);
        news.fetch_add(1, std::memory_order_release);
    }
    const int helpers = std::min(int(workers.size()), (count - 1) / grain);
    if (helpers == int(workers.size()))
        wake.notify_all();
    else
        for (int i = 0; i < helpers; ++i)
            wake.notify_one();
    while (loop.take()) {
    }
    std::unique_lock<std::mutex> guard(lock);
    loops.erase(std::find(loops.begin(), loops.end(), &loop)); // Nobody else can enter it now.
    idle.wait(guard, [&] { return loop.users == 0; });
}
Jobs::Ticket Jobs::later(std::function<void()> fn) {
    auto task = std::make_shared<Task>();
    task->work = std::move(fn);
    {
        std::lock_guard<std::mutex> guard(lock);
        tasks.push_back(task);
        news.fetch_add(1, std::memory_order_release);
    }
    wake.notify_one();
    return task;
}
bool Jobs::perform(const Ticket &t) {
    int waiting = 0;
    if (!t->state.compare_exchange_strong(waiting, 1, std::memory_order_acq_rel))
        return false;
    t->work();
    t->work = nullptr; // Frees what it captured.
    {
        std::lock_guard<std::mutex> guard(lock);
        t->state.store(2, std::memory_order_release);
    }
    idle.notify_all();
    return true;
}
void Jobs::finish(const Ticket &t) {
    if (done(t) || perform(t))
        return;
    std::unique_lock<std::mutex> guard(lock);
    idle.wait(guard, [&] { return done(t); });
}
void Jobs::work() {
    std::unique_lock<std::mutex> guard(lock);
    for (;;) {
        // Loops first: somebody waits for them. The newest one is the innermost.
        Loop *loop = nullptr;
        for (size_t i = loops.size(); i-- > 0 && !loop;)
            if (loops[i]->next.load(std::memory_order_relaxed) < loops[i]->count)
                loop = loops[i];
        if (loop) {
            loop->users++;
            guard.unlock();
            while (loop->take()) {
            }
            guard.lock();
            if (--loop->users == 0)
                idle.notify_all();
            continue;
        }
        if (quit)
            return;
        if (!tasks.empty()) {
            Ticket t = std::move(tasks.front());
            tasks.pop_front();
            guard.unlock();
            perform(t);
            t.reset();
            guard.lock();
            continue;
        }
        // The loops of one frame come close together: look for the next one a moment before sleeping, which
        // costs far more to wake up from.
        const unsigned seen = news.load(std::memory_order_acquire);
        guard.unlock();
        const auto until = std::chrono::steady_clock::now() + std::chrono::microseconds(30);
        while (news.load(std::memory_order_acquire) == seen && std::chrono::steady_clock::now() < until)
            std::this_thread::yield();
        guard.lock();
        wake.wait(guard, [&] { return quit || !tasks.empty() || news.load(std::memory_order_relaxed) != seen; });
    }
}
