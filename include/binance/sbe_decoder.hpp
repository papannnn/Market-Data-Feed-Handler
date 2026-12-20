#pragma once

#include <cstddef>
#include <expected>
#include <span>

#include "binance/consts.hpp"
#include "binance/depth_diff_view.hpp"
#include "binance/depth_snapshot_view.hpp"
#include "binance/helper.hpp"
#include "binance/level_range.hpp"
#include "binance/types.hpp"

namespace binance {

    class SbeDecoder {
    public:

        static std::expected<DepthSnapshotView, ParseError> parseDepthSnapshot(std::span<const std::byte> buffer) {
            std::span<const std::byte> currBuffer = buffer;
            if (currBuffer.size() < 8) {
                return std::unexpected(ParseError::Truncated);
            }

            MessageHeader messageHeader = parseMessageHeader(currBuffer);
            if (messageHeader.templateId != SUPPORTED_SNAPSHOT_TEMPLATE_ID) {
                return std::unexpected(ParseError::UnknownTemplate);
            }

            if (messageHeader.version != SUPPORTED_SNAPSHOT_VERSION) {
                return std::unexpected(ParseError::UnsupportedVersion);
            }

            if (messageHeader.schemaId != SUPPORTED_SNAPSHOT_SCHEMA_ID) {
                return std::unexpected(ParseError::UnknownSchema);
            }

            if (messageHeader.blockLength < SNAPSHOT_ROOT_BLOCK_LENGTH) {
                return std::unexpected(ParseError::RootBlockTooSmall);
            }

            if (currBuffer.size() < messageHeader.blockLength) {
                return std::unexpected(ParseError::Truncated);
            }

            SnapshotRootBlock rootBlock = parseSnapshotRootBlock(messageHeader, currBuffer);
            if (currBuffer.size() < SNAPSHOT_GROUP_HEADER_SIZE) {
                return std::unexpected(ParseError::Truncated);
            }

            GroupHeader bidsHeader = parseGroupHeader<std::uint16_t, std::uint32_t>(currBuffer, SNAPSHOT_GROUP_HEADER_SIZE);
            if (bidsHeader.blockLength < sizeof(LevelEntry)) {
                return std::unexpected(ParseError::EntryBlockTooSmall);
            }

            std::size_t bidsSize = std::size_t{bidsHeader.blockLength} * bidsHeader.numInGroup;
            if (currBuffer.size() < bidsSize) {
                return std::unexpected(ParseError::Truncated);
            }

            LevelRange bidsRange = parseLevelRange(currBuffer, bidsHeader, bidsSize);
            if (currBuffer.size() < SNAPSHOT_GROUP_HEADER_SIZE) {
                return std::unexpected(ParseError::Truncated);
            }

            GroupHeader asksHeader = parseGroupHeader<std::uint16_t, std::uint32_t>(currBuffer, SNAPSHOT_GROUP_HEADER_SIZE);
            if (asksHeader.blockLength < sizeof(LevelEntry)) {
                return std::unexpected(ParseError::EntryBlockTooSmall);
            }

            std::size_t asksSize = std::size_t{asksHeader.blockLength} * asksHeader.numInGroup;
            if (currBuffer.size() < asksSize) {
                return std::unexpected(ParseError::Truncated);
            }

            LevelRange asksRange = parseLevelRange(currBuffer, asksHeader, asksSize);
            return DepthSnapshotView{rootBlock, bidsRange, asksRange};
        }

        static std::expected<DepthDiffView, ParseError>  parseDepthDiff(std::span<const std::byte> buffer) {
            std::span<const std::byte> currBuffer = buffer;
            if (currBuffer.size() < 8) {
                return std::unexpected(ParseError::Truncated);
            }

            MessageHeader messageHeader = parseMessageHeader(currBuffer);

            if (messageHeader.templateId != SUPPORTED_TEMPLATE_ID) {
                return std::unexpected(ParseError::UnknownTemplate);
            }

            if (messageHeader.version != SUPPORTED_VERSION) {
                return std::unexpected(ParseError::UnsupportedVersion);
            }

            if (messageHeader.blockLength < BLOCK_LENGTH) {
                return std::unexpected(ParseError::RootBlockTooSmall);
            }

            if (currBuffer.size() < messageHeader.blockLength) {
                return std::unexpected(ParseError::Truncated);
            }

            DiffRootBlock rootBlock = parseDiffRootBlock(messageHeader, currBuffer);
            if (currBuffer.size() < DIFF_GROUP_HEADER_SIZE) {
                return std::unexpected(ParseError::Truncated);
            }

            GroupHeader bidsHeader = parseGroupHeader<std::uint16_t, std::uint16_t>(currBuffer, DIFF_GROUP_HEADER_SIZE);
            if (bidsHeader.blockLength < sizeof(LevelEntry)) {
                return std::unexpected(ParseError::EntryBlockTooSmall);
            }

            std::size_t bidsSize = std::size_t{bidsHeader.blockLength} * bidsHeader.numInGroup;
            if (currBuffer.size() < bidsSize) {
                return std::unexpected(ParseError::Truncated);
            }

            LevelRange bidsRange = parseLevelRange(currBuffer, bidsHeader, bidsSize);
            if (currBuffer.size() < DIFF_GROUP_HEADER_SIZE) {
                return std::unexpected(ParseError::Truncated);
            }

            GroupHeader asksHeader = parseGroupHeader<std::uint16_t, std::uint16_t>(currBuffer, DIFF_GROUP_HEADER_SIZE);
            if (asksHeader.blockLength < sizeof(LevelEntry)) {
                return std::unexpected(ParseError::EntryBlockTooSmall);
            }

            std::size_t asksSize = std::size_t{asksHeader.blockLength} * asksHeader.numInGroup;
            if (currBuffer.size() < asksSize) {
                return std::unexpected(ParseError::Truncated);
            }

            LevelRange asksRange = parseLevelRange(currBuffer, asksHeader, asksSize);
            return DepthDiffView{bidsRange, asksRange, rootBlock};
        }
    
    private:
        static MessageHeader parseMessageHeader(std::span<const std::byte>& currBuffer) {
            MessageHeader messageHeader;
            messageHeader.blockLength = read<std::uint16_t>(currBuffer.data());
            messageHeader.templateId = read<std::uint16_t>(currBuffer.data() + 2);
            messageHeader.schemaId = read<std::uint16_t>(currBuffer.data() + 4);
            messageHeader.version = read<std::uint16_t>(currBuffer.data() + 6);
            
            currBuffer = currBuffer.subspan(sizeof(MessageHeader));
            return messageHeader;
        }

        static DiffRootBlock parseDiffRootBlock(const MessageHeader& messageHeader, std::span<const std::byte>& currBuffer) {
            DiffRootBlock rootBlock;
            rootBlock.eventTime = read<std::int64_t>(currBuffer.data());
            rootBlock.firstBookUpdateId = read<std::int64_t>(currBuffer.data() + 8);
            rootBlock.lastBookUpdateId = read<std::int64_t>(currBuffer.data() + 16);
            rootBlock.priceExponent = read<std::int8_t>(currBuffer.data() + 24);
            rootBlock.qtyExponent = read<std::int8_t>(currBuffer.data() + 25);
            
            currBuffer = currBuffer.subspan(messageHeader.blockLength);
            return rootBlock;
        }

        static SnapshotRootBlock parseSnapshotRootBlock(const MessageHeader& messageHeader, std::span<const std::byte>& currBuffer) {
            SnapshotRootBlock rootBlock;
            rootBlock.lastUpdateId = read<std::int64_t>(currBuffer.data());
            rootBlock.priceExponent = read<std::int8_t>(currBuffer.data() + 8);
            rootBlock.qtyExponent = read<std::int8_t>(currBuffer.data() + 9);

            currBuffer = currBuffer.subspan(messageHeader.blockLength);
            return rootBlock;
        }

        template <typename BlockLengthType, typename NumInGroupType>
        static GroupHeader parseGroupHeader(std::span<const std::byte>& currBuffer, std::size_t groupHeaderSize) {
            GroupHeader groupHeader;
            groupHeader.blockLength = read<BlockLengthType>(currBuffer.data());
            groupHeader.numInGroup = read<NumInGroupType>(currBuffer.data() + 2);
            currBuffer = currBuffer.subspan(groupHeaderSize);
            return groupHeader;
        }

        static LevelRange parseLevelRange(std::span<const std::byte>& currBuffer, const GroupHeader& groupHeader, std::size_t entrySize) {
            LevelRange levelRange{currBuffer, groupHeader.numInGroup, groupHeader.blockLength};
            currBuffer = currBuffer.subspan(entrySize);
            return levelRange;
        }
    };

}