#include <cstddef>
#include <span>
#include <vector>

#include <gtest/gtest.h>

#include "binance/feed_handler.hpp"
#include "binance/types.hpp"
#include "orderbook/book_event.hpp"
#include "orderbook/types.hpp"

namespace binance {

    namespace {
        class VectorSink {
        public:
            std::vector<orderbook::BookEvent> events;    
        
            void push(const orderbook::BookEvent& event) {
                events.push_back(event);
            }
        };
    }

    TEST(BinanceFeedHandler, HappyCaseSnapshotOnly) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastUpdateId 100
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] qty   40
        };

        VectorSink sink;
        FeedHandler<VectorSink> feedHandler(sink);
        auto result = feedHandler.onSnapshot(std::as_bytes(std::span{kSnapshot100}));
        ASSERT_TRUE(result.has_value());

        std::vector<orderbook::BookEvent> expectedEvent{
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                50,
                10
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                49,
                20
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                51,
                30
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                52,
                40
            },
            {
                orderbook::BookEventType::SnapshotEnd,
                orderbook::Side::Ask,
                0,
                0
            }
        };

        ASSERT_EQ(expectedEvent, sink.events);
    }

    TEST(BinanceFeedHandler, ErrorCaseSnapshotTruncated) {
        constexpr unsigned char kSnapshot100Cut[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastUpdateId 100
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] price 52
            0x28, 0x00, 0x00, 0x00,                           // <-- cut: only 4 of 8 bytes of ask[1] qty   40
        };

        VectorSink sink;
        FeedHandler<VectorSink> feedHandler(sink);
        auto result = feedHandler.onSnapshot(std::as_bytes(std::span{kSnapshot100Cut}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());

        std::vector<orderbook::BookEvent> expectedEvent{};
        ASSERT_EQ(expectedEvent, sink.events);
    }

    TEST(BinanceFeedHandler, HappyCaseSnapshotThenTwoApply) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastUpdateId 100
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] qty   40
        };

        VectorSink sink;
        FeedHandler<VectorSink> feedHandler(sink);
        auto result = feedHandler.onSnapshot(std::as_bytes(std::span{kSnapshot100}));
        ASSERT_TRUE(result.has_value());

        constexpr unsigned char kUpdate101To103[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,   // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // eventTime 1
            0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // firstBookUpdateId 101
            0x67, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastBookUpdateId 103
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00,                           // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 50
            0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   7
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 49
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   0 (remove this level)
            0x10, 0x00, 0x01, 0x00,                           // asks: blockLength 16, numInGroup 1
            0x35, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 53
            0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   5
        };

        auto depthUpdateResult = feedHandler.onDepthUpdate(std::as_bytes(std::span{kUpdate101To103}));
        ASSERT_TRUE(depthUpdateResult.has_value());
        ASSERT_EQ(SequenceStatus::Apply, *depthUpdateResult);

        constexpr unsigned char kUpdate104[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,   // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // eventTime 1
            0x68, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // firstBookUpdateId 104
            0x68, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastBookUpdateId 104
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x01, 0x00,                           // bids: blockLength 16, numInGroup 1
            0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 48
            0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   9
            0x10, 0x00, 0x01, 0x00,                           // asks: blockLength 16, numInGroup 1
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 51
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   0 (remove this level)
        };
        
        depthUpdateResult = feedHandler.onDepthUpdate(std::as_bytes(std::span{kUpdate104}));
        ASSERT_TRUE(depthUpdateResult.has_value());
        ASSERT_EQ(SequenceStatus::Apply, *depthUpdateResult);

        std::vector<orderbook::BookEvent> expectedEvent{
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                50,
                10
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                49,
                20
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                51,
                30
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                52,
                40
            },
            {
                orderbook::BookEventType::SnapshotEnd,
                orderbook::Side::Ask,
                0,
                0
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                50,
                7
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                49,
                0
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                53,
                5
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                48,
                9
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                51,
                0
            },
        };
        ASSERT_EQ(expectedEvent, sink.events);
    }

    TEST(BinanceFeedHandler, HappyCaseSnapshotThenDrop) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastUpdateId 100
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] qty   40
        };

        VectorSink sink;
        FeedHandler<VectorSink> feedHandler(sink);
        auto result = feedHandler.onSnapshot(std::as_bytes(std::span{kSnapshot100}));
        ASSERT_TRUE(result.has_value());

        constexpr unsigned char kUpdate98To100[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,   // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // eventTime 1
            0x62, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // firstBookUpdateId 98
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastBookUpdateId 100
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x01, 0x00,                           // bids: blockLength 16, numInGroup 1
            0x2f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 47
            0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   8
            0x10, 0x00, 0x01, 0x00,                           // asks: blockLength 16, numInGroup 1
            0x36, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 54
            0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   6
        };

        auto depthUpdateResult = feedHandler.onDepthUpdate(std::as_bytes(std::span{kUpdate98To100}));
        ASSERT_TRUE(depthUpdateResult.has_value());
        ASSERT_EQ(SequenceStatus::Drop, *depthUpdateResult);

        std::vector<orderbook::BookEvent> expectedEvent{
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                50,
                10
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                49,
                20
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                51,
                30
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                52,
                40
            },
            {
                orderbook::BookEventType::SnapshotEnd,
                orderbook::Side::Ask,
                0,
                0
            }
        };

        ASSERT_EQ(expectedEvent, sink.events);
    }

    TEST(BinanceFeedHandler, HappyCaseSnapshotThenOverlap) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastUpdateId 100
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] qty   40
        };

        VectorSink sink;
        FeedHandler<VectorSink> feedHandler(sink);
        auto result = feedHandler.onSnapshot(std::as_bytes(std::span{kSnapshot100}));
        ASSERT_TRUE(result.has_value());

        constexpr unsigned char kUpdate99To102[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,   // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // eventTime 1
            0x63, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // firstBookUpdateId 99
            0x66, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastBookUpdateId 102
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x01, 0x00,                           // bids: blockLength 16, numInGroup 1
            0x2e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 46
            0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   12
            0x10, 0x00, 0x01, 0x00,                           // asks: blockLength 16, numInGroup 1
            0x37, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 55
            0x0d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   13
        };

        auto depthUpdateResult = feedHandler.onDepthUpdate(std::as_bytes(std::span{kUpdate99To102}));
        ASSERT_TRUE(depthUpdateResult.has_value());
        ASSERT_EQ(SequenceStatus::Apply, *depthUpdateResult);

        std::vector<orderbook::BookEvent> expectedEvent{
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                50,
                10
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                49,
                20
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                51,
                30
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                52,
                40
            },
            {
                orderbook::BookEventType::SnapshotEnd,
                orderbook::Side::Ask,
                0,
                0
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                46,
                12
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                55,
                13
            },
        };

        ASSERT_EQ(expectedEvent, sink.events);
    }

    TEST(BinanceFeedHandler, ErrorCaseUpdateBeforeSnapshot) {
        constexpr unsigned char kUpdate101To103[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,   // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // eventTime 1
            0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // firstBookUpdateId 101
            0x67, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastBookUpdateId 103
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00,                           // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 50
            0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   7
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 49
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   0 (remove this level)
            0x10, 0x00, 0x01, 0x00,                           // asks: blockLength 16, numInGroup 1
            0x35, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 53
            0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   5
        };

        VectorSink sink;
        FeedHandler<VectorSink> feedHandler(sink);
        auto depthUpdateResult = feedHandler.onDepthUpdate(std::as_bytes(std::span{kUpdate101To103}));
        ASSERT_TRUE(depthUpdateResult.has_value());
        ASSERT_EQ(SequenceStatus::Gap, *depthUpdateResult);

        std::vector<orderbook::BookEvent> expectedEvent{
            {
                orderbook::BookEventType::Reset,
                orderbook::Side::Ask,
                0,
                0
            }
        };
        ASSERT_EQ(expectedEvent, sink.events);
    }

    TEST(BinanceFeedHandler, ErrorCaseTruncatedUpdateThenRecover) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastUpdateId 100
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] qty   40
        };

        VectorSink sink;
        FeedHandler<VectorSink> feedHandler(sink);
        auto result = feedHandler.onSnapshot(std::as_bytes(std::span{kSnapshot100}));
        ASSERT_TRUE(result.has_value());

        constexpr unsigned char kUpdate101To103Cut[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,   // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // eventTime 1
            0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // firstBookUpdateId 101
            0x67, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastBookUpdateId 103
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00,                           // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 50
            0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   7
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 49
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   0 (remove this level)
            0x10, 0x00, 0x01, 0x00,                           // asks: blockLength 16, numInGroup 1
            0x35, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 53
            0x05, 0x00, 0x00, 0x00,                           // <-- cut: only 4 of 8 bytes of ask[0] qty   5
        };

        auto depthUpdateResult = feedHandler.onDepthUpdate(std::as_bytes(std::span{kUpdate101To103Cut}));
        ASSERT_FALSE(depthUpdateResult.has_value());
        ASSERT_EQ(ParseError::Truncated, depthUpdateResult.error());

        constexpr unsigned char kSnapshot105[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x69, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastUpdateId 105
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x3c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 60
            0x0b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   11
            0x3b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 59
            0x15, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   21
            0x10, 0x00, 0x01, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 1
            0x3d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 61
            0x1f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   31
        };

        result = feedHandler.onSnapshot(std::as_bytes(std::span{kSnapshot105}));
        ASSERT_TRUE(result.has_value());

        constexpr unsigned char kUpdate105To107[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,   // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // eventTime 1
            0x69, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // firstBookUpdateId 105
            0x6b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastBookUpdateId 107
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x01, 0x00,                           // bids: blockLength 16, numInGroup 1
            0x3c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 60
            0x0e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   14
            0x10, 0x00, 0x01, 0x00,                           // asks: blockLength 16, numInGroup 1
            0x3e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 62
            0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   15
        };

        depthUpdateResult = feedHandler.onDepthUpdate(std::as_bytes(std::span{kUpdate105To107}));
        ASSERT_TRUE(depthUpdateResult.has_value());
        ASSERT_EQ(SequenceStatus::Apply, *depthUpdateResult);

        std::vector<orderbook::BookEvent> expectedEvent{
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                50,
                10
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                49,
                20
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                51,
                30
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                52,
                40
            },
            {
                orderbook::BookEventType::SnapshotEnd,
                orderbook::Side::Ask,
                0,
                0
            },
            {
                orderbook::BookEventType::Reset,
                orderbook::Side::Ask,
                0,
                0
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                60,
                11
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                59,
                21
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                61,
                31
            },
            {
                orderbook::BookEventType::SnapshotEnd,
                orderbook::Side::Ask,
                0,
                0
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                60,
                14
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                62,
                15
            },
        };

        ASSERT_EQ(expectedEvent, sink.events);
    }

    TEST(BinanceFeedHandler, GapAndRecovery) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastUpdateId 100
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] qty   40
        };

        VectorSink sink;
        FeedHandler<VectorSink> feedHandler(sink);
        
        auto result = feedHandler.onSnapshot(std::as_bytes(std::span{kSnapshot100}));
        ASSERT_TRUE(result.has_value());

        constexpr unsigned char kUpdate105To107[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,   // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // eventTime 1
            0x69, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // firstBookUpdateId 105
            0x6b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastBookUpdateId 107
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x01, 0x00,                           // bids: blockLength 16, numInGroup 1
            0x3c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 60
            0x0e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   14
            0x10, 0x00, 0x01, 0x00,                           // asks: blockLength 16, numInGroup 1
            0x3e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 62
            0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   15
        };

        auto depthUpdateResult = feedHandler.onDepthUpdate(std::as_bytes(std::span{kUpdate105To107}));
        ASSERT_TRUE(depthUpdateResult.has_value());
        ASSERT_EQ(SequenceStatus::Gap, *depthUpdateResult);

        constexpr unsigned char kSnapshot105[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x69, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastUpdateId 105
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x3c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 60
            0x0b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   11
            0x3b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 59
            0x15, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   21
            0x10, 0x00, 0x01, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 1
            0x3d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 61
            0x1f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   31
        };

        result = feedHandler.onSnapshot(std::as_bytes(std::span{kSnapshot105}));
        ASSERT_TRUE(result.has_value());
        
        depthUpdateResult = feedHandler.onDepthUpdate(std::as_bytes(std::span{kUpdate105To107}));
        ASSERT_TRUE(depthUpdateResult.has_value());
        ASSERT_EQ(SequenceStatus::Apply, *depthUpdateResult);

        std::vector<orderbook::BookEvent> expectedEvent{
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                50,
                10
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                49,
                20
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                51,
                30
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                52,
                40
            },
            {
                orderbook::BookEventType::SnapshotEnd,
                orderbook::Side::Ask,
                0,
                0
            },
            {
                orderbook::BookEventType::Reset,
                orderbook::Side::Ask,
                0,
                0
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                60,
                11
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                59,
                21
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                61,
                31
            },
            {
                orderbook::BookEventType::SnapshotEnd,
                orderbook::Side::Ask,
                0,
                0
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                60,
                14
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                62,
                15
            },
        };

        ASSERT_EQ(expectedEvent, sink.events);
    }

    TEST(BinanceFeedHandler, PriceExponentMismatched) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastUpdateId 100
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] qty   40
        };

        VectorSink sink;
        FeedHandler<VectorSink> feedHandler(sink);
        auto result = feedHandler.onSnapshot(std::as_bytes(std::span{kSnapshot100}));
        ASSERT_TRUE(result.has_value());

        constexpr unsigned char kUpdate101To103PriceExp7[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,   // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // eventTime 1
            0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // firstBookUpdateId 101
            0x67, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastBookUpdateId 103
            0xf9, 0xf8,                                       // priceExponent -7, qtyExponent -8   <-- price exponent changed
            0x10, 0x00, 0x02, 0x00,                           // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 50
            0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   7
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 49
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   0 (remove this level)
            0x10, 0x00, 0x01, 0x00,                           // asks: blockLength 16, numInGroup 1
            0x35, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 53
            0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   5
        };

        auto depthUpdateResult = feedHandler.onDepthUpdate(std::as_bytes(std::span{kUpdate101To103PriceExp7}));
        ASSERT_FALSE(depthUpdateResult.has_value());
        ASSERT_EQ(ParseError::ExponentMismatched, depthUpdateResult.error());

        std::vector<orderbook::BookEvent> expectedEvent{
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                50,
                10
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                49,
                20
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                51,
                30
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                52,
                40
            },
            {
                orderbook::BookEventType::SnapshotEnd,
                orderbook::Side::Ask,
                0,
                0
            },
            {
                orderbook::BookEventType::Reset,
                orderbook::Side::Ask,
                0,
                0
            }
        };
        ASSERT_EQ(expectedEvent, sink.events);
    }

    TEST(BinanceFeedHandler, QtyExponentMismatched) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastUpdateId 100
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] qty   40
        };

        VectorSink sink;
        FeedHandler<VectorSink> feedHandler(sink);
        auto result = feedHandler.onSnapshot(std::as_bytes(std::span{kSnapshot100}));
        ASSERT_TRUE(result.has_value());

        constexpr unsigned char kUpdate101To103QtyExp7[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,   // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // eventTime 1
            0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // firstBookUpdateId 101
            0x67, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // lastBookUpdateId 103
            0xf8, 0xf9,                                       // priceExponent -8, qtyExponent -7   <-- qty exponent changed
            0x10, 0x00, 0x02, 0x00,                           // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] price 50
            0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   7
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] price 49
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   0 (remove this level)
            0x10, 0x00, 0x01, 0x00,                           // asks: blockLength 16, numInGroup 1
            0x35, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] price 53
            0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   5
        };

        auto depthUpdateResult = feedHandler.onDepthUpdate(std::as_bytes(std::span{kUpdate101To103QtyExp7}));
        ASSERT_FALSE(depthUpdateResult.has_value());
        ASSERT_EQ(ParseError::ExponentMismatched, depthUpdateResult.error());

        std::vector<orderbook::BookEvent> expectedEvent{
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                50,
                10
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Bid,
                49,
                20
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                51,
                30
            },
            {
                orderbook::BookEventType::SetLevel,
                orderbook::Side::Ask,
                52,
                40
            },
            {
                orderbook::BookEventType::SnapshotEnd,
                orderbook::Side::Ask,
                0,
                0
            },
            {
                orderbook::BookEventType::Reset,
                orderbook::Side::Ask,
                0,
                0
            }
        };
        ASSERT_EQ(expectedEvent, sink.events);
    }

}
