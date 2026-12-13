#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <optional>
#include <span>

#include "orderbook/types.hpp"

namespace orderbook::l2 {

    template <typename Comp, std::size_t N>
    class BookSideTopN {
    static_assert(N > 0);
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
            return std::unexpected(BooksideError::BookEmpty);
        }

        std::expected<std::size_t, BooksideError> topNLevel(std::span<Level> out) const {
            return std::unexpected(BooksideError::BookEmpty);
        }

        std::size_t size() const {
            return 0u;
        }

        bool isValid() const {
            return false;
        }
    
    private:
        std::array<Level, N> levels_{};
        std::size_t cnt_{};
        std::optional<Price> droppedFloor_{};
        bool valid_{false};
    };
    
}