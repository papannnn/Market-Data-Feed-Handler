#pragma once

#include <algorithm>
#include <cstddef>
#include <expected>
#include <functional>
#include <optional>
#include <span>
#include <vector>

#include "orderbook/types.hpp"

namespace orderbook::l2 {

    template <typename Comp>
    class BookSideVector {
    public:
        explicit BookSideVector(std::size_t initialSize) {
            levels_.reserve(initialSize);
        }

        void set(Level level) {
            if (level.second == 0) { // Qty 0 means remove
                remove(level.first);
                return;
            }

            auto it = findPrice(level.first);
            if (foundPrice(it, level.first)) {
                it->second = level.second;
                return;
            }
            
            levels_.insert(it, level);
        }

        void remove(Price price) {
            auto it = findPrice(price);
            if (foundPrice(it, price)) {
                levels_.erase(it);
            }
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
            return levels_.back();
        }        

        std::expected<std::size_t, BooksideError> topNLevel(std::span<Level> out) const {
            if (!isValid()) {
                return std::unexpected(BooksideError::BookInvalid);
            }

            size_t n = std::min(out.size(), levels_.size());
            for (std::size_t i = 0; i < n; ++i) {
                out[i] = levels_[levels_.size() - 1 - i];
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
        std::vector<Level> levels_;
        bool valid{false};


        std::vector<Level>::iterator findPrice(Price price) {
            return std::lower_bound(levels_.begin(), levels_.end(), price, [] (const Level& l, Price p) {
                return Comp{}(l.first, p);
            });
        }

        bool foundPrice(std::vector<Level>::iterator it, Price price) {
            return it != levels_.end() && it->first == price;
        }
    };
}
