#pragma once

#include <cstddef>
#include <expected>
#include <span>

#include "binance/sequence_rules.hpp"
#include "binance/types.hpp"

#include "orderbook/book_event.hpp"

namespace binance {

    template <typename Sink>
    class FeedHandler {
    public:

        explicit FeedHandler(Sink& sink): sink_{sink} {}

        std::expected<void, ParseError> onSnapshot([[maybe_unused]] std::span<const std::byte> buf) {
            return std::unexpected{ParseError::Truncated};
        }

        std::expected<SequenceStatus, ParseError> onDepthUpdate([[maybe_unused]] std::span<const std::byte> buf) {
            return std::unexpected{ParseError::Truncated};
        }

    private:
        SequenceRules sequenceRules_{};
        Sink& sink_;
    };

}