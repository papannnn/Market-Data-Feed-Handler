#pragma once

#include <charconv>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "orderbook/types.hpp"
#include "binance/sbe_decoder.hpp"

namespace bench {

    struct Message {
        std::vector<orderbook::Level> bids;
        std::vector<orderbook::Level> asks;
    };

    inline std::vector<Message> loadMessage(const std::string& path) {
        std::ifstream file(path);
        if (!file) {
            throw std::runtime_error("can't open capture file: " + path);
        }

        std::string line;
        std::size_t lineNo = 0;
        std::vector<std::byte> bytes;
        std::vector<Message> messages;
        while (std::getline(file, line)) {
            bytes.clear();
            if (lineNo++ <= 5) {
                continue;
            }

            std::string_view s = line;
            auto space = s.find(' ');
            if (space == std::string_view::npos) {
                throw std::runtime_error("invalid line " + line);
            }

            Message msg;
            std::string_view hex = s.substr(space + 1);
            for (std::size_t idx = 0; idx < hex.size(); idx += 2) {
                std::uint8_t val{};
                const char* ptr = hex.data() + idx;
                std::from_chars(ptr, ptr + 2, val, 16);
                bytes.push_back(std::byte{val});
            }

            auto result = binance::SbeDecoder::parseDepthDiff(bytes);
            if (result) {
                for (const auto& ask : result->asks()) {
                    msg.asks.push_back(ask);
                }

                for (const auto& bid : result->bids()) {
                    msg.bids.push_back(bid);
                }

                messages.push_back(std::move(msg));
            } else {
                std::cout << "Fail to parse" << std::endl;
            }
        }

        return messages;
    }

}