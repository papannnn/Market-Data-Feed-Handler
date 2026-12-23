#pragma once

#include <concepts>
#include <cstdint>

namespace logging {

    enum class LogType : std::uint8_t {
        SnapshotLoaded,
        GapRecovering,
        Stopped
    };

    struct LogRecord {
        LogType type{LogType::Stopped};
        std::int64_t value{0};

        bool operator==(const LogRecord&) const = default;
    };

    template <typename T>
    concept LogSink = requires (T& sink, const LogRecord& record) {
        { sink.log(record) } -> std::same_as<void>;
    };

}