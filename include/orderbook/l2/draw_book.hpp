#pragma once

#include <iomanip>
#include <ostream>

#include "orderbook/l2/book_frame.hpp"

namespace orderbook::l2 {

    template <std::size_t N>
    void drawBook(std::ostream& os, const BookFrame<N>& bookFrame) {
        // move the cursor to the top-left corner
        // clear the whole screen
        os << "\x1b[H\x1b[2J";

        bool valid = bookFrame.valid;
        if (!valid) {
            os << "Book not valid" << std::endl;
            return;
        }

        auto bestAsk = bookFrame.asks[0].price;
        auto bestBid = bookFrame.bids[0].price;
        double spread = (static_cast<double>(bestAsk) / 1e8) - (static_cast<double>(bestBid) / 1e8);

        os << "    PRICE    QTY" << std::endl;
        for (std::size_t i = bookFrame.askCnt; i-- > 0;) {
            os << "ASK " << std::fixed << std::setprecision(2) << static_cast<double>(bookFrame.asks[i].price) / 1e8 << " " << std::setprecision(5) << static_cast<double>(bookFrame.asks[i].qty) / 1e8 << std::endl;
        }

        os << std::fixed << std::setprecision(2) << "  ---spread " << spread << "---" << std::endl;

        for (std::size_t i = 0; i < bookFrame.bidCnt; ++i) {
            os << "BID " << std::fixed << std::setprecision(2) << static_cast<double>(bookFrame.bids[i].price) / 1e8 << " " << std::setprecision(5) << static_cast<double>(bookFrame.bids[i].qty) / 1e8 << std::endl;
        }
    }
    
}