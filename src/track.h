#pragma once
#include <algorithm>
#include <cmath>

// When to show what comes from another computer. Every packet says at which moment of that computer its pictures were
// taken, and the way takes longer for some than for others. So all of it is shown a little late, in order: just late
// enough for nearly every picture to be there when its turn comes. Seconds everywhere.
struct Clock {
    static constexpr int most = 64; // Packets it remembers, about two seconds.
    static constexpr double least = .030, longest = .35; // How late it may show.
    double late = .1;      // How late it shows now.
    bool running = false;
    double shown = 0;      // The moment of the other computer that is on the screen.

    // A packet arrived. Each: seconds from one to the next when none is lost.
    void heard(double moment, double now, double each) {
        if (count && moment > last) // Of the ones that did not come, what came instead says when they would have been missed.
            for (int i = 1; i <= 8 && last + i * each < moment - each / 2; i++)
                gaps[count++ % most] = now - (last + i * each);
        if (!count || moment > last)
            last = moment;
        gaps[count++ % most] = now - moment;
        step = each;
        measure();
    }
    // Goes on by this much. It never jumps, except after a long silence: it runs up to a tenth faster or slower.
    double pass(double now, double elapsed) {
        if (!count)
            return shown;
        const double goal = now - first - late;
        if (!running || fabs(goal - shown) > .6)
            shown = goal, running = true;
        else
            shown += elapsed + std::clamp(goal - shown - elapsed, -.1 * elapsed, .1 * elapsed);
        return shown;
    }

  private:
    double gaps[most];
    int count = 0;
    double last = 0, first = 0, step = .033;
    void measure() {
        double sorted[most];
        const int n = std::min(count, most);
        std::copy(gaps, gaps + n, sorted);
        std::sort(sorted, sorted + n);
        first = sorted[0];
        late = std::clamp(step + (sorted[std::max(0, n - 1 - n / 24)] - first) + .006, least, longest);
    }
};
// The last pictures of one body, and the two around a moment.
template <class T> struct Track {
    static constexpr int most = 32;
    struct Shot {
        double at = 0;
        T what{};
    };
    Shot shots[most];
    int count = 0; // Ever. The last ones are kept.

    const Shot &back(int n) const { return shots[(count - 1 - n) % most]; }
    void add(double at, const T &what) {
        if (count && at <= back(0).at) // Late or twice.
            return;
        shots[count++ % most] = {at, what};
    }
    void clear() { count = 0; }
    // Share: from a, zero, to b, one. Before the first and after the last one they are the same picture.
    bool around(double moment, const T *&a, const T *&b, float &share) const {
        if (!count)
            return false;
        const int n = std::min(count, most);
        int i = 0;
        while (i < n && back(i).at > moment)
            i++;
        a = &back(std::min(i, n - 1)).what, b = &back(std::max(i - 1, 0)).what;
        const double from = back(std::min(i, n - 1)).at, to = back(std::max(i - 1, 0)).at;
        share = to > from ? float((moment - from) / (to - from)) : 1;
        return true;
    }
};
