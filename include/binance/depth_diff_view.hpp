#pragma once

#include "binance/level_range.hpp"
#include "binance/types.hpp"

namespace binance {

    class DepthDiffView {
    public:

        RootBlock getRootBlock() const {
            return rootBlock_;
        }

        LevelRange bids() const {
            return bids_;
        }

        LevelRange asks() const {
            return asks_;
        }

    private:
        DepthDiffView(LevelRange bids, LevelRange asks, RootBlock rootBlock): rootBlock_{rootBlock}, bids_{bids}, asks_{asks} {}

        RootBlock rootBlock_;
        LevelRange bids_;
        LevelRange asks_;
        friend class SbeDecoder;
    };

}