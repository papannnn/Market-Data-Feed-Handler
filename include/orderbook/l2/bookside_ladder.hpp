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
        }

        void reset() {
            valid_ = false;
            for (std::size_t i = 0; i < levels_.size(); ++i) {
                levels_[i] = 0;
            }
            size_ = 0;
        }

        void onSnapshotEvent() {
            valid_ = true;
        }

        std::expected<Level, BooksideError> bestLevel() const {
            if (!valid_) {
                return std::unexpected{BooksideError::BookInvalid};
            }

            if (size_ == 0) {
                return std::unexpected{BooksideError::BookEmpty};
            }

            if constexpr (std::is_same_v<Comp, BuySide>) {
                for (std::size_t i = levels_.size(); i-- > 0;) {
                    if (levels_[i] != 0) {
                        return Level{ idxToPrice(i), levels_[i] };
                    }
                }
            } else {
                for (std::size_t i = 0; i < levels_.size(); i++) {
                    if (levels_[i] != 0) {
                        return Level{ idxToPrice(i), levels_[i] };
                    }
                }
            }

            return std::unexpected{BooksideError::BookInvalid};
        }

        std::expected<std::size_t, BooksideError> topNLevel(std::span<Level> out) const {
            if (!valid_) {
                return std::unexpected{BooksideError::BookInvalid};
            }

            std::size_t n = std::min(out.size(), size_);
            std::size_t cnt = 0;
            if constexpr (std::is_same_v<Comp, BuySide>) {
                for (std::size_t i = levels_.size(); i-- > 0 && cnt < n;) {
                    if (levels_[i] != 0) {
                        out[cnt++] = { idxToPrice(i), levels_[i] };
                    }
                }
            } else {
                for (std::size_t i = 0; i < levels_.size() && cnt < n; ++i) {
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

        Price idxToPrice(std::size_t idx) const {
            return base_ + (static_cast<Price>(idx) * tick_);
        }
    };

}