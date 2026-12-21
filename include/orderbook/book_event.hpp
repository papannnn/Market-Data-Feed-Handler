#pragma once

#include <concepts>
#include <cstdint>

#include "orderbook/types.hpp"

namespace orderbook {

    enum class BookEventType : std::uint8_t {
        Reset,
        SetLevel,
        SnapshotEnd
    };

    struct BookEvent {
        BookEventType type{BookEventType::Reset};
        Side side{Side::Ask};
        Price price{0};
        Quantity qty{0};

        bool operator==(const BookEvent&) const = default;
    };

    template <typename T>
    concept BookEventSink = requires (T& sink, const BookEvent& event) {
        { sink.push(event) } -> std::same_as<void>;
    };

}