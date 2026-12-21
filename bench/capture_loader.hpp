#pragma once

#include <charconv>
#include <cstddef>
#include <cstdint>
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

    inline std::vector<std::byte> loadSnapshot(const std::string& path) {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file) {
            throw std::runtime_error("can't open snapshot file: " + path);
        }

        std::vector<std::byte> bytes(static_cast<std::size_t>(file.tellg()));
        file.seekg(0);
        file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        if (!file) {
            throw std::runtime_error("can't read snapshot file: " + path);
        }
        return bytes;
    }

    inline std::vector<std::byte> hexLineToBytes(const std::string& messageStr) {
        std::vector<std::byte> bytes;
        std::string_view s = messageStr;
        auto space = s.find(' ');
        if (space == std::string_view::npos) {
            throw std::runtime_error("invalid line " + messageStr);
        }

        std::string_view hex = s.substr(space + 1);
        for (std::size_t idx = 0; idx < hex.size(); idx += 2) {
            std::uint8_t val{};
            const char* ptr = hex.data() + idx;
            std::from_chars(ptr, ptr + 2, val, 16);
            bytes.push_back(std::byte{val});
        }
        return bytes;
    }

    inline std::vector<std::vector<std::byte>> loadMessageToVectorOfBytes(const std::string& path) {
        std::ifstream file(path);
        if (!file) {
            throw std::runtime_error("can't open capture file: " + path);
        }

        std::string line;
        std::size_t lineNo = 0;
        std::vector<std::vector<std::byte>> result;
        while (std::getline(file, line)) {
            if (lineNo++ <= 5) {
                continue;
            }

            result.push_back(hexLineToBytes(line));
        }

        return result;
    }

    inline std::vector<Message> loadMessage(const std::string& path) {
        std::vector<Message> messages;
        for (const std::vector<std::byte>& bytes : loadMessageToVectorOfBytes(path)) {
            auto result = binance::SbeDecoder::parseDepthDiff(bytes);
            if (!result) {
                throw std::runtime_error("can't decode message in capture: " + path);
            }

            Message msg;
            for (const auto& ask : result->asks()) {
                msg.asks.push_back(ask);
            }

            for (const auto& bid : result->bids()) {
                msg.bids.push_back(bid);
            }

            messages.push_back(std::move(msg));
        }

        return messages;
    }

}