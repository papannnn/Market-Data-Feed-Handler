#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <vector>

#include <benchmark/benchmark.h>

#include "binance/feed_handler.hpp"
#include "capture_loader.hpp"
#include "concurrency/seqlock.hpp"
#include "ladder_config.hpp"
#include "orderbook/l2/book_frame.hpp"
#include "orderbook/l2/book_sink.hpp"
#include "orderbook/l2/draw_book.hpp"
#include "orderbook/l2/orderbook.hpp"

static void BM_PublishSeqlockLatency(benchmark::State& state) {
    const char* pathStream = std::getenv("CAPTURE_BENCH_PATH");
    const char* pathSnapshot = std::getenv("CAPTURE_BENCH_SNAPSHOT_PATH");

    auto dataStream = bench::loadMessageToVectorOfBytes(pathStream);
    auto dataSnapshot = bench::loadSnapshot(pathSnapshot);

    std::vector<std::int64_t> deltas(dataStream.size());
    for (auto _ : state) {
        orderbook::l2::Orderbook<bench::kLadderSlots> orderbook(bench::kLadderBase, bench::kLadderTick);
        orderbook::l2::BookSink<bench::kLadderSlots> sink(orderbook);
        binance::FeedHandler<orderbook::l2::BookSink<bench::kLadderSlots>> feedHandler(sink);

        feedHandler.onSnapshot(dataSnapshot);

        concurrency::Seqlock<orderbook::l2::BookFrame<10>> latest;
        for (std::size_t i = 0; i < dataStream.size(); i++) {
            feedHandler.onDepthUpdate(dataStream[i]);
            auto t1 = std::chrono::steady_clock::now();
            latest.write(orderbook::l2::makeFrame<10>(orderbook));
            auto t2 = std::chrono::steady_clock::now();

            deltas[i] = std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count();
        }

        std::sort(deltas.begin(), deltas.end());
        std::size_t n = deltas.size();
        state.counters["p50_ns"]   = static_cast<double>(deltas[n * 50 / 100]);
        state.counters["p90_ns"]   = static_cast<double>(deltas[n * 90 / 100]);
        state.counters["p99_ns"]   = static_cast<double>(deltas[n * 99 / 100]);
        state.counters["p99_9_ns"] = static_cast<double>(deltas[n * 999 / 1000]);
        state.counters["maxLatency_ns"] = static_cast<double>(deltas.back());
        state.counters["applied"]  = static_cast<double>(n);
    }
}

static void BM_PublishDrawLatency(benchmark::State& state) {
    const char* pathStream = std::getenv("CAPTURE_BENCH_PATH");
    const char* pathSnapshot = std::getenv("CAPTURE_BENCH_SNAPSHOT_PATH");

    auto dataStream = bench::loadMessageToVectorOfBytes(pathStream);
    auto dataSnapshot = bench::loadSnapshot(pathSnapshot);

    std::vector<std::int64_t> deltas(dataStream.size());
    for (auto _ : state) {
        orderbook::l2::Orderbook<bench::kLadderSlots> orderbook(bench::kLadderBase, bench::kLadderTick);
        orderbook::l2::BookSink<bench::kLadderSlots> sink(orderbook);
        binance::FeedHandler<orderbook::l2::BookSink<bench::kLadderSlots>> feedHandler(sink);

        feedHandler.onSnapshot(dataSnapshot);
        std::ofstream out("/dev/null");
        for (std::size_t i = 0; i < dataStream.size(); i++) {
            feedHandler.onDepthUpdate(dataStream[i]);
            auto t1 = std::chrono::steady_clock::now();
            orderbook::l2::drawBook(out, orderbook::l2::makeFrame<10>(orderbook));
            auto t2 = std::chrono::steady_clock::now();

            deltas[i] = std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count();
        }

        std::sort(deltas.begin(), deltas.end());
        std::size_t n = deltas.size();
        state.counters["p50_ns"]   = static_cast<double>(deltas[n * 50 / 100]);
        state.counters["p90_ns"]   = static_cast<double>(deltas[n * 90 / 100]);
        state.counters["p99_ns"]   = static_cast<double>(deltas[n * 99 / 100]);
        state.counters["p99_9_ns"] = static_cast<double>(deltas[n * 999 / 1000]);
        state.counters["maxLatency_ns"] = static_cast<double>(deltas.back());
        state.counters["applied"]  = static_cast<double>(n);
    }
}

BENCHMARK(BM_PublishSeqlockLatency)->Iterations(1)->Repetitions(5);
BENCHMARK(BM_PublishDrawLatency)->Iterations(1)->Repetitions(5);