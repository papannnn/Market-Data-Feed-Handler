#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include <gtest/gtest.h>

#include "binance/feed_loop.hpp"
#include "logging/log_record.hpp"
#include "orderbook/book_event.hpp"

namespace binance {

    namespace {

        class FakeUpdate {
        public:
            std::size_t nextCall{0};
            std::optional<std::span<const std::byte>> next() {
                ++nextCall;
                if (idx == update_.size()) {
                    return std::nullopt;
                }

                return update_[idx++];
            }
            
            void appendUpdate(std::span<const std::byte> update) {
                update_.push_back({update.begin(), update.end()});
            }

        private:
            std::size_t idx{0};
            std::vector<std::vector<std::byte>> update_;
        };

        class FakeSnapshot {
        public:
            std::size_t fetchCall{0};
            std::vector<std::byte> fetch() {
                ++fetchCall;
                if (idx == snaphot_.size()) {
                    return {};
                }
                return snaphot_[idx++];
            }

            void appendSnapshot(std::span<const std::byte> snaphot) {
                snaphot_.push_back({snaphot.begin(), snaphot.end()});
            }
        
        private:
            std::size_t idx{0};
            std::vector<std::vector<std::byte>> snaphot_;
        };

        class VectorSink {
        public:
            std::vector<orderbook::BookEvent> events;    
        
            void push(const orderbook::BookEvent& event) {
                events.push_back(event);
            }
        };

        class VectorLog {
        public:
            std::vector<logging::LogRecord> records;
            void log(const logging::LogRecord& record) {
                records.push_back(record);
            }
        };

    }

    TEST(FeedLoopTest, HappyPath) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,    // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastUpdateId 100
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] qty   40
        };

        constexpr unsigned char kUpdate101To103[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,    // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // eventTime 1
            0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // firstBookUpdateId 101
            0x67, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastBookUpdateId 103
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00,                            // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 50
            0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   7
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 49
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   0 (remove this level)
            0x10, 0x00, 0x01, 0x00,                            // asks: blockLength 16, numInGroup 1
            0x35, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 53
            0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   5
        };

        constexpr unsigned char kUpdate104[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,    // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // eventTime 1
            0x68, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // firstBookUpdateId 104
            0x68, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastBookUpdateId 104
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x01, 0x00,                            // bids: blockLength 16, numInGroup 1
            0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 48
            0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   9
            0x10, 0x00, 0x01, 0x00,                            // asks: blockLength 16, numInGroup 1
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 51
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   0 (remove this level)
        };

        FakeUpdate fakeUpdate;
        FakeSnapshot fakeSnapshot;
        VectorSink vectorSink;
        VectorLog vectorLog;

        fakeUpdate.appendUpdate(std::as_bytes(std::span{kUpdate101To103}));
        fakeUpdate.appendUpdate(std::as_bytes(std::span{kUpdate104}));

        
        FeedLoop<FakeUpdate, FakeSnapshot, VectorSink, VectorLog> feedLoop{fakeUpdate, fakeSnapshot, vectorSink, vectorLog};

        fakeSnapshot.appendSnapshot(std::as_bytes(std::span{kSnapshot100}));
        auto startResult = feedLoop.start();
        ASSERT_TRUE(startResult.has_value());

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

        ASSERT_EQ(expectedEvent, vectorSink.events);

        auto stepResult = feedLoop.step();
        ASSERT_TRUE(stepResult.has_value());

        expectedEvent.insert(expectedEvent.end(), {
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
            }
        });

        ASSERT_EQ(expectedEvent, vectorSink.events);

        stepResult = feedLoop.step();
        ASSERT_TRUE(stepResult.has_value());

        expectedEvent.insert(expectedEvent.end(), {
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
            }
        });

        ASSERT_EQ(expectedEvent, vectorSink.events);

        stepResult = feedLoop.step();
        ASSERT_FALSE(stepResult.has_value());
        ASSERT_EQ(StopReason::StreamEnded, stepResult.error());
        ASSERT_EQ(expectedEvent, vectorSink.events);

        ASSERT_EQ(1u, fakeSnapshot.fetchCall);

        std::vector<logging::LogRecord> expectedLog{
            {
                logging::LogType::SnapshotLoaded,
                static_cast<std::int64_t>(sizeof(kSnapshot100))
            },
            {
                logging::LogType::Stopped,
                static_cast<std::int64_t>(StopReason::StreamEnded)
            }
        };

        ASSERT_EQ(expectedLog, vectorLog.records);
    }

    TEST(FeedLoopTest, OldUpdateIsDropped) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,    // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastUpdateId 100
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] qty   40
        };

        constexpr unsigned char kUpdate98To100[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,    // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // eventTime 1
            0x62, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // firstBookUpdateId 98
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastBookUpdateId 100
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x01, 0x00,                            // bids: blockLength 16, numInGroup 1
            0x2f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 47
            0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   8
            0x10, 0x00, 0x01, 0x00,                            // asks: blockLength 16, numInGroup 1
            0x36, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 54
            0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   6
        };

        FakeUpdate fakeUpdate;
        FakeSnapshot fakeSnapshot;
        VectorSink vectorSink;
        VectorLog vectorLog;

        fakeSnapshot.appendSnapshot(std::as_bytes(std::span{kSnapshot100}));
        fakeUpdate.appendUpdate(std::as_bytes(std::span{kUpdate98To100}));

        FeedLoop<FakeUpdate, FakeSnapshot, VectorSink, VectorLog> feedLoop{fakeUpdate, fakeSnapshot, vectorSink, vectorLog};

        auto startResult = feedLoop.start();
        ASSERT_TRUE(startResult.has_value());

        auto stepResult = feedLoop.step();
        ASSERT_TRUE(stepResult.has_value());

        stepResult = feedLoop.step();
        ASSERT_FALSE(stepResult.has_value());
        ASSERT_EQ(StopReason::StreamEnded, stepResult.error());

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

        ASSERT_EQ(expectedEvent, vectorSink.events);
        ASSERT_EQ(1u, fakeSnapshot.fetchCall);

        std::vector<logging::LogRecord> expectedLog{
            {
                logging::LogType::SnapshotLoaded,
                static_cast<std::int64_t>(sizeof(kSnapshot100))
            },
            {
                logging::LogType::Stopped,
                static_cast<std::int64_t>(StopReason::StreamEnded)
            }
        };

        ASSERT_EQ(expectedLog, vectorLog.records);
    }

    TEST(FeedLoopTest, EmptyStream) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,    // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastUpdateId 100
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] qty   40
        };

        FakeUpdate fakeUpdate;
        FakeSnapshot fakeSnapshot;
        VectorSink vectorSink;
        VectorLog vectorLog;

        fakeSnapshot.appendSnapshot(std::as_bytes(std::span{kSnapshot100}));

        FeedLoop<FakeUpdate, FakeSnapshot, VectorSink, VectorLog> feedLoop{fakeUpdate, fakeSnapshot, vectorSink, vectorLog};

        auto startResult = feedLoop.start();
        ASSERT_TRUE(startResult.has_value());

        auto stepResult = feedLoop.step();
        ASSERT_FALSE(stepResult.has_value());
        ASSERT_EQ(StopReason::StreamEnded, stepResult.error());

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

        ASSERT_EQ(expectedEvent, vectorSink.events);
        ASSERT_EQ(1u, fakeSnapshot.fetchCall);

        std::vector<logging::LogRecord> expectedLog{
            {
                logging::LogType::SnapshotLoaded,
                static_cast<std::int64_t>(sizeof(kSnapshot100))
            },
            {
                logging::LogType::Stopped,
                static_cast<std::int64_t>(StopReason::StreamEnded)
            }
        };

        ASSERT_EQ(expectedLog, vectorLog.records);
    }

    TEST(FeedLoopTest, GapThenRecover) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,    // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastUpdateId 100
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] qty   40
        };

        constexpr unsigned char kSnapshot105[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,    // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x69, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastUpdateId 105
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // bids: blockLength 16, numInGroup 2
            0x3c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 60
            0x0b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   11
            0x3b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 59
            0x15, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   21
            0x10, 0x00, 0x01, 0x00, 0x00, 0x00,                // asks: blockLength 16, numInGroup 1
            0x3d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 61
            0x1f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   31
        };

        constexpr unsigned char kUpdate105To107[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,    // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // eventTime 1
            0x69, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // firstBookUpdateId 105
            0x6b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastBookUpdateId 107
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x01, 0x00,                            // bids: blockLength 16, numInGroup 1
            0x3c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 60
            0x0e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   14
            0x10, 0x00, 0x01, 0x00,                            // asks: blockLength 16, numInGroup 1
            0x3e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 62
            0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   15
        };

        FakeUpdate fakeUpdate;
        FakeSnapshot fakeSnapshot;
        VectorSink vectorSink;
        VectorLog vectorLog;

        fakeSnapshot.appendSnapshot(std::as_bytes(std::span{kSnapshot100}));
        fakeSnapshot.appendSnapshot(std::as_bytes(std::span{kSnapshot105}));
        fakeUpdate.appendUpdate(std::as_bytes(std::span{kUpdate105To107}));

        FeedLoop<FakeUpdate, FakeSnapshot, VectorSink, VectorLog> feedLoop{fakeUpdate, fakeSnapshot, vectorSink, vectorLog};

        auto startResult = feedLoop.start();
        ASSERT_TRUE(startResult.has_value());

        auto stepResult = feedLoop.step();
        ASSERT_TRUE(stepResult.has_value());

        stepResult = feedLoop.step();
        ASSERT_FALSE(stepResult.has_value());
        ASSERT_EQ(StopReason::StreamEnded, stepResult.error());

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
            }
        };

        ASSERT_EQ(expectedEvent, vectorSink.events);
        ASSERT_EQ(2u, fakeSnapshot.fetchCall);

        std::vector<logging::LogRecord> expectedLog{
            {
                logging::LogType::SnapshotLoaded,
                static_cast<std::int64_t>(sizeof(kSnapshot100))
            },
            {
                logging::LogType::GapRecovering,
                0
            },
            {
                logging::LogType::SnapshotLoaded,
                static_cast<std::int64_t>(sizeof(kSnapshot105))
            },
            {
                logging::LogType::Stopped,
                static_cast<std::int64_t>(StopReason::StreamEnded)
            }
        };

        ASSERT_EQ(expectedLog, vectorLog.records);
    }

    TEST(FeedLoopTest, GapAfterRecovery) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,    // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastUpdateId 100
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] qty   40
        };

        constexpr unsigned char kUpdate105To107[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,    // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // eventTime 1
            0x69, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // firstBookUpdateId 105
            0x6b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastBookUpdateId 107
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x01, 0x00,                            // bids: blockLength 16, numInGroup 1
            0x3c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 60
            0x0e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   14
            0x10, 0x00, 0x01, 0x00,                            // asks: blockLength 16, numInGroup 1
            0x3e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 62
            0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   15
        };

        FakeUpdate fakeUpdate;
        FakeSnapshot fakeSnapshot;
        VectorSink vectorSink;
        VectorLog vectorLog;

        fakeSnapshot.appendSnapshot(std::as_bytes(std::span{kSnapshot100}));
        fakeSnapshot.appendSnapshot(std::as_bytes(std::span{kSnapshot100}));
        fakeUpdate.appendUpdate(std::as_bytes(std::span{kUpdate105To107}));

        FeedLoop<FakeUpdate, FakeSnapshot, VectorSink, VectorLog> feedLoop{fakeUpdate, fakeSnapshot, vectorSink, vectorLog};

        auto startResult = feedLoop.start();
        ASSERT_TRUE(startResult.has_value());

        auto stepResult = feedLoop.step();
        ASSERT_FALSE(stepResult.has_value());
        ASSERT_EQ(StopReason::GapAfterRecovery, stepResult.error());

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

        ASSERT_EQ(expectedEvent, vectorSink.events);
        ASSERT_EQ(2u, fakeSnapshot.fetchCall);

        std::vector<logging::LogRecord> expectedLog{
            {
                logging::LogType::SnapshotLoaded,
                static_cast<std::int64_t>(sizeof(kSnapshot100))
            },
            {
                logging::LogType::GapRecovering,
                0
            },
            {
                logging::LogType::SnapshotLoaded,
                static_cast<std::int64_t>(sizeof(kSnapshot100))
            },
            {
                logging::LogType::Stopped,
                static_cast<std::int64_t>(StopReason::GapAfterRecovery)
            }
        };

        ASSERT_EQ(expectedLog, vectorLog.records);
    }

    TEST(FeedLoopTest, BrokenUpdate) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,    // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastUpdateId 100
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] qty   40
        };

        constexpr unsigned char kUpdate101To103Cut[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,    // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // eventTime 1
            0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // firstBookUpdateId 101
            0x67, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastBookUpdateId 103
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00,                            // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 50
            0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   7
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 49
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   0 (remove this level)
            0x10, 0x00, 0x01, 0x00,                            // asks: blockLength 16, numInGroup 1
            0x35, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 53
            0x05, 0x00, 0x00, 0x00,                            // <-- cut: only 4 of 8 bytes of ask[0] qty   5
        };

        FakeUpdate fakeUpdate;
        FakeSnapshot fakeSnapshot;
        VectorSink vectorSink;
        VectorLog vectorLog;

        fakeSnapshot.appendSnapshot(std::as_bytes(std::span{kSnapshot100}));
        fakeUpdate.appendUpdate(std::as_bytes(std::span{kUpdate101To103Cut}));

        FeedLoop<FakeUpdate, FakeSnapshot, VectorSink, VectorLog> feedLoop{fakeUpdate, fakeSnapshot, vectorSink, vectorLog};

        auto startResult = feedLoop.start();
        ASSERT_TRUE(startResult.has_value());

        auto stepResult = feedLoop.step();
        ASSERT_FALSE(stepResult.has_value());
        ASSERT_EQ(StopReason::DecodeError, stepResult.error());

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

        ASSERT_EQ(expectedEvent, vectorSink.events);
        ASSERT_EQ(1u, fakeSnapshot.fetchCall);

        std::vector<logging::LogRecord> expectedLog{
            {
                logging::LogType::SnapshotLoaded,
                static_cast<std::int64_t>(sizeof(kSnapshot100))
            },
            {
                logging::LogType::Stopped,
                static_cast<std::int64_t>(StopReason::DecodeError)
            }
        };

        ASSERT_EQ(expectedLog, vectorLog.records);
    }

    TEST(FeedLoopTest, ExponentChanged) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,    // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastUpdateId 100
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] qty   40
        };

        constexpr unsigned char kUpdate101To103PriceExp7[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,    // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // eventTime 1
            0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // firstBookUpdateId 101
            0x67, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastBookUpdateId 103
            0xf9, 0xf8,                                        // priceExponent -7, qtyExponent -8   <-- price exponent changed
            0x10, 0x00, 0x02, 0x00,                            // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 50
            0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   7
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 49
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   0 (remove this level)
            0x10, 0x00, 0x01, 0x00,                            // asks: blockLength 16, numInGroup 1
            0x35, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 53
            0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   5
        };

        FakeUpdate fakeUpdate;
        FakeSnapshot fakeSnapshot;
        VectorSink vectorSink;
        VectorLog vectorLog;

        fakeSnapshot.appendSnapshot(std::as_bytes(std::span{kSnapshot100}));
        fakeUpdate.appendUpdate(std::as_bytes(std::span{kUpdate101To103PriceExp7}));

        FeedLoop<FakeUpdate, FakeSnapshot, VectorSink, VectorLog> feedLoop{fakeUpdate, fakeSnapshot, vectorSink, vectorLog};

        auto startResult = feedLoop.start();
        ASSERT_TRUE(startResult.has_value());

        auto stepResult = feedLoop.step();
        ASSERT_FALSE(stepResult.has_value());
        ASSERT_EQ(StopReason::DecodeError, stepResult.error());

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

        ASSERT_EQ(expectedEvent, vectorSink.events);
        ASSERT_EQ(1u, fakeSnapshot.fetchCall);

        std::vector<logging::LogRecord> expectedLog{
            {
                logging::LogType::SnapshotLoaded,
                static_cast<std::int64_t>(sizeof(kSnapshot100))
            },
            {
                logging::LogType::Stopped,
                static_cast<std::int64_t>(StopReason::DecodeError)
            }
        };

        ASSERT_EQ(expectedLog, vectorLog.records);
    }

    TEST(FeedLoopTest, BrokenFirstSnapshot) {
        constexpr unsigned char kSnapshot100Cut[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,    // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastUpdateId 100
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] price 52
            0x28, 0x00, 0x00, 0x00,                            // <-- cut: only 4 of 8 bytes of ask[1] qty   40
        };

        constexpr unsigned char kUpdate101To103[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,    // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // eventTime 1
            0x65, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // firstBookUpdateId 101
            0x67, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastBookUpdateId 103
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00,                            // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 50
            0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   7
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 49
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   0 (remove this level)
            0x10, 0x00, 0x01, 0x00,                            // asks: blockLength 16, numInGroup 1
            0x35, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 53
            0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   5
        };

        FakeUpdate fakeUpdate;
        FakeSnapshot fakeSnapshot;
        VectorSink vectorSink;
        VectorLog vectorLog;

        fakeSnapshot.appendSnapshot(std::as_bytes(std::span{kSnapshot100Cut}));
        fakeUpdate.appendUpdate(std::as_bytes(std::span{kUpdate101To103}));

        FeedLoop<FakeUpdate, FakeSnapshot, VectorSink, VectorLog> feedLoop{fakeUpdate, fakeSnapshot, vectorSink, vectorLog};

        auto startResult = feedLoop.start();
        ASSERT_FALSE(startResult.has_value());
        ASSERT_EQ(StopReason::SnapshotFailed, startResult.error());

        std::vector<orderbook::BookEvent> expectedEvent{};

        ASSERT_EQ(expectedEvent, vectorSink.events);
        ASSERT_EQ(1u, fakeSnapshot.fetchCall);

        std::vector<logging::LogRecord> expectedLog{
            {
                logging::LogType::Stopped,
                static_cast<std::int64_t>(StopReason::SnapshotFailed)
            }
        };

        ASSERT_EQ(expectedLog, vectorLog.records);
        ASSERT_EQ(0u, fakeUpdate.nextCall);
    }

    TEST(FeedLoopTest, BrokenRecoverySnapshot) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,    // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastUpdateId 100
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] qty   40
        };

        constexpr unsigned char kSnapshot100Cut[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,    // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastUpdateId 100
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] price 52
            0x28, 0x00, 0x00, 0x00,                            // <-- cut: only 4 of 8 bytes of ask[1] qty   40
        };

        constexpr unsigned char kUpdate105To107[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,    // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // eventTime 1
            0x69, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // firstBookUpdateId 105
            0x6b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastBookUpdateId 107
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x01, 0x00,                            // bids: blockLength 16, numInGroup 1
            0x3c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 60
            0x0e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   14
            0x10, 0x00, 0x01, 0x00,                            // asks: blockLength 16, numInGroup 1
            0x3e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 62
            0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   15
        };

        FakeUpdate fakeUpdate;
        FakeSnapshot fakeSnapshot;
        VectorSink vectorSink;
        VectorLog vectorLog;

        fakeSnapshot.appendSnapshot(std::as_bytes(std::span{kSnapshot100}));
        fakeSnapshot.appendSnapshot(std::as_bytes(std::span{kSnapshot100Cut}));
        fakeUpdate.appendUpdate(std::as_bytes(std::span{kUpdate105To107}));

        FeedLoop<FakeUpdate, FakeSnapshot, VectorSink, VectorLog> feedLoop{fakeUpdate, fakeSnapshot, vectorSink, vectorLog};

        auto startResult = feedLoop.start();
        ASSERT_TRUE(startResult.has_value());

        auto stepResult = feedLoop.step();
        ASSERT_FALSE(stepResult.has_value());
        ASSERT_EQ(StopReason::SnapshotFailed, stepResult.error());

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

        ASSERT_EQ(expectedEvent, vectorSink.events);
        ASSERT_EQ(2u, fakeSnapshot.fetchCall);

        std::vector<logging::LogRecord> expectedLog{
            {
                logging::LogType::SnapshotLoaded,
                static_cast<std::int64_t>(sizeof(kSnapshot100))
            },
            {
                logging::LogType::GapRecovering,
                0
            },
            {
                logging::LogType::Stopped,
                static_cast<std::int64_t>(StopReason::SnapshotFailed)
            }
        };

        ASSERT_EQ(expectedLog, vectorLog.records);
    }

    TEST(FeedLoopTest, ExponentChangedAfterRecovery) {
        constexpr unsigned char kSnapshot100[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,    // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastUpdateId 100
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // bids: blockLength 16, numInGroup 2
            0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 50
            0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   10
            0x31, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 49
            0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   20
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // asks: blockLength 16, numInGroup 2
            0x33, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 51
            0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   30
            0x34, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] price 52
            0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[1] qty   40
        };

        constexpr unsigned char kSnapshot105PriceExp7[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,    // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x69, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastUpdateId 105
            0xf9, 0xf8,                                        // priceExponent -7 (changed), qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,                // bids: blockLength 16, numInGroup 2
            0x3c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 60
            0x0b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   11
            0x3b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] price 59
            0x15, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[1] qty   21
            0x10, 0x00, 0x01, 0x00, 0x00, 0x00,                // asks: blockLength 16, numInGroup 1
            0x3d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 61
            0x1f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   31
        };

        constexpr unsigned char kUpdate105To107[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,    // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // eventTime 1
            0x69, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // firstBookUpdateId 105
            0x6b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // lastBookUpdateId 107
            0xf8, 0xf8,                                        // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x01, 0x00,                            // bids: blockLength 16, numInGroup 1
            0x3c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] price 60
            0x0e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // bid[0] qty   14
            0x10, 0x00, 0x01, 0x00,                            // asks: blockLength 16, numInGroup 1
            0x3e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] price 62
            0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,    // ask[0] qty   15
        };

        FakeUpdate fakeUpdate;
        FakeSnapshot fakeSnapshot;
        VectorSink vectorSink;
        VectorLog vectorLog;

        fakeSnapshot.appendSnapshot(std::as_bytes(std::span{kSnapshot100}));
        fakeSnapshot.appendSnapshot(std::as_bytes(std::span{kSnapshot105PriceExp7}));
        fakeUpdate.appendUpdate(std::as_bytes(std::span{kUpdate105To107}));

        FeedLoop<FakeUpdate, FakeSnapshot, VectorSink, VectorLog> feedLoop{fakeUpdate, fakeSnapshot, vectorSink, vectorLog};

        auto startResult = feedLoop.start();
        ASSERT_TRUE(startResult.has_value());

        auto stepResult = feedLoop.step();
        ASSERT_FALSE(stepResult.has_value());
        ASSERT_EQ(StopReason::DecodeError, stepResult.error());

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
                orderbook::BookEventType::Reset,
                orderbook::Side::Ask,
                0,
                0
            }
        };

        ASSERT_EQ(expectedEvent, vectorSink.events);
        ASSERT_EQ(2u, fakeSnapshot.fetchCall);

        std::vector<logging::LogRecord> expectedLog{
            {
                logging::LogType::SnapshotLoaded,
                static_cast<std::int64_t>(sizeof(kSnapshot100))
            },
            {
                logging::LogType::GapRecovering,
                0
            },
            {
                logging::LogType::SnapshotLoaded,
                static_cast<std::int64_t>(sizeof(kSnapshot105PriceExp7))
            },
            {
                logging::LogType::Stopped,
                static_cast<std::int64_t>(StopReason::DecodeError)
            }
        };

        ASSERT_EQ(expectedLog, vectorLog.records);
    }

}
