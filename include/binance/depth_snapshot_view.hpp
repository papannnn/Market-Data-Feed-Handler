#pragma once

#include "binance/level_range.hpp"
#include "binance/types.hpp"

namespace binance {

    class DepthSnapshotView {
    public:

        SnapshotRootBlock getRootBlock() const {
            return rootBlock_;
        }

        LevelRange bids() const {
            return bids_;
        }

        LevelRange asks() const {
            return asks_;
        }

    private:
        DepthSnapshotView(SnapshotRootBlock rootBlock, LevelRange bids, LevelRange asks): rootBlock_{rootBlock}, bids_{bids}, asks_{asks} {}

        SnapshotRootBlock rootBlock_;
        LevelRange bids_;
        LevelRange asks_;

        friend class SbeDecoder;
    };

}