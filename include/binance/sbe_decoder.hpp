#pragma once

#include <cstddef>
#include <expected>
#include <span>

#include "binance/consts.hpp"
#include "binance/depth_diff_view.hpp"
#include "binance/depth_snapshot_view.hpp"
#include "binance/helper.hpp"
#include "binance/types.hpp"

namespace binance {

    class SbeDecoder {
    public:

        static std::expected<DepthSnapshotView, ParseError> parseDepthSnapshot([[maybe_unused]] std::span<const std::byte> buffer) {
            return std::unexpected{ParseError::UnsupportedVersion};
        }

        static std::expected<DepthDiffView, ParseError>  parseDepthDiff(std::span<const std::byte> buffer) {
            std::span<const std::byte> currBuffer = buffer;
            if (currBuffer.size() < 8) {
                return std::unexpected(ParseError::Truncated);
            }

            MessageHeader messageHeader;
            messageHeader.blockLength = read<std::uint16_t>(currBuffer.data());
            messageHeader.templateId = read<std::uint16_t>(currBuffer.data() + 2);
            messageHeader.schemaId = read<std::uint16_t>(currBuffer.data() + 4);
            messageHeader.version = read<std::uint16_t>(currBuffer.data() + 6);

            if (messageHeader.templateId != SUPPORTED_TEMPLATE_ID) {
                return std::unexpected(ParseError::UnknownTemplate);
            }

            if (messageHeader.version != SUPPORTED_VERSION) {
                return std::unexpected(ParseError::UnsupportedVersion);
            }

            if (messageHeader.blockLength < BLOCK_LENGTH) {
                return std::unexpected(ParseError::RootBlockTooSmall);
            }

            currBuffer = currBuffer.subspan(sizeof(MessageHeader));
            if (currBuffer.size() < messageHeader.blockLength) {
                return std::unexpected(ParseError::Truncated);
            }

            DiffRootBlock rootBlock;
            rootBlock.eventTime = read<std::int64_t>(currBuffer.data());
            rootBlock.firstBookUpdateId = read<std::int64_t>(currBuffer.data() + 8);
            rootBlock.lastBookUpdateId = read<std::int64_t>(currBuffer.data() + 16);
            rootBlock.priceExponent = read<std::int8_t>(currBuffer.data() + 24);
            rootBlock.qtyExponent = read<std::int8_t>(currBuffer.data() + 25);
            
            currBuffer = currBuffer.subspan(messageHeader.blockLength);
            if (currBuffer.size() < DIFF_GROUP_HEADER_SIZE) {
                return std::unexpected(ParseError::Truncated);
            }

            GroupHeader bidsHeader;
            bidsHeader.blockLength = read<std::uint16_t>(currBuffer.data());
            bidsHeader.numInGroup = read<std::uint16_t>(currBuffer.data() + 2);
            if (bidsHeader.blockLength < sizeof(LevelEntry)) {
                return std::unexpected(ParseError::EntryBlockTooSmall);
            }
            currBuffer = currBuffer.subspan(DIFF_GROUP_HEADER_SIZE);

            std::size_t bidsSize = std::size_t{bidsHeader.blockLength} * bidsHeader.numInGroup;
            if (currBuffer.size() < bidsSize) {
                return std::unexpected(ParseError::Truncated);
            }

            LevelRange bidsRange{currBuffer, bidsHeader.numInGroup, bidsHeader.blockLength};
            currBuffer = currBuffer.subspan(bidsSize);

            if (currBuffer.size() < DIFF_GROUP_HEADER_SIZE) {
                return std::unexpected(ParseError::Truncated);
            }

            GroupHeader asksHeader;
            asksHeader.blockLength = read<std::uint16_t>(currBuffer.data());
            asksHeader.numInGroup = read<std::uint16_t>(currBuffer.data() + 2);
            if (asksHeader.blockLength < sizeof(LevelEntry)) {
                return std::unexpected(ParseError::EntryBlockTooSmall);
            }

            currBuffer = currBuffer.subspan(DIFF_GROUP_HEADER_SIZE);

            std::size_t asksSize = std::size_t{asksHeader.blockLength} * asksHeader.numInGroup;
            if (currBuffer.size() < asksSize) {
                return std::unexpected(ParseError::Truncated);
            }

            LevelRange asksRange{currBuffer, asksHeader.numInGroup, asksHeader.blockLength};
            currBuffer = currBuffer.subspan(asksSize);

            return DepthDiffView{bidsRange, asksRange, rootBlock};
        }

    };

}