#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include <gtest/gtest.h>

#include "binance/level_range.hpp"
#include "binance/sbe_decoder.hpp"
#include "binance/types.hpp"
#include "orderbook/types.hpp"

namespace binance {

    TEST(BinanceSBEDecoderSnapshotTest, HappyCase) {
        // happy path -> OK   (78 bytes)
        constexpr unsigned char kTwoBidsOneAsk[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x80, 0xf0, 0x46, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[0] price 4698162000000
            0x18, 0x71, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   2847000
            0x40, 0xae, 0x37, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[1] price 4698161000000
            0xe8, 0x38, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   801000
            0x10, 0x00, 0x01, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 1
            0xc0, 0x32, 0x56, 0xe0, 0x45, 0x04, 0x00, 0x00,   // ask[0] price 4698163000000
            0xc8, 0x81, 0x88, 0x37, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   931693000
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kTwoBidsOneAsk}));
        ASSERT_TRUE(result.has_value());

        SnapshotRootBlock root = result->getRootBlock();
        ASSERT_EQ(105706336822, root.lastUpdateId);
        ASSERT_EQ(-8, root.priceExponent);
        ASSERT_EQ(-8, root.qtyExponent);

        LevelRange asks = result->asks();
        std::vector<orderbook::Level> expectedAsks{
            {4698163000000, 931693000}
        };

        ASSERT_EQ(expectedAsks.size(), asks.size());
        
        std::size_t idx = 0;
        for (const auto& ask : asks) {
            ASSERT_EQ(expectedAsks[idx].first, ask.first);
            ASSERT_EQ(expectedAsks[idx++].second, ask.second);
        }

        LevelRange bids = result->bids();
        std::vector<orderbook::Level> expectedBids{
            {4698162000000, 2847000},
            {4698161000000, 801000}
        };
        ASSERT_EQ(expectedBids.size(), bids.size());

        idx = 0;
        for (const auto& bid: bids) {
            ASSERT_EQ(expectedBids[idx].first, bid.first);
            ASSERT_EQ(expectedBids[idx++].second, bid.second);
        }
    }

    TEST(BinanceSBEDecoderSnapshotTest, HappyCaseNoBids) {
        constexpr unsigned char kNoBids[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x00, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 0
            0x10, 0x00, 0x01, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 1
            0xc0, 0x32, 0x56, 0xe0, 0x45, 0x04, 0x00, 0x00,   // ask[0] price 4698163000000
            0xc8, 0x81, 0x88, 0x37, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   931693000
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kNoBids}));
        ASSERT_TRUE(result.has_value());

        SnapshotRootBlock root = result->getRootBlock();
        ASSERT_EQ(105706336822, root.lastUpdateId);
        ASSERT_EQ(-8, root.priceExponent);
        ASSERT_EQ(-8, root.qtyExponent);

        LevelRange bids = result->bids();
        std::vector<orderbook::Level> expectedBids{};
        ASSERT_EQ(expectedBids.size(), bids.size());

        std::size_t idx = 0;
        for (const auto& bid : bids) {
            ASSERT_EQ(expectedBids[idx].first, bid.first);
            ASSERT_EQ(expectedBids[idx++].second, bid.second);
        }

        LevelRange asks = result->asks();
        std::vector<orderbook::Level> expectedAsks{
            {4698163000000, 931693000}
        };
        ASSERT_EQ(expectedAsks.size(), asks.size());

        idx = 0;
        for (const auto& ask : asks) {
            ASSERT_EQ(expectedAsks[idx].first, ask.first);
            ASSERT_EQ(expectedAsks[idx++].second, ask.second);
        }
    }

    TEST(BinanceSBEDecoderSnapshotTest, HappyCaseNoAsks) {
        constexpr unsigned char kNoAsks[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x80, 0xf0, 0x46, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[0] price 4698162000000
            0x18, 0x71, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   2847000
            0x40, 0xae, 0x37, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[1] price 4698161000000
            0xe8, 0x38, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   801000
            0x10, 0x00, 0x00, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 0
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kNoAsks}));
        ASSERT_TRUE(result.has_value());

        SnapshotRootBlock root = result->getRootBlock();
        ASSERT_EQ(105706336822, root.lastUpdateId);
        ASSERT_EQ(-8, root.priceExponent);
        ASSERT_EQ(-8, root.qtyExponent);

        LevelRange bids = result->bids();
        std::vector<orderbook::Level> expectedBids{
            {4698162000000, 2847000},
            {4698161000000, 801000}
        };
        ASSERT_EQ(expectedBids.size(), bids.size());

        std::size_t idx = 0;
        for (const auto& bid : bids) {
            ASSERT_EQ(expectedBids[idx].first, bid.first);
            ASSERT_EQ(expectedBids[idx++].second, bid.second);
        }

        LevelRange asks = result->asks();
        std::vector<orderbook::Level> expectedAsks{};
        ASSERT_EQ(expectedAsks.size(), asks.size());

        idx = 0;
        for (const auto& ask : asks) {
            ASSERT_EQ(expectedAsks[idx].first, ask.first);
            ASSERT_EQ(expectedAsks[idx++].second, ask.second);
        }
    }

    TEST(BinanceSBEDecoderSnapshotTest, HappyCaseEmptyBook) {
        constexpr unsigned char kEmptyBook[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x00, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 0
            0x10, 0x00, 0x00, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 0
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kEmptyBook}));
        ASSERT_TRUE(result.has_value());

        SnapshotRootBlock root = result->getRootBlock();
        ASSERT_EQ(105706336822, root.lastUpdateId);
        ASSERT_EQ(-8, root.priceExponent);
        ASSERT_EQ(-8, root.qtyExponent);

        LevelRange bids = result->bids();
        std::vector<orderbook::Level> expectedBids{};
        ASSERT_EQ(expectedBids.size(), bids.size());

        std::size_t idx = 0;
        for (const auto& bid : bids) {
            ASSERT_EQ(expectedBids[idx].first, bid.first);
            ASSERT_EQ(expectedBids[idx++].second, bid.second);
        }

        LevelRange asks = result->asks();
        std::vector<orderbook::Level> expectedAsks{};
        ASSERT_EQ(expectedAsks.size(), asks.size());

        idx = 0;
        for (const auto& ask : asks) {
            ASSERT_EQ(expectedAsks[idx].first, ask.first);
            ASSERT_EQ(expectedAsks[idx++].second, ask.second);
        }
    }

    TEST(BinanceSBEDecoderSnapshotTest, HappyCaseRootBlockLargerThanUsual) {
        constexpr unsigned char kRootBlock12[] = {
            0x0c, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // <-- header: blockLength 12, templateId 200, schemaId 3, version 6
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0xee, 0xee,                                       // <-- extra root block bytes, must be skipped
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x80, 0xf0, 0x46, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[0] price 4698162000000
            0x18, 0x71, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   2847000
            0x40, 0xae, 0x37, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[1] price 4698161000000
            0xe8, 0x38, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   801000
            0x10, 0x00, 0x01, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 1
            0xc0, 0x32, 0x56, 0xe0, 0x45, 0x04, 0x00, 0x00,   // ask[0] price 4698163000000
            0xc8, 0x81, 0x88, 0x37, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   931693000
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kRootBlock12}));
        ASSERT_TRUE(result.has_value());

        SnapshotRootBlock root = result->getRootBlock();
        ASSERT_EQ(105706336822, root.lastUpdateId);
        ASSERT_EQ(-8, root.priceExponent);
        ASSERT_EQ(-8, root.qtyExponent);

        LevelRange asks = result->asks();
        std::vector<orderbook::Level> expectedAsks{
            {4698163000000, 931693000}
        };

        ASSERT_EQ(expectedAsks.size(), asks.size());
        
        std::size_t idx = 0;
        for (const auto& ask : asks) {
            ASSERT_EQ(expectedAsks[idx].first, ask.first);
            ASSERT_EQ(expectedAsks[idx++].second, ask.second);
        }

        LevelRange bids = result->bids();
        std::vector<orderbook::Level> expectedBids{
            {4698162000000, 2847000},
            {4698161000000, 801000}
        };
        ASSERT_EQ(expectedBids.size(), bids.size());

        idx = 0;
        for (const auto& bid: bids) {
            ASSERT_EQ(expectedBids[idx].first, bid.first);
            ASSERT_EQ(expectedBids[idx++].second, bid.second);
        }
    }
    
    TEST(BinanceSBEDecoderSnapshotTest, HappyCaseBlockLengthLarger) {
        constexpr unsigned char kStride24[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x18, 0x00, 0x02, 0x00, 0x00, 0x00,               // <-- bids: blockLength 24, numInGroup 2
            0x80, 0xf0, 0x46, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[0] price 4698162000000
            0x18, 0x71, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   2847000
            0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee,   // extra level bytes, must be skipped
            0x40, 0xae, 0x37, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[1] price 4698161000000
            0xe8, 0x38, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   801000
            0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee,   // extra level bytes, must be skipped
            0x18, 0x00, 0x01, 0x00, 0x00, 0x00,               // <-- asks: blockLength 24, numInGroup 1
            0xc0, 0x32, 0x56, 0xe0, 0x45, 0x04, 0x00, 0x00,   // ask[0] price 4698163000000
            0xc8, 0x81, 0x88, 0x37, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   931693000
            0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee,   // extra level bytes, must be skipped
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kStride24}));
        ASSERT_TRUE(result.has_value());

        SnapshotRootBlock root = result->getRootBlock();
        ASSERT_EQ(105706336822, root.lastUpdateId);
        ASSERT_EQ(-8, root.priceExponent);
        ASSERT_EQ(-8, root.qtyExponent);

        LevelRange asks = result->asks();
        std::vector<orderbook::Level> expectedAsks{
            {4698163000000, 931693000}
        };

        ASSERT_EQ(expectedAsks.size(), asks.size());
        
        std::size_t idx = 0;
        for (const auto& ask : asks) {
            ASSERT_EQ(expectedAsks[idx].first, ask.first);
            ASSERT_EQ(expectedAsks[idx++].second, ask.second);
        }

        LevelRange bids = result->bids();
        std::vector<orderbook::Level> expectedBids{
            {4698162000000, 2847000},
            {4698161000000, 801000}
        };
        ASSERT_EQ(expectedBids.size(), bids.size());

        idx = 0;
        for (const auto& bid: bids) {
            ASSERT_EQ(expectedBids[idx].first, bid.first);
            ASSERT_EQ(expectedBids[idx++].second, bid.second);
        }
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseWrongTemplate) {
        constexpr unsigned char kWrongTemplate[] = {
            0x0a, 0x00, 0xc9, 0x00, 0x03, 0x00, 0x06, 0x00,   // <-- header: blockLength 10, templateId 201, schemaId 3, version 6 (expected template 200)
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x80, 0xf0, 0x46, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[0] price 4698162000000
            0x18, 0x71, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   2847000
            0x40, 0xae, 0x37, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[1] price 4698161000000
            0xe8, 0x38, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   801000
            0x10, 0x00, 0x01, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 1
            0xc0, 0x32, 0x56, 0xe0, 0x45, 0x04, 0x00, 0x00,   // ask[0] price 4698163000000
            0xc8, 0x81, 0x88, 0x37, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   931693000
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kWrongTemplate}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::UnknownTemplate, result.error());
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseWrongSchema) {
        constexpr unsigned char kWrongSchema[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x01, 0x00, 0x06, 0x00,   // <-- header: blockLength 10, templateId 200, schemaId 1, version 6 (expected schema 3)
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x80, 0xf0, 0x46, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[0] price 4698162000000
            0x18, 0x71, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   2847000
            0x40, 0xae, 0x37, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[1] price 4698161000000
            0xe8, 0x38, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   801000
            0x10, 0x00, 0x01, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 1
            0xc0, 0x32, 0x56, 0xe0, 0x45, 0x04, 0x00, 0x00,   // ask[0] price 4698163000000
            0xc8, 0x81, 0x88, 0x37, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   931693000
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kWrongSchema}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::UnknownSchema, result.error());
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseWrongVersion) {
        constexpr unsigned char kVersion7[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x07, 0x00,   // <-- header: blockLength 10, templateId 200, schemaId 3, version 7 (you support 6)
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x80, 0xf0, 0x46, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[0] price 4698162000000
            0x18, 0x71, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   2847000
            0x40, 0xae, 0x37, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[1] price 4698161000000
            0xe8, 0x38, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   801000
            0x10, 0x00, 0x01, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 1
            0xc0, 0x32, 0x56, 0xe0, 0x45, 0x04, 0x00, 0x00,   // ask[0] price 4698163000000
            0xc8, 0x81, 0x88, 0x37, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   931693000
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kVersion7}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::UnsupportedVersion, result.error());
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseRootBlockTooSmall) {
        constexpr unsigned char kRootBlockTooSmall[] = {
            0x09, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // <-- header: blockLength 9, templateId 200, schemaId 3, version 6 (needs at least 10)
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x80, 0xf0, 0x46, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[0] price 4698162000000
            0x18, 0x71, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   2847000
            0x40, 0xae, 0x37, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[1] price 4698161000000
            0xe8, 0x38, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   801000
            0x10, 0x00, 0x01, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 1
            0xc0, 0x32, 0x56, 0xe0, 0x45, 0x04, 0x00, 0x00,   // ask[0] price 4698163000000
            0xc8, 0x81, 0x88, 0x37, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   931693000
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kRootBlockTooSmall}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::RootBlockTooSmall, result.error());
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseBidEntryTooSmall) {
        constexpr unsigned char kBidEntryTooSmall[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x0f, 0x00, 0x02, 0x00, 0x00, 0x00,               // <-- bids: blockLength 15, numInGroup 2 (needs at least 16)
            0x80, 0xf0, 0x46, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[0] price 4698162000000
            0x18, 0x71, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   2847000
            0x40, 0xae, 0x37, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[1] price 4698161000000
            0xe8, 0x38, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   801000
            0x10, 0x00, 0x01, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 1
            0xc0, 0x32, 0x56, 0xe0, 0x45, 0x04, 0x00, 0x00,   // ask[0] price 4698163000000
            0xc8, 0x81, 0x88, 0x37, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   931693000
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kBidEntryTooSmall}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::EntryBlockTooSmall, result.error());
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseAskEntryTooSmall) {
        constexpr unsigned char kAskEntryTooSmall[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x80, 0xf0, 0x46, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[0] price 4698162000000
            0x18, 0x71, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   2847000
            0x40, 0xae, 0x37, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[1] price 4698161000000
            0xe8, 0x38, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   801000
            0x0f, 0x00, 0x01, 0x00, 0x00, 0x00,               // <-- asks: blockLength 15, numInGroup 1 (needs at least 16)
            0xc0, 0x32, 0x56, 0xe0, 0x45, 0x04, 0x00, 0x00,   // ask[0] price 4698163000000
            0xc8, 0x81, 0x88, 0x37, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   931693000
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kAskEntryTooSmall}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::EntryBlockTooSmall, result.error());
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseHeaderTooSmall) {
        constexpr unsigned char kHeaderCut[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06,         // <-- only 7 of 8 header bytes
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kHeaderCut}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseRootBlockSizeSmallerThanHeaderSaid) {
        constexpr unsigned char kRootBlockCut[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kRootBlockCut}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseRootBlockLongerThanBuffer) {
        constexpr unsigned char kRootBlockLongerThanBuffer[] = {
            0x1e, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // <-- header: blockLength 30
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kRootBlockLongerThanBuffer}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseNoBidsHeader) {
        constexpr unsigned char kNoBidsHeader[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kNoBidsHeader}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseBidCountTooBig) {
        constexpr unsigned char kBidsCountTooBig[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x05, 0x00, 0x00, 0x00,               // <-- bids: blockLength 16, numInGroup 5, but only 2 bids follow
            0x80, 0xf0, 0x46, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[0] price 4698162000000
            0x18, 0x71, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   2847000
            0x40, 0xae, 0x37, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[1] price 4698161000000
            0xe8, 0x38, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   801000
            0x10, 0x00, 0x01, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 1
            0xc0, 0x32, 0x56, 0xe0, 0x45, 0x04, 0x00, 0x00,   // ask[0] price 4698163000000
            0xc8, 0x81, 0x88, 0x37, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   931693000
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kBidsCountTooBig}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseNoAsksHeader) {
        constexpr unsigned char kCutAfterBids[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x80, 0xf0, 0x46, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[0] price 4698162000000
            0x18, 0x71, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   2847000
            0x40, 0xae, 0x37, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[1] price 4698161000000
            0xe8, 0x38, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   801000
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kCutAfterBids}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseAskCountTooBig) {
        constexpr unsigned char kAsksCountTooBig[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 2
            0x80, 0xf0, 0x46, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[0] price 4698162000000
            0x18, 0x71, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   2847000
            0x40, 0xae, 0x37, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[1] price 4698161000000
            0xe8, 0x38, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   801000
            0x10, 0x00, 0x02, 0x00, 0x00, 0x00,               // <-- asks: blockLength 16, numInGroup 2, but only 1 ask follows
            0xc0, 0x32, 0x56, 0xe0, 0x45, 0x04, 0x00, 0x00,   // ask[0] price 4698163000000
            0xc8, 0x81, 0x88, 0x37, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   931693000
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kAsksCountTooBig}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseHugeBidCount) {
        constexpr unsigned char kHugeBidCount[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x00, 0x00, 0x00, 0x10,               // <-- bids: blockLength 16, numInGroup 268435456 (16 x this wraps to 0 in 32 bits)
            0x80, 0xf0, 0x46, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[0] price 4698162000000
            0x18, 0x71, 0x2b, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   2847000
            0x40, 0xae, 0x37, 0xe0, 0x45, 0x04, 0x00, 0x00,   // bid[1] price 4698161000000
            0xe8, 0x38, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   801000
            0x10, 0x00, 0x01, 0x00, 0x00, 0x00,               // asks: blockLength 16, numInGroup 1
            0xc0, 0x32, 0x56, 0xe0, 0x45, 0x04, 0x00, 0x00,   // ask[0] price 4698163000000
            0xc8, 0x81, 0x88, 0x37, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   931693000
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kHugeBidCount}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseEmptyBuffer) {
        auto result = SbeDecoder::parseDepthSnapshot({});
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }

    TEST(BinanceSBEDecoderSnapshotTest, ErrorCaseAsksHeaderCut) {
        constexpr unsigned char kAsksHeaderCut[] = {
            0x0a, 0x00, 0xc8, 0x00, 0x03, 0x00, 0x06, 0x00,   // header: blockLength 10, templateId 200, schemaId 3, version 6
            0x36, 0xb2, 0x96, 0x9c, 0x18, 0x00, 0x00, 0x00,   // lastUpdateId 105706336822
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x00, 0x00, 0x00, 0x00,               // bids: blockLength 16, numInGroup 0
            0x10, 0x00, 0x00, 0x00,                           // <-- asks: only 4 of 6 header bytes
        };

        auto result = SbeDecoder::parseDepthSnapshot(std::as_bytes(std::span{kAsksHeaderCut}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }
}
