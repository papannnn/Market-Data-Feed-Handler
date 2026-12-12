#pragma once

#include <cstddef>
#include <span>

#include "binance/level_iterator.hpp"

namespace binance {

    class LevelRange {
    public:
        
        LevelIterator begin() const {

        }

        LevelIterator end() const {

        }
        
        std::size_t size() const {

        }

        bool empty() const {

        }

    private:
        LevelRange(std::span<const std::byte> pos, std::size_t cnt, std::size_t stride): pos_{pos}, cnt_{cnt}, stride_{stride} {}

        std::span<const std::byte> pos_;
        std::size_t cnt_;
        std::size_t stride_;

        friend class SbeDecoder;
    };

}