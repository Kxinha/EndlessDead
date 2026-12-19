#include "../src/world.h"
#include <chrono>
#include <cstdio>
template <int N> void run(bool turned = false) {
    Grid<N> w;
    for (int j = -300; j < 300; j += 2)
        for (int i = -300; i < 300; i += 2)
            if (turned)
                w.add(turnedBox(i + .4f, j + .35f, .8f, .7f, 10 + (i + j) % 70, 1, Solid | Cutaway));
            else
                w.add({{float(i), float(j), i + .8f, j + .7f}, 1, Solid | Cutaway});
    for (int j = -600; j < 600; ++j)
        for (int i = -600; i < 600; ++i)
            w.setTile(i, j, 1);
    auto t = std::chrono::steady_clock::now();
    unsigned sum = 0;
    for (int k = 0; k < 20000; k++) {
        float x = k % 511 - 255, z = (k * 13) % 511 - 255;
        w.visit({x - 9, z - 6, x + 9, z + 6}, [&](unsigned n, const Fixture &) { sum += n; });
        sum += w.trace(0, 0, 300 * sinf(k * .13f), 300 * cosf(k * .13f), Opaque).id;
    }
    printf("%s %d %zu chunks %.2f MiB payload %.1f ms checksum %u\n", turned ? "turned  " : "straight", N, w.countChunks(),
           sizeof(typename Grid<N>::Chunk) * w.countChunks() / 1048576.,
           std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(), sum);
}
int main() {
    for (int i = 0; i < 3; i++) {
        run<16>();
        run<32>();
        run<64>();
        run<32>(true);
    }
}
