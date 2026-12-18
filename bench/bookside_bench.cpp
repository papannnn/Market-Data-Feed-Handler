#include <benchmark/benchmark.h>

#include <cstdlib>

#include "capture_loader.hpp"

#include "orderbook/l2/bookside_ladder.hpp"
#include "orderbook/l2/bookside_map.hpp"
#include "orderbook/l2/bookside_vector.hpp"
#include "orderbook/types.hpp"

static void BM_BookSideVector(benchmark::State& state) {
    const char* path = std::getenv("CAPTURE_BENCH_PATH");
    auto data = bench::loadMessage(path);
    
    std::size_t updates = 0;
    std::size_t bidLevelSize = 0;
    std::size_t askLevelSize = 0;

    for (const auto& msg : data) {
        updates += msg.bids.size() + msg.asks.size();
    }

    for (auto _ : state) {
        state.PauseTiming();

        orderbook::l2::BookSideVector<orderbook::BuySide> buySide(10000);
        orderbook::l2::BookSideVector<orderbook::SellSide> sellSide(10000);        

        buySide.onSnapshotEvent();
        sellSide.onSnapshotEvent();

        state.ResumeTiming();

        for (const bench::Message& msg : data) {
            for (orderbook::Level lvl : msg.asks) {
                sellSide.set(lvl);
            }

            for (orderbook::Level lvl : msg.bids) {
                buySide.set(lvl);
            }
        }

        bidLevelSize = buySide.size();
        askLevelSize = sellSide.size();

        benchmark::DoNotOptimize(sellSide.bestLevel());
        benchmark::DoNotOptimize(buySide.bestLevel());
    }
    state.SetItemsProcessed(state.iterations() * static_cast<std::int64_t>(updates));
    state.counters["bid_levels"] = static_cast<double>(bidLevelSize);
    state.counters["ask_levels"] = static_cast<double>(askLevelSize);
}

static void BM_BookSideMap(benchmark::State& state) {
    const char* path = std::getenv("CAPTURE_BENCH_PATH");
    auto data = bench::loadMessage(path);
    
    std::size_t updates = 0;
    std::size_t bidLevelSize = 0;
    std::size_t askLevelSize = 0;

    for (const auto& msg : data) {
        updates += msg.bids.size() + msg.asks.size();
    }

    for (auto _ : state) {
        state.PauseTiming();

        orderbook::l2::BookSideMap<orderbook::BuySide> buySide;
        orderbook::l2::BookSideMap<orderbook::SellSide> sellSide;

        buySide.onSnapshotEvent();
        sellSide.onSnapshotEvent();

        state.ResumeTiming();

        for (const bench::Message& msg : data) {
            for (orderbook::Level lvl : msg.asks) {
                sellSide.set(lvl);
            }

            for (orderbook::Level lvl : msg.bids) {
                buySide.set(lvl);
            }
        }

        bidLevelSize = buySide.size();
        askLevelSize = sellSide.size();

        benchmark::DoNotOptimize(sellSide.bestLevel());
        benchmark::DoNotOptimize(buySide.bestLevel());
    }
    state.SetItemsProcessed(state.iterations() * static_cast<std::int64_t>(updates));
    state.counters["bid_levels"] = static_cast<double>(bidLevelSize);
    state.counters["ask_levels"] = static_cast<double>(askLevelSize);
}

static void BM_BookSideLadder(benchmark::State& state) {
    const char* path = std::getenv("CAPTURE_BENCH_PATH");
    auto data = bench::loadMessage(path);
    
    std::size_t updates = 0;
    std::size_t bidLevelSize = 0;
    std::size_t askLevelSize = 0;

    for (const auto& msg : data) {
        updates += msg.bids.size() + msg.asks.size();
    }

    for (auto _ : state) {
        state.PauseTiming();

        orderbook::l2::BookSideLadder<orderbook::BuySide, 131072> buySide(4'760'000'000'000, 1'000'000);
        orderbook::l2::BookSideLadder<orderbook::SellSide, 131072> sellSide(4'760'000'000'000, 1'000'000);

        buySide.onSnapshotEvent();
        sellSide.onSnapshotEvent();

        state.ResumeTiming();

        for (const bench::Message& msg : data) {
            for (orderbook::Level lvl : msg.asks) {
                sellSide.set(lvl);
            }

            for (orderbook::Level lvl : msg.bids) {
                buySide.set(lvl);
            }
        }

        bidLevelSize = buySide.size();
        askLevelSize = sellSide.size();

        benchmark::DoNotOptimize(sellSide.bestLevel());
        benchmark::DoNotOptimize(buySide.bestLevel());
    }
    state.SetItemsProcessed(state.iterations() * static_cast<std::int64_t>(updates));
    state.counters["bid_levels"] = static_cast<double>(bidLevelSize);
    state.counters["ask_levels"] = static_cast<double>(askLevelSize);
}

BENCHMARK(BM_BookSideVector)->Repetitions(5);
BENCHMARK(BM_BookSideMap)->Repetitions(5);
BENCHMARK(BM_BookSideLadder)->Repetitions(5);