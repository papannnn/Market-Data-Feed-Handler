#pragma once

#include <array>
#include <cstdint>

namespace binance {

    struct MessageHeader {
        std::uint16_t blockLength;
        std::uint16_t templateId;
        std::uint16_t schemaId;
        std::uint16_t version;
    };

    struct DiffRootBlock {
        std::int64_t eventTime;
        std::int64_t firstBookUpdateId;
        std::int64_t lastBookUpdateId;
        std::int8_t priceExponent;
        std::int8_t qtyExponent;
    };

    struct SnapshotRootBlock {
        std::int64_t lastUpdateId;
        std::int8_t priceExponent;
        std::int8_t qtyExponent;
    };

    struct GroupHeader {
        std::uint16_t blockLength;
        std::uint32_t numInGroup;
    };

    struct LevelEntry {
        std::int64_t price;
        std::int64_t qty;
    };

    enum class ParseError : std::uint8_t {
        Truncated,
        UnknownTemplate,
        RootBlockTooSmall,
        EntryBlockTooSmall,
        UnsupportedVersion,
        UnknownSchema,
        ExponentMismatched
    };

    enum class SequenceStatus : std::uint8_t {
        Gap,
        Drop,
        Apply
    };
}