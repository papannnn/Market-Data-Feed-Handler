#pragma once

#include <cstddef>

#include "orderbook/book_event.hpp"
#include "orderbook/l2/orderbook.hpp"

namespace orderbook::l2 {

    template <std::size_t Slots>
    class BookSink {
    public:
        explicit BookSink(Orderbook<Slots>& orderbook): orderbook_{orderbook} {}

        void push(const BookEvent& event) {
            switch (event.type) {
            case orderbook::BookEventType::Reset:
                orderbook_.reset();
                break;
            case orderbook::BookEventType::SetLevel:
                orderbook_.set(event.side, { event.price, event.qty });
                break;
            case orderbook::BookEventType::SnapshotEnd:
                orderbook_.onSnapshotEvent();
                break;
            }
        }

    private:
        Orderbook<Slots>& orderbook_;
    };

}