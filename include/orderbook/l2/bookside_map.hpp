#pragma once

#include <algorithm>
#include <cstddef>
#include <map>
#include <expected>
#include <span>

#include "orderbook/types.hpp"

namespace orderbook::l2 {

    template <typename Comp>
    class BookSideMap {
    public:

        void set(Level level) {
            if (level.second == 0) {
                remove(level.first);
                return;
            }

            levels_[level.first] = level.second;
        }

        void remove(Price price) {
            levels_.erase(price);
        }

        void reset() {
            valid = false;
            levels_.clear();
        }

        void onSnapshotEvent() {
            valid = true;
        }

        std::expected<Level, BooksideError> bestLevel() const {
            if (!isValid()) {
                return std::unexpected(BooksideError::BookInvalid);
            }

            if (levels_.empty()) {
                return std::unexpected(BooksideError::BookEmpty);
            }

            return *levels_.rbegin();
        }

        std::expected<std::size_t, BooksideError> topNLevel(std::span<Level> out) const {
            if (!isValid()) {
                return std::unexpected(BooksideError::BookInvalid);
            }

            std::size_t n = std::min(out.size(), levels_.size());
            auto it = levels_.rbegin();
            for (std::size_t i = 0; i < n; ++i) {
                out[i] = *it;
                ++it;
            }

            return n;
        }

        std::size_t size() const {
            return levels_.size();
        }

        bool isValid() const {
            return valid;
        }

    private:
        std::map<Price, Quantity, Comp> levels_;
        bool valid{false};
    };

}