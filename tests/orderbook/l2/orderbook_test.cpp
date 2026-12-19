// Orderbook is a thin layer over two BookSideLadders. The ladder tests already
// cover price logic (best level, top-N order, removal, edge prices), so these
// tests only check what Orderbook adds: routing by Side, the two sides staying
// independent, and the whole-book operations.
#include <array>
#include <cstddef>
#include <expected>
#include <type_traits>
#include <utility>
#include <vector>

#include <orderbook/l2/orderbook.hpp>
#include <orderbook/types.hpp>

#include <gtest/gtest.h>

namespace orderbook::l2 {

    using Book = Orderbook<16>;

    // Copying a real book would copy 2 GB, so it must not compile; moving must
    // work, and must be noexcept so std::vector<Orderbook> can grow.
    static_assert(!std::is_copy_constructible_v<Book>);
    static_assert(!std::is_copy_assignable_v<Book>);
    static_assert(std::is_nothrow_move_constructible_v<Book>);
    static_assert(std::is_nothrow_move_assignable_v<Book>);
    static_assert(!std::is_convertible_v<std::pair<Price, Price>, Book>);

    TEST(Orderbook, InvalidBeforeSnapshot) {
        Book book(0, 1);
        book.set(Side::Bid, { 3, 1 });
        book.set(Side::Ask, { 5, 1 });

        ASSERT_FALSE(book.isValid());
        ASSERT_EQ(BooksideError::BookInvalid, book.bestBid().error());
        ASSERT_EQ(BooksideError::BookInvalid, book.bestAsk().error());

        std::array<Level, 5> out;
        ASSERT_EQ(BooksideError::BookInvalid, book.topNBid(out).error());
        ASSERT_EQ(BooksideError::BookInvalid, book.topNAsk(out).error());
    }

    TEST(Orderbook, ValidAfterSnapshot) {
        Book book(0, 1);
        book.onSnapshotEvent();

        ASSERT_TRUE(book.isValid());
    }

    TEST(Orderbook, EmptyAfterSnapshot) {
        Book book(0, 1);
        book.onSnapshotEvent();

        ASSERT_EQ(BooksideError::BookEmpty, book.bestBid().error());
        ASSERT_EQ(BooksideError::BookEmpty, book.bestAsk().error());
        ASSERT_EQ(0u, book.bidSize());
        ASSERT_EQ(0u, book.askSize());
    }

    TEST(Orderbook, SetRoutesToCorrectSide) {
        Book book(0, 1);
        book.set(Side::Bid, { 3, 7 });
        book.set(Side::Ask, { 5, 9 });
        book.onSnapshotEvent();

        ASSERT_EQ(1u, book.bidSize());
        ASSERT_EQ(1u, book.askSize());

        auto bid = book.bestBid();
        ASSERT_TRUE(bid.has_value());
        ASSERT_EQ(3, bid->first);
        ASSERT_EQ(7, bid->second);

        auto ask = book.bestAsk();
        ASSERT_TRUE(ask.has_value());
        ASSERT_EQ(5, ask->first);
        ASSERT_EQ(9, ask->second);
    }

    TEST(Orderbook, SidesUseTheirOwnBestDirection) {
        Book book(0, 1);
        for (Price p : { 1, 2, 3 }) {
            book.set(Side::Bid, { p, 1 });
        }
        for (Price p : { 4, 5, 6 }) {
            book.set(Side::Ask, { p, 1 });
        }
        book.onSnapshotEvent();

        ASSERT_EQ(3, book.bestBid()->first);  // highest bid
        ASSERT_EQ(4, book.bestAsk()->first);  // lowest ask
    }

    TEST(Orderbook, SamePriceOnBothSidesIsIndependent) {
        Book book(0, 1);
        book.set(Side::Bid, { 5, 1 });
        book.set(Side::Ask, { 5, 2 });
        book.onSnapshotEvent();

        ASSERT_EQ(1, book.bestBid()->second);
        ASSERT_EQ(2, book.bestAsk()->second);
    }

    TEST(Orderbook, RemoveOnlyTouchesItsSide) {
        Book book(0, 1);
        book.set(Side::Bid, { 5, 1 });
        book.set(Side::Ask, { 5, 2 });
        book.onSnapshotEvent();

        book.remove(Side::Bid, 5);

        ASSERT_EQ(0u, book.bidSize());
        ASSERT_EQ(BooksideError::BookEmpty, book.bestBid().error());

        ASSERT_EQ(1u, book.askSize());
        ASSERT_EQ(5, book.bestAsk()->first);
        ASSERT_EQ(2, book.bestAsk()->second);
    }

    TEST(Orderbook, SetZeroQuantityRemovesOnItsSide) {
        Book book(0, 1);
        book.set(Side::Bid, { 5, 1 });
        book.set(Side::Ask, { 5, 2 });
        book.onSnapshotEvent();

        book.set(Side::Ask, { 5, 0 });

        ASSERT_EQ(0u, book.askSize());
        ASSERT_EQ(1u, book.bidSize());
    }

    TEST(Orderbook, TopNRoutesToCorrectSide) {
        Book book(0, 1);
        for (Price p : { 1, 2, 3 }) {
            book.set(Side::Bid, { p, 1 });
        }
        for (Price p : { 4, 5, 6 }) {
            book.set(Side::Ask, { p, 1 });
        }
        book.onSnapshotEvent();

        std::array<Level, 5> bids;
        std::array<Level, 5> asks;
        std::size_t nBid = book.topNBid(bids).value();
        std::size_t nAsk = book.topNAsk(asks).value();

        std::vector<Level> expectedBids = { {3, 1}, {2, 1}, {1, 1} };
        std::vector<Level> expectedAsks = { {4, 1}, {5, 1}, {6, 1} };

        ASSERT_EQ(expectedBids.size(), nBid);
        ASSERT_EQ(expectedAsks.size(), nAsk);
        for (std::size_t i = 0; i < expectedBids.size(); ++i) {
            ASSERT_EQ(expectedBids[i], bids[i]);
            ASSERT_EQ(expectedAsks[i], asks[i]);
        }
    }

    TEST(Orderbook, ResetClearsBothSides) {
        Book book(0, 1);
        book.set(Side::Bid, { 3, 1 });
        book.set(Side::Ask, { 5, 1 });
        book.onSnapshotEvent();

        book.reset();

        ASSERT_FALSE(book.isValid());
        ASSERT_EQ(0u, book.bidSize());
        ASSERT_EQ(0u, book.askSize());

        book.onSnapshotEvent();
        ASSERT_EQ(BooksideError::BookEmpty, book.bestBid().error());
        ASSERT_EQ(BooksideError::BookEmpty, book.bestAsk().error());
    }

    TEST(Orderbook, InvalidSideIsIgnored) {
        Book book(0, 1);
        book.set(static_cast<Side>(7), { 5, 1 });
        book.onSnapshotEvent();

        ASSERT_EQ(0u, book.bidSize());
        ASSERT_EQ(0u, book.askSize());

        book.set(Side::Bid, { 5, 1 });
        book.remove(static_cast<Side>(7), 5);
        ASSERT_EQ(1u, book.bidSize());
    }

    TEST(Orderbook, MoveKeepsTheBook) {
        Book book(0, 1);
        book.set(Side::Bid, { 3, 1 });
        book.set(Side::Ask, { 5, 1 });
        book.onSnapshotEvent();

        Book moved = std::move(book);

        ASSERT_TRUE(moved.isValid());
        ASSERT_EQ(3, moved.bestBid()->first);
        ASSERT_EQ(5, moved.bestAsk()->first);
    }

}
