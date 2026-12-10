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

        void set(Level _) {

        }

        void remove(Price _) {

        }

        void reset() {
            valid = false;
        }

        void onSnapshotEvent() {
            valid = true;
        }

        std::optional<Level> bestLevel() const {
            return std::nullopt;
        }        

        std::size_t topNLevel(std::span<Level> _) const {
            return 0;
        }

        bool isValid() const {
            return valid;
        }

    private:
        std::vector<Level> levels_;
        bool valid{false};
    };
}
