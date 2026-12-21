#pragma once

#include <cstddef>

#include "orderbook/book_event.hpp"
#include "orderbook/l2/orderbook.hpp"

namespace orderbook::l2 {

    template <std::size_t Slots>
    class BookSink {
    public:
        explicit BookSink(Orderbook<Slots>& orderbook): orderbook_{orderbook} {}

        void push([[maybe_unused]] const BookEvent& event) {

        }

    private:
        Orderbook<Slots>& orderbook_;
    };

}