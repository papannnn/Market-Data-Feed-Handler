#include <benchmark/benchmark.h>

#include <cstdlib>

#include "capture_loader.hpp"

#include "orderbook/l2/bookside_map.hpp"
#include "orderbook/l2/bookside_vector.hpp"
#include "orderbook/types.hpp"

static void BM_BookSideVector(benchmark::State& state) {
    const char* path = std::getenv("CAPTURE_BENCH_PATH");
    auto data = bench::loadCapture(path);
    std::int64_t updateSize = static_cast<std::int64_t>(data.asks.size() + data.bids.size());
    
    std::size_t bidLevelSize;;
    std::size_t askLevelSize;
    for (auto _ : state) {
        state.PauseTiming();

        orderbook::l2::BookSideVector<orderbook::BuySide> buySide(10000);
        orderbook::l2::BookSideVector<orderbook::SellSide> sellSide(10000);

        buySide.onSnapshotEvent();
        sellSide.onSnapshotEvent();

        state.ResumeTiming();

        for (auto d : data.asks) {
            sellSide.set(d);
            askLevelSize = sellSide.size();
        }

        for (auto d : data.bids) {
            buySide.set(d);
            bidLevelSize = buySide.size();
        }

        benchmark::DoNotOptimize(sellSide.bestLevel());
        benchmark::DoNotOptimize(buySide.bestLevel());
    }
    state.SetItemsProcessed(state.iterations() * updateSize);
    state.counters["bid_levels"] = static_cast<double>(bidLevelSize);
    state.counters["ask_levels"] = static_cast<double>(askLevelSize);
}

static void BM_BookSideMap(benchmark::State& state) {
    const char* path = std::getenv("CAPTURE_BENCH_PATH");
    auto data = bench::loadCapture(path);
    std::int64_t updateSize = static_cast<std::int64_t>(data.asks.size() + data.bids.size());

    std::size_t bidLevelSize;;
    std::size_t askLevelSize;
    for (auto _ : state) {
        state.PauseTiming();

        orderbook::l2::BookSideMap<orderbook::BuySide> buySide;
        orderbook::l2::BookSideMap<orderbook::SellSide> sellSide;

        buySide.onSnapshotEvent();
        sellSide.onSnapshotEvent();

        state.ResumeTiming();

        for (auto d : data.asks) {
            sellSide.set(d);
            askLevelSize = sellSide.size();
        }

        for (auto d : data.bids) {
            buySide.set(d);
            bidLevelSize = buySide.size();
        }

        benchmark::DoNotOptimize(sellSide.bestLevel());
        benchmark::DoNotOptimize(buySide.bestLevel());
    }
    state.SetItemsProcessed(state.iterations() * updateSize);
    
    state.counters["bid_levels"] = static_cast<double>(bidLevelSize);
    state.counters["ask_levels"] = static_cast<double>(askLevelSize);
}

BENCHMARK(BM_BookSideVector)->Repetitions(5);
BENCHMARK(BM_BookSideMap)->Repetitions(5);