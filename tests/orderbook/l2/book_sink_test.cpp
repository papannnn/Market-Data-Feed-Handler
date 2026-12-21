#include <vector>

#include <gtest/gtest.h>

#include "orderbook/book_event.hpp"
#include "orderbook/l2/book_sink.hpp"
#include "orderbook/l2/orderbook.hpp"
#include "orderbook/types.hpp"

namespace orderbook::l2 {

    TEST(BookSinkTest, Snapshot) {
        Orderbook<100> orderbook(0, 1);
        BookSink<100> bookSink(orderbook);

        const std::vector<BookEvent> kSnapshot100Events{
            {BookEventType::SetLevel, Side::Bid, 50, 10},
            {BookEventType::SetLevel, Side::Bid, 49, 20},
            {BookEventType::SetLevel, Side::Ask, 51, 30},
            {BookEventType::SetLevel, Side::Ask, 52, 40},
            {.type = BookEventType::SnapshotEnd},
        };

        for (const BookEvent& event : kSnapshot100Events) {
            bookSink.push(event);
        }

        ASSERT_TRUE(orderbook.isValid());
        ASSERT_EQ(2, orderbook.bidSize());
        ASSERT_EQ(2, orderbook.askSize());
        
        auto bestBid = orderbook.bestBid();
        auto bestAsk = orderbook.bestAsk();
        ASSERT_TRUE(bestBid.has_value());
        ASSERT_TRUE(bestAsk.has_value());
        ASSERT_EQ(50, bestBid->first);
        ASSERT_EQ(10, bestBid->second);
        ASSERT_EQ(51, bestAsk->first);
        ASSERT_EQ(30, bestAsk->second);
    }

    TEST(BookSinkTest, ApplyWithoutSnapshot) {
        Orderbook<100> orderbook(0, 1);
        BookSink<100> bookSink(orderbook);

        const std::vector<BookEvent> kSnapshot100Events{
            {BookEventType::SetLevel, Side::Bid, 50, 10},
            {BookEventType::SetLevel, Side::Bid, 49, 20},
            {BookEventType::SetLevel, Side::Ask, 51, 30},
            {BookEventType::SetLevel, Side::Ask, 52, 40},
        };

        for (const BookEvent& event : kSnapshot100Events) {
            bookSink.push(event);
        }

        ASSERT_FALSE(orderbook.isValid());
        ASSERT_EQ(2, orderbook.bidSize());
        ASSERT_EQ(2, orderbook.askSize());
        
        auto bestBid = orderbook.bestBid();
        auto bestAsk = orderbook.bestAsk();
        ASSERT_FALSE(bestBid.has_value());
        ASSERT_FALSE(bestAsk.has_value());
        ASSERT_EQ(BooksideError::BookInvalid, bestBid.error());
        ASSERT_EQ(BooksideError::BookInvalid, bestAsk.error());
    }

    TEST(BookSinkTest, SnapshotThenRemove) {
        Orderbook<100> orderbook(0, 1);
        BookSink<100> bookSink(orderbook);

        const std::vector<BookEvent> kSnapshot100Events{
            {BookEventType::SetLevel, Side::Bid, 50, 10},
            {BookEventType::SetLevel, Side::Bid, 49, 20},
            {BookEventType::SetLevel, Side::Ask, 51, 30},
            {BookEventType::SetLevel, Side::Ask, 52, 40},
            {.type = BookEventType::SnapshotEnd},
        };

        for (const BookEvent& event : kSnapshot100Events) {
            bookSink.push(event);
        }

        ASSERT_TRUE(orderbook.isValid());
        ASSERT_EQ(2, orderbook.bidSize());
        ASSERT_EQ(2, orderbook.askSize());
        
        auto bestBid = orderbook.bestBid();
        auto bestAsk = orderbook.bestAsk();
        ASSERT_TRUE(bestBid.has_value());
        ASSERT_TRUE(bestAsk.has_value());
        ASSERT_EQ(50, bestBid->first);
        ASSERT_EQ(10, bestBid->second);
        ASSERT_EQ(51, bestAsk->first);
        ASSERT_EQ(30, bestAsk->second);

        bookSink.push({
            BookEventType::SetLevel,
            Side::Bid,
            50,
            0
        });

        bestBid = orderbook.bestBid();
        bestAsk = orderbook.bestAsk();
        ASSERT_TRUE(bestBid.has_value());
        ASSERT_TRUE(bestAsk.has_value());
        ASSERT_EQ(49, bestBid->first);
        ASSERT_EQ(20, bestBid->second);
        ASSERT_EQ(51, bestAsk->first);
        ASSERT_EQ(30, bestAsk->second);
    }

    TEST(BookSinkTest, SnapshotThenReset) {
        Orderbook<100> orderbook(0, 1);
        BookSink<100> bookSink(orderbook);

        const std::vector<BookEvent> kSnapshot100Events{
            {BookEventType::SetLevel, Side::Bid, 50, 10},
            {BookEventType::SetLevel, Side::Bid, 49, 20},
            {BookEventType::SetLevel, Side::Ask, 51, 30},
            {BookEventType::SetLevel, Side::Ask, 52, 40},
            {.type = BookEventType::SnapshotEnd},
        };

        for (const BookEvent& event : kSnapshot100Events) {
            bookSink.push(event);
        }

        ASSERT_TRUE(orderbook.isValid());
        ASSERT_EQ(2, orderbook.bidSize());
        ASSERT_EQ(2, orderbook.askSize());
        
        auto bestBid = orderbook.bestBid();
        auto bestAsk = orderbook.bestAsk();
        ASSERT_TRUE(bestBid.has_value());
        ASSERT_TRUE(bestAsk.has_value());
        ASSERT_EQ(50, bestBid->first);
        ASSERT_EQ(10, bestBid->second);
        ASSERT_EQ(51, bestAsk->first);
        ASSERT_EQ(30, bestAsk->second);

        bookSink.push({
            BookEventType::Reset,
            Side::Ask,
            0,
            0
        });

        ASSERT_FALSE(orderbook.isValid());
        ASSERT_EQ(0, orderbook.bidSize());
        ASSERT_EQ(0, orderbook.askSize());
    }

}
