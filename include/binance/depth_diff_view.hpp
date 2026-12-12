#pragma once

#include <cstddef>
#include <span>

#include "binance/level_range.hpp"
#include "binance/types.hpp"

namespace binance {

    class DepthDiffView {
    public:

        RootBlock getRootBlock() const {

        }

        LevelRange bids() const {

        }

        LevelRange asks() const {

        }

    private:
        DepthDiffView(LevelRange bids, LevelRange asks, RootBlock rootBlock): rootBlock_{rootBlock}, bids_{bids}, asks_{asks} {}

        RootBlock rootBlock_;
        LevelRange bids_;
        LevelRange asks_;
        friend class SbeDecoder;
    };

}