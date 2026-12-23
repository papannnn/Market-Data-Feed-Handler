#pragma once

#include <concepts>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

#include "binance/feed_handler.hpp"
#include "binance/types.hpp"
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
            auto resultOnSnapshot = applySnapshot();
            if (!resultOnSnapshot.has_value()) {
                log_.log(logging::LogRecord{
                    logging::LogType::Stopped,
                    static_cast<std::int64_t>(StopReason::SnapshotFailed)
                });

                return std::unexpected{StopReason::SnapshotFailed};
            }

            return {};
        }

        std::expected<void, StopReason> step() {
            std::optional<std::span<const std::byte>> bytes = updates_.next();
            if (!bytes.has_value()) {
                log_.log(logging::LogRecord{
                    logging::LogType::Stopped,
                    static_cast<std::int64_t>(StopReason::StreamEnded)
                });
                return std::unexpected{StopReason::StreamEnded};
            }

            auto onDepthUpdateResult = feedHandler_.onDepthUpdate(*bytes);
            if (!onDepthUpdateResult.has_value()) {
                log_.log(logging::LogRecord{
                    logging::LogType::Stopped,
                    static_cast<std::int64_t>(StopReason::DecodeError)
                });
                return std::unexpected{StopReason::DecodeError};
            }

            if (*onDepthUpdateResult == SequenceStatus::Gap) {
                log_.log(logging::LogRecord{
                    logging::LogType::GapRecovering,
                    0
                });

                auto onSnapshotResult = applySnapshot();
                if (!onSnapshotResult.has_value()) {
                    log_.log(logging::LogRecord{
                        logging::LogType::Stopped,
                        static_cast<std::int64_t>(StopReason::SnapshotFailed)
                    });
                    return std::unexpected{StopReason::SnapshotFailed};
                }

                onDepthUpdateResult = feedHandler_.onDepthUpdate(*bytes);
                if (!onDepthUpdateResult.has_value()) {
                    log_.log(logging::LogRecord{
                        logging::LogType::Stopped,
                        static_cast<std::int64_t>(StopReason::DecodeError)
                    });
                    return std::unexpected{StopReason::DecodeError};
                }

                if (*onDepthUpdateResult == SequenceStatus::Gap) {
                    log_.log(logging::LogRecord{
                        logging::LogType::Stopped,
                        static_cast<std::int64_t>(StopReason::GapAfterRecovery)
                    });
                    return std::unexpected{StopReason::GapAfterRecovery};
                }
            }

            return {};
        }

    private:
        Updates& updates_;
        Snapshots& snapshots_;
        Log& log_;
        FeedHandler<Sink> feedHandler_;

        std::expected<void, ParseError> applySnapshot() {
            std::vector<std::byte> bytes = snapshots_.fetch();
            auto onSnapshotResult = feedHandler_.onSnapshot(bytes);
            if (!onSnapshotResult.has_value()) {
                return std::unexpected{onSnapshotResult.error()};
            }

            log_.log(logging::LogRecord{
                logging::LogType::SnapshotLoaded,
                static_cast<std::int64_t>(bytes.size())
            });

            return {};
        }
    };

}