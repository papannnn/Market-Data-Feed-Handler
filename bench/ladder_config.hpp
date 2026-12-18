#pragma once

#include <cstddef>

#include "orderbook/types.hpp"

namespace bench {

    // BTCUSDT ladder: 2^27 lockers x $0.01 covers every price from $0 to ~$1.34M.
    // 1 GB per side, 2 GB per book.
    inline constexpr std::size_t kLadderSlots = std::size_t{1} << 27;
    inline constexpr orderbook::Price kLadderBase = 0;
    inline constexpr orderbook::Price kLadderTick = 1'000'000; // 0.01 x 1e8

}
