#pragma once

#include <cstddef>
#include <span>

#include "binance/helper.hpp"
#include "orderbook/types.hpp"

namespace binance {

    class LevelIterator {
    public:
        
        orderbook::Level operator*() const {
            orderbook::Level level;
            
            level.first = read<orderbook::Price>(pos_.data());
            level.second = read<orderbook::Quantity>(pos_.data() + 8);
            return level;
        }

        LevelIterator& operator++() {
            pos_ = pos_.subspan(stride_);
            return *this;
        }

        LevelIterator operator++(int) {
            LevelIterator ret = *this;
            ++*this;
            return ret;
        }

        bool operator==(const LevelIterator& other) const {
            return pos_.data() == other.pos_.data();
        }
    
    private:
        LevelIterator(std::span<const std::byte> pos, std::size_t stride): pos_{pos}, stride_{stride} {}

        std::span<const std::byte> pos_;
        std::size_t stride_;
        friend class LevelRange;
    };

}