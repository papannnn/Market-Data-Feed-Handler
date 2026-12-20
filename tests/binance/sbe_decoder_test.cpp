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

    TEST(BinanceSBEDecoderTest, HappyCase) {
        constexpr unsigned char kThreeAsks[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,   // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x88, 0x7b, 0xd9, 0x9f, 0x47, 0x62, 0x06, 0x00,   // eventTime 1796909624294280
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,   // firstBookUpdateId 105069539807
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,   // lastBookUpdateId 105069539807
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x10, 0x00, 0x00, 0x00,                           // bids: blockLength 16, numInGroup 0
            0x10, 0x00, 0x03, 0x00,                           // asks: blockLength 16, numInGroup 3
            0xc0, 0xb1, 0xc4, 0x0c, 0x72, 0x04, 0x00, 0x00,   // ask[0] price 4887887000000 (48878.87)
            0x80, 0xf0, 0xfa, 0x02, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   50000000      (0.5)
            0x00, 0xf4, 0xd3, 0x0c, 0x72, 0x04, 0x00, 0x00,   // ask[1] price 4887888000000 (48878.88)
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // ask[1] qty   0             (delete)
            0x40, 0x36, 0xe3, 0x0c, 0x72, 0x04, 0x00, 0x00,   // ask[2] price 4887889000000 (48878.89)
            0x40, 0x59, 0x73, 0x07, 0x00, 0x00, 0x00, 0x00,   // ask[2] qty   125000000     (1.25)
            0x07, 0x42, 0x54, 0x43, 0x55, 0x53, 0x44, 0x54,   // symbol length 7, "BTCUSDT"
        };

        auto result = SbeDecoder::parseDepthDiff(std::as_bytes(std::span{kThreeAsks}));
        ASSERT_TRUE(result.has_value());

        DiffRootBlock root = result->getRootBlock();
        ASSERT_EQ(std::int64_t{1796909624294280}, root.eventTime);
        ASSERT_EQ(std::int64_t{105069539807}, root.firstBookUpdateId);
        ASSERT_EQ(std::int64_t{105069539807}, root.lastBookUpdateId);
        ASSERT_EQ(std::int8_t{-8}, root.priceExponent);
        ASSERT_EQ(std::int8_t{-8}, root.qtyExponent);

        LevelRange bids = result->bids();
        ASSERT_EQ(0u, bids.size());

        std::vector<orderbook::Level> expectedBids = {};
        std::size_t idx = 0;
        for (const auto& bid : bids) {
            ASSERT_EQ(expectedBids.at(idx).first, bid.first);
            ASSERT_EQ(expectedBids.at(idx++).second, bid.second);
        }
        ASSERT_EQ(0u, idx);

        LevelRange asks = result->asks();
        ASSERT_EQ(3u, asks.size());

        std::vector<orderbook::Level> expectedAsks = {
            {4887887000000, 50000000},
            {4887888000000, 0},
            {4887889000000, 125000000}
        };

        idx = 0;
        for (const auto& ask : asks) {
            ASSERT_EQ(expectedAsks.at(idx).first, ask.first);
            ASSERT_EQ(expectedAsks.at(idx++).second, ask.second);
        }
        ASSERT_EQ(3u, idx);
    }

    TEST(BinanceSBEDecoderTest, HappyCaseBlockLength24) {
        constexpr unsigned char kStride24[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,   // header: blockLength 26, templateId 10003, schemaId 1, version 0
            0x88, 0x7b, 0xd9, 0x9f, 0x47, 0x62, 0x06, 0x00,   // eventTime 1796909624294280
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,   // firstBookUpdateId 105069539807
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,   // lastBookUpdateId 105069539807
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0x18, 0x00, 0x02, 0x00,                           // bids: blockLength 24, numInGroup 2
            0x80, 0x6f, 0xb5, 0x0c, 0x72, 0x04, 0x00, 0x00,   // bid[0] price 4887886000000 (48878.86)
            0x00, 0xc2, 0xeb, 0x0b, 0x00, 0x00, 0x00, 0x00,   // bid[0] qty   200000000     (2.0)
            0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee,   // bid[0] padding
            0x40, 0x2d, 0xa6, 0x0c, 0x72, 0x04, 0x00, 0x00,   // bid[1] price 4887885000000 (48878.85)
            0xc0, 0x68, 0x78, 0x04, 0x00, 0x00, 0x00, 0x00,   // bid[1] qty   75000000      (0.75)
            0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee,   // bid[1] padding
            0x18, 0x00, 0x02, 0x00,                           // asks: blockLength 24, numInGroup 2
            0xc0, 0xb1, 0xc4, 0x0c, 0x72, 0x04, 0x00, 0x00,   // ask[0] price 4887887000000 (48878.87)
            0x80, 0xf0, 0xfa, 0x02, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   50000000      (0.5)
            0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee,   // ask[0] padding
            0x00, 0xf4, 0xd3, 0x0c, 0x72, 0x04, 0x00, 0x00,   // ask[1] price 4887888000000 (48878.88)
            0x40, 0x59, 0x73, 0x07, 0x00, 0x00, 0x00, 0x00,   // ask[1] qty   125000000     (1.25)
            0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee,   // ask[1] padding
            0x07, 0x42, 0x54, 0x43, 0x55, 0x53, 0x44, 0x54,   // symbol length 7, "BTCUSDT"
        };

        auto result = SbeDecoder::parseDepthDiff(std::as_bytes(std::span{kStride24}));
        ASSERT_TRUE(result.has_value());
        
        DiffRootBlock root = result->getRootBlock();
        ASSERT_EQ(std::int64_t{1796909624294280}, root.eventTime);
        ASSERT_EQ(std::int64_t{105069539807}, root.firstBookUpdateId);
        ASSERT_EQ(std::int64_t{105069539807}, root.lastBookUpdateId);
        ASSERT_EQ(std::int8_t{-8}, root.priceExponent);
        ASSERT_EQ(std::int8_t{-8}, root.qtyExponent);

        LevelRange bids = result->bids();
        ASSERT_EQ(2u, bids.size());

        std::vector<orderbook::Level> expectedBids{
            {4887886000000, 200000000},
            {4887885000000, 75000000}
        };
        std::size_t idx = 0;
        for (const auto& bid : bids) {
            ASSERT_EQ(expectedBids.at(idx).first, bid.first);
            ASSERT_EQ(expectedBids.at(idx++).second, bid.second);
        }
        ASSERT_EQ(2u, idx);

        LevelRange asks = result->asks();
        ASSERT_EQ(2u, asks.size());

        std::vector<orderbook::Level> expectedAsks{
            {4887887000000, 50000000},
            {4887888000000, 125000000}
        };
        idx = 0;
        for (const auto& ask : asks) {
            ASSERT_EQ(expectedAsks.at(idx).first, ask.first);
            ASSERT_EQ(expectedAsks.at(idx++).second, ask.second);
        }
        ASSERT_EQ(2u, idx);
    }

    TEST(BinanceSBEDecoderTest, HappyCaseRootBlockLength30) {
        constexpr unsigned char kRootBlock30[] = {
            0x1e, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,   // header: blockLength 30, templateId 10003, schemaId 1, version 0
            0x88, 0x7b, 0xd9, 0x9f, 0x47, 0x62, 0x06, 0x00,   // eventTime 1796909624294280
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,   // firstBookUpdateId 105069539807
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,   // lastBookUpdateId 105069539807
            0xf8, 0xf8,                                       // priceExponent -8, qtyExponent -8
            0xee, 0xee, 0xee, 0xee,                           // <-- 4 bytes of unknown root fields, skip them
            0x10, 0x00, 0x00, 0x00,                           // bids: blockLength 16, numInGroup 0
            0x10, 0x00, 0x01, 0x00,                           // asks: blockLength 16, numInGroup 1
            0xc0, 0xb1, 0xc4, 0x0c, 0x72, 0x04, 0x00, 0x00,   // ask[0] price 4887887000000
            0x80, 0xf0, 0xfa, 0x02, 0x00, 0x00, 0x00, 0x00,   // ask[0] qty   50000000
            0x07, 0x42, 0x54, 0x43, 0x55, 0x53, 0x44, 0x54,   // symbol length 7, "BTCUSDT"
        };

        auto result = SbeDecoder::parseDepthDiff(std::as_bytes(std::span{kRootBlock30}));
        ASSERT_TRUE(result.has_value());

        DiffRootBlock root = result->getRootBlock();
        ASSERT_EQ(std::int64_t{1796909624294280}, root.eventTime);
        ASSERT_EQ(std::int64_t{105069539807}, root.firstBookUpdateId);
        ASSERT_EQ(std::int64_t{105069539807}, root.lastBookUpdateId);
        ASSERT_EQ(std::int8_t{-8}, root.priceExponent);
        ASSERT_EQ(std::int8_t{-8}, root.qtyExponent);

        LevelRange bids = result->bids();
        ASSERT_EQ(0u, bids.size());

        std::vector<orderbook::Level> expectedBids{};
        std::size_t idx = 0;
        for (const auto& bid : bids) {
            ASSERT_EQ(expectedBids.at(idx).first, bid.first);
            ASSERT_EQ(expectedBids.at(idx++).second, bid.second);
        }
        ASSERT_EQ(0u, idx);

        LevelRange asks = result->asks();
        ASSERT_EQ(1u, asks.size());

        std::vector<orderbook::Level> expectedAsks{
            {4887887000000, 50000000}
        };
        idx = 0;
        for (const auto& ask : asks) {
            ASSERT_EQ(expectedAsks.at(idx).first, ask.first);
            ASSERT_EQ(expectedAsks.at(idx++).second, ask.second);
        }
        ASSERT_EQ(1u, idx);
    }

    TEST(BinanceSBEDecoderTest, ErrorCaseShorterThanHeader) {
        constexpr unsigned char kShorterThanHeader[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00,               // <-- only 6 bytes, header needs 8
        };

        auto result = SbeDecoder::parseDepthDiff(std::as_bytes(std::span{kShorterThanHeader}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }

    TEST(BinanceSBEDecoderTest, ErrorCaseGroupLargerThanBufferIsTruncated) {
        constexpr unsigned char kHugeGroup[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,
            0x88, 0x7b, 0xd9, 0x9f, 0x47, 0x62, 0x06, 0x00,
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,
            0xf8, 0xf8,
            0xff, 0xff, 0xff, 0xff,                           // <-- bids: blockLength 65535, numInGroup 65535
            0x10, 0x00, 0x00, 0x00,
            0x07, 0x42, 0x54, 0x43, 0x55, 0x53, 0x44, 0x54,
        };

        auto result = SbeDecoder::parseDepthDiff(std::as_bytes(std::span{kHugeGroup}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }

    TEST(BinanceSBEDecoderTest, ErrorCaseGroupTruncated) {
        constexpr unsigned char kTruncated[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,
            0x88, 0x7b, 0xd9, 0x9f, 0x47, 0x62, 0x06, 0x00,
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,
            0xf8, 0xf8,
            0x10, 0x00, 0x00, 0x00,
            0x10, 0x00, 0x01, 0x00,                           // claims 1 ask (16 bytes) ...
            0xc0, 0xb1, 0xc4, 0x0c, 0x72, 0x04, 0x00, 0x00,   // <-- ... but only 8 bytes follow (50 bytes total)
        };

        auto result = SbeDecoder::parseDepthDiff(std::as_bytes(std::span{kTruncated}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }

    TEST(BinanceSBEDecoderTest, ErrorCaseUnknownTemplate) {
        constexpr unsigned char kUnknownTemplate[] = {
            0x1a, 0x00, 0x10, 0x27, 0x01, 0x00, 0x00, 0x00,   // <-- templateId 0x2710 = 10000 (trade)
            0x88, 0x7b, 0xd9, 0x9f, 0x47, 0x62, 0x06, 0x00,
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,
            0xf8, 0xf8,
            0x10, 0x00, 0x00, 0x00,
            0x10, 0x00, 0x01, 0x00,
            0xc0, 0xb1, 0xc4, 0x0c, 0x72, 0x04, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x07, 0x42, 0x54, 0x43, 0x55, 0x53, 0x44, 0x54,
        };

        auto result = SbeDecoder::parseDepthDiff(std::as_bytes(std::span{kUnknownTemplate}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::UnknownTemplate, result.error());
    }

    TEST(BinanceSBEDecoderTest, ErrorCaseRootBlockTooSmall) {
        constexpr unsigned char kRootBlockTooSmall[] = {
            0x14, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,   // <-- blockLength 0x14 = 20 (< 26)
            0x88, 0x7b, 0xd9, 0x9f, 0x47, 0x62, 0x06, 0x00,
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,
            0xf8, 0xf8,
            0x10, 0x00, 0x00, 0x00,
            0x10, 0x00, 0x01, 0x00,
            0xc0, 0xb1, 0xc4, 0x0c, 0x72, 0x04, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x07, 0x42, 0x54, 0x43, 0x55, 0x53, 0x44, 0x54,
        };

        auto result = SbeDecoder::parseDepthDiff(std::as_bytes(std::span{kRootBlockTooSmall}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::RootBlockTooSmall, result.error());
    }

    TEST(BinanceSBEDecoderTest, ErrorCaseEntryBlockTooSmall) {
        constexpr unsigned char kEntryBlockTooSmall[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,
            0x88, 0x7b, 0xd9, 0x9f, 0x47, 0x62, 0x06, 0x00,
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,
            0xf8, 0xf8,
            0x10, 0x00, 0x00, 0x00,
            0x08, 0x00, 0x01, 0x00,                           // <-- asks blockLength 8 (< 16)
            0xc0, 0xb1, 0xc4, 0x0c, 0x72, 0x04, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x07, 0x42, 0x54, 0x43, 0x55, 0x53, 0x44, 0x54,
        };

        auto result = SbeDecoder::parseDepthDiff(std::as_bytes(std::span{kEntryBlockTooSmall}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::EntryBlockTooSmall, result.error());
    }

    TEST(BinanceSBEDecoderTest, ErrorCaseUnsupportedVersion) {
        constexpr unsigned char kUnsupportedVersion[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x01, 0x00,   // <-- version 1 (we support 0)
            0x88, 0x7b, 0xd9, 0x9f, 0x47, 0x62, 0x06, 0x00,
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,
            0xf8, 0xf8,
            0x10, 0x00, 0x00, 0x00,
            0x10, 0x00, 0x01, 0x00,
            0xc0, 0xb1, 0xc4, 0x0c, 0x72, 0x04, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x07, 0x42, 0x54, 0x43, 0x55, 0x53, 0x44, 0x54,
        };

        auto result = SbeDecoder::parseDepthDiff(std::as_bytes(std::span{kUnsupportedVersion}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::UnsupportedVersion, result.error());
    }

    TEST(BinanceSBEDecoderTest, ErrorCaseEmptySpan) {
        auto result = SbeDecoder::parseDepthDiff({});
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }

    TEST(BinanceSBEDecoderTest, ErrorCaseCutAfterBids) {
        constexpr unsigned char kCutAfterBids[] = {
            0x1a, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,
            0x88, 0x7b, 0xd9, 0x9f, 0x47, 0x62, 0x06, 0x00,
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,
            0xf8, 0xf8,
            0x18, 0x00, 0x02, 0x00,                           // bids: blockLength 24, numInGroup 2
            0x80, 0x6f, 0xb5, 0x0c, 0x72, 0x04, 0x00, 0x00,
            0x00, 0xc2, 0xeb, 0x0b, 0x00, 0x00, 0x00, 0x00,
            0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee,
            0x40, 0x2d, 0xa6, 0x0c, 0x72, 0x04, 0x00, 0x00,
            0xc0, 0x68, 0x78, 0x04, 0x00, 0x00, 0x00, 0x00,
            0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee,   // <-- ends here: no asks header
        };

        auto result = SbeDecoder::parseDepthDiff(std::as_bytes(std::span{kCutAfterBids}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }

    TEST(BinanceSBEDecoderTest, ErrorCaseRootBlockLongerThanBuffer) {
        constexpr unsigned char kRootBlockLongerThanBuffer[] = {
            0x1e, 0x00, 0x13, 0x27, 0x01, 0x00, 0x00, 0x00,   // header: blockLength 30
            0x88, 0x7b, 0xd9, 0x9f, 0x47, 0x62, 0x06, 0x00,   // eventTime
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,   // firstBookUpdateId
            0xdf, 0xf1, 0xa1, 0x76, 0x18, 0x00, 0x00, 0x00,   // lastBookUpdateId
            0xf8, 0xf8,                                       // exponents
            0xee, 0xee,                                       // <-- only 28 bytes after the header, root needs 30
        };
        
        auto result = SbeDecoder::parseDepthDiff(std::as_bytes(std::span{kRootBlockLongerThanBuffer}));
        ASSERT_FALSE(result.has_value());
        ASSERT_EQ(ParseError::Truncated, result.error());
    }

}
