#pragma once

#include <array>
#include <cstdint>

namespace orderbook {
    using Price = std::int64_t;
    using Quantity = std::int64_t;

    struct Level {
        Price price;
        Quantity quantity;
    };
    static_assert(sizeof(Level) == 16);
}