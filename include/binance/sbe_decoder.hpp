#pragma once

#include <cstddef>
#include <expected>
#include <span>

#include "binance/depth_diff_view.hpp"
#include "binance/types.hpp"

namespace binance {

    class SbeDecoder {
    public:

        static std::expected<DepthDiffView, ParseError>  parseDepthDiff(std::span<const std::byte> buffer) {

        }

    };

}