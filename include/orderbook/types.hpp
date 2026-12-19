#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <utility>

namespace orderbook {
    using Price = std::int64_t;
    using Quantity = std::int64_t;
    using Level = std::pair<Price, Quantity>;
    static_assert(sizeof(Level) == 16);
    
    using BuySide = std::less<Price>;
    using SellSide = std::greater<Price>;

    enum class BooksideError : std::uint8_t {
        BookEmpty, BookInvalid
    };

    enum class Side : std::uint8_t {
        Ask, Bid
    };

}