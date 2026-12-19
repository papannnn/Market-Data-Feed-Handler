#pragma once

#include <cstddef>
#include <expected>
#include <span>
#include <utility>

#include "orderbook/l2/bookside_ladder.hpp"
#include "orderbook/types.hpp"

namespace orderbook::l2 {

    template <std::size_t Slots>
    class Orderbook {
    public:

        explicit Orderbook(Price base, Price tick): bookSideAsk_{base, tick}, bookSideBid_{base, tick} {}

        Orderbook(const Orderbook& that) = delete;
        Orderbook& operator=(const Orderbook& that) = delete;

        Orderbook(Orderbook&& that) = default;
        Orderbook& operator=(Orderbook&& that) = default;

        void set(Side side, Level level) {
            if (side == Side::Ask) {
                bookSideAsk_.set(level);
            } else if (side == Side::Bid) {
                bookSideBid_.set(level);
            }
        }

        void remove(Side side, Price price) {
            if (side == Side::Ask) {
                bookSideAsk_.remove(price);
            } else if (side == Side::Bid) {
                bookSideBid_.remove(price);
            }
        }

        void reset() {
            bookSideAsk_.reset();
            bookSideBid_.reset();
        }

        void onSnapshotEvent() {
            bookSideAsk_.onSnapshotEvent();
            bookSideBid_.onSnapshotEvent();
        }

        std::expected<Level, BooksideError> bestAsk() const {
            return bookSideAsk_.bestLevel();
        }

        std::expected<Level, BooksideError> bestBid() const {
            return bookSideBid_.bestLevel();
        }

        std::expected<std::size_t, BooksideError> topNAsk(std::span<Level> out) const {
            return bookSideAsk_.topNLevel(out);
        }

        std::expected<std::size_t, BooksideError> topNBid(std::span<Level> out) const {
            return bookSideBid_.topNLevel(out);
        }

        std::size_t askSize() const {
            return bookSideAsk_.size();
        }

        std::size_t bidSize() const {
            return bookSideBid_.size();
        }

        bool isValid() const {
            return bookSideAsk_.isValid() && bookSideBid_.isValid();
        }

    private:
        BookSideLadder<SellSide, Slots> bookSideAsk_;
        BookSideLadder<BuySide, Slots> bookSideBid_;
    };

}