#pragma once

#include <cstddef>
#include <cstdint>

namespace binance {
    constexpr std::uint16_t SUPPORTED_TEMPLATE_ID = 10003;
    constexpr std::uint16_t SUPPORTED_VERSION = 0;
    constexpr std::uint16_t BLOCK_LENGTH = 26;
    constexpr std::size_t DIFF_GROUP_HEADER_SIZE = 4;

    constexpr std::uint16_t SUPPORTED_SNAPSHOT_TEMPLATE_ID = 200;
    constexpr std::uint16_t SUPPORTED_SNAPSHOT_SCHEMA_ID = 3;
    constexpr std::uint16_t SUPPORTED_SNAPSHOT_VERSION = 6;
    constexpr std::size_t SNAPSHOT_ROOT_BLOCK_LENGTH = 10;
    constexpr std::size_t SNAPSHOT_GROUP_HEADER_SIZE = 6;
}