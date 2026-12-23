#pragma once

#include "orderbook/l2/orderbook.hpp"
#include "orderbook/types.hpp"
#include <array>
#include <cstddef>
#include <type_traits>

namespace orderbook::l2 {

    struct FrameLevel {
        Price price;
        Quantity qty;
    };

    template <std::size_t N>
    struct BookFrame {
        std::array<FrameLevel, N> asks;
        std::array<FrameLevel, N> bids;
        std::size_t askCnt{0};
        std::size_t bidCnt{0};
        bool valid{false};
    };
    static_assert(std::is_trivially_copyable_v<BookFrame<10>>);

    template <std::size_t N, std::size_t Slots>
    BookFrame<N> makeFrame(const Orderbook<Slots>& orderbook) {
        BookFrame<N> frame{};
        if (!orderbook.isValid()) {
            return frame;
        }

        std::array<Level, N> topNAsk;
        std::array<Level, N> topNBid;
        
        auto askCnt = orderbook.topNAsk(topNAsk);
        auto bidCnt = orderbook.topNBid(topNBid);

        frame.askCnt = *askCnt;
        frame.bidCnt = *bidCnt;

        for (std::size_t i = 0; i < frame.askCnt; ++i) {
            frame.asks[i] = { topNAsk[i].first, topNAsk[i].second };
        }

        for (std::size_t i = 0; i < frame.bidCnt; ++i) {
            frame.bids[i] = { topNBid[i].first, topNBid[i].second };
        }

        frame.valid = true;
        return frame;
    }
}