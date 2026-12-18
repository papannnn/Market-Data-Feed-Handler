#include <benchmark/benchmark.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <cstdint>
#include <vector>

#include "capture_loader.hpp"
#include "ladder_config.hpp"
#include "orderbook/l2/bookside_ladder.hpp"
#include "orderbook/l2/bookside_map.hpp"
#include "orderbook/l2/bookside_vector.hpp"

static void BM_BookSideVectorLatency(benchmark::State& state) {
    const char* path = std::getenv("CAPTURE_BENCH_PATH");
    auto data = bench::loadMessage(path);
    
    std::size_t updates = 0;

    for (const auto& msg : data) {
        updates += msg.bids.size() + msg.asks.size();
    }

    std::vector<std::int64_t> deltas(data.size());

    for (auto _ : state) {
        orderbook::l2::BookSideVector<orderbook::BuySide> bookSideBuySide(10000);
        orderbook::l2::BookSideVector<orderbook::SellSide> bookSideSellSide(10000);
        
        bookSideBuySide.onSnapshotEvent();
        bookSideSellSide.onSnapshotEvent();

        for (std::size_t i = 0; i < data.size(); i++) {
            auto t1 = std::chrono::steady_clock::now();
            
            for (auto ask : data[i].asks) {
                bookSideSellSide.set(ask);
            }

            for (auto bid : data[i].bids) {
                bookSideBuySide.set(bid);
            }

            benchmark::DoNotOptimize(bookSideBuySide.bestLevel());
            benchmark::DoNotOptimize(bookSideSellSide.bestLevel());

            auto t2 = std::chrono::steady_clock::now();
            deltas[i] = std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count();
        }

        std::sort(deltas.begin(), deltas.end());
        std::size_t n = deltas.size();
        auto p50  = deltas[n * 50  / 100];
        auto p90  = deltas[n * 90  / 100];
        auto p99  = deltas[n * 99  / 100];
        auto p999 = deltas[n * 999 / 1000];
        auto maxLatency  = deltas.back();

        state.counters["p50_ns"] = static_cast<double>(p50);
        state.counters["p90_ns"] = static_cast<double>(p90);
        state.counters["p99_ns"] = static_cast<double>(p99);
        state.counters["p99_9_ns"] = static_cast<double>(p999);
        state.counters["maxLatency_ns"] = static_cast<double>(maxLatency);
        state.counters["updates"] = static_cast<double>(updates);
    }
}

static void BM_BookSideMapLatency(benchmark::State& state) {
    const char* path = std::getenv("CAPTURE_BENCH_PATH");
    auto data = bench::loadMessage(path);
    
    std::size_t updates = 0;

    for (const auto& msg : data) {
        updates += msg.bids.size() + msg.asks.size();
    }

    std::vector<std::int64_t> deltas(data.size());

    for (auto _ : state) {
        orderbook::l2::BookSideMap<orderbook::BuySide> bookSideBuySide;
        orderbook::l2::BookSideMap<orderbook::SellSide> bookSideSellSide;
        
        bookSideBuySide.onSnapshotEvent();
        bookSideSellSide.onSnapshotEvent();

        for (std::size_t i = 0; i < data.size(); i++) {
            auto t1 = std::chrono::steady_clock::now();
            
            for (auto ask : data[i].asks) {
                bookSideSellSide.set(ask);
            }

            for (auto bid : data[i].bids) {
                bookSideBuySide.set(bid);
            }

            benchmark::DoNotOptimize(bookSideBuySide.bestLevel());
            benchmark::DoNotOptimize(bookSideSellSide.bestLevel());

            auto t2 = std::chrono::steady_clock::now();
            deltas[i] = std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count();
        }

        std::sort(deltas.begin(), deltas.end());
        std::size_t n = deltas.size();
        auto p50  = deltas[n * 50  / 100];
        auto p90  = deltas[n * 90  / 100];
        auto p99  = deltas[n * 99  / 100];
        auto p999 = deltas[n * 999 / 1000];
        auto maxLatency  = deltas.back();

        state.counters["p50_ns"] = static_cast<double>(p50);
        state.counters["p90_ns"] = static_cast<double>(p90);
        state.counters["p99_ns"] = static_cast<double>(p99);
        state.counters["p99_9_ns"] = static_cast<double>(p999);
        state.counters["maxLatency_ns"] = static_cast<double>(maxLatency);
        state.counters["updates"] = static_cast<double>(updates);
    }
}

static void BM_BookSideLadderLatency(benchmark::State& state) {
    const char* path = std::getenv("CAPTURE_BENCH_PATH");
    auto data = bench::loadMessage(path);
    
    std::size_t updates = 0;

    for (const auto& msg : data) {
        updates += msg.bids.size() + msg.asks.size();
    }

    std::vector<std::int64_t> deltas(data.size());

    for (auto _ : state) {
        orderbook::l2::BookSideLadder<orderbook::BuySide, bench::kLadderSlots> bookSideBuySide(bench::kLadderBase, bench::kLadderTick);
        orderbook::l2::BookSideLadder<orderbook::SellSide, bench::kLadderSlots> bookSideSellSide(bench::kLadderBase, bench::kLadderTick);
        
        bookSideBuySide.onSnapshotEvent();
        bookSideSellSide.onSnapshotEvent();

        for (std::size_t i = 0; i < data.size(); i++) {
            auto t1 = std::chrono::steady_clock::now();
            
            for (auto ask : data[i].asks) {
                bookSideSellSide.set(ask);
            }

            for (auto bid : data[i].bids) {
                bookSideBuySide.set(bid);
            }

            benchmark::DoNotOptimize(bookSideBuySide.bestLevel());
            benchmark::DoNotOptimize(bookSideSellSide.bestLevel());

            auto t2 = std::chrono::steady_clock::now();
            deltas[i] = std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count();
        }

        std::sort(deltas.begin(), deltas.end());
        std::size_t n = deltas.size();
        auto p50  = deltas[n * 50  / 100];
        auto p90  = deltas[n * 90  / 100];
        auto p99  = deltas[n * 99  / 100];
        auto p999 = deltas[n * 999 / 1000];
        auto maxLatency  = deltas.back();

        state.counters["p50_ns"] = static_cast<double>(p50);
        state.counters["p90_ns"] = static_cast<double>(p90);
        state.counters["p99_ns"] = static_cast<double>(p99);
        state.counters["p99_9_ns"] = static_cast<double>(p999);
        state.counters["maxLatency_ns"] = static_cast<double>(maxLatency);
        state.counters["updates"] = static_cast<double>(updates);
    }
}

BENCHMARK(BM_BookSideVectorLatency)->Iterations(1)->Repetitions(5);
BENCHMARK(BM_BookSideMapLatency)->Iterations(1)->Repetitions(5);
BENCHMARK(BM_BookSideLadderLatency)->Iterations(1)->Repetitions(5);