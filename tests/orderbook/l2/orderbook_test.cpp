#include <array>
#include <cstddef>
#include <type_traits>
#include <vector>

#include <orderbook/l2/orderbook.hpp>
#include <orderbook/types.hpp>

#include <gtest/gtest.h>

namespace orderbook::l2 {

    // Don't have copy constructor
    static_assert(!std::is_copy_constructible_v<Orderbook<16>>);
    // Don't have copy assignment
    static_assert(!std::is_copy_assignable_v<Orderbook<16>>);
    // Move construction without throw
    static_assert(std::is_nothrow_move_constructible_v<Orderbook<16>>);
    // Move assignment without throw
    static_assert(std::is_nothrow_move_assignable_v<Orderbook<16>>);

    TEST(OrderbookTest, SnapshotThenUpdatesThenReset) {
        Orderbook<16> orderbook(0, 1);

        ASSERT_FALSE(orderbook.isValid());

        std::vector<Level> askComing{
            {9, 1},
            {10, 1},
            {11, 1}
        };

        std::vector<Level> bidComing{
            {6, 1},
            {7, 1},
            {8, 1}
        };

        for (std::size_t i = 0; i < bidComing.size(); ++i) {
            orderbook.set(Side::Bid, bidComing[i]);
        }

        for (std::size_t i = 0; i < askComing.size(); ++i) {
            orderbook.set(Side::Ask, askComing[i]);
        }

        orderbook.onSnapshotEvent();
        ASSERT_TRUE(orderbook.isValid());

        ASSERT_EQ(3, orderbook.askSize());
        ASSERT_EQ(3, orderbook.bidSize());

        auto bestAsk = orderbook.bestAsk();
        auto bestBid = orderbook.bestBid();
        ASSERT_TRUE(bestAsk.has_value());
        ASSERT_TRUE(bestBid.has_value());
        ASSERT_EQ(9, bestAsk->first);
        ASSERT_EQ(1, bestAsk->second);
        ASSERT_EQ(8, bestBid->first);
        ASSERT_EQ(1, bestBid->second);

        std::array<Level, 3> top3Ask;
        std::array<Level, 3> top3Bid;

        auto nAsk = orderbook.topNAsk(top3Ask);
        auto nBid = orderbook.topNBid(top3Bid);
        ASSERT_EQ(3, nAsk);
        ASSERT_EQ(3, nBid);

        std::vector<Level> expectedAsk{
            {9, 1},
            {10, 1},
            {11, 1}
        };

        std::vector<Level> expectedBid{
            {8, 1},
            {7, 1},
            {6, 1}
        };

        for (std::size_t i = 0; i < expectedAsk.size(); ++i) {
            ASSERT_EQ(expectedAsk[i].first, top3Ask[i].first);
            ASSERT_EQ(expectedAsk[i].second, top3Ask[i].second);
        }

        for (std::size_t i = 0; i < expectedBid.size(); ++i) {
            ASSERT_EQ(expectedBid[i].first, top3Bid[i].first);
            ASSERT_EQ(expectedBid[i].second, top3Bid[i].second);
        }

        askComing = {
            {9, 0},
            {10, 12},
            {11, 19},
            {13, 0}
        };

        bidComing = {
            {6, 2},
            {7, 13},
            {8, 0},
            {13, 0}
        };

        for (std::size_t i = 0; i < bidComing.size(); ++i) {
            orderbook.set(Side::Bid, bidComing[i]);
        }

        for (std::size_t i = 0; i < askComing.size(); ++i) {
            orderbook.set(Side::Ask, askComing[i]);
        }

        ASSERT_EQ(2, orderbook.askSize());
        ASSERT_EQ(2, orderbook.bidSize());

        bestAsk = orderbook.bestAsk();
        bestBid = orderbook.bestBid();
        ASSERT_TRUE(bestAsk.has_value());
        ASSERT_TRUE(bestBid.has_value());
        ASSERT_EQ(10, bestAsk->first);
        ASSERT_EQ(12, bestAsk->second);
        ASSERT_EQ(7, bestBid->first);
        ASSERT_EQ(13, bestBid->second);

        nAsk = orderbook.topNAsk(top3Ask);
        nBid = orderbook.topNBid(top3Bid);
        ASSERT_EQ(2, nAsk);
        ASSERT_EQ(2, nBid);

        expectedAsk = {
            {10, 12},
            {11, 19}
        };

        expectedBid = {
            {7, 13},
            {6, 2}
        };

        for (std::size_t i = 0; i < expectedAsk.size(); ++i) {
            ASSERT_EQ(expectedAsk[i].first, top3Ask[i].first);
            ASSERT_EQ(expectedAsk[i].second, top3Ask[i].second);
        }

        for (std::size_t i = 0; i < expectedBid.size(); ++i) {
            ASSERT_EQ(expectedBid[i].first, top3Bid[i].first);
            ASSERT_EQ(expectedBid[i].second, top3Bid[i].second);
        }

        orderbook.reset();
        ASSERT_FALSE(orderbook.isValid());
        ASSERT_EQ(0, orderbook.askSize());
        ASSERT_EQ(0, orderbook.bidSize());
    }

}
