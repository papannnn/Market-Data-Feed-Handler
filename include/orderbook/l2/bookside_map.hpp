#pragma once

#include <cstddef>
#include <map>
#include <expected>
#include <span>

#include "orderbook/types.hpp"

namespace orderbook::l2 {

    template <typename Comp>
    class BookSideMap {
    public:

        void set(Level _) {

        }

        void remove(Price _) {

        }

        void reset() {

        }

        void onSnapshotEvent() {

        }

        std::expected<Level, BooksideError> bestLevel() const {
            return std::unexpected(BooksideError::BookInvalid);
        }

        std::expected<std::size_t, BooksideError> topNLevel(std::span<Level> _) const {
            return std::unexpected(BooksideError::BookInvalid);
        }

        bool isValid() const {
            return valid;
        }

    private:
        std::map<Price, Quantity, Comp> levels_;
        bool valid{false};
    };

}