#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "binance/level_range.hpp"
#include "binance/sbe_decoder.hpp"
#include "binance/sequence_rules.hpp"
#include "binance/types.hpp"

#include "orderbook/book_event.hpp"
#include "orderbook/types.hpp"

namespace binance {

    template <orderbook::BookEventSink Sink>
    class FeedHandler {
    public:

        explicit FeedHandler(Sink& sink): sink_{sink} {}

        std::expected<void, ParseError> onSnapshot(std::span<const std::byte> buf) {
            auto parseResult = SbeDecoder::parseDepthSnapshot(buf);
            if (!parseResult.has_value()) {
                return std::unexpected{parseResult.error()};
            }
            
            LevelRange bids = parseResult->bids();
            for (orderbook::Level bid : bids) {
                sink_.push({
                    orderbook::BookEventType::SetLevel,
                    orderbook::Side::Bid,
                    bid.first,
                    bid.second
                });
            }

            LevelRange asks = parseResult->asks();
            for (orderbook::Level ask : asks) {
                sink_.push({
                    orderbook::BookEventType::SetLevel,
                    orderbook::Side::Ask,
                    ask.first,
                    ask.second
                });
            }

            SnapshotRootBlock root = parseResult->getRootBlock();
            priceExp_ = root.priceExponent;
            qtyExp_ = root.qtyExponent;
            sequenceRules_.onSnapshot(root.lastUpdateId);

            sink_.push({
                orderbook::BookEventType::SnapshotEnd,
                orderbook::Side::Ask,
                0,
                0
            });

            return {};
        }

        std::expected<SequenceStatus, ParseError> onDepthUpdate(std::span<const std::byte> buf) {
            auto parseResult = SbeDecoder::parseDepthDiff(buf);
            if (!parseResult.has_value()) {
                sink_.push({
                    orderbook::BookEventType::Reset,
                    orderbook::Side::Ask,
                    0,
                    0
                });
                return std::unexpected{parseResult.error()};
            }

            DiffRootBlock root = parseResult->getRootBlock();
            SequenceStatus status = sequenceRules_.onDepthUpdate(root.firstBookUpdateId, root.lastBookUpdateId);
            if (status == SequenceStatus::Drop) {
                return SequenceStatus::Drop;
            }

            if (status == SequenceStatus::Gap) {
                sink_.push({
                    orderbook::BookEventType::Reset,
                    orderbook::Side::Ask,
                    0,
                    0
                });

                return SequenceStatus::Gap;
            }

            if (!priceExp_.has_value() || root.priceExponent != *priceExp_) {
                sink_.push({
                    orderbook::BookEventType::Reset,
                    orderbook::Side::Ask,
                    0,
                    0
                });
                return std::unexpected{ParseError::ExponentMismatched};
            }

            if (!qtyExp_.has_value() || root.qtyExponent != *qtyExp_) {
                sink_.push({
                    orderbook::BookEventType::Reset,
                    orderbook::Side::Ask,
                    0,
                    0
                });
                return std::unexpected{ParseError::ExponentMismatched};
            }

            LevelRange bids = parseResult->bids();
            for (orderbook::Level bid : bids) {
                sink_.push({
                    orderbook::BookEventType::SetLevel,
                    orderbook::Side::Bid,
                    bid.first,
                    bid.second
                });
            }

            LevelRange asks = parseResult->asks();
            for (orderbook::Level ask : asks) {
                sink_.push({
                    orderbook::BookEventType::SetLevel,
                    orderbook::Side::Ask,
                    ask.first,
                    ask.second
                });
            }

            return SequenceStatus::Apply;
        }

    private:
        SequenceRules sequenceRules_{};
        Sink& sink_;
        std::optional<std::int8_t> priceExp_;
        std::optional<std::int8_t> qtyExp_;
    };

}