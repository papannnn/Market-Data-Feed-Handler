#pragma once

#include <algorithm>
#include <cstddef>
#include <expected>
#include <optional>
#include <span>
#include <type_traits>
#include <vector>

#include "orderbook/types.hpp"

namespace orderbook::l2 {

    template <typename Comp, std::size_t Slots>
    class BookSideLadder {
    public:
        static_assert(Slots > 0, "BookSideLadder needs at least one slot");

        BookSideLadder(Price base, Price tick): levels_(Slots), base_{base}, tick_{tick} { }

        BookSideLadder(const BookSideLadder& that) = delete;
        BookSideLadder& operator=(const BookSideLadder& that) = delete;

        BookSideLadder(BookSideLadder&& that) = default;
        BookSideLadder& operator=(BookSideLadder&& that) = default;

        void set(Level level) {
            if (level.second == 0) {
                remove(level.first);
                return;
            }

            std::optional<std::size_t> idx = getIdx(level.first);
            if (!idx.has_value()) {
                return;
            }

            if (levels_[*idx] == 0) {
                ++size_;
            }

            levels_[*idx] = level.second;
            updateBestIdx(*idx);
        }

        void remove(Price price) {
            std::optional<std::size_t> idx = getIdx(price);
            if (!idx.has_value()) {
                return;
            }

            if (levels_[*idx] != 0) {
                --size_;
            }

            levels_[*idx] = 0;
            if (bestIdx_.has_value() && *idx == *bestIdx_) {
                getNewBestIdx();
            }
        }

        void reset() {
            valid_ = false;
            for (std::size_t i = 0; i < levels_.size(); ++i) {
                levels_[i] = 0;
            }
            size_ = 0;
            bestIdx_ = std::nullopt;
        }

        void onSnapshotEvent() {
            valid_ = true;
        }

        std::expected<Level, BooksideError> bestLevel() const {
            if (!valid_) {
                return std::unexpected{BooksideError::BookInvalid};
            }

            if (!bestIdx_.has_value() || size_ == 0) {
                return std::unexpected{BooksideError::BookEmpty};
            }

            return Level{ idxToPrice(*bestIdx_), levels_[*bestIdx_]};
        }

        std::expected<std::size_t, BooksideError> topNLevel(std::span<Level> out) const {
            if (!valid_) {
                return std::unexpected{BooksideError::BookInvalid};
            }

            if (size_ == 0) {
                return 0;
            }

            std::size_t n = std::min(out.size(), size_);
            std::size_t cnt = 0;
            if constexpr (std::is_same_v<Comp, BuySide>) {
                for (std::size_t i = *bestIdx_ + 1; i-- > 0 && cnt < n;) {
                    if (levels_[i] != 0) {
                        out[cnt++] = { idxToPrice(i), levels_[i] };
                    }
                }
            } else {
                for (std::size_t i = *bestIdx_; i < levels_.size() && cnt < n; ++i) {
                    if (levels_[i] != 0) {
                        out[cnt++] = { idxToPrice(i), levels_[i] };
                    }
                }
            }

            return cnt;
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
        std::optional<std::size_t> bestIdx_{std::nullopt};
        bool valid_{false};

        std::optional<std::size_t> getIdx(Price price) const {
            Price offset = price - base_;
            if (offset < 0) {
                return std::nullopt;
            }

            Price idx = offset / tick_;
            if (idx >= static_cast<Price>(Slots)) {
                return std::nullopt;
            }

            return static_cast<std::size_t>(idx);
        }

        void updateBestIdx(std::size_t idx) {
            if (!bestIdx_.has_value()) {
                bestIdx_ = idx;
                return;
            }

            if constexpr (std::is_same_v<BuySide, Comp>) {
                if (idx > *bestIdx_) {
                    bestIdx_ = idx;
                }
            } else {
                if (idx < *bestIdx_) {
                    bestIdx_ = idx;
                }
            }
        }

        void getNewBestIdx() {
            if (size_ == 0) {
                bestIdx_ = std::nullopt;
                return;
            }

            std::size_t currIdx = *bestIdx_;
            if constexpr (std::is_same_v<BuySide, Comp>) {
                for (std::size_t i = currIdx; i-- > 0;) {
                    if (levels_[i] != 0) {
                        bestIdx_ = i;
                        return;
                    }
                }
            } else {
                for (std::size_t i = currIdx; i < levels_.size(); ++i) {
                    if (levels_[i] != 0) {
                        bestIdx_ = i;
                        return;
                    }
                }
            }

            bestIdx_ = std::nullopt;
        }

        Price idxToPrice(std::size_t idx) const {
            return base_ + (static_cast<Price>(idx) * tick_);
        }
    };

}