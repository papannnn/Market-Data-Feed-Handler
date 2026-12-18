#include <cstddef>
#include <optional>
#include <print>

#include "capture_loader.hpp"
#include "ladder_config.hpp"

#include "orderbook/l2/bookside_ladder.hpp"
#include "orderbook/l2/bookside_map.hpp"
#include "orderbook/types.hpp"


int main () {
    const char* path = std::getenv("CAPTURE_BENCH_PATH");
    auto data = bench::loadMessage(path);

    orderbook::l2::BookSideLadder<orderbook::BuySide, bench::kLadderSlots> buySideLadder(bench::kLadderBase, bench::kLadderTick);
    orderbook::l2::BookSideLadder<orderbook::SellSide, bench::kLadderSlots> sellSideLadder(bench::kLadderBase, bench::kLadderTick);

    orderbook::l2::BookSideMap<orderbook::BuySide> buySideMap;
    orderbook::l2::BookSideMap<orderbook::SellSide> sellSideMap;

    buySideLadder.onSnapshotEvent();
    sellSideLadder.onSnapshotEvent();
    buySideMap.onSnapshotEvent();
    sellSideMap.onSnapshotEvent();

    std::size_t disparityCnt = 0;
    for (std::size_t i = 0; i < data.size(); ++i) {
        
        for (auto ask : data[i].asks) {
            sellSideLadder.set(ask);
            sellSideMap.set(ask);
        }

        for (auto bid : data[i].bids) {
            buySideLadder.set(bid);
            buySideMap.set(bid);
        }

        auto bestAskLadder = sellSideLadder.bestLevel();
        auto bestBidLadder = buySideLadder.bestLevel();

        auto bestAskMap = sellSideMap.bestLevel();
        auto bestBidMap = buySideMap.bestLevel();

        bool disparity = false;
        disparity |= bestAskLadder->first != bestAskMap->first;
        disparity |= bestAskLadder->second != bestAskMap->second;

        disparity |= bestBidLadder->first != bestBidMap->first;
        disparity |= bestBidLadder->second != bestBidMap->second;
        disparityCnt += disparity;

        if (disparity) {
            std::print("idx: {}\n", i);
            std::print("bestAskLadder Price: {}, Qty: {}\n", bestAskLadder->first, bestAskLadder->second);
            std::print("bestAskMap Price: {}, Qty: {}\n", bestAskMap->first, bestAskMap->second);
            std::print("bestBidLadder Price: {}, Qty: {}\n", bestBidLadder->first, bestBidLadder->second);
            std::print("bestBidMap Price: {}, Qty: {}\n", bestBidMap->first, bestBidMap->second);
        }
    }
    std::print("Disparity cnt: {}\n", disparityCnt);
}