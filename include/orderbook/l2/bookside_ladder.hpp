#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "orderbook/types.hpp"

namespace orderbook::l2 {

    template <typename Comp, std::size_t Slots>
    class BookSideLadder {
    public:
        static_assert(Slots > 0, "BookSideLadder needs at least one slot");

        BookSideLadder(Price base, Price tick): levels_(Slots), base_{base}, tick_{tick} { }

        void set(Level _) {

        }

        void remove(Price _) {

        }

        void reset() {

        }

        void onSnapshotEvent() {

        }

        std::expected<Level, BooksideError> bestLevel() const {
            return std::unexpected{BooksideError::BookEmpty};
        }

        std::expected<std::size_t, BooksideError> topNLevel(std::span<Level> _) const {
            return std::unexpected{BooksideError::BookEmpty};
        }

        std::size_t size() const {
            return size_;
        }

        bool isValid() const {
            return valid_;
        }

    private:
        std::vector<Quantity> levels_;
        Price base_;
        Price tick_;
        std::size_t size_{0};
        bool valid_{false};
    };

}