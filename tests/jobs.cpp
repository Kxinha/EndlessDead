#undef NDEBUG
#include "../src/jobs.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <numeric>
// Every index runs exactly once, the caller always helps, and the result does not depend on the threads.
int main() {
    for (int threads : {1, 2, 3, 8, 16, 0}) {
        Jobs jobs(threads);
        assert(jobs.threads() >= 2);
        for (int count : {0, 1, 7, 64, 5000})
            for (int grain : {0, 1, 3, 100}) {
                std::vector<int> times(count);
                jobs.each(count, grain, [&](int i) { times[i]++; });
                for (int n : times)
                    assert(n == 1);
            }
        // Thousands of short loops, as in a frame, with background work at the same time.
        std::vector<Jobs::Ticket> tickets;
        std::vector<uint64_t> sums(40);
        for (int k = 0; k < 40; ++k)
            tickets.push_back(jobs.later([&, k] {
                std::vector<uint64_t> part(200);
                jobs.each(200, 5, [&](int i) { part[i] = uint64_t(i) * k; }); // A loop inside a job.
                sums[k] = std::accumulate(part.begin(), part.end(), uint64_t(0));
            }));
        for (int round = 0; round < 3000; ++round) {
            int cells[48] = {};
            jobs.each(48, 4, [&](int i) { cells[i] = i * round; });
            for (int i = 0; i < 48; ++i)
                assert(cells[i] == i * round);
        }
        for (int k = 39; k >= 0; --k) {
            jobs.finish(tickets[k]); // Out of order: does it here when it is still waiting.
            assert(Jobs::done(tickets[k]) && sums[k] == uint64_t(199 * 100) * k);
        }
        jobs.finish(tickets[0]);
        jobs.finish(nullptr);
        // Leaving with work in the queue neither hangs nor crashes.
        for (int k = 0; k < 20; ++k)
            jobs.later([] {});
    }
    puts("jobs ok");
}
