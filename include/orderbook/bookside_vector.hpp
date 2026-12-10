#pragma once

#include <cstddef>
#include <expected>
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

        std::expected<Level, BooksideError> bestLevel() const {
            return std::unexpected(BooksideError::BookEmpty);
        }        

        std::expected<std::size_t, BooksideError> topNLevel(std::span<Level> _) const {
            return std::unexpected(BooksideError::BookEmpty);
        }

        bool isValid() const {
            return valid;
        }

    private:
        std::vector<Level> levels_;
        bool valid{false};
    };
}
