#pragma once

#include "binance/level_range.hpp"
#include "binance/types.hpp"

namespace binance {

    class DepthDiffView {
    public:

        DiffRootBlock getRootBlock() const {
            return rootBlock_;
        }

        LevelRange bids() const {
            return bids_;
        }

        LevelRange asks() const {
            return asks_;
        }

    private:
        DepthDiffView(LevelRange bids, LevelRange asks, DiffRootBlock rootBlock): rootBlock_{rootBlock}, bids_{bids}, asks_{asks} {}

        DiffRootBlock rootBlock_;
        LevelRange bids_;
        LevelRange asks_;
        friend class SbeDecoder;
    };

}