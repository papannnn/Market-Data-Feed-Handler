#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <print>
#include <vector>

int main () {
    using clock = std::chrono::steady_clock;

    constexpr std::size_t N = 1'000'000;
    std::vector<std::int64_t> deltas(N);

    std::print("{}\n", clock::period::den);
    for (std::size_t i = 0; i < N; ++i) {
        auto t1 = clock::now();
        auto t2 = clock::now();
        deltas[i] = std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count();
    }

    std::sort(deltas.begin(), deltas.end());
    std::size_t zeroCnt = 0;
    std::int64_t minNonZero = 1e7;
    std::int64_t median = 1e7;
    std::int64_t p99 = 1e7;
    std::int64_t maxVal = 1e7;

    for (std::size_t i = 0; i < N; ++i) {
        if (deltas[i] == 0) {
            ++zeroCnt;
            continue;
        }

        minNonZero = deltas[i];
        break;
    }

    median = deltas[N / 2];
    p99 = deltas[990'000];
    maxVal = deltas[N - 1];

    std::print("zeroCnt: {}\n", zeroCnt);
    std::print("minNonZero: {}\n", minNonZero);
    std::print("median: {}\n", median);
    std::print("p99: {}\n", p99);
    std::print("maxVal: {}\n", maxVal);
}