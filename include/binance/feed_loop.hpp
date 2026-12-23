#pragma once

#include <concepts>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

#include "binance/feed_handler.hpp"
#include "logging/log_record.hpp"
#include "orderbook/book_event.hpp"

namespace binance {

    template <typename T>
    concept UpdateSource = requires (T& source) {
        { source.next() } -> std::same_as<std::optional<std::span<const std::byte>>>;
    };

    template <typename T>
    concept SnapshotSource = requires (T& source) {
        { source.fetch() } -> std::same_as<std::vector<std::byte>>;
    };

    enum class StopReason : std::uint8_t {
        StreamEnded,
        SnapshotFailed,
        DecodeError,
        GapAfterRecovery
    };

    template <UpdateSource Updates, SnapshotSource Snapshots, orderbook::BookEventSink Sink, logging::LogSink Log>
    class FeedLoop {
    public:

        explicit FeedLoop(Updates& updates, Snapshots& snapshots, Sink& sink, Log& log): updates_{updates}, 
            snapshots_{snapshots}, log_{log}, feedHandler_{sink} { }

        std::expected<void, StopReason> start() {
            return {};
        }

        std::expected<void, StopReason> step() {
            return {};
        }

    private:
        Updates& updates_;
        Snapshots& snapshots_;
        Log& log_;
        FeedHandler<Sink> feedHandler_;
    };

}