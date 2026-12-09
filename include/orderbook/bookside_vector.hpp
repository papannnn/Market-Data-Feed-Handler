#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

#include "orderbook/types.hpp"

namespace orderbook {

    template <typename Comp>
    class BookSideVector {
    public:

        void set(Level level) {

        }

        void remove(Price price) {

        }

        std::optional<Level> bestLevel() const {
            return std::nullopt;
        }        

        std::size_t topNLevel(std::span<Level> out) const {

        }

    private:
        std::vector<Level> levels_;
    };
}
