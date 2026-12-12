#pragma once

#include <cstddef>
#include <span>

#include "orderbook/types.hpp"

namespace binance {

    class LevelIterator {
    public:
        
        orderbook::Level operator*() const {

        }

        LevelIterator& operator++() {

        }

        LevelIterator operator++(int) {

        }

        bool operator==(const LevelIterator&) const {

        }
    
    private:
        LevelIterator(std::span<const std::byte> pos, std::size_t stride): pos_{pos}, stride_{stride} {}

        std::span<const std::byte> pos_;
        std::size_t stride_;
        friend class LevelRange;
    };

}